/* cordon_one_gateway.c — loopback front door for the frozen Cordon One RC1 API.
 *
 * RC1's native server (one/one_server.cor) exposes exactly:
 *   GET  /health            POST /v1/chat
 *   POST /v1/session/save   POST /v1/session/load
 * and keeps ONE in-process conversational state (Nodus memory + stream) that
 * every request shares; session_id only names the file used by save/load.
 *
 * This gateway listens on 127.0.0.1:<listen> only and forwards to the RC1
 * backend on 127.0.0.1:<backend>, adding operator aliases without touching
 * the frozen RC1 sources:
 *   POST /chat    -> POST /v1/chat      (identical behaviour)
 *   GET  /status  -> GET  /health  + gateway fields (backend pid, state dir)
 *   GET  /memory  -> snapshot the live Nodus memory (via the backend's own
 *                    /v1/session/save into sessions/cordon_one_sess___memory_snapshot)
 *                    and return the CNOD records as JSON.
 * It also enforces a request-size cap (default 64 KiB, matching RC1's 64 KiB
 * read limit) and an optional bearer token (CORDON_API_TOKEN) for every path
 * except GET /health.
 *
 * Build: gcc -O2 -Wall -Wextra -o cordon-one-gateway cordon_one_gateway.c
 */
#define _GNU_SOURCE
#include <arpa/inet.h>
#include <errno.h>
#include <netinet/in.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <sys/socket.h>
#include <sys/time.h>
#include <unistd.h>

static int g_backend_port = 8081;
static long g_max_body = 65536;
static const char *g_token = NULL;
static const char *g_state_dir = NULL;
static long g_backend_pid = 0;

static int listen_loopback(int port) {
    int fd = socket(AF_INET, SOCK_STREAM, 0);
    if (fd < 0) return -1;
    int opt = 1;
    setsockopt(fd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));
    struct sockaddr_in a;
    memset(&a, 0, sizeof(a));
    a.sin_family = AF_INET;
    a.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
    a.sin_port = htons((uint16_t)port);
    if (bind(fd, (struct sockaddr *)&a, sizeof(a)) < 0) { close(fd); return -1; }
    if (listen(fd, 64) < 0) { close(fd); return -1; }
    return fd;
}

static int connect_backend(void) {
    int fd = socket(AF_INET, SOCK_STREAM, 0);
    if (fd < 0) return -1;
    struct sockaddr_in a;
    memset(&a, 0, sizeof(a));
    a.sin_family = AF_INET;
    a.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
    a.sin_port = htons((uint16_t)g_backend_port);
    if (connect(fd, (struct sockaddr *)&a, sizeof(a)) < 0) { close(fd); return -1; }
    struct timeval tv = { .tv_sec = 120, .tv_usec = 0 };
    setsockopt(fd, SOL_SOCKET, SO_RCVTIMEO, &tv, sizeof(tv));
    return fd;
}

static int write_all(int fd, const char *buf, size_t n) {
    size_t off = 0;
    while (off < n) {
        ssize_t w = send(fd, buf + off, n - off, MSG_NOSIGNAL);
        if (w <= 0) return -1;
        off += (size_t)w;
    }
    return 0;
}

static void reply(int cfd, const char *status, const char *body) {
    char hdr[256];
    int n = snprintf(hdr, sizeof(hdr),
        "HTTP/1.1 %s\r\nContent-Type: application/json\r\nContent-Length: %zu\r\nConnection: close\r\n\r\n",
        status, strlen(body));
    write_all(cfd, hdr, (size_t)n);
    write_all(cfd, body, strlen(body));
}

static long content_length(const char *req, size_t hdr_end) {
    /* search headers case-insensitively */
    for (size_t i = 0; i + 15 < hdr_end; i++) {
        if ((i == 0 || req[i - 1] == '\n') && strncasecmp(req + i, "content-length:", 15) == 0) {
            return strtol(req + i + 15, NULL, 10);
        }
    }
    return 0;
}

