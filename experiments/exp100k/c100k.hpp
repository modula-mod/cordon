#pragma once
#include <algorithm>
#include <cassert>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <numeric>
#include <queue>
#include <random>
#include <sstream>
#include <string>
#include <unordered_map>
#include <vector>
#include <omp.h>
#include <sys/resource.h>

namespace c100k {

inline uint16_t f32_to_f16(float f) {
    uint32_t x;
    std::memcpy(&x, &f, 4);
    uint16_t sign = (uint16_t)((x >> 16) & 0x8000);
    int exp = ((x >> 23) & 0xFF) - 127 + 15;
    uint32_t mant = x & 0x7FFFFF;
    if (exp <= 0) {
        if (exp < -10) return sign;
        mant = (mant | 0x800000) >> (1 - exp);
        return sign | (uint16_t)((mant + 0x1000) >> 13);
    } else if (exp >= 31) {
        return sign | 0x7BFF;
    }
    return sign | (uint16_t)(exp << 10) | (uint16_t)((mant + 0x1000) >> 13);
}

inline float f16_to_f32(uint16_t h) {
    uint32_t sign = (uint32_t)(h & 0x8000) << 16;
    uint32_t exp = (h >> 10) & 0x1F;
    uint32_t mant = h & 0x3FF;
    uint32_t x;
    if (exp == 0) {
        if (mant == 0) x = sign;
        else {
            exp = 1;
            while ((mant & 0x400) == 0) { mant <<= 1; exp--; }
            mant &= 0x3FF;
            x = sign | ((exp + 127 - 15) << 23) | (mant << 13);
        }
    } else if (exp == 31) {
        x = sign | 0x7F800000 | (mant << 13);
    } else {
        x = sign | ((exp + 127 - 15) << 23) | (mant << 13);
    }
    float f;
    std::memcpy(&f, &x, 4);
    return f;
}

inline float round_f16(float f) { return f16_to_f32(f32_to_f16(f)); }

struct PeakRAM {
    double vm_hwm_mb = 0.0;
    double ru_maxrss_mb = 0.0;
};

inline PeakRAM measure_peak_ram() {
    PeakRAM r;
    struct rusage ru{};
    if (getrusage(RUSAGE_SELF, &ru) == 0) r.ru_maxrss_mb = (double)ru.ru_maxrss / 1024.0;
    std::ifstream f("/proc/self/status");
    std::string line;
    while (std::getline(f, line)) {
        if (line.rfind("VmHWM:", 0) == 0) {
            long kb = 0;
            if (std::sscanf(line.c_str() + 6, "%ld", &kb) == 1) r.vm_hwm_mb = (double)kb / 1024.0;
            break;
        }
    }
    return r;
}

inline std::string read_file_str(const std::string& path) {
    std::ifstream f(path, std::ios::binary);
    if (!f) { std::cerr << "ERROR: cannot open " << path << "\n"; std::exit(1); }
    std::ostringstream ss;
    ss << f.rdbuf();
    return ss.str();
}

// Exact Order-0 32-bit carryless range coder
inline std::vector<uint8_t> rc_encode(const std::vector<uint8_t>& syms, int K) {
    constexpr uint32_t TOT = 16384;
    std::vector<uint64_t> cnt(K, 0);
    for (uint8_t s : syms) { assert((int)s < K); cnt[s]++; }
    uint64_t sum = syms.size();
    std::vector<uint16_t> freq(K, 1);
    uint32_t used = K;
    if (sum > 0) {
        uint32_t rem = TOT - K;
        for (int i = 0; i < K; ++i) {
            uint32_t add = (uint32_t)((cnt[i] * rem) / sum);
            freq[i] += add;
            used += add;
        }
        int best = 0;
        for (int i = 1; i < K; ++i) if (cnt[i] > cnt[best]) best = i;
        freq[best] += (uint16_t)(TOT - used);
    } else {
        freq[0] += (uint16_t)(TOT - used);
    }
    std::vector<uint32_t> cum(K + 1, 0);
    for (int i = 0; i < K; ++i) cum[i + 1] = cum[i] + freq[i];

    std::vector<uint8_t> out;
    for (int i = 0; i < K - 1; ++i) {
        out.push_back(freq[i] & 0xFF);
        out.push_back((freq[i] >> 8) & 0xFF);
    }
    uint32_t low = 0, range = 0xFFFFFFFFu;
    constexpr uint32_t TOP = 1u << 24, BOT = 1u << 16;
    for (uint8_t s : syms) {
        range >>= 14;
        low += cum[s] * range;
        range *= freq[s];
        while (((low ^ (low + range)) < TOP) || (range < BOT)) {
            if ((range < BOT) && ((low ^ (low + range)) >= TOP)) {
                range = (uint32_t)(-(int32_t)low) & (BOT - 1);
            }
            out.push_back((uint8_t)(low >> 24));
            low <<= 8;
            range <<= 8;
        }
    }
    for (int i = 0; i < 4; ++i) {
        out.push_back((uint8_t)(low >> 24));
        low <<= 8;
    }
    return out;
}

inline std::vector<uint8_t> rc_decode(const uint8_t* data, size_t len, size_t n_syms, int K) {
    constexpr uint32_t TOT = 16384;
    size_t pos = 0;
    std::vector<uint16_t> freq(K, 0);
    uint32_t acc = 0;
    for (int i = 0; i < K - 1; ++i) {
        assert(pos + 2 <= len);
        freq[i] = (uint16_t)data[pos] | ((uint16_t)data[pos + 1] << 8);
        pos += 2;
        acc += freq[i];
    }
    freq[K - 1] = (uint16_t)(TOT - acc);
    std::vector<uint32_t> cum(K + 1, 0);
    for (int i = 0; i < K; ++i) cum[i + 1] = cum[i] + freq[i];

    uint32_t low = 0, range = 0xFFFFFFFFu, code = 0;
    for (int i = 0; i < 4; ++i) code = (code << 8) | (pos < len ? data[pos++] : 0);
    constexpr uint32_t TOP = 1u << 24, BOT = 1u << 16;
    std::vector<uint8_t> out(n_syms);
    for (size_t idx = 0; idx < n_syms; ++idx) {
        range >>= 14;
        uint32_t target = (code - low) / range;
        int s = 0;
        while (s + 1 < K && cum[s + 1] <= target) s++;
        out[idx] = (uint8_t)s;
        low += cum[s] * range;
        range *= freq[s];
        while (((low ^ (low + range)) < TOP) || (range < BOT)) {
            if ((range < BOT) && ((low ^ (low + range)) >= TOP)) {
                range = (uint32_t)(-(int32_t)low) & (BOT - 1);
            }
            code = (code << 8) | (pos < len ? data[pos++] : 0);
            low <<= 8;
            range <<= 8;
        }
    }
    return out;
}

struct Tokenizer {
    std::vector<int> ma, mb;
    int vocab_size() const { return 256 + (int)ma.size(); }

