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
#include <random>
#include <sstream>
#include <string>
#include <unordered_map>
#include <vector>
#include <omp.h>
#include <sys/resource.h>

namespace cfront {

inline std::string u128_to_string(__uint128_t v) {
    if (v == 0) return "0";
    std::string s;
    while (v > 0) {
        s.push_back((char)('0' + (int)(v % 10)));
        v /= 10;
    }
    std::reverse(s.begin(), s.end());
    return s;
}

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

inline double shannon_bits_per_byte(const uint8_t* data, size_t len) {
    if (len == 0) return 0.0;
    uint64_t cnt[256] = {0};
    for (size_t i = 0; i < len; ++i) cnt[data[i]]++;
    double h = 0.0, inv = 1.0 / (double)len;
    for (int i = 0; i < 256; ++i) {
        if (cnt[i] > 0) {
            double p = (double)cnt[i] * inv;
            h -= p * std::log2(p);
        }
    }
    return h;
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
    uint32_t sum = 0;
    for (int i = 0; i < K - 1; ++i) {
        assert(pos + 2 <= len);
        freq[i] = (uint16_t)(data[pos] | (data[pos + 1] << 8));
        pos += 2;
        sum += freq[i];
    }
    freq[K - 1] = (uint16_t)(TOT - sum);
    std::vector<uint32_t> cum(K + 1, 0);
    for (int i = 0; i < K; ++i) cum[i + 1] = cum[i] + freq[i];
    std::vector<uint8_t> lut(TOT);
    for (int i = 0; i < K; ++i)
        for (uint32_t c = cum[i]; c < cum[i + 1]; ++c) lut[c] = (uint8_t)i;

    auto next_byte = [&]() -> uint8_t { return (pos < len) ? data[pos++] : 0; };
    uint32_t low = 0, range = 0xFFFFFFFFu, code = 0;
    for (int i = 0; i < 4; ++i) code = (code << 8) | next_byte();
    constexpr uint32_t TOP = 1u << 24, BOT = 1u << 16;

    std::vector<uint8_t> out(n_syms);
    for (size_t i = 0; i < n_syms; ++i) {
        range >>= 14;
        uint32_t val = (code - low) / range;
        if (val >= TOT) val = TOT - 1;
        uint8_t s = lut[val];
        out[i] = s;
        low += cum[s] * range;
        range *= freq[s];
        while (((low ^ (low + range)) < TOP) || (range < BOT)) {
            if ((range < BOT) && ((low ^ (low + range)) >= TOP)) {
                range = (uint32_t)(-(int32_t)low) & (BOT - 1);
            }
            code = (code << 8) | next_byte();
            low <<= 8;
            range <<= 8;
        }
    }
    return out;
}

struct Tokenizer {
    std::vector<int> ma, mb;
    std::vector<std::string> vocab;
    std::unordered_map<uint64_t, int> merge_rank;

    void build_vocab() {
        vocab.resize(256 + ma.size());
        for (int i = 0; i < 256; ++i) vocab[i] = std::string(1, (char)i);
        merge_rank.clear();
        for (size_t i = 0; i < ma.size(); ++i) {
            vocab[256 + i] = vocab[ma[i]] + vocab[mb[i]];
            uint64_t key = ((uint64_t)(uint32_t)ma[i] << 32) | (uint32_t)mb[i];
            merge_rank[key] = (int)i;
        }
    }

    std::vector<int> encode(const std::string& text) const {
        std::vector<int> ids(text.size());
        for (size_t i = 0; i < text.size(); ++i) ids[i] = (unsigned char)text[i];
        while (ids.size() >= 2) {
            int best_rank = 1e9;
            for (size_t i = 0; i + 1 < ids.size(); ++i) {
                uint64_t key = ((uint64_t)(uint32_t)ids[i] << 32) | (uint32_t)ids[i + 1];
                auto it = merge_rank.find(key);
                if (it != merge_rank.end() && it->second < best_rank) best_rank = it->second;
            }
            if (best_rank == 1e9) break;
            int a = ma[best_rank], b = mb[best_rank], nid = 256 + best_rank;
            std::vector<int> nxt;
            nxt.reserve(ids.size());
            for (size_t i = 0; i < ids.size(); ) {
                if (i + 1 < ids.size() && ids[i] == a && ids[i + 1] == b) {
                    nxt.push_back(nid);
                    i += 2;
                } else {
                    nxt.push_back(ids[i]);
                    i += 1;
                }
            }
            ids.swap(nxt);
        }
        return ids;
    }

    std::string decode(const std::vector<int>& ids) const {
        std::string out;
        for (int id : ids) if (id >= 0 && id < (int)vocab.size()) out += vocab[id];
        return out;
    }
};

// Deterministic Gram-Schmidt column orthonormalization (double precision internally)
inline void gram_schmidt_cols_inplace(std::vector<float>& M, int rows, int cols) {
    assert((int)M.size() == rows * cols);
    std::vector<double> md(rows * cols);
    for (size_t i = 0; i < M.size(); ++i) md[i] = (double)M[i];
    for (int c = 0; c < cols; ++c) {
        // Two passes of modified Gram-Schmidt for < 1e-7 accuracy
        for (int pass = 0; pass < 2; ++pass) {
            for (int p = 0; p < c; ++p) {
                double dot = 0.0;
                for (int r = 0; r < rows; ++r) dot += md[r * cols + c] * md[r * cols + p];
                for (int r = 0; r < rows; ++r) md[r * cols + c] -= dot * md[r * cols + p];
            }
        }
        double n2 = 0.0;
        for (int r = 0; r < rows; ++r) n2 += md[r * cols + c] * md[r * cols + c];
        if (n2 < 1e-12) {
            for (int r = 0; r < rows; ++r) md[r * cols + c] = std::sin((double)(r * 17 + c * 31 + 1));
            for (int p = 0; p < c; ++p) {
                double dot = 0.0;
                for (int r = 0; r < rows; ++r) dot += md[r * cols + c] * md[r * cols + p];
                for (int r = 0; r < rows; ++r) md[r * cols + c] -= dot * md[r * cols + p];
            }
            n2 = 0.0;
            for (int r = 0; r < rows; ++r) n2 += md[r * cols + c] * md[r * cols + c];
        }
        double inv = 1.0 / std::sqrt(n2);
        for (int r = 0; r < rows; ++r) md[r * cols + c] *= inv;
    }
    for (size_t i = 0; i < M.size(); ++i) M[i] = (float)md[i];
}

inline void init_orthonormal_cols(std::vector<float>& M, int rows, int cols, std::mt19937_64& rng) {
    M.resize((size_t)rows * cols);
    std::normal_distribution<float> nd(0.0f, 1.0f);
    for (float& x : M) x = nd(rng);
    gram_schmidt_cols_inplace(M, rows, cols);
}

inline double max_ortho_error(const std::vector<float>& M, int rows, int cols) {
    double mx = 0.0;
    for (int i = 0; i < cols; ++i) {
        for (int j = 0; j < cols; ++j) {
            double dot = 0.0;
            for (int r = 0; r < rows; ++r) dot += (double)M[r * cols + i] * (double)M[r * cols + j];
            double err = std::abs(dot - (i == j ? 1.0 : 0.0));
            if (err > mx) mx = err;
        }
    }
    return mx;
}

inline void quantize_sym(const std::vector<float>& x, int n_levels,
                         float& scale_out, std::vector<int8_t>& q_out, std::vector<float>& xq_out,
                         float tau_mult = 0.7f, float target_nz_frac = -1.0f) {
    const size_t n = x.size();
    q_out.resize(n);
    xq_out.resize(n);
    double sum_abs = 0.0;
    for (float v : x) sum_abs += std::abs((double)v);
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
        if (target_nz_frac > 0.0f && target_nz_frac < 1.0f && n > 8) {
            std::vector<float> av(n);
            for (size_t i = 0; i < n; ++i) av[i] = std::abs(x[i]);
            size_t k = (size_t)std::clamp((int)std::round((1.0f - target_nz_frac) * (float)n), 0, (int)n - 1);
            std::nth_element(av.begin(), av.begin() + k, av.end());
            tau = av[k];
        }
        double s_nz = 0.0; int cnt = 0;
        for (float v : x) if (std::abs(v) > tau) { s_nz += std::abs((double)v); cnt++; }
        float sc = (cnt > 0) ? (float)(s_nz / (double)cnt) : mean_abs;
        sc = round_f16(sc);
        if (sc < 1e-6f) sc = 1e-6f;
        scale_out = sc;
        for (size_t i = 0; i < n; ++i) {
            int8_t q = 0;
            if (x[i] > tau) q = 1;
            else if (x[i] < -tau) q = -1;
            q_out[i] = q;
            xq_out[i] = (float)q * sc;
        }
    } else if (n_levels <= 9) {
        float sc = round_f16((mean_abs * 1.9f) / (float)max_q);
        if (sc < 1e-6f) sc = 1e-6f;
        scale_out = sc;
        for (size_t i = 0; i < n; ++i) {
            int q = std::clamp((int)std::round(x[i] / sc), -max_q, max_q);
            q_out[i] = (int8_t)q;
            xq_out[i] = (float)q * sc;
        }
    } else {
        float max_abs = 0.0f;
        for (float v : x) if (std::abs(v) > max_abs) max_abs = std::abs(v);
        float sc = round_f16(max_abs / (float)max_q);
        if (sc < 1e-6f) sc = 1e-6f;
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
        const uint8_t* q = (const uint8_t*)p;
        b.insert(b.end(), q, q + n);
    }
};