static int header_value(const char *req, size_t hdr_end, const char *name, char *out, size_t outlen) {
    size_t nl = strlen(name);
    for (size_t i = 0; i + nl < hdr_end; i++) {
        if ((i == 0 || req[i - 1] == '\n') && strncasecmp(req + i, name, nl) == 0) {
            size_t j = i + nl;
            while (j < hdr_end && (req[j] == ' ' || req[j] == '\t')) j++;
            size_t k = j;
            while (k < hdr_end && req[k] != '\r' && req[k] != '\n') k++;
            size_t n = k - j;
            if (n >= outlen) n = outlen - 1;
            memcpy(out, req + j, n);
            out[n] = '\0';
            return 1;
        }
    }
    return 0;
}

/* Read one full HTTP request (headers + Content-Length body). Returns length or -1. */
static long read_request(int fd, char *buf, size_t cap, size_t *hdr_end_out) {
    size_t got = 0;
    long hdr_end = -1;
    long clen = 0;
    for (;;) {
        if (got >= cap) return -2; /* too large */
        ssize_t n = recv(fd, buf + got, cap - got, 0);
        if (n <= 0) break;
        got += (size_t)n;
        if (hdr_end < 0) {
            for (size_t i = 0; i + 3 < got; i++) {
                if (memcmp(buf + i, "\r\n\r\n", 4) == 0) { hdr_end = (long)i; break; }
            }
            if (hdr_end >= 0) {
                clen = content_length(buf, (size_t)hdr_end);
                if (clen < 0 || clen > g_max_body) return -2;
            }
        }
        if (hdr_end >= 0 && (long)(got - ((size_t)hdr_end + 4)) >= clen) break;
    }
    if (hdr_end < 0) return -1;
    *hdr_end_out = (size_t)hdr_end;
    return (long)got;
}

/* Forward raw request bytes to backend and relay the full response. */
static int forward(int cfd, const char *req, size_t len, char *resp_capture, size_t cap, size_t *resp_len) {
    int bfd = connect_backend();
    if (bfd < 0) {
        if (cfd >= 0) reply(cfd, "502 Bad Gateway", "{\"error\":\"backend_unavailable\"}");
        return -1;
    }
    if (write_all(bfd, req, len) < 0) { close(bfd); if (cfd >= 0) reply(cfd, "502 Bad Gateway", "{\"error\":\"backend_write_failed\"}"); return -1; }
    size_t total = 0;
    for (;;) {
        char tmp[8192];
        ssize_t n = recv(bfd, tmp, sizeof(tmp), 0);
        if (n <= 0) break;
        if (cfd >= 0 && write_all(cfd, tmp, (size_t)n) < 0) break;
        if (resp_capture && total + (size_t)n < cap) { memcpy(resp_capture + total, tmp, (size_t)n); }
        total += (size_t)n;
    }
    close(bfd);
    if (resp_len) *resp_len = total;
    if (resp_capture) resp_capture[total < cap ? total : cap - 1] = '\0';
    return 0;
}

static void json_escape_to(const char *s, char *out, size_t outlen) {
    size_t o = 0;
    for (size_t i = 0; s[i] && o + 7 < outlen; i++) {
        unsigned char c = (unsigned char)s[i];
        if (c == '"' || c == '\\') { out[o++] = '\\'; out[o++] = (char)c; }
        else if (c == '\n') { out[o++] = '\\'; out[o++] = 'n'; }
        else if (c == '\r') { out[o++] = '\\'; out[o++] = 'r'; }
        else if (c == '\t') { out[o++] = '\\'; out[o++] = 't'; }
        else if (c < 0x20) { o += (size_t)snprintf(out + o, outlen - o, "\\u%04x", c); }
        else out[o++] = (char)c;
    }
    out[o] = '\0';
}

static const char *status_name(int st) {
    if (st == 0) return "ACTIVE";
    if (st == 1) return "SUPERSEDED";
    return "CONFLICT";
}

static void snapshot_path(char *out, size_t n) {
    if (g_state_dir && g_state_dir[0]) snprintf(out, n, "%s/sessions/cordon_one_sess___memory_snapshot.cnod", g_state_dir);
    else snprintf(out, n, "/tmp/cordon_one_sess___memory_snapshot.cnod");
}