    bool load_merges_from_cmodel(const std::string& path) {
        std::ifstream f(path, std::ios::binary);
        if (!f) return false;
        ma.clear(); mb.clear();
        std::string line;
        while (std::getline(f, line)) {
            if (line == "data" || line == "end") break;
            if (line.rfind("merge ", 0) == 0) {
                int a, b;
                if (std::sscanf(line.c_str() + 6, "%d %d", &a, &b) == 2) {
                    ma.push_back(a); mb.push_back(b);
                }
            }
        }
        return !ma.empty();
    }

    std::vector<int> encode(const std::string& text) const {
        if (text.empty()) return {};
        const int n = (int)text.size();
        if (ma.empty()) {
            std::vector<int> out(n);
            for (int i = 0; i < n; ++i) out[i] = (unsigned char)text[i];
            return out;
        }
        std::unordered_map<uint32_t, int> rank_map;
        rank_map.reserve(ma.size() * 2);
        for (int i = 0; i < (int)ma.size(); ++i) {
            rank_map[((uint32_t)ma[i] << 16) | (uint32_t)mb[i]] = i;
        }
        std::vector<int> val(n), prev(n), next(n);
        std::vector<uint8_t> alive(n, 1);
        for (int i = 0; i < n; ++i) {
            val[i] = (unsigned char)text[i];
            prev[i] = i - 1;
            next[i] = (i + 1 < n) ? i + 1 : -1;
        }
        struct Item {
            int rank, pos;
            bool operator>(const Item& o) const {
                if (rank != o.rank) return rank > o.rank;
                return pos > o.pos;
            }
        };
        std::priority_queue<Item, std::vector<Item>, std::greater<Item>> pq;
        auto push_pair = [&](int p) {
            if (p < 0 || !alive[p]) return;
            int q = next[p];
            if (q < 0 || !alive[q]) return;
            uint32_t key = ((uint32_t)val[p] << 16) | (uint32_t)val[q];
            auto it = rank_map.find(key);
            if (it != rank_map.end()) pq.push({it->second, p});
        };
        for (int i = 0; i + 1 < n; ++i) push_pair(i);
        while (!pq.empty()) {
            auto it = pq.top(); pq.pop();
            int p = it.pos;
            if (!alive[p]) continue;
            int q = next[p];
            if (q < 0 || !alive[q]) continue;
            uint32_t key = ((uint32_t)val[p] << 16) | (uint32_t)val[q];
            auto f = rank_map.find(key);
            if (f == rank_map.end() || f->second != it.rank) continue;
            val[p] = 256 + it.rank;
            alive[q] = 0;
            int nq = next[q];
            next[p] = nq;
            if (nq >= 0) prev[nq] = p;
            push_pair(prev[p]);
            push_pair(p);
        }
        std::vector<int> out;
        out.reserve(n / 2);
        for (int p = 0; p >= 0; p = next[p]) if (alive[p]) out.push_back(val[p]);
        return out;
    }