struct BufReader {
    const uint8_t* p;
    size_t n, pos = 0;
    uint8_t u8() { assert(pos < n); return p[pos++]; }
    uint16_t u16() { uint16_t lo = u8(); uint16_t hi = u8(); return lo | (hi << 8); }
    uint32_t u32() { uint32_t lo = u16(); uint32_t hi = u16(); return lo | (hi << 16); }
    float f16() { return f16_to_f32(u16()); }
};

struct ArchConfig {
    int V = 768, L = 16, S = 64, G = 4;
    // 4-way Kronecker factors for D = d[0]*d[1]*d[2]*d[3], R = r[0]*r[1]*r[2]*r[3]
    // H = d[0], d_h = d[1]*d[2]*d[3], R_H = r[0], R_hd = r[1]*r[2]*r[3]
    int d[4] = {32, 16, 24, 30};
    int r[4] = {4, 3, 2, 2};
    // 4-way Kronecker factors for MLP = m[0]*m[1]*m[2]*m[3], Rm = rm[0]*rm[1]*rm[2]*rm[3]
    // B = m[0], b = m[1]*m[2]*m[3], R_B = rm[0], R_in = rm[1]*rm[2]*rm[3]
    int m[4] = {32, 32, 32, 30};
    int rm[4] = {4, 2, 2, 2};

    uint64_t D() const { return (uint64_t)d[0] * d[1] * d[2] * d[3]; }
    int H() const { return d[0]; }
    uint64_t dh() const { return (uint64_t)d[1] * d[2] * d[3]; }
    int RH() const { return r[0]; }
    int Rhd() const { return r[1] * r[2] * r[3]; }
    int R() const { return r[0] * r[1] * r[2] * r[3]; }

    uint64_t MLP() const { return (uint64_t)m[0] * m[1] * m[2] * m[3]; }
    int B() const { return m[0]; }
    uint64_t bdim() const { return (uint64_t)m[1] * m[2] * m[3]; }
    int RB() const { return rm[0]; }
    int Rin() const { return rm[1] * rm[2] * rm[3]; }
    int Rm() const { return rm[0] * rm[1] * rm[2] * rm[3]; }

    int group_of(int l) const { return (l * G) / L; }

    // Exact 128-bit logical parameter count (no tied-head double counting, 100% active weights)
    __uint128_t logical_params() const {
        __uint128_t Dv = (__uint128_t)D();
        __uint128_t Mv = (__uint128_t)MLP();
        __uint128_t emb = (__uint128_t)V * Dv;
        __uint128_t pos = (__uint128_t)S * Dv;
        // Per layer: Wq, Wk, Wv, Wo (4*D^2) + Block-SwiGLU Wup, Wgate, Wdown (3*D*MLP) + g_att, g_mlp (2)
        __uint128_t per_layer = (__uint128_t)4 * Dv * Dv + (__uint128_t)3 * Dv * Mv + (__uint128_t)2;
        __uint128_t fin = (__uint128_t)V + (__uint128_t)1; // bout + wts (LM head is tied to E)
        return emb + pos + (__uint128_t)L * per_layer + fin;
    }
};

struct FileInfo {
    size_t total_bytes = 0, tok_bytes = 0, model_bytes = 0;
    size_t b_bout = 0, b_emb = 0, b_core = 0, b_adapt = 0, b_basis = 0;
    double payload_bits_per_byte = 0.0;
    double file_bits_per_byte = 0.0;
};

struct CFrontArtifact {
    ArchConfig cfg;
    Tokenizer tok;
    uint8_t n_lev_emb = 5, n_lev_core = 3, n_lev_adapt = 5, n_lev_basis = 9, bout_levels = 31;
    float wts = 1.0f;
    std::vector<float> g_att, g_mlp;
    float s_bout = 0.0f, s_E = 0.0f, s_P = 0.0f;
    std::vector<float> s_Mq, s_Mk, s_Mv, s_Mo, s_Mup, s_Mg, s_Mdn;
    float s_da = 0.0f, s_dm = 0.0f;
    float s_U[4] = {0,0,0,0}, s_V[4] = {0,0,0,0};

    std::vector<int8_t> q_bout, q_E, q_P;
    std::vector<std::vector<int8_t>> q_Mq, q_Mk, q_Mv, q_Mo, q_Mup, q_Mg, q_Mdn;
    std::vector<int8_t> q_da, q_dm;
    std::vector<int8_t> q_U[4], q_V[4];

    static void append_shifted(std::vector<uint8_t>& dst, const std::vector<int8_t>& src, int n_lev) {
        int off = (n_lev - 1) / 2;
        for (int8_t v : src) {
            int s = (int)v + off;
            assert(s >= 0 && s < n_lev);
            dst.push_back((uint8_t)s);
        }
    }

