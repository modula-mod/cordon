/* cordon_one_redirect.c — deployment shim for the frozen Cordon One RC1 binary.
 *
 * The RC1 runtime (compiler net builtins) binds its HTTP listener to
 * INADDR_ANY (0.0.0.0) and persists HTTP sessions under the fixed prefix
 * /tmp/cordon_one_sess_<session_id>.{cinf,cnod}. Rather than modify the frozen
 * RC1 sources, this tiny LD_PRELOAD shim enforces the deployment policy:
 *
 *   1. Loopback only: any IPv4 bind to INADDR_ANY is rewritten to 127.0.0.1
 *      (disable with CORDON_BIND_ANY=1, never recommended).
 *   2. Durable state: /tmp/cordon_one_sess_<id>.<ext> is redirected to
 *      $CORDON_STATE_DIR/sessions/cordon_one_sess_<id>.<ext>, so sessions
 *      survive restarts and PrivateTmp=true, and land in the backed-up
 *      state directory. Session ids containing '/', '\' or '..' are refused.
 *
 * libstdc++ file streams open files through fopen(), which is interposed here.
 * Build: gcc -shared -fPIC -O2 -o cordon_one_redirect.so cordon_one_redirect.c -ldl
 */
#define _GNU_SOURCE
#include <dlfcn.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include <limits.h>
#include <netinet/in.h>
#include <sys/socket.h>
#include <sys/stat.h>

static const char TMP_PREFIX[] = "/tmp/cordon_one_sess_";

static int session_id_ok(const char *rest) {
    /* rest = "<id>.cinf" or "<id>.cnod" */
    size_t n = strlen(rest);
    if (n == 0 || n > 200) return 0;
    if (strstr(rest, "..") != NULL) return 0;
    for (size_t i = 0; i < n; i++) {
        unsigned char c = (unsigned char)rest[i];
        if (c == '/' || c == '\\' || c < 0x20 || c == 0x7f) return 0;
    }
    return 1;
}

static const char *remap(const char *path, char *buf, size_t buflen) {
    if (path == NULL) return path;
    const char *dir = getenv("CORDON_STATE_DIR");
    if (dir == NULL || dir[0] == '\0') return path;
    size_t plen = sizeof(TMP_PREFIX) - 1;
    if (strncmp(path, TMP_PREFIX, plen) != 0) return path;
    const char *rest = path + plen;
    if (!session_id_ok(rest)) {
        /* Refuse traversal: point at a path that cannot be opened. */
        snprintf(buf, buflen, "%s/sessions/.rejected_session_id", dir);
        return buf;
    }
    char sessions[PATH_MAX];
    snprintf(sessions, sizeof(sessions), "%s/sessions", dir);
    mkdir(dir, 0750);
    mkdir(sessions, 0750);
    snprintf(buf, buflen, "%s/cordon_one_sess_%s", sessions, rest);
    return buf;
}

FILE *fopen(const char *path, const char *mode) {
    static FILE *(*real)(const char *, const char *);
    if (!real) real = (FILE *(*)(const char *, const char *))dlsym(RTLD_NEXT, "fopen");
    char buf[PATH_MAX];
    return real(remap(path, buf, sizeof(buf)), mode);
}

FILE *fopen64(const char *path, const char *mode) {
    static FILE *(*real)(const char *, const char *);
    if (!real) real = (FILE *(*)(const char *, const char *))dlsym(RTLD_NEXT, "fopen64");
    if (!real) real = (FILE *(*)(const char *, const char *))dlsym(RTLD_NEXT, "fopen");
    char buf[PATH_MAX];
    return real(remap(path, buf, sizeof(buf)), mode);
}

int bind(int fd, const struct sockaddr *addr, socklen_t len) {
    static int (*real)(int, const struct sockaddr *, socklen_t);
    if (!real) real = (int (*)(int, const struct sockaddr *, socklen_t))dlsym(RTLD_NEXT, "bind");
    const char *any = getenv("CORDON_BIND_ANY");
    if (addr != NULL && addr->sa_family == AF_INET && len >= sizeof(struct sockaddr_in) &&
        !(any && strcmp(any, "1") == 0)) {
        struct sockaddr_in copy;
        memcpy(&copy, addr, sizeof(copy));
        if (copy.sin_addr.s_addr == htonl(INADDR_ANY)) {
            copy.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
            return real(fd, (const struct sockaddr *)&copy, len);
        }
    }
    return real(fd, addr, len);
}