    std::string decode(const std::vector<int>& ids) const {
        std::vector<std::string> table(256 + ma.size());
        for (int i = 0; i < 256; ++i) table[i] = std::string(1, (char)i);
        for (int i = 0; i < (int)ma.size(); ++i) table[256 + i] = table[ma[i]] + table[mb[i]];
        std::string out;
        for (int id : ids) if (id >= 0 && id < (int)table.size()) out += table[id];
        return out;
    }
};

// Fast row-major matmuls
inline void matmul_nn(const float* __restrict A, const float* __restrict B, float* __restrict C,
                      int M, int K, int N, bool add = false) {
    if (!add) std::memset(C, 0, sizeof(float) * (size_t)M * N);
    for (int i = 0; i < M; ++i) {
        const float* arow = A + (size_t)i * K;
        float* crow = C + (size_t)i * N;
        for (int k = 0; k < K; ++k) {
            float a = arow[k];
            const float* brow = B + (size_t)k * N;
            for (int j = 0; j < N; ++j) crow[j] += a * brow[j];
        }
    }
}

// C[M, N] = A[M, K] @ B_T[N, K]^T  (inner dot over K)
inline void matmul_nt(const float* __restrict A, const float* __restrict B, float* __restrict C,
                      int M, int K, int N, bool add = false) {
    for (int i = 0; i < M; ++i) {
        const float* arow = A + (size_t)i * K;
        float* crow = C + (size_t)i * N;
        for (int j = 0; j < N; ++j) {
            const float* brow = B + (size_t)j * K;
            float s = 0.0f;
            for (int k = 0; k < K; ++k) s += arow[k] * brow[k];
            if (add) crow[j] += s; else crow[j] = s;
        }
    }
}

// C[K, N] += A[M, K]^T @ B[M, N]
inline void matmul_tn_add(const float* __restrict A, const float* __restrict B, float* __restrict C,
                          int M, int K, int N) {
    for (int m = 0; m < M; ++m) {
        const float* arow = A + (size_t)m * K;
        const float* brow = B + (size_t)m * N;
        for (int i = 0; i < K; ++i) {
            float a = arow[i];
            float* crow = C + (size_t)i * N;
            for (int j = 0; j < N; ++j) crow[j] += a * brow[j];
        }
    }
}

inline void fill_sinusoidal_pos(float* pos, int S, int D, float scale = 0.05f) {
    for (int p = 0; p < S; ++p) {
        for (int i = 0; i < D; i += 2) {
            double div = std::pow(10000.0, (double)i / (double)D);
            double ang = (double)p / div;
            pos[p * D + i] = (float)(std::sin(ang) * scale);
            if (i + 1 < D) pos[p * D + i + 1] = (float)(std::cos(ang) * scale);
        }
    }
}

inline void quantize_sym(const std::vector<float>& x, int n_levels,
                         float& scale_out, std::vector<int8_t>& q_out, std::vector<float>& xq_out,
                         float tau_mult = 0.7f, float target_nz_frac = -1.0f) {
    size_t n = x.size();
    q_out.resize(n);
    xq_out.resize(n);
    double sum_abs = 0.0;
    for (float v : x) sum_abs += std::abs(v);
    float mean_abs = (n > 0) ? (float)(sum_abs / (double)n) : 0.0f;
    if (mean_abs < 1e-8f) {
        scale_out = 0.0f;
        std::fill(q_out.begin(), q_out.end(), 0);
        std::fill(xq_out.begin(), xq_out.end(), 0.0f);
        return;
    }
    int max_q = (n_levels - 1) / 2;
    if (n_levels == 3) {
        float tau = tau_mult * mean_abs;
        if (target_nz_frac > 0.0f && target_nz_frac < 1.0f && n > 0) {
            std::vector<float> av(n);
            for (size_t i = 0; i < n; ++i) av[i] = std::abs(x[i]);
            size_t k = (size_t)std::clamp((double)n * (1.0 - (double)target_nz_frac), 0.0, (double)(n - 1));
            std::nth_element(av.begin(), av.begin() + k, av.end());
            tau = av[k];
        }
        double s_nz = 0.0;
        int cnt = 0;
        for (float v : x) {
            if (std::abs(v) > tau) { s_nz += std::abs(v); cnt++; }
        }
        float sc = (cnt > 0) ? (float)(s_nz / (double)cnt) : mean_abs;
        sc = round_f16(sc);
        if (sc < 1e-7f) sc = 1e-7f;
        scale_out = sc;
        for (size_t i = 0; i < n; ++i) {
            int8_t q = 0;
            if (x[i] > tau) q = 1;
            else if (x[i] < -tau) q = -1;
            q_out[i] = q;
            xq_out[i] = (float)q * sc;
        }
    } else if (n_levels == 5 || n_levels == 7) {
        // Clip at ~2.5 * mean_abs * (max_q / 2.0) to preserve resolution on bulk
        float sc = round_f16((mean_abs * 1.8f) / (float)max_q);
        if (sc < 1e-7f) sc = 1e-7f;
        scale_out = sc;
        for (size_t i = 0; i < n; ++i) {
            int q = std::clamp((int)std::round(x[i] / sc), -max_q, max_q);
            q_out[i] = (int8_t)q;
            xq_out[i] = (float)q * sc;
        }
    } else {
        float max_abs = 0.0f;
        for (float v : x) max_abs = std::max(max_abs, std::abs(v));
        float sc = round_f16(max_abs / (float)max_q);
        if (sc < 1e-7f) sc = 1e-7f;
        scale_out = sc;
        for (size_t i = 0; i < n; ++i) {
            int q = std::clamp((int)std::round(x[i] / sc), -max_q, max_q);
            q_out[i] = (int8_t)q;
            xq_out[i] = (float)q * sc;
        }
    }
}

struct BufWriter {
    std::vector<uint8_t> b;
    void u8(uint8_t v) { b.push_back(v); }
    void u16(uint16_t v) { b.push_back(v & 0xFF); b.push_back((v >> 8) & 0xFF); }
    void u32(uint32_t v) { u16(v & 0xFFFF); u16((v >> 16) & 0xFFFF); }
    void f16(float v) { u16(f32_to_f16(v)); }
    void bytes(const void* p, size_t n) {
        const uint8_t* u = (const uint8_t*)p;
        b.insert(b.end(), u, u + n);
    }
};

struct BufReader {
    const uint8_t* p;
    size_t n, pos = 0;
    BufReader(const uint8_t* d, size_t sz) : p(d), n(sz) {}
    uint8_t u8() { assert(pos < n); return p[pos++]; }
    uint16_t u16() { uint16_t lo = u8(); uint16_t hi = u8(); return lo | (hi << 8); }
    uint32_t u32() { uint32_t lo = u16(); uint32_t hi = u16(); return lo | (hi << 16); }
    float f16() { return f16_to_f32(u16()); }
};

struct ArchConfig {
    int V = 768, L = 32, D = 2048, H = 32, MLP = 8192, S = 64;
    int R = 24, R_m = 12, G = 4;
    int HD() const { return D / H; }
    int group_of(int l) const { return (l * G) / L; }

    int64_t logical_params() const {
        int64_t emb = (int64_t)V * D;
        int64_t pos = (int64_t)S * D;
        int64_t per_layer = 4LL * D * D + 2LL * D * MLP + 5LL * D + MLP;
        int64_t fin = 2LL * D + (int64_t)D * V + V;
        return emb + pos + (int64_t)L * per_layer + fin;
    }
};

struct FileInfo {
    size_t total_bytes = 0;
    size_t tok_bytes = 0;
    size_t model_bytes = 0;
    size_t b_bout = 0, b_emb = 0, b_core = 0, b_u = 0, b_umlp = 0;
};

struct C1K3Artifact {
    ArchConfig cfg;
    Tokenizer tok;
    uint8_t n_lev_emb = 5;
    uint8_t n_lev_core = 5;
    uint8_t n_lev_basis = 3;
    uint8_t bout_levels = 31;

    float wts = 1.0f;
    std::vector<float> g_att, g_mlp;
    float s_bout = 0.0f;
    float s_E = 0.0f, s_P = 0.0f;
    std::vector<float> s_Mq, s_Mk, s_Mv, s_Mo, s_M1, s_M2;
    float s_U = 0.0f, s_Umlp = 0.0f;

    std::vector<int8_t> q_bout;
    std::vector<int8_t> q_E, q_P;
    std::vector<std::vector<int8_t>> q_Mq, q_Mk, q_Mv, q_Mo, q_M1, q_M2;
    std::vector<int8_t> q_U, q_Umlp;