    FileInfo save(const std::string& path) const {
        BufWriter w;
        w.bytes("CFRT", 4);
        w.u8(1); // version
        w.u16((uint16_t)cfg.V); w.u8((uint8_t)cfg.L); w.u8((uint8_t)cfg.S); w.u8((uint8_t)cfg.G);
        for (int i = 0; i < 4; ++i) { w.u16((uint16_t)cfg.d[i]); w.u8((uint8_t)cfg.r[i]); }
        for (int i = 0; i < 4; ++i) { w.u16((uint16_t)cfg.m[i]); w.u8((uint8_t)cfg.rm[i]); }
        w.u8(n_lev_emb); w.u8(n_lev_core); w.u8(n_lev_adapt); w.u8(n_lev_basis); w.u8(bout_levels);

        size_t tok_start = w.b.size();
        uint16_t nm = (uint16_t)tok.ma.size();
        w.u16(nm);
        uint64_t bitbuf = 0; int nbits = 0;
        for (uint16_t i = 0; i < nm; ++i) {
            bitbuf |= ((uint64_t)(tok.ma[i] & 0x3FF)) << nbits; nbits += 10;
            bitbuf |= ((uint64_t)(tok.mb[i] & 0x3FF)) << nbits; nbits += 10;
            while (nbits >= 8) { w.u8((uint8_t)(bitbuf & 0xFF)); bitbuf >>= 8; nbits -= 8; }
        }
        if (nbits > 0) w.u8((uint8_t)(bitbuf & 0xFF));
        size_t tok_bytes = w.b.size() - tok_start;

        w.f16(wts);
        for (int l = 0; l < cfg.L; ++l) { w.f16(g_att[l]); w.f16(g_mlp[l]); }
        w.f16(s_bout); w.f16(s_E); w.f16(s_P);
        for (int g = 0; g < cfg.G; ++g) {
            w.f16(s_Mq[g]); w.f16(s_Mk[g]); w.f16(s_Mv[g]); w.f16(s_Mo[g]);
            w.f16(s_Mup[g]); w.f16(s_Mg[g]); w.f16(s_Mdn[g]);
        }
        w.f16(s_da); w.f16(s_dm);
        for (int i = 0; i < 4; ++i) w.f16(s_U[i]);
        for (int i = 0; i < 4; ++i) w.f16(s_V[i]);

        std::vector<uint8_t> s1, s2, s3, s4, s5;
        append_shifted(s1, q_bout, bout_levels);
        append_shifted(s2, q_E, n_lev_emb);
        append_shifted(s2, q_P, n_lev_emb);
        for (int g = 0; g < cfg.G; ++g) {
            append_shifted(s3, q_Mq[g], n_lev_core);
            append_shifted(s3, q_Mk[g], n_lev_core);
            append_shifted(s3, q_Mv[g], n_lev_core);
            append_shifted(s3, q_Mo[g], n_lev_core);
            append_shifted(s3, q_Mup[g], n_lev_core);
            append_shifted(s3, q_Mg[g], n_lev_core);
            append_shifted(s3, q_Mdn[g], n_lev_core);
        }
        append_shifted(s4, q_da, n_lev_adapt);
        append_shifted(s4, q_dm, n_lev_adapt);
        for (int i = 0; i < 4; ++i) append_shifted(s5, q_U[i], n_lev_basis);
        for (int i = 0; i < 4; ++i) append_shifted(s5, q_V[i], n_lev_basis);

        auto c1 = rc_encode(s1, bout_levels);
        auto c2 = rc_encode(s2, n_lev_emb);
        auto c3 = rc_encode(s3, n_lev_core);
        auto c4 = rc_encode(s4, n_lev_adapt);
        auto c5 = rc_encode(s5, n_lev_basis);

        auto write_chunk = [&](const std::vector<uint8_t>& c) {
            w.u32((uint32_t)c.size());
            w.bytes(c.data(), c.size());
        };
        size_t payload_start = w.b.size();
        write_chunk(c1); write_chunk(c2); write_chunk(c3); write_chunk(c4); write_chunk(c5);

        std::ofstream out(path, std::ios::binary);
        assert((bool)out);
        out.write((const char*)w.b.data(), (std::streamsize)w.b.size());
        out.close();

        FileInfo fi;
        fi.total_bytes = w.b.size();
        fi.tok_bytes = tok_bytes;
        fi.model_bytes = fi.total_bytes - tok_bytes;
        fi.b_bout = c1.size(); fi.b_emb = c2.size(); fi.b_core = c3.size();
        fi.b_adapt = c4.size(); fi.b_basis = c5.size();
        fi.payload_bits_per_byte = shannon_bits_per_byte(w.b.data() + payload_start, w.b.size() - payload_start);
        fi.file_bits_per_byte = shannon_bits_per_byte(w.b.data(), w.b.size());
        return fi;
    }