static void handle_memory(int cfd) {
    static const char save_req[] =
        "POST /v1/session/save HTTP/1.1\r\nHost: 127.0.0.1\r\nContent-Type: application/json\r\n"
        "Content-Length: 34\r\nConnection: close\r\n\r\n{\"session_id\":\"__memory_snapshot\"}";
    char resp[4096];
    size_t rlen = 0;
    if (forward(-1, save_req, strlen(save_req), resp, sizeof(resp), &rlen) < 0 || strstr(resp, "\"saved\":true") == NULL) {
        reply(cfd, "502 Bad Gateway", "{\"error\":\"snapshot_failed\"}");
        return;
    }
    char path[4096];
    snapshot_path(path, sizeof(path));
    FILE *f = fopen(path, "r");
    if (!f) { reply(cfd, "500 Internal Server Error", "{\"error\":\"snapshot_unreadable\"}"); return; }
    size_t cap = 1 << 20;
    char *body = malloc(cap);
    if (!body) { fclose(f); reply(cfd, "500 Internal Server Error", "{\"error\":\"oom\"}"); return; }
    size_t o = 0;
    char line[16384];
    long turn = 0, declared = 0, count = 0;
    if (fgets(line, sizeof(line), f)) {
        if (strncmp(line, "CNOD1\t", 6) == 0) sscanf(line + 6, "%ld\t%ld", &turn, &declared);
    }
    o += (size_t)snprintf(body + o, cap - o, "{\"format\":\"CNOD1\",\"turn_counter\":%ld,\"records\":[", turn);
    while (fgets(line, sizeof(line), f)) {
        size_t L = strlen(line);
        while (L > 0 && (line[L - 1] == '\n' || line[L - 1] == '\r')) line[--L] = '\0';
        if (L == 0) continue;
        char *cols[8];
        int nc = 0;
        cols[nc++] = line;
        for (size_t i = 0; i < L && nc < 8; i++) {
            if (line[i] == '\t') { line[i] = '\0'; cols[nc++] = line + i + 1; }
        }
        if (nc < 8) continue;
        char ek[2048], ev[8192], es[2048];
        json_escape_to(cols[0], ek, sizeof(ek));
        json_escape_to(cols[2], ev, sizeof(ev));
        json_escape_to(cols[3], es, sizeof(es));
        if (o + 16384 > cap) break;
        o += (size_t)snprintf(body + o, cap - o,
            "%s{\"key\":\"%s\",\"value\":\"%s\",\"source\":\"%s\",\"turn\":%ld,\"version\":%ld,\"status\":\"%s\"}",
            count ? "," : "", ek, ev, es, strtol(cols[4], NULL, 10), strtol(cols[6], NULL, 10), status_name(atoi(cols[7])));
        count++;
    }
    fclose(f);
    o += (size_t)snprintf(body + o, cap - o, "],\"nodus_records\":%ld}", count);
    reply(cfd, "200 OK", body);
    free(body);
}

static void handle_status(int cfd) {
    static const char hreq[] = "GET /health HTTP/1.1\r\nHost: 127.0.0.1\r\nConnection: close\r\n\r\n";
    char resp[8192];
    size_t rlen = 0;
    if (forward(-1, hreq, strlen(hreq), resp, sizeof(resp), &rlen) < 0) {
        reply(cfd, "502 Bad Gateway", "{\"error\":\"backend_unavailable\"}");
        return;
    }
    char *b = strstr(resp, "\r\n\r\n");
    if (!b || strncmp(resp, "HTTP/1.1 200", 12) != 0) {
        reply(cfd, "502 Bad Gateway", "{\"error\":\"backend_unhealthy\"}");
        return;
    }
    b += 4;
    size_t bl = strlen(b);
    while (bl > 0 && (b[bl - 1] == '\n' || b[bl - 1] == '\r' || b[bl - 1] == ' ')) b[--bl] = '\0';
    if (bl == 0 || b[bl - 1] != '}') { reply(cfd, "502 Bad Gateway", "{\"error\":\"backend_bad_health\"}"); return; }
    b[bl - 1] = '\0';
    char out[9000];
    char edir[4096];
    json_escape_to(g_state_dir ? g_state_dir : "", edir, sizeof(edir));
    snprintf(out, sizeof(out), "%s,\"gateway\":\"cordon-one-gateway\",\"backend_pid\":%ld,\"state_dir\":\"%s\"}", b, g_backend_pid, edir);
    reply(cfd, "200 OK", out);
}