    FileInfo save(const std::string& path) const {
        BufWriter fw;
        fw.bytes("C1K3", 4);
        fw.u16((uint16_t)cfg.V); fw.u16((uint16_t)cfg.L); fw.u16((uint16_t)cfg.D);
        fw.u16((uint16_t)cfg.H); fw.u16((uint16_t)cfg.MLP); fw.u16((uint16_t)cfg.S);
        fw.u8((uint8_t)cfg.R); fw.u8((uint8_t)cfg.R_m); fw.u8((uint8_t)cfg.G);
        fw.u8(n_lev_emb); fw.u8(n_lev_core); fw.u8(n_lev_basis); fw.u8(bout_levels);

        size_t tok_start = fw.b.size();
        uint16_t nm = (uint16_t)tok.ma.size();
        fw.u16(nm);
        if (nm > 0) {
            uint64_t bitbuf = 0; int nbits = 0;
            auto put10 = [&](int v) {
                bitbuf |= ((uint64_t)(v & 0x3FF) << nbits);
                nbits += 10;
                while (nbits >= 8) { fw.u8((uint8_t)(bitbuf & 0xFF)); bitbuf >>= 8; nbits -= 8; }
            };
            for (int i = 0; i < nm; ++i) { put10(tok.ma[i]); put10(tok.mb[i]); }
            if (nbits > 0) fw.u8((uint8_t)(bitbuf & 0xFF));
        }
        size_t tok_bytes = (nm > 0) ? (fw.b.size() - tok_start) : 0;

        fw.f16(wts);
        for (int l = 0; l < cfg.L; ++l) fw.f16(g_att[l]);
        for (int l = 0; l < cfg.L; ++l) fw.f16(g_mlp[l]);
        fw.f16(s_bout);
        fw.f16(s_E); fw.f16(s_P);
        for (int g = 0; g < cfg.G; ++g) {
            fw.f16(s_Mq[g]); fw.f16(s_Mk[g]); fw.f16(s_Mv[g]); fw.f16(s_Mo[g]);
            fw.f16(s_M1[g]); fw.f16(s_M2[g]);
        }
        fw.f16(s_U); fw.f16(s_Umlp);

        auto write_stream = [&](const std::vector<int8_t>& syms_i8, int K) -> size_t {
            int off = (K - 1) / 2;
            std::vector<uint8_t> u(syms_i8.size());
            for (size_t i = 0; i < syms_i8.size(); ++i) u[i] = (uint8_t)((int)syms_i8[i] + off);
            auto comp = rc_encode(u, K);
            assert(rc_decode(comp.data(), comp.size(), u.size(), K) == u);
            fw.u32((uint32_t)comp.size());
            fw.bytes(comp.data(), comp.size());
            return comp.size();
        };

        FileInfo fi;
        fi.b_bout = write_stream(q_bout, bout_levels);

        std::vector<int8_t> emb_all;
        emb_all.insert(emb_all.end(), q_E.begin(), q_E.end());
        emb_all.insert(emb_all.end(), q_P.begin(), q_P.end());
        fi.b_emb = write_stream(emb_all, n_lev_emb);

        std::vector<int8_t> core_all;
        for (int g = 0; g < cfg.G; ++g) {
            core_all.insert(core_all.end(), q_Mq[g].begin(), q_Mq[g].end());
            core_all.insert(core_all.end(), q_Mk[g].begin(), q_Mk[g].end());
            core_all.insert(core_all.end(), q_Mv[g].begin(), q_Mv[g].end());
            core_all.insert(core_all.end(), q_Mo[g].begin(), q_Mo[g].end());
            core_all.insert(core_all.end(), q_M1[g].begin(), q_M1[g].end());
            core_all.insert(core_all.end(), q_M2[g].begin(), q_M2[g].end());
        }
        fi.b_core = write_stream(core_all, n_lev_core);
        fi.b_u = write_stream(q_U, n_lev_basis);
        fi.b_umlp = write_stream(q_Umlp, n_lev_basis);

        std::ofstream f(path, std::ios::binary);
        f.write((const char*)fw.b.data(), fw.b.size());
        assert(f.good());
        fi.total_bytes = fw.b.size();
        fi.tok_bytes = tok_bytes;
        fi.model_bytes = fw.b.size() - tok_bytes;
        return fi;
    }