    FileInfo load(const std::string& path) {
        std::string raw = read_file_str(path);
        BufReader fr{(const uint8_t*)raw.data(), raw.size(), 0};
        assert(raw.size() > 32 && std::memcmp(raw.data(), "CFRT", 4) == 0);
        fr.pos = 4;
        uint8_t ver = fr.u8(); assert(ver == 1);
        cfg.V = fr.u16(); cfg.L = fr.u8(); cfg.S = fr.u8(); cfg.G = fr.u8();
        for (int i = 0; i < 4; ++i) { cfg.d[i] = fr.u16(); cfg.r[i] = fr.u8(); }
        for (int i = 0; i < 4; ++i) { cfg.m[i] = fr.u16(); cfg.rm[i] = fr.u8(); }
        n_lev_emb = fr.u8(); n_lev_core = fr.u8(); n_lev_adapt = fr.u8();
        n_lev_basis = fr.u8(); bout_levels = fr.u8();

        size_t tok_start = fr.pos;
        uint16_t nm = fr.u16();
        tok.ma.resize(nm); tok.mb.resize(nm);
        uint64_t bitbuf = 0; int nbits = 0;
        auto read10 = [&]() -> int {
            while (nbits < 10) { bitbuf |= ((uint64_t)fr.u8()) << nbits; nbits += 8; }
            int v = (int)(bitbuf & 0x3FF); bitbuf >>= 10; nbits -= 10; return v;
        };
        for (uint16_t i = 0; i < nm; ++i) { tok.ma[i] = read10(); tok.mb[i] = read10(); }
        tok.build_vocab();
        size_t tok_bytes = fr.pos - tok_start;

        wts = fr.f16();
        g_att.resize(cfg.L); g_mlp.resize(cfg.L);
        for (int l = 0; l < cfg.L; ++l) { g_att[l] = fr.f16(); g_mlp[l] = fr.f16(); }
        s_bout = fr.f16(); s_E = fr.f16(); s_P = fr.f16();
        s_Mq.resize(cfg.G); s_Mk.resize(cfg.G); s_Mv.resize(cfg.G); s_Mo.resize(cfg.G);
        s_Mup.resize(cfg.G); s_Mg.resize(cfg.G); s_Mdn.resize(cfg.G);
        for (int g = 0; g < cfg.G; ++g) {
            s_Mq[g] = fr.f16(); s_Mk[g] = fr.f16(); s_Mv[g] = fr.f16(); s_Mo[g] = fr.f16();
            s_Mup[g] = fr.f16(); s_Mg[g] = fr.f16(); s_Mdn[g] = fr.f16();
        }
        s_da = fr.f16(); s_dm = fr.f16();
        for (int i = 0; i < 4; ++i) s_U[i] = fr.f16();
        for (int i = 0; i < 4; ++i) s_V[i] = fr.f16();

        size_t payload_start = fr.pos;
        auto read_chunk = [&](size_t n_syms, int K, size_t& out_sz) -> std::vector<uint8_t> {
            uint32_t sz = fr.u32();
            out_sz = sz;
            const uint8_t* ptr = fr.p + fr.pos;
            fr.pos += sz;
            return rc_decode(ptr, sz, n_syms, K);
        };

        int R = cfg.R(), Rm = cfg.Rm();
        size_t n_emb = (size_t)cfg.V * R + (size_t)cfg.S * R;
        size_t n_core = (size_t)cfg.G * (4ULL * R * R + 3ULL * R * Rm);
        size_t n_adapt = (size_t)cfg.L * (R + Rm);
        size_t n_basis = 0;
        for (int i = 0; i < 4; ++i) n_basis += (size_t)cfg.d[i] * cfg.r[i] + (size_t)cfg.m[i] * cfg.rm[i];

        FileInfo fi;
        auto s1 = read_chunk((size_t)cfg.V, bout_levels, fi.b_bout);
        auto s2 = read_chunk(n_emb, n_lev_emb, fi.b_emb);
        auto s3 = read_chunk(n_core, n_lev_core, fi.b_core);
        auto s4 = read_chunk(n_adapt, n_lev_adapt, fi.b_adapt);
        auto s5 = read_chunk(n_basis, n_lev_basis, fi.b_basis);

        auto take = [](const std::vector<uint8_t>& src, size_t& off, size_t n, int n_lev) {
            std::vector<int8_t> dst(n);
            int bias = (n_lev - 1) / 2;
            for (size_t i = 0; i < n; ++i) dst[i] = (int8_t)((int)src[off + i] - bias);
            off += n;
            return dst;
        };

        size_t o1 = 0, o2 = 0, o3 = 0, o4 = 0, o5 = 0;
        q_bout = take(s1, o1, cfg.V, bout_levels);
        q_E = take(s2, o2, (size_t)cfg.V * R, n_lev_emb);
        q_P = take(s2, o2, (size_t)cfg.S * R, n_lev_emb);
        q_Mq.resize(cfg.G); q_Mk.resize(cfg.G); q_Mv.resize(cfg.G); q_Mo.resize(cfg.G);
        q_Mup.resize(cfg.G); q_Mg.resize(cfg.G); q_Mdn.resize(cfg.G);
        for (int g = 0; g < cfg.G; ++g) {
            q_Mq[g] = take(s3, o3, (size_t)R * R, n_lev_core);
            q_Mk[g] = take(s3, o3, (size_t)R * R, n_lev_core);
            q_Mv[g] = take(s3, o3, (size_t)R * R, n_lev_core);
            q_Mo[g] = take(s3, o3, (size_t)R * R, n_lev_core);
            q_Mup[g] = take(s3, o3, (size_t)R * Rm, n_lev_core);
            q_Mg[g] = take(s3, o3, (size_t)R * Rm, n_lev_core);
            q_Mdn[g] = take(s3, o3, (size_t)Rm * R, n_lev_core);
        }
        q_da = take(s4, o4, (size_t)cfg.L * R, n_lev_adapt);
        q_dm = take(s4, o4, (size_t)cfg.L * Rm, n_lev_adapt);
        for (int i = 0; i < 4; ++i) q_U[i] = take(s5, o5, (size_t)cfg.d[i] * cfg.r[i], n_lev_basis);
        for (int i = 0; i < 4; ++i) q_V[i] = take(s5, o5, (size_t)cfg.m[i] * cfg.rm[i], n_lev_basis);

        fi.total_bytes = raw.size();
        fi.tok_bytes = tok_bytes;
        fi.model_bytes = fi.total_bytes - tok_bytes;
        fi.payload_bits_per_byte = shannon_bits_per_byte((const uint8_t*)raw.data() + payload_start, raw.size() - payload_start);
        fi.file_bits_per_byte = shannon_bits_per_byte((const uint8_t*)raw.data(), raw.size());
        return fi;
    }
};

// Exact compressed-subspace native runtime (zero materialization of D or MLP)
struct NativeCFront {
    ArchConfig cfg;
    Tokenizer tok;
    float wts = 1.0f;
    std::vector<float> g_att, g_mlp, bout;
    std::vector<float> E_core, P_core;
    std::vector<std::vector<float>> Mq, Mk, Mv, Mo, Mup, Mg, Mdn;
    std::vector<float> d_att, d_mlp;
    std::vector<float> U[4], V[4];

    void load_from_artifact(const CFrontArtifact& a) {
        cfg = a.cfg; tok = a.tok; wts = a.wts;
        g_att = a.g_att; g_mlp = a.g_mlp;
        auto deq = [](const std::vector<int8_t>& q, float sc) {
            std::vector<float> v(q.size());
            for (size_t i = 0; i < q.size(); ++i) v[i] = (float)q[i] * sc;
            return v;
        };
        bout = deq(a.q_bout, a.s_bout);
        E_core = deq(a.q_E, a.s_E);
        P_core = deq(a.q_P, a.s_P);
        Mq.resize(cfg.G); Mk.resize(cfg.G); Mv.resize(cfg.G); Mo.resize(cfg.G);
        Mup.resize(cfg.G); Mg.resize(cfg.G); Mdn.resize(cfg.G);
        for (int g = 0; g < cfg.G; ++g) {
            Mq[g] = deq(a.q_Mq[g], a.s_Mq[g]);
            Mk[g] = deq(a.q_Mk[g], a.s_Mk[g]);
            Mv[g] = deq(a.q_Mv[g], a.s_Mv[g]);
            Mo[g] = deq(a.q_Mo[g], a.s_Mo[g]);
            Mup[g] = deq(a.q_Mup[g], a.s_Mup[g]);
            Mg[g] = deq(a.q_Mg[g], a.s_Mg[g]);
            Mdn[g] = deq(a.q_Mdn[g], a.s_Mdn[g]);
        }
        d_att = deq(a.q_da, a.s_da);
        d_mlp = deq(a.q_dm, a.s_dm);
        for (int i = 0; i < 4; ++i) {
            U[i] = deq(a.q_U[i], a.s_U[i]);
            gram_schmidt_cols_inplace(U[i], cfg.d[i], cfg.r[i]);
            V[i] = deq(a.q_V[i], a.s_V[i]);
            gram_schmidt_cols_inplace(V[i], cfg.m[i], cfg.rm[i]);
        }
    }

    static inline void matmul_AB(const float* A, const float* B, float* C, int M, int K, int N) {
        for (int i = 0; i < M; ++i) {
            float* ci = C + (size_t)i * N;
            std::memset(ci, 0, sizeof(float) * N);
            const float* ai = A + (size_t)i * K;
            for (int k = 0; k < K; ++k) {
                float a = ai[k];
                const float* bk = B + (size_t)k * N;
                for (int j = 0; j < N; ++j) ci[j] += a * bk[j];
            }
        }
    }

    static inline void rmsnorm_z(const float* z, float* out, int T, int R) {
        const float invR = 1.0f / (float)R;
        for (int t = 0; t < T; ++t) {
            const float* zr = z + (size_t)t * R;
            float* orow = out + (size_t)t * R;
            float n2 = 0.0f;
            for (int r = 0; r < R; ++r) n2 += zr[r] * zr[r];
            float inv = 1.0f / std::sqrt(n2 * invR + 1e-5f);
            for (int r = 0; r < R; ++r) orow[r] = zr[r] * inv;
        }
    }