static int authorized(const char *req, size_t hdr_end) {
    if (!g_token || !g_token[0]) return 1;
    char hv[1024];
    if (!header_value(req, hdr_end, "authorization:", hv, sizeof(hv))) return 0;
    char want[1024];
    snprintf(want, sizeof(want), "Bearer %s", g_token);
    if (strlen(hv) != strlen(want)) return 0;
    unsigned char diff = 0;
    for (size_t i = 0; i < strlen(want); i++) diff |= (unsigned char)(hv[i] ^ want[i]);
    return diff == 0;
}

int main(int argc, char **argv) {
    int listen_port = 8080;
    for (int i = 1; i < argc; i++) {
        if (strcmp(argv[i], "--listen") == 0 && i + 1 < argc) listen_port = atoi(argv[++i]);
        else if (strcmp(argv[i], "--backend") == 0 && i + 1 < argc) g_backend_port = atoi(argv[++i]);
        else if (strcmp(argv[i], "--max-body") == 0 && i + 1 < argc) g_max_body = strtol(argv[++i], NULL, 10);
    }
    g_token = getenv("CORDON_API_TOKEN");
    g_state_dir = getenv("CORDON_STATE_DIR");
    const char *bp = getenv("CORDON_BACKEND_PID");
    if (bp) g_backend_pid = strtol(bp, NULL, 10);
    signal(SIGPIPE, SIG_IGN);

    int lfd = listen_loopback(listen_port);
    if (lfd < 0) {
        fprintf(stderr, "gateway: failed to bind 127.0.0.1:%d: %s\n", listen_port, strerror(errno));
        return 1;
    }
    printf("CORDON_ONE_GATEWAY_READY listen=127.0.0.1:%d backend=127.0.0.1:%d auth=%s\n",
           listen_port, g_backend_port, (g_token && g_token[0]) ? "bearer" : "off");
    fflush(stdout);

    size_t cap = (size_t)g_max_body + 16384;
    char *buf = malloc(cap + 1);
    if (!buf) return 1;
    for (;;) {
        int cfd = accept(lfd, NULL, NULL);
        if (cfd < 0) continue;
        struct timeval tv = { .tv_sec = 10, .tv_usec = 0 };
        setsockopt(cfd, SOL_SOCKET, SO_RCVTIMEO, &tv, sizeof(tv));
        size_t hdr_end = 0;
        long n = read_request(cfd, buf, cap, &hdr_end);
        if (n == -2) { reply(cfd, "413 Payload Too Large", "{\"error\":\"request_too_large\"}"); close(cfd); continue; }
        if (n < 0) { close(cfd); continue; }
        buf[n] = '\0';

        char method[16] = {0}, path[2048] = {0};
        sscanf(buf, "%15s %2047s", method, path);
        char *q = strchr(path, '?');
        if (q) *q = '\0';

        int is_health = strcmp(method, "GET") == 0 && strcmp(path, "/health") == 0;
        if (!is_health && !authorized(buf, hdr_end)) {
            reply(cfd, "401 Unauthorized", "{\"error\":\"unauthorized\"}");
            close(cfd);
            continue;
        }
        if (strcmp(method, "GET") == 0 && strcmp(path, "/memory") == 0) {
            handle_memory(cfd);
        } else if (strcmp(method, "GET") == 0 && strcmp(path, "/status") == 0) {
            handle_status(cfd);
        } else if (strcmp(path, "/chat") == 0) {
            /* rewrite POST /chat -> POST /v1/chat */
            const char *sp = strchr(buf, ' ');
            size_t prefix = (size_t)(sp - buf) + 1;
            const char *rest = buf + prefix + strlen("/chat");
            size_t rest_len = (size_t)n - (prefix + strlen("/chat"));
            size_t newlen = prefix + strlen("/v1/chat") + rest_len;
            char *nb = malloc(newlen);
            if (nb) {
                memcpy(nb, buf, prefix);
                memcpy(nb + prefix, "/v1/chat", strlen("/v1/chat"));
                memcpy(nb + prefix + strlen("/v1/chat"), rest, rest_len);
                forward(cfd, nb, newlen, NULL, 0, NULL);
                free(nb);
            }
        } else {
            forward(cfd, buf, (size_t)n, NULL, 0, NULL);
        }
        close(cfd);
    }
}