    FileInfo load(const std::string& path) {
        std::string raw = read_file_str(path);
        assert(raw.size() >= 24 && raw.substr(0, 4) == "C1K3");
        BufReader fr((const uint8_t*)raw.data(), raw.size());
        fr.pos = 4;
        cfg.V = fr.u16(); cfg.L = fr.u16(); cfg.D = fr.u16();
        cfg.H = fr.u16(); cfg.MLP = fr.u16(); cfg.S = fr.u16();
        cfg.R = fr.u8(); cfg.R_m = fr.u8(); cfg.G = fr.u8();
        n_lev_emb = fr.u8(); n_lev_core = fr.u8(); n_lev_basis = fr.u8(); bout_levels = fr.u8();

        size_t tok_start = fr.pos;
        uint16_t nm = fr.u16();
        tok.ma.clear(); tok.mb.clear();
        if (nm > 0) {
            uint64_t bitbuf = 0; int nbits = 0;
            auto get10 = [&]() -> int {
                while (nbits < 10) { bitbuf |= ((uint64_t)fr.u8() << nbits); nbits += 8; }
                int v = (int)(bitbuf & 0x3FF); bitbuf >>= 10; nbits -= 10; return v;
            };
            tok.ma.resize(nm); tok.mb.resize(nm);
            for (int i = 0; i < nm; ++i) { tok.ma[i] = get10(); tok.mb[i] = get10(); }
        }
        size_t tok_bytes = (nm > 0) ? (fr.pos - tok_start) : 0;

        wts = fr.f16();
        g_att.resize(cfg.L); g_mlp.resize(cfg.L);
        for (int l = 0; l < cfg.L; ++l) g_att[l] = fr.f16();
        for (int l = 0; l < cfg.L; ++l) g_mlp[l] = fr.f16();
        s_bout = fr.f16();
        s_E = fr.f16(); s_P = fr.f16();
        s_Mq.resize(cfg.G); s_Mk.resize(cfg.G); s_Mv.resize(cfg.G); s_Mo.resize(cfg.G);
        s_M1.resize(cfg.G); s_M2.resize(cfg.G);
        for (int g = 0; g < cfg.G; ++g) {
            s_Mq[g] = fr.f16(); s_Mk[g] = fr.f16(); s_Mv[g] = fr.f16(); s_Mo[g] = fr.f16();
            s_M1[g] = fr.f16(); s_M2[g] = fr.f16();
        }
        s_U = fr.f16(); s_Umlp = fr.f16();

        auto read_stream = [&](size_t n_syms, int K, size_t& comp_bytes) -> std::vector<int8_t> {
            uint32_t clen = fr.u32();
            comp_bytes = clen;
            auto u = rc_decode(fr.p + fr.pos, clen, n_syms, K);
            fr.pos += clen;
            int off = (K - 1) / 2;
            std::vector<int8_t> out(n_syms);
            for (size_t i = 0; i < n_syms; ++i) out[i] = (int8_t)((int)u[i] - off);
            return out;
        };

        FileInfo fi;
        q_bout = read_stream(cfg.V, bout_levels, fi.b_bout);
        auto emb_all = read_stream((size_t)(cfg.V + cfg.S) * cfg.R, n_lev_emb, fi.b_emb);
        size_t e_sz = (size_t)cfg.V * cfg.R;
        q_E.assign(emb_all.begin(), emb_all.begin() + e_sz);
        q_P.assign(emb_all.begin() + e_sz, emb_all.end());

        size_t per_g = 4 * (size_t)cfg.R * cfg.R + 2 * (size_t)cfg.R * cfg.R_m;
        auto core_all = read_stream((size_t)cfg.G * per_g, n_lev_core, fi.b_core);
        q_Mq.resize(cfg.G); q_Mk.resize(cfg.G); q_Mv.resize(cfg.G); q_Mo.resize(cfg.G);
        q_M1.resize(cfg.G); q_M2.resize(cfg.G);
        size_t p = 0;
        auto take = [&](size_t n) {
            std::vector<int8_t> v(core_all.begin() + p, core_all.begin() + p + n);
            p += n;
            return v;
        };
        for (int g = 0; g < cfg.G; ++g) {
            q_Mq[g] = take((size_t)cfg.R * cfg.R);
            q_Mk[g] = take((size_t)cfg.R * cfg.R);
            q_Mv[g] = take((size_t)cfg.R * cfg.R);
            q_Mo[g] = take((size_t)cfg.R * cfg.R);
            q_M1[g] = take((size_t)cfg.R * cfg.R_m);
            q_M2[g] = take((size_t)cfg.R_m * cfg.R);
        }
        q_U = read_stream((size_t)cfg.D * cfg.R, n_lev_basis, fi.b_u);
        q_Umlp = read_stream((size_t)cfg.MLP * cfg.R_m, n_lev_basis, fi.b_umlp);
        assert(fr.pos == fr.n);

        fi.total_bytes = raw.size();
        fi.tok_bytes = tok_bytes;
        fi.model_bytes = raw.size() - tok_bytes;
        return fi;
    }
};

struct NativeC1K3 {
    ArchConfig cfg;
    Tokenizer tok;
    float wts = 1.0f;
    std::vector<float> g_att, g_mlp, bout, sin_pos;
    std::vector<float> E_core, P_core; // [V, R], [S, R]
    std::vector<std::vector<float>> Mq, Mk, Mv, Mo, M1, M2;
    std::vector<float> U, U_T;         // [D, R], [R, D]
    std::vector<float> Umlp, Umlp_T;   // [MLP, R_m], [R_m, MLP]

    static void transpose(const float* src, float* dst, int rows, int cols) {
        for (int i = 0; i < rows; ++i)
            for (int j = 0; j < cols; ++j)
                dst[(size_t)j * rows + i] = src[(size_t)i * cols + j];
    }

    void load_from_artifact(const C1K3Artifact& a) {
        cfg = a.cfg;
        tok = a.tok;
        wts = a.wts;
        g_att = a.g_att;
        g_mlp = a.g_mlp;
        auto deq = [](const std::vector<int8_t>& q, float sc) {
            std::vector<float> f(q.size());
            for (size_t i = 0; i < q.size(); ++i) f[i] = (float)q[i] * sc;
            return f;
        };
        bout = deq(a.q_bout, a.s_bout);
        E_core = deq(a.q_E, a.s_E);
        P_core = deq(a.q_P, a.s_P);
        Mq.resize(cfg.G); Mk.resize(cfg.G); Mv.resize(cfg.G); Mo.resize(cfg.G);
        M1.resize(cfg.G); M2.resize(cfg.G);
        for (int g = 0; g < cfg.G; ++g) {
            Mq[g] = deq(a.q_Mq[g], a.s_Mq[g]);
            Mk[g] = deq(a.q_Mk[g], a.s_Mk[g]);
            Mv[g] = deq(a.q_Mv[g], a.s_Mv[g]);
            Mo[g] = deq(a.q_Mo[g], a.s_Mo[g]);
            M1[g] = deq(a.q_M1[g], a.s_M1[g]);
            M2[g] = deq(a.q_M2[g], a.s_M2[g]);
        }
        U = deq(a.q_U, a.s_U);
        U_T.resize(U.size());
        transpose(U.data(), U_T.data(), cfg.D, cfg.R);
        Umlp = deq(a.q_Umlp, a.s_Umlp);
        Umlp_T.resize(Umlp.size());
        transpose(Umlp.data(), Umlp_T.data(), cfg.MLP, cfg.R_m);
        sin_pos.resize((size_t)cfg.S * cfg.D);
        fill_sinusoidal_pos(sin_pos.data(), cfg.S, cfg.D, 0.01f);
    }

    size_t factor_ram_bytes() const {
        size_t n = bout.size() + sin_pos.size() + E_core.size() + P_core.size()
                 + U.size() + U_T.size() + Umlp.size() + Umlp_T.size();
        for (int g = 0; g < cfg.G; ++g) {
            n += Mq[g].size() + Mk[g].size() + Mv[g].size() + Mo[g].size() + M1[g].size() + M2[g].size();
        }
        return n * sizeof(float);
    }