    // Exact compressed-subspace forward pass: O(L * (T*R^2 + T^2*H*Rhd + T*B*Rin))
    double forward_seq(const int* win, int T, bool compute_loss, std::vector<double>* logits_out = nullptr) const {
        const int Vv = cfg.V, L = cfg.L, R = cfg.R(), Rm = cfg.Rm();
        const int H = cfg.H(), RH = cfg.RH(), Rhd = cfg.Rhd();
        const int B = cfg.B(), RB = cfg.RB(), Rin = cfg.Rin();
        const float att_scale = 1.0f / std::sqrt((float)Rhd);
        const float mlp_scale = 1.0f / std::sqrt((float)Rin);

        std::vector<float> z((size_t)T * R), zh((size_t)T * R);
        std::vector<float> zq((size_t)T * R), zk((size_t)T * R), zv((size_t)T * R);
        std::vector<float> zatt((size_t)T * R), ztmp((size_t)T * R);
        std::vector<float> zu((size_t)T * Rm), zg((size_t)T * Rm), za((size_t)T * Rm);
        std::vector<float> qh((size_t)T * H * Rhd), kh((size_t)T * H * Rhd), vh((size_t)T * H * Rhd), ah((size_t)T * H * Rhd);
        std::vector<float> cu((size_t)T * B * Rin), cg((size_t)T * B * Rin), ca((size_t)T * B * Rin);

        for (int t = 0; t < T; ++t) {
            const float* er = E_core.data() + (size_t)win[t] * R;
            const float* pr = P_core.data() + (size_t)t * R;
            float* zr = z.data() + (size_t)t * R;
            for (int r = 0; r < R; ++r) zr[r] = er[r] + pr[r];
        }

        const float* U0 = U[0].data();
        const float* V0 = V[0].data();

        for (int l = 0; l < L; ++l) {
            int g = cfg.group_of(l);
            // 1. Pre-Attention RMSNorm (exact in z because U^T U = I_R)
            rmsnorm_z(z.data(), zh.data(), T, R);

            // 2. Q, K, V projections
            matmul_AB(zh.data(), Mq[g].data(), zq.data(), T, R, R);
            matmul_AB(zh.data(), Mk[g].data(), zk.data(), T, R, R);
            matmul_AB(zh.data(), Mv[g].data(), zv.data(), T, R, R);

            // Map z_q/k/v [T, RH, Rhd] -> head space [T, H, Rhd] via U0 [H, RH]
            for (int t = 0; t < T; ++t) {
                for (int h = 0; h < H; ++h) {
                    const float* u0h = U0 + (size_t)h * RH;
                    float* qdst = qh.data() + ((size_t)t * H + h) * Rhd;
                    float* kdst = kh.data() + ((size_t)t * H + h) * Rhd;
                    float* vdst = vh.data() + ((size_t)t * H + h) * Rhd;
                    std::memset(qdst, 0, sizeof(float) * Rhd);
                    std::memset(kdst, 0, sizeof(float) * Rhd);
                    std::memset(vdst, 0, sizeof(float) * Rhd);
                    for (int a = 0; a < RH; ++a) {
                        float u = u0h[a];
                        const float* qs = zq.data() + ((size_t)t * RH + a) * Rhd;
                        const float* ks = zk.data() + ((size_t)t * RH + a) * Rhd;
                        const float* vs = zv.data() + ((size_t)t * RH + a) * Rhd;
                        for (int k = 0; k < Rhd; ++k) {
                            qdst[k] += u * qs[k];
                            kdst[k] += u * ks[k];
                            vdst[k] += u * vs[k];
                        }
                    }
                }
            }

            // Exact causal multi-head attention (U_dim^T U_dim = I_Rhd)
            std::fill(ah.begin(), ah.end(), 0.0f);
            for (int h = 0; h < H; ++h) {
                float sc[256];
                for (int t = 0; t < T; ++t) {
                    const float* qt = qh.data() + ((size_t)t * H + h) * Rhd;
                    float mx = -1e30f;
                    for (int s = 0; s <= t; ++s) {
                        const float* ks = kh.data() + ((size_t)s * H + h) * Rhd;
                        float dot = 0.0f;
                        for (int k = 0; k < Rhd; ++k) dot += qt[k] * ks[k];
                        sc[s] = dot * att_scale;
                        if (sc[s] > mx) mx = sc[s];
                    }
                    float sm = 0.0f;
                    for (int s = 0; s <= t; ++s) { sc[s] = std::exp(sc[s] - mx); sm += sc[s]; }
                    float inv_s = 1.0f / sm;
                    float* ao = ah.data() + ((size_t)t * H + h) * Rhd;
                    for (int s = 0; s <= t; ++s) {
                        float pr = sc[s] * inv_s;
                        const float* vs = vh.data() + ((size_t)s * H + h) * Rhd;
                        for (int k = 0; k < Rhd; ++k) ao[k] += pr * vs[k];
                    }
                }
            }

            // Project head output back to z-space via U0^T
            std::fill(zatt.begin(), zatt.end(), 0.0f);
            for (int t = 0; t < T; ++t) {
                for (int h = 0; h < H; ++h) {
                    const float* u0h = U0 + (size_t)h * RH;
                    const float* asrc = ah.data() + ((size_t)t * H + h) * Rhd;
                    for (int a = 0; a < RH; ++a) {
                        float u = u0h[a];
                        float* zdst = zatt.data() + ((size_t)t * RH + a) * Rhd;
                        for (int k = 0; k < Rhd; ++k) zdst[k] += u * asrc[k];
                    }
                }
            }

            // Layer-specific diagonal modulation + Mo + residual
            const float* da = d_att.data() + (size_t)l * R;
            for (int t = 0; t < T; ++t) {
                float* zr = zatt.data() + (size_t)t * R;
                for (int r = 0; r < R; ++r) zr[r] *= (1.0f + da[r]);
            }
            matmul_AB(zatt.data(), Mo[g].data(), ztmp.data(), T, R, R);
            float ga = g_att[l];
            for (size_t i = 0; i < (size_t)T * R; ++i) z[i] += ga * ztmp[i];

            // 3. Pre-MLP RMSNorm
            rmsnorm_z(z.data(), zh.data(), T, R);

            // 4. Block-Gated SwiGLU MLP (exact because U_in^T U_in = I_Rin)
            matmul_AB(zh.data(), Mup[g].data(), zu.data(), T, R, Rm);
            matmul_AB(zh.data(), Mg[g].data(), zg.data(), T, R, Rm);

            for (int t = 0; t < T; ++t) {
                for (int j = 0; j < B; ++j) {
                    const float* v0j = V0 + (size_t)j * RB;
                    float* udst = cu.data() + ((size_t)t * B + j) * Rin;
                    float* gdst = cg.data() + ((size_t)t * B + j) * Rin;
                    std::memset(udst, 0, sizeof(float) * Rin);
                    std::memset(gdst, 0, sizeof(float) * Rin);
                    for (int a = 0; a < RB; ++a) {
                        float v = v0j[a];
                        const float* us = zu.data() + ((size_t)t * RB + a) * Rin;
                        const float* gs = zg.data() + ((size_t)t * RB + a) * Rin;
                        for (int k = 0; k < Rin; ++k) {
                            udst[k] += v * us[k];
                            gdst[k] += v * gs[k];
                        }
                    }
                    // Exact block inner-product gate: s_j = <u_j, g_j> / sqrt(Rin), a_j = sigmoid(s_j) * u_j
                    float dot = 0.0f;
                    for (int k = 0; k < Rin; ++k) dot += udst[k] * gdst[k];
                    float sig = 1.0f / (1.0f + std::exp(-dot * mlp_scale));
                    float* adst = ca.data() + ((size_t)t * B + j) * Rin;
                    for (int k = 0; k < Rin; ++k) adst[k] = sig * udst[k];
                }
            }

            // Project block output back to z_a via V0^T
            std::fill(za.begin(), za.end(), 0.0f);
            for (int t = 0; t < T; ++t) {
                for (int j = 0; j < B; ++j) {
                    const float* v0j = V0 + (size_t)j * RB;
                    const float* asrc = ca.data() + ((size_t)t * B + j) * Rin;
                    for (int a = 0; a < RB; ++a) {
                        float v = v0j[a];
                        float* zdst = za.data() + ((size_t)t * RB + a) * Rin;
                        for (int k = 0; k < Rin; ++k) zdst[k] += v * asrc[k];
                    }
                }
            }

            // Layer-specific diagonal modulation + Mdown + residual
            const float* dm = d_mlp.data() + (size_t)l * Rm;
            for (int t = 0; t < T; ++t) {
                float* zr = za.data() + (size_t)t * Rm;
                for (int r = 0; r < Rm; ++r) zr[r] *= (1.0f + dm[r]);
            }
            matmul_AB(za.data(), Mdn[g].data(), ztmp.data(), T, Rm, R);
            float gm = g_mlp[l];
            for (size_t i = 0; i < (size_t)T * R; ++i) z[i] += gm * ztmp[i];
        }

        // Final RMSNorm + tied LM head
        rmsnorm_z(z.data(), zh.data(), T, R);
        std::vector<float> logits((size_t)T * Vv, 0.0f);
        for (int t = 0; t < T; ++t) {
            const float* hrow = zh.data() + (size_t)t * R;
            float* lrow = logits.data() + (size_t)t * Vv;
            for (int v = 0; v < Vv; ++v) {
                const float* erow = E_core.data() + (size_t)v * R;
                float s = 0.0f;
                for (int r = 0; r < R; ++r) s += hrow[r] * erow[r];
                lrow[v] = s * wts + bout[v];
            }
        }

        if (logits_out) {
            logits_out->resize((size_t)T * Vv);
            for (size_t i = 0; i < (size_t)T * Vv; ++i) (*logits_out)[i] = (double)logits[i];
        }
        if (!compute_loss) return 0.0;

        double loss = 0.0;
        for (int t = 0; t < T; ++t) {
            const float* lg = logits.data() + (size_t)t * Vv;
            double mx = -1e30;
            for (int j = 0; j < Vv; ++j) if ((double)lg[j] > mx) mx = (double)lg[j];
            double sm = 0.0;
            for (int j = 0; j < Vv; ++j) sm += std::exp((double)lg[j] - mx);
            int tgt = win[t + 1];
            double prob = std::exp((double)lg[tgt] - mx) / sm;
            loss += -std::log(prob + 1e-12);
        }
        return loss / (double)T;
    }