    static void do_ln_unit(const float* in, float* out, int T, int D) {
        const float invD = 1.0f / (float)D;
        for (int t = 0; t < T; ++t) {
            const float* ir = in + (size_t)t * D;
            float* orow = out + (size_t)t * D;
            float m = 0.0f;
            for (int j = 0; j < D; ++j) m += ir[j];
            m *= invD;
            float va = 0.0f;
            for (int j = 0; j < D; ++j) { float d = ir[j] - m; va += d * d; }
            float inv = 1.0f / std::sqrt(va * invD + 1e-5f);
            for (int j = 0; j < D; ++j) orow[j] = (ir[j] - m) * inv;
        }
    }

    double forward_window(const int* win, std::vector<double>* logits_out = nullptr) const {
        const int T = cfg.S, D = cfg.D, H = cfg.H, HD = cfg.HD(), MLP = cfg.MLP, V = cfg.V;
        const int R = cfg.R, Rm = cfg.R_m;
        std::vector<float> x((size_t)T * D), h((size_t)T * D), x1((size_t)T * D);
        std::vector<float> q((size_t)T * D), k((size_t)T * D), v((size_t)T * D), att((size_t)T * D);
        std::vector<float> pre((size_t)T * MLP), act((size_t)T * MLP);
        std::vector<float> z_ep((size_t)T * R), z_h((size_t)T * R), z_tmp((size_t)T * R);
        std::vector<float> z_m((size_t)T * Rm);

        // x = (E_core[win] + P_core) @ U_T + sin_pos
        for (int t = 0; t < T; ++t) {
            const float* er = E_core.data() + (size_t)win[t] * R;
            const float* pr = P_core.data() + (size_t)t * R;
            float* zr = z_ep.data() + (size_t)t * R;
            for (int r = 0; r < R; ++r) zr[r] = er[r] + pr[r];
        }
        matmul_nn(z_ep.data(), U_T.data(), x.data(), T, R, D, false);
        for (size_t i = 0; i < x.size(); ++i) x[i] += sin_pos[i];

        const float att_sc = 1.0f / std::sqrt((float)HD);
        for (int l = 0; l < cfg.L; ++l) {
            int g = cfg.group_of(l);
            do_ln_unit(x.data(), h.data(), T, D);
            // z_h = h @ U
            matmul_nn(h.data(), U.data(), z_h.data(), T, D, R, false);
            matmul_nn(z_h.data(), Mq[g].data(), z_tmp.data(), T, R, R, false);
            matmul_nn(z_tmp.data(), U_T.data(), q.data(), T, R, D, false);
            matmul_nn(z_h.data(), Mk[g].data(), z_tmp.data(), T, R, R, false);
            matmul_nn(z_tmp.data(), U_T.data(), k.data(), T, R, D, false);
            matmul_nn(z_h.data(), Mv[g].data(), z_tmp.data(), T, R, R, false);
            matmul_nn(z_tmp.data(), U_T.data(), v.data(), T, R, D, false);

            std::fill(att.begin(), att.end(), 0.0f);
            for (int hd = 0; hd < H; ++hd) {
                int off = hd * HD;
                for (int t = 0; t < T; ++t) {
                    const float* qt = q.data() + (size_t)t * D + off;
                    float mx = -1e30f;
                    float sc[256];
                    for (int s = 0; s <= t; ++s) {
                        const float* ks = k.data() + (size_t)s * D + off;
                        float dot = 0.0f;
                        for (int j = 0; j < HD; ++j) dot += qt[j] * ks[j];
                        sc[s] = dot * att_sc;
                        if (sc[s] > mx) mx = sc[s];
                    }
                    float sm = 0.0f;
                    for (int s = 0; s <= t; ++s) { sc[s] = std::exp(sc[s] - mx); sm += sc[s]; }
                    float inv_s = 1.0f / sm;
                    float* ao = att.data() + (size_t)t * D + off;
                    for (int s = 0; s <= t; ++s) {
                        float pr = sc[s] * inv_s;
                        const float* vs = v.data() + (size_t)s * D + off;
                        for (int j = 0; j < HD; ++j) ao[j] += pr * vs[j];
                    }
                }
            }

            x1 = x;
            matmul_nn(att.data(), U.data(), z_h.data(), T, D, R, false);
            matmul_nn(z_h.data(), Mo[g].data(), z_tmp.data(), T, R, R, false);
            float ga = g_att[l];
            for (float& z : z_tmp) z *= ga;
            matmul_nn(z_tmp.data(), U_T.data(), x1.data(), T, R, D, true);

            do_ln_unit(x1.data(), h.data(), T, D);
            matmul_nn(h.data(), U.data(), z_h.data(), T, D, R, false);
            matmul_nn(z_h.data(), M1[g].data(), z_m.data(), T, R, Rm, false);
            matmul_nn(z_m.data(), Umlp_T.data(), pre.data(), T, Rm, MLP, false);
            for (size_t i = 0; i < pre.size(); ++i) act[i] = pre[i] > 0.0f ? pre[i] : 0.0f;
            x = x1;
            matmul_nn(act.data(), Umlp.data(), z_m.data(), T, MLP, Rm, false);
            matmul_nn(z_m.data(), M2[g].data(), z_tmp.data(), T, Rm, R, false);
            float gm = g_mlp[l];
            for (float& z : z_tmp) z *= gm;
            matmul_nn(z_tmp.data(), U_T.data(), x.data(), T, R, D, true);
        }

        do_ln_unit(x.data(), h.data(), T, D);
        matmul_nn(h.data(), U.data(), z_h.data(), T, D, R, false);
        std::vector<float> logits((size_t)T * V);
        matmul_nt(z_h.data(), E_core.data(), logits.data(), T, R, V, false);

        double loss = 0.0;
        if (logits_out) logits_out->resize((size_t)T * V);
        for (int t = 0; t < T; ++t) {
            float* lg = logits.data() + (size_t)t * V;
            double mx = -1e30;
            for (int j = 0; j < V; ++j) {
                double val = (double)lg[j] * (double)wts + (double)bout[j];
                if (logits_out) (*logits_out)[(size_t)t * V + j] = val;
                if (val > mx) mx = val;
            }
            double sm = 0.0;
            for (int j = 0; j < V; ++j) {
                double val = (double)lg[j] * (double)wts + (double)bout[j];
                sm += std::exp(val - mx);
            }
            int tgt = win[t + 1];
            double vt = (double)lg[tgt] * (double)wts + (double)bout[tgt];
            double prob = std::exp(vt - mx) / sm;
            loss += -std::log(prob + 1e-9);
        }
        return loss / (double)T;
    }

    // Verify native vs materialized dense equivalence on a single layer (exact W_q, W_k, W_v, W_o, W_1, W_2 + emb/wout)
    double verify_layer_equivalence(int layer_idx, const int* win) const {
        const int T = 8, D = cfg.D, H = cfg.H, HD = cfg.HD(), MLP = cfg.MLP, V = cfg.V;
        const int R = cfg.R, Rm = cfg.R_m;
        int g = cfg.group_of(layer_idx);

        // 1. Check emb equivalence: (E_core[win] + P_core) @ U_T + sin_pos vs dense emb[win] + pos
        std::vector<float> dense_emb((size_t)V * D), dense_pos((size_t)cfg.S * D);
        matmul_nn(E_core.data(), U_T.data(), dense_emb.data(), V, R, D, false);
        matmul_nn(P_core.data(), U_T.data(), dense_pos.data(), cfg.S, R, D, false);
        for (size_t i = 0; i < dense_pos.size(); ++i) dense_pos[i] += sin_pos[i];

        std::vector<float> x_nat((size_t)T * D), x_mat((size_t)T * D), z_ep((size_t)T * R);
        for (int t = 0; t < T; ++t) {
            for (int r = 0; r < R; ++r) z_ep[(size_t)t * R + r] = E_core[(size_t)win[t] * R + r] + P_core[(size_t)t * R + r];
            for (int j = 0; j < D; ++j) x_mat[(size_t)t * D + j] = dense_emb[(size_t)win[t] * D + j] + dense_pos[(size_t)t * D + j];
        }
        matmul_nn(z_ep.data(), U_T.data(), x_nat.data(), T, R, D, false);
        for (int t = 0; t < T; ++t)
            for (int j = 0; j < D; ++j) x_nat[(size_t)t * D + j] += sin_pos[(size_t)t * D + j];

        double max_diff = 0.0;
        for (size_t i = 0; i < x_nat.size(); ++i) max_diff = std::max(max_diff, (double)std::abs(x_nat[i] - x_mat[i]));

        // 2. Materialize single layer dense matrices: Wq, Wk, Wv, Wo [D, D], W1 [D, MLP], W2 [MLP, D]
        auto mat_dd = [&](const std::vector<float>& M, float sc) {
            std::vector<float> UM((size_t)D * R), W((size_t)D * D);
            matmul_nn(U.data(), M.data(), UM.data(), D, R, R, false);
            for (float& v : UM) v *= sc;
            matmul_nn(UM.data(), U_T.data(), W.data(), D, R, D, false);
            return W;
        };
        auto Wq = mat_dd(Mq[g], 1.0f);
        auto Wk = mat_dd(Mk[g], 1.0f);
        auto Wv = mat_dd(Mv[g], 1.0f);
        auto Wo = mat_dd(Mo[g], g_att[layer_idx]);

        std::vector<float> UM1((size_t)D * Rm), W1((size_t)D * MLP);
        matmul_nn(U.data(), M1[g].data(), UM1.data(), D, R, Rm, false);
        matmul_nn(UM1.data(), Umlp_T.data(), W1.data(), D, Rm, MLP, false);

        std::vector<float> UM2((size_t)MLP * R), W2((size_t)MLP * D);
        matmul_nn(Umlp.data(), M2[g].data(), UM2.data(), MLP, Rm, R, false);
        for (float& v : UM2) v *= g_mlp[layer_idx];
        matmul_nn(UM2.data(), U_T.data(), W2.data(), MLP, R, D, false);

        // Run NATIVE layer on x_nat
        std::vector<float> h((size_t)T * D), q((size_t)T * D), k((size_t)T * D), v((size_t)T * D), att((size_t)T * D);
        std::vector<float> x1_nat = x_nat, z_h((size_t)T * R), z_tmp((size_t)T * R), z_m((size_t)T * Rm);
        std::vector<float> pre((size_t)T * MLP), act((size_t)T * MLP);
        const float att_sc = 1.0f / std::sqrt((float)HD);

        do_ln_unit(x_nat.data(), h.data(), T, D);
        matmul_nn(h.data(), U.data(), z_h.data(), T, D, R, false);
        matmul_nn(z_h.data(), Mq[g].data(), z_tmp.data(), T, R, R, false); matmul_nn(z_tmp.data(), U_T.data(), q.data(), T, R, D, false);
        matmul_nn(z_h.data(), Mk[g].data(), z_tmp.data(), T, R, R, false); matmul_nn(z_tmp.data(), U_T.data(), k.data(), T, R, D, false);
        matmul_nn(z_h.data(), Mv[g].data(), z_tmp.data(), T, R, R, false); matmul_nn(z_tmp.data(), U_T.data(), v.data(), T, R, D, false);
        auto run_attn = [&]() {
            std::fill(att.begin(), att.end(), 0.0f);
            for (int hd = 0; hd < H; ++hd) {
                int off = hd * HD;
                for (int t = 0; t < T; ++t) {
                    const float* qt = q.data() + (size_t)t * D + off;
                    float mx = -1e30f, sc[64];
                    for (int s = 0; s <= t; ++s) {
                        const float* ks = k.data() + (size_t)s * D + off;
                        float dot = 0.0f; for (int j = 0; j < HD; ++j) dot += qt[j] * ks[j];
                        sc[s] = dot * att_sc; if (sc[s] > mx) mx = sc[s];
                    }
                    float sm = 0.0f; for (int s = 0; s <= t; ++s) { sc[s] = std::exp(sc[s] - mx); sm += sc[s]; }
                    float inv_s = 1.0f / sm;
                    float* ao = att.data() + (size_t)t * D + off;
                    for (int s = 0; s <= t; ++s) {
                        float pr = sc[s] * inv_s; const float* vs = v.data() + (size_t)s * D + off;
                        for (int j = 0; j < HD; ++j) ao[j] += pr * vs[j];
                    }
                }
            }
        };
        run_attn();
        matmul_nn(att.data(), U.data(), z_h.data(), T, D, R, false);
        matmul_nn(z_h.data(), Mo[g].data(), z_tmp.data(), T, R, R, false);
        for (float& z : z_tmp) z *= g_att[layer_idx];
        matmul_nn(z_tmp.data(), U_T.data(), x1_nat.data(), T, R, D, true);
        do_ln_unit(x1_nat.data(), h.data(), T, D);
        matmul_nn(h.data(), U.data(), z_h.data(), T, D, R, false);
        matmul_nn(z_h.data(), M1[g].data(), z_m.data(), T, R, Rm, false);
        matmul_nn(z_m.data(), Umlp_T.data(), pre.data(), T, Rm, MLP, false);
        for (size_t i = 0; i < pre.size(); ++i) act[i] = pre[i] > 0.0f ? pre[i] : 0.0f;
        std::vector<float> out_nat = x1_nat;
        matmul_nn(act.data(), Umlp.data(), z_m.data(), T, MLP, Rm, false);
        matmul_nn(z_m.data(), M2[g].data(), z_tmp.data(), T, Rm, R, false);
        for (float& z : z_tmp) z *= g_mlp[layer_idx];
        matmul_nn(z_tmp.data(), U_T.data(), out_nat.data(), T, R, D, true);

        // Run MATERIALIZED DENSE layer on x_mat
        std::vector<float> x1_mat = x_mat;
        do_ln_unit(x_mat.data(), h.data(), T, D);
        matmul_nn(h.data(), Wq.data(), q.data(), T, D, D, false);
        matmul_nn(h.data(), Wk.data(), k.data(), T, D, D, false);
        matmul_nn(h.data(), Wv.data(), v.data(), T, D, D, false);
        run_attn();
        matmul_nn(att.data(), Wo.data(), x1_mat.data(), T, D, D, true);
        do_ln_unit(x1_mat.data(), h.data(), T, D);
        matmul_nn(h.data(), W1.data(), pre.data(), T, D, MLP, false);
        for (size_t i = 0; i < pre.size(); ++i) act[i] = pre[i] > 0.0f ? pre[i] : 0.0f;
        std::vector<float> out_mat = x1_mat;
        matmul_nn(act.data(), W2.data(), out_mat.data(), T, MLP, D, true);

        for (size_t i = 0; i < out_nat.size(); ++i)
            max_diff = std::max(max_diff, (double)std::abs(out_nat[i] - out_mat[i]));

        // 3. Check output head logits equivalence
        do_ln_unit(out_nat.data(), h.data(), T, D);
        matmul_nn(h.data(), U.data(), z_h.data(), T, D, R, false);
        std::vector<float> lg_nat((size_t)T * V), lg_mat((size_t)T * V);
        matmul_nt(z_h.data(), E_core.data(), lg_nat.data(), T, R, V, false);
        do_ln_unit(out_mat.data(), h.data(), T, D);
        matmul_nt(h.data(), dense_emb.data(), lg_mat.data(), T, D, V, false);
        for (size_t i = 0; i < lg_nat.size(); ++i) {
            double a = (double)lg_nat[i] * wts + bout[i % V];
            double b = (double)lg_mat[i] * wts + bout[i % V];
            max_diff = std::max(max_diff, std::abs(a - b));
        }
        return max_diff;
    }