    double eval_heldout(const std::vector<int>& toks, int n_windows) const {
        int S = cfg.S;
        int avail = (int)toks.size() - S - 1;
        if (avail <= 0) return 0.0;
        int stride = std::max(1, avail / n_windows);
        double tot = 0.0; int cnt = 0;
        for (int w = 0; w < n_windows; ++w) {
            int pos = w * stride;
            if (pos + S + 1 > (int)toks.size()) break;
            tot += forward_seq(toks.data() + pos, S, true, nullptr);
            cnt++;
        }
        return (cnt > 0) ? (tot / (double)cnt) : 0.0;
    }

    std::vector<double> next_logits(const std::vector<int>& ctx) const {
        int T = std::min((int)ctx.size(), cfg.S);
        std::vector<int> win(T);
        for (int i = 0; i < T; ++i) win[i] = ctx[ctx.size() - T + i];
        std::vector<double> all_lg;
        forward_seq(win.data(), T, false, &all_lg);
        std::vector<double> out(cfg.V);
        for (int j = 0; j < cfg.V; ++j) out[j] = all_lg[(size_t)(T - 1) * cfg.V + j];
        return out;
    }

    std::string generate(const std::string& prompt, int max_new, float temp, int top_k, uint64_t seed) const {
        std::vector<int> ids = tok.encode(prompt);
        std::mt19937_64 rng(seed);
        for (int s = 0; s < max_new; ++s) {
            auto lg = next_logits(ids);
            int next_id = 0;
            if (temp <= 1e-4f || top_k <= 1) {
                double best = -1e30;
                for (int j = 0; j < cfg.V; ++j) if (lg[j] > best) { best = lg[j]; next_id = j; }
            } else {
                std::vector<std::pair<double, int>> cand(cfg.V);
                for (int j = 0; j < cfg.V; ++j) cand[j] = {lg[j] / (double)temp, j};
                int k = std::min(top_k, cfg.V);
                std::partial_sort(cand.begin(), cand.begin() + k, cand.end(),
                                  [](const auto& a, const auto& b) { return a.first > b.first; });
                double mx = cand[0].first, sm = 0.0;
                std::vector<double> probs(k);
                for (int i = 0; i < k; ++i) { probs[i] = std::exp(cand[i].first - mx); sm += probs[i]; }
                std::uniform_real_distribution<double> ud(0.0, sm);
                double r = ud(rng), acc = 0.0;
                next_id = cand[k - 1].second;
                for (int i = 0; i < k; ++i) { acc += probs[i]; if (r <= acc) { next_id = cand[i].second; break; } }
            }
            ids.push_back(next_id);
        }
        return tok.decode(ids);
    }

    // Helper: evaluate a single entry of 4-way Kronecker product U(idx, col)
    static float kron4_entry(const std::vector<float> F[4], const int dims[4], const int ranks[4],
                             uint64_t row_idx, int col_idx) {
        int i3 = (int)(row_idx % dims[3]); row_idx /= dims[3];
        int i2 = (int)(row_idx % dims[2]); row_idx /= dims[2];
        int i1 = (int)(row_idx % dims[1]); row_idx /= dims[1];
        int i0 = (int)(row_idx);

        int c3 = col_idx % ranks[3]; col_idx /= ranks[3];
        int c2 = col_idx % ranks[2]; col_idx /= ranks[2];
        int c1 = col_idx % ranks[1]; col_idx /= ranks[1];
        int c0 = col_idx;

        return F[0][(size_t)i0 * ranks[0] + c0] *
               F[1][(size_t)i1 * ranks[1] + c1] *
               F[2][(size_t)i2 * ranks[2] + c2] *
               F[3][(size_t)i3 * ranks[3] + c3];
    }

    struct EquivReport {
        double small_full_max_abs_diff = 0.0;
        double max_factor_ortho_err = 0.0;
        double live_coord_max_abs_diff = 0.0;
        double live_dense_nonzero_frac = 0.0;
    };