    std::vector<double> next_logits(const std::vector<int>& ctx) const {
        int T = cfg.S;
        std::vector<int> win(T + 1, 0);
        int start = std::max(0, (int)ctx.size() - T);
        int len = (int)ctx.size() - start;
        for (int i = 0; i < len; ++i) win[i] = ctx[start + i];
        std::vector<double> lg;
        forward_window(win.data(), &lg);
        int pos = std::max(0, len - 1);
        return std::vector<double>(lg.begin() + (size_t)pos * cfg.V, lg.begin() + (size_t)(pos + 1) * cfg.V);
    }

    std::string generate(const std::string& prompt, int max_new, float temp, int top_k, uint64_t seed) const {
        std::vector<int> ids = tok.encode(prompt);
        if (ids.empty()) ids.push_back(' ');
        std::mt19937_64 rng(seed);
        for (int step = 0; step < max_new; ++step) {
            auto lg = next_logits(ids);
            int next_id = 0;
            if (temp <= 1e-5f) {
                double best = -1e30;
                for (int v = 0; v < cfg.V; ++v) if (lg[v] > best) { best = lg[v]; next_id = v; }
            } else {
                std::vector<int> idx(cfg.V);
                std::iota(idx.begin(), idx.end(), 0);
                int k = std::clamp(top_k, 1, cfg.V);
                std::partial_sort(idx.begin(), idx.begin() + k, idx.end(),
                                  [&](int a, int b) { return lg[a] > lg[b]; });
                double mx = lg[idx[0]], sm = 0.0;
                std::vector<double> pr(k);
                for (int i = 0; i < k; ++i) { pr[i] = std::exp((lg[idx[i]] - mx) / (double)temp); sm += pr[i]; }
                std::uniform_real_distribution<double> ud(0.0, sm);
                double r = ud(rng), acc = 0.0;
                next_id = idx[k - 1];
                for (int i = 0; i < k; ++i) { acc += pr[i]; if (r <= acc) { next_id = idx[i]; break; } }
            }
            ids.push_back(next_id);
        }
        return tok.decode(ids);
    }

    double eval_heldout(const std::vector<int>& ev, int nw) const {
        int S = cfg.S, span = (int)ev.size() - S - 1;
        double sum = 0.0;
        #pragma omp parallel for reduction(+:sum) schedule(dynamic)
        for (int w = 0; w < nw; ++w) {
            int st = (w * 113) % span; st -= st % 9;
            sum += forward_window(ev.data() + st, nullptr);
        }
        return sum / (double)nw;
    }
};

} // namespace c100k