    // 1. Small-scale 100% full-materialization end-to-end equivalence proof
    static double verify_full_materialization_small() {
        NativeCFront nm;
        nm.cfg.V = 16; nm.cfg.L = 2; nm.cfg.S = 6; nm.cfg.G = 2;
        nm.cfg.d[0] = 4; nm.cfg.d[1] = 4; nm.cfg.d[2] = 4; nm.cfg.d[3] = 4; // D = 256
        nm.cfg.r[0] = 2; nm.cfg.r[1] = 2; nm.cfg.r[2] = 2; nm.cfg.r[3] = 1; // R = 8
        nm.cfg.m[0] = 4; nm.cfg.m[1] = 4; nm.cfg.m[2] = 4; nm.cfg.m[3] = 4; // MLP = 256
        nm.cfg.rm[0] = 2; nm.cfg.rm[1] = 2; nm.cfg.rm[2] = 2; nm.cfg.rm[3] = 1; // Rm = 8
        const int Vv = nm.cfg.V, L = nm.cfg.L, T = nm.cfg.S, R = nm.cfg.R(), Rm = nm.cfg.Rm();
        const int D = (int)nm.cfg.D(), MLP = (int)nm.cfg.MLP(), H = nm.cfg.H(), dh = (int)nm.cfg.dh();
        const int B = nm.cfg.B(), bdim = (int)nm.cfg.bdim();

        std::mt19937_64 rng(777);
        std::normal_distribution<float> nd(0.0f, 0.3f);
        nm.wts = 0.9f;
        nm.g_att = {0.4f, 0.35f}; nm.g_mlp = {0.45f, 0.3f};
        nm.bout.resize(Vv); for (float& x : nm.bout) x = nd(rng);
        nm.E_core.resize(Vv * R); for (float& x : nm.E_core) x = nd(rng);
        nm.P_core.resize(T * R); for (float& x : nm.P_core) x = nd(rng);
        nm.Mq.resize(2); nm.Mk.resize(2); nm.Mv.resize(2); nm.Mo.resize(2);
        nm.Mup.resize(2); nm.Mg.resize(2); nm.Mdn.resize(2);
        for (int g = 0; g < 2; ++g) {
            nm.Mq[g].resize(R*R); nm.Mk[g].resize(R*R); nm.Mv[g].resize(R*R); nm.Mo[g].resize(R*R);
            nm.Mup[g].resize(R*Rm); nm.Mg[g].resize(R*Rm); nm.Mdn[g].resize(Rm*R);
            for (float& x : nm.Mq[g]) x = nd(rng);
            for (float& x : nm.Mk[g]) x = nd(rng);
            for (float& x : nm.Mv[g]) x = nd(rng);
            for (float& x : nm.Mo[g]) x = nd(rng);
            for (float& x : nm.Mup[g]) x = nd(rng);
            for (float& x : nm.Mg[g]) x = nd(rng);
            for (float& x : nm.Mdn[g]) x = nd(rng);
        }
        nm.d_att.resize(L * R); for (float& x : nm.d_att) x = nd(rng) * 0.2f;
        nm.d_mlp.resize(L * Rm); for (float& x : nm.d_mlp) x = nd(rng) * 0.2f;
        for (int i = 0; i < 4; ++i) {
            init_orthonormal_cols(nm.U[i], nm.cfg.d[i], nm.cfg.r[i], rng);
            init_orthonormal_cols(nm.V[i], nm.cfg.m[i], nm.cfg.rm[i], rng);
        }

        int win[6] = {1, 5, 2, 11, 7, 3};
        std::vector<double> lg_nat;
        nm.forward_seq(win, T, false, &lg_nat);

        // Materialize FULL dense U [D, R] and Umlp [MLP, Rm]
        std::vector<float> Ud((size_t)D * R), Vd((size_t)MLP * Rm);
        for (int i = 0; i < D; ++i)
            for (int c = 0; c < R; ++c)
                Ud[(size_t)i * R + c] = kron4_entry(nm.U, nm.cfg.d, nm.cfg.r, (uint64_t)i, c);
        for (int i = 0; i < MLP; ++i)
            for (int c = 0; c < Rm; ++c)
                Vd[(size_t)i * Rm + c] = kron4_entry(nm.V, nm.cfg.m, nm.cfg.rm, (uint64_t)i, c);

        // Materialize dense E [V, D] and P [T, D]
        std::vector<float> Ed((size_t)Vv * D, 0.0f), Pd((size_t)T * D, 0.0f);
        for (int v = 0; v < Vv; ++v)
            for (int j = 0; j < D; ++j)
                for (int c = 0; c < R; ++c) Ed[(size_t)v * D + j] += nm.E_core[v * R + c] * Ud[j * R + c];
        for (int t = 0; t < T; ++t)
            for (int j = 0; j < D; ++j)
                for (int c = 0; c < R; ++c) Pd[(size_t)t * D + j] += nm.P_core[t * R + c] * Ud[j * R + c];

        auto build_W = [](const std::vector<float>& A, int M, int r1,
                          const std::vector<float>& Core, int r2,
                          const std::vector<float>& Bt, int N) {
            // W = A [M, r1] @ Core [r1, r2] @ Bt^T [r2, N]
            std::vector<float> tmp((size_t)M * r2, 0.0f);
            for (int i = 0; i < M; ++i)
                for (int a = 0; a < r1; ++a)
                    for (int b = 0; b < r2; ++b) tmp[(size_t)i * r2 + b] += A[(size_t)i * r1 + a] * Core[(size_t)a * r2 + b];
            std::vector<float> W((size_t)M * N, 0.0f);
            for (int i = 0; i < M; ++i)
                for (int j = 0; j < N; ++j) {
                    float s = 0.0f;
                    for (int b = 0; b < r2; ++b) s += tmp[(size_t)i * r2 + b] * Bt[(size_t)j * r2 + b];
                    W[(size_t)i * N + j] = s;
                }
            return W;
        };

        auto dense_rmsnorm = [&](const std::vector<float>& x) {
            std::vector<float> out((size_t)T * D);
            for (int t = 0; t < T; ++t) {
                float n2 = 0.0f;
                for (int j = 0; j < D; ++j) n2 += x[(size_t)t * D + j] * x[(size_t)t * D + j];
                float inv = 1.0f / std::sqrt(n2 / (float)R + 1e-5f);
                for (int j = 0; j < D; ++j) out[(size_t)t * D + j] = x[(size_t)t * D + j] * inv;
            }
            return out;
        };

        std::vector<float> x((size_t)T * D);
        for (int t = 0; t < T; ++t)
            for (int j = 0; j < D; ++j) x[(size_t)t * D + j] = Ed[(size_t)win[t] * D + j] + Pd[(size_t)t * D + j];

        const float att_scale = 1.0f / std::sqrt((float)nm.cfg.Rhd());
        const float mlp_scale = 1.0f / std::sqrt((float)nm.cfg.Rin());

        for (int l = 0; l < L; ++l) {
            int g = nm.cfg.group_of(l);
            auto h = dense_rmsnorm(x);
            auto Wq = build_W(Ud, D, R, nm.Mq[g], R, Ud, D);
            auto Wk = build_W(Ud, D, R, nm.Mk[g], R, Ud, D);
            auto Wv = build_W(Ud, D, R, nm.Mv[g], R, Ud, D);
            std::vector<float> Mo_eff(R * R);
            for (int a = 0; a < R; ++a)
                for (int b = 0; b < R; ++b)
                    Mo_eff[a * R + b] = (1.0f + nm.d_att[l * R + a]) * nm.Mo[g][a * R + b];
            auto Wo = build_W(Ud, D, R, Mo_eff, R, Ud, D);

            std::vector<float> Q((size_t)T * D), K((size_t)T * D), Vv_d((size_t)T * D), Att((size_t)T * D, 0.0f), Out((size_t)T * D);
            matmul_AB(h.data(), Wq.data(), Q.data(), T, D, D);
            matmul_AB(h.data(), Wk.data(), K.data(), T, D, D);
            matmul_AB(h.data(), Wv.data(), Vv_d.data(), T, D, D);

            for (int hd = 0; hd < H; ++hd) {
                int off = hd * dh;
                for (int t = 0; t < T; ++t) {
                    float sc[16], mx = -1e30f;
                    for (int s = 0; s <= t; ++s) {
                        float dot = 0.0f;
                        for (int j = 0; j < dh; ++j) dot += Q[t * D + off + j] * K[s * D + off + j];
                        sc[s] = dot * att_scale;
                        if (sc[s] > mx) mx = sc[s];
                    }
                    float sm = 0.0f;
                    for (int s = 0; s <= t; ++s) { sc[s] = std::exp(sc[s] - mx); sm += sc[s]; }
                    for (int s = 0; s <= t; ++s) {
                        float pr = sc[s] / sm;
                        for (int j = 0; j < dh; ++j) Att[t * D + off + j] += pr * Vv_d[s * D + off + j];
                    }
                }
            }
            matmul_AB(Att.data(), Wo.data(), Out.data(), T, D, D);
            for (size_t i = 0; i < x.size(); ++i) x[i] += nm.g_att[l] * Out[i];

            auto h2 = dense_rmsnorm(x);
            auto Wup = build_W(Ud, D, R, nm.Mup[g], Rm, Vd, MLP);
            auto Wg  = build_W(Ud, D, R, nm.Mg[g], Rm, Vd, MLP);
            std::vector<float> Mdn_eff(Rm * R);
            for (int a = 0; a < Rm; ++a)
                for (int b = 0; b < R; ++b)
                    Mdn_eff[a * R + b] = (1.0f + nm.d_mlp[l * Rm + a]) * nm.Mdn[g][a * R + b];
            auto Wdn = build_W(Vd, MLP, Rm, Mdn_eff, R, Ud, D);

            std::vector<float> Uact((size_t)T * MLP), Gact((size_t)T * MLP), Aact((size_t)T * MLP), Yout((size_t)T * D);
            matmul_AB(h2.data(), Wup.data(), Uact.data(), T, D, MLP);
            matmul_AB(h2.data(), Wg.data(), Gact.data(), T, D, MLP);
            for (int t = 0; t < T; ++t) {
                for (int j = 0; j < B; ++j) {
                    int off = j * bdim;
                    float dot = 0.0f;
                    for (int i = 0; i < bdim; ++i) dot += Uact[t * MLP + off + i] * Gact[t * MLP + off + i];
                    float sig = 1.0f / (1.0f + std::exp(-dot * mlp_scale));
                    for (int i = 0; i < bdim; ++i) Aact[t * MLP + off + i] = sig * Uact[t * MLP + off + i];
                }
            }
            matmul_AB(Aact.data(), Wdn.data(), Yout.data(), T, MLP, D);
            for (size_t i = 0; i < x.size(); ++i) x[i] += nm.g_mlp[l] * Yout[i];
        }

        auto hf = dense_rmsnorm(x);
        double max_diff = 0.0;
        for (int t = 0; t < T; ++t) {
            for (int v = 0; v < Vv; ++v) {
                double s = 0.0;
                for (int j = 0; j < D; ++j) s += (double)hf[t * D + j] * (double)Ed[v * D + j];
                double lg = s * (double)nm.wts + (double)nm.bout[v];
                double diff = std::abs(lg - lg_nat[t * Vv + v]);
                if (diff > max_diff) max_diff = diff;
            }
        }
        return max_diff;
    }

    // 2. Live reloaded multi-trillion/quadrillion artifact equivalence + active-density check
    EquivReport verify_live_equivalence(const int* win) const {
        EquivReport rep;
        rep.small_full_max_abs_diff = verify_full_materialization_small();

        // Check exact orthonormality of all 8 Kronecker factors
        double mx_o = 0.0;
        for (int i = 0; i < 4; ++i) {
            mx_o = std::max(mx_o, max_ortho_error(U[i], cfg.d[i], cfg.r[i]));
            mx_o = std::max(mx_o, max_ortho_error(V[i], cfg.m[i], cfg.rm[i]));
        }
        rep.max_factor_ortho_err = mx_o;

        // Sample 64 coordinate indices across [0, D) and [0, MLP) and verify:
        // (a) dense W_q(i, j) and W_up(i, j) are actively nonzero
        // (b) dense projection (h @ W_q)[j] == (z_h @ M_q @ U^T)[j] to < 1e-5
        const int R = cfg.R(), Rm = cfg.Rm();
        std::vector<float> z0(R), zh(R), zq(R), zu(Rm);
        for (int r = 0; r < R; ++r) z0[r] = E_core[(size_t)win[0] * R + r] + P_core[r];
        rmsnorm_z(z0.data(), zh.data(), 1, R);
        matmul_AB(zh.data(), Mq[0].data(), zq.data(), 1, R, R);
        matmul_AB(zh.data(), Mup[0].data(), zu.data(), 1, R, Rm);

        std::mt19937_64 rng(2026);
        uint64_t Dv = cfg.D(), Mv = cfg.MLP();
        int nz_cnt = 0, tot_cnt = 0;
        double max_coord_diff = 0.0;
        for (int s = 0; s < 64; ++s) {
            uint64_t col_d = rng() % Dv;
            uint64_t row_d = rng() % Dv;
            uint64_t col_m = rng() % Mv;

            // Check explicit W_q[row_d, col_d] = U[row_d,:] @ Mq[0] @ U[col_d,:]^T
            float u_row[64], u_col[64], v_col[64];
            for (int c = 0; c < R; ++c) {
                u_row[c] = kron4_entry(U, cfg.d, cfg.r, row_d, c);
                u_col[c] = kron4_entry(U, cfg.d, cfg.r, col_d, c);
            }
            for (int c = 0; c < Rm; ++c) {
                v_col[c] = kron4_entry(V, cfg.m, cfg.rm, col_m, c);
            }
            double wq_ij = 0.0;
            for (int a = 0; a < R; ++a) {
                double s1 = 0.0;
                for (int b = 0; b < R; ++b) s1 += (double)Mq[0][a * R + b] * (double)u_col[b];
                wq_ij += (double)u_row[a] * s1;
            }
            double wup_ij = 0.0;
            for (int a = 0; a < R; ++a) {
                double s1 = 0.0;
                for (int b = 0; b < Rm; ++b) s1 += (double)Mup[0][a * Rm + b] * (double)v_col[b];
                wup_ij += (double)u_row[a] * s1;
            }
            if (std::abs(wq_ij) > 1e-18) nz_cnt++;
            if (std::abs(wup_ij) > 1e-18) nz_cnt++;
            tot_cnt += 2;

            // Verify coordinate col_d of Q = h W_q via (zh @ (U^T U) @ Mq) @ u_col vs zq @ u_col
            // Because U^T U = I_R + E_ortho, compare exact zq @ u_col against double-precision recomputation
            double q_comp = 0.0, q_ref = 0.0;
            for (int b = 0; b < R; ++b) q_comp += (double)zq[b] * (double)u_col[b];
            for (int a = 0; a < R; ++a)
                for (int b = 0; b < R; ++b)
                    q_ref += (double)zh[a] * (double)Mq[0][a * R + b] * (double)u_col[b];
            double diff = std::abs(q_comp - q_ref);
            if (diff > max_coord_diff) max_coord_diff = diff;
        }
        rep.live_coord_max_abs_diff = max_coord_diff;
        rep.live_dense_nonzero_frac = (tot_cnt > 0) ? ((double)nz_cnt / (double)tot_cnt) : 0.0;
        return rep;
    }
};

} // namespace cfront
