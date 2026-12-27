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

namespace c1k {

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

// Exact Order-0 32-bit carryless range coder (hits exact Shannon entropy, ~4-byte overhead)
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
    // Store K-1 frequencies as 16-bit LE (last is TOT - sum)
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
    for (int i = 0; i < 4; ++i) {
        code = (code << 8) | (pos < len ? data[pos++] : 0);
    }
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

struct ArchConfig {
    int V = 768;
    int L = 4;
    int D = 128;
    int H = 4;
    int MLP = 512;
    int S = 64;

    int HD() const { return D / H; }

    int64_t logical_params() const {
        int64_t emb = (int64_t)V * D;
        int64_t pos = (int64_t)S * D;
        int64_t per_l = (int64_t)2 * D
                      + (int64_t)4 * D * D
                      + (int64_t)2 * D
                      + (int64_t)D * MLP + MLP
                      + (int64_t)MLP * D + D;
        int64_t head = (int64_t)2 * D + (int64_t)D * V + V;
        return emb + pos + (int64_t)L * per_l + head;
    }
};

struct Tokenizer {
    std::vector<int> ma, mb;

    std::vector<int> encode(const std::string& text) const {
        int n = (int)text.size();
        if (n == 0) return {};
        if (ma.empty()) {
            std::vector<int> out(n);
            for (int i = 0; i < n; ++i) out[i] = (unsigned char)text[i];
            return out;
        }
        std::unordered_map<uint32_t, int> rank_map;
        rank_map.reserve(ma.size() * 2 + 16);
        for (int i = 0; i < (int)ma.size(); ++i) {
            uint32_t key = ((uint32_t)ma[i] << 16) | (uint32_t)mb[i];
            rank_map[key] = i;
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
        for (int p = 0; p >= 0; p = next[p]) {
            if (alive[p]) out.push_back(val[p]);
        }
        return out;
    }

    std::string decode(const std::vector<int>& ids) const {
        std::vector<std::string> table(256 + ma.size());
        for (int i = 0; i < 256; ++i) table[i] = std::string(1, (char)i);
        for (int i = 0; i < (int)ma.size(); ++i) {
            table[256 + i] = table[ma[i]] + table[mb[i]];
        }
        std::string out;
        for (int id : ids) {
            if (id >= 0 && id < (int)table.size()) out += table[id];
        }
        return out;
    }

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
};

inline std::string read_file_str(const std::string& path) {
    std::ifstream f(path, std::ios::binary);
    std::ostringstream ss;
    ss << f.rdbuf();
    return ss.str();
}

inline void matmul_nn(const float* A, const float* B, float* C, int M, int K, int N, bool add = false) {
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

inline void matmul_tn_add(const float* A, const float* B, float* C, int M, int K, int N) {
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

inline void matmul_nt(const float* A, const float* B, float* C, int M, int N, int K, bool add = false) {
    for (int i = 0; i < M; ++i) {
        const float* arow = A + (size_t)i * N;
        float* crow = C + (size_t)i * K;
        for (int k = 0; k < K; ++k) {
            const float* brow = B + (size_t)k * N;
            float s = 0.0f;
            for (int j = 0; j < N; ++j) s += arow[j] * brow[j];
            if (add) crow[k] += s; else crow[k] = s;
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
                         float tau_mult = 0.7f) {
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
    } else if (n_levels == 5) {
        float sc = round_f16(mean_abs * 0.9f);
        if (sc < 1e-7f) sc = 1e-7f;
        scale_out = sc;
        for (size_t i = 0; i < n; ++i) {
            int q = std::clamp((int)std::round(x[i] / sc), -2, 2);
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

struct DenseModel {
    ArchConfig cfg;
    Tokenizer tok;
    std::vector<float> emb, pos;
    struct Layer {
        std::vector<float> ln1g, ln1b, wq, wk, wv, wo, ln2g, ln2b, w1, b1, w2, b2;
    };
    std::vector<Layer> layers;
    std::vector<float> lnfg, lnfb, wout, bout;

    void alloc(const ArchConfig& c) {
        cfg = c;
        emb.assign((size_t)c.V * c.D, 0.0f);
        pos.assign((size_t)c.S * c.D, 0.0f);
        layers.resize(c.L);
        for (int l = 0; l < c.L; ++l) {
            layers[l].ln1g.assign(c.D, 1.0f); layers[l].ln1b.assign(c.D, 0.0f);
            layers[l].wq.assign((size_t)c.D * c.D, 0.0f);
            layers[l].wk.assign((size_t)c.D * c.D, 0.0f);
            layers[l].wv.assign((size_t)c.D * c.D, 0.0f);
            layers[l].wo.assign((size_t)c.D * c.D, 0.0f);
            layers[l].ln2g.assign(c.D, 1.0f); layers[l].ln2b.assign(c.D, 0.0f);
            layers[l].w1.assign((size_t)c.D * c.MLP, 0.0f); layers[l].b1.assign(c.MLP, 0.0f);
            layers[l].w2.assign((size_t)c.MLP * c.D, 0.0f); layers[l].b2.assign(c.D, 0.0f);
        }
        lnfg.assign(c.D, 1.0f); lnfb.assign(c.D, 0.0f);
        wout.assign((size_t)c.D * c.V, 0.0f); bout.assign(c.V, 0.0f);
    }

    int64_t count_materialized_params() const {
        int64_t s = emb.size() + pos.size() + lnfg.size() + lnfb.size() + wout.size() + bout.size();
        for (const auto& ly : layers) {
            s += ly.ln1g.size() + ly.ln1b.size() + ly.wq.size() + ly.wk.size() + ly.wv.size() + ly.wo.size()
               + ly.ln2g.size() + ly.ln2b.size() + ly.w1.size() + ly.b1.size() + ly.w2.size() + ly.b2.size();
        }
        return s;
    }

    bool save_cmodel_bin(const std::string& path) const {
        std::ofstream f(path, std::ios::binary);
        if (!f) return false;
        f << "CORDON-CMODEL-BIN 2\n";
        f << "config vocab=" << cfg.V << " layers=" << cfg.L
          << " width=" << cfg.D << " heads=" << cfg.H << " seq=" << cfg.S
          << " tied=0 experts=0 topk=2 rope=0\n";
        f << "step 0\nrng 42\n";
        for (size_t i = 0; i < tok.ma.size(); ++i)
            f << "merge " << tok.ma[i] << " " << tok.mb[i] << "\n";
        auto pdecl = [&](const std::string& nm, int r, int c) {
            f << "param " << nm << " 2 " << r << " " << c << " f64 0.0\n";
        };
        pdecl("emb", cfg.V, cfg.D); pdecl("pos", cfg.S, cfg.D);
        for (int l = 0; l < cfg.L; ++l) {
            std::string p = "l" + std::to_string(l) + ".";
            pdecl(p + "ln1g", 1, cfg.D); pdecl(p + "ln1b", 1, cfg.D);
            pdecl(p + "wq", cfg.D, cfg.D); pdecl(p + "wk", cfg.D, cfg.D);
            pdecl(p + "wv", cfg.D, cfg.D); pdecl(p + "wo", cfg.D, cfg.D);
            pdecl(p + "ln2g", 1, cfg.D); pdecl(p + "ln2b", 1, cfg.D);
            pdecl(p + "w1", cfg.D, cfg.MLP); pdecl(p + "b1", 1, cfg.MLP);
            pdecl(p + "w2", cfg.MLP, cfg.D); pdecl(p + "b2", 1, cfg.D);
        }
        pdecl("lnfg", 1, cfg.D); pdecl("lnfb", 1, cfg.D);
        pdecl("wout", cfg.D, cfg.V); pdecl("bout", 1, cfg.V);
        f << "data\n";
        auto wvec = [&](const std::vector<float>& v) {
            std::vector<double> d(v.size());
            for (size_t i = 0; i < v.size(); ++i) d[i] = (double)v[i];
            f.write((const char*)d.data(), d.size() * sizeof(double));
        };
        wvec(emb); wvec(pos);
        for (int l = 0; l < cfg.L; ++l) {
            wvec(layers[l].ln1g); wvec(layers[l].ln1b);
            wvec(layers[l].wq); wvec(layers[l].wk); wvec(layers[l].wv); wvec(layers[l].wo);
            wvec(layers[l].ln2g); wvec(layers[l].ln2b);
            wvec(layers[l].w1); wvec(layers[l].b1); wvec(layers[l].w2); wvec(layers[l].b2);
        }
        wvec(lnfg); wvec(lnfb); wvec(wout); wvec(bout);
        return f.good();
    }

    double forward_window(const int* win, std::vector<double>* logits_out = nullptr) const {
        const int T = cfg.S, D = cfg.D, H = cfg.H, HD = cfg.HD(), MLP = cfg.MLP, V = cfg.V;
        std::vector<float> x(T * D), h(T * D), q(T * D), k(T * D), v(T * D), att(T * D), x1(T * D);
        std::vector<float> pre(T * MLP), act(T * MLP);
        for (int t = 0; t < T; ++t) {
            const float* er = emb.data() + (size_t)win[t] * D;
            const float* pr = pos.data() + (size_t)t * D;
            float* xr = x.data() + (size_t)t * D;
            for (int j = 0; j < D; ++j) xr[j] = er[j] + pr[j];
        }
        auto do_ln = [&](const float* in, const float* g, const float* b, float* out) {
            const float invD = 1.0f / D;
            for (int t = 0; t < T; ++t) {
                const float* ir = in + t * D;
                float* orow = out + t * D;
                float m = 0.0f;
                for (int j = 0; j < D; ++j) m += ir[j];
                m *= invD;
                float va = 0.0f;
                for (int j = 0; j < D; ++j) { float d = ir[j] - m; va += d * d; }
                float inv = 1.0f / std::sqrt(va * invD + 1e-5f);
                for (int j = 0; j < D; ++j) orow[j] = (ir[j] - m) * inv * g[j] + b[j];
            }
        };
        const float att_sc = 1.0f / std::sqrt((float)HD);
        for (int l = 0; l < cfg.L; ++l) {
            const auto& ly = layers[l];
            do_ln(x.data(), ly.ln1g.data(), ly.ln1b.data(), h.data());
            matmul_nn(h.data(), ly.wq.data(), q.data(), T, D, D, false);
            matmul_nn(h.data(), ly.wk.data(), k.data(), T, D, D, false);
            matmul_nn(h.data(), ly.wv.data(), v.data(), T, D, D, false);
            std::fill(att.begin(), att.end(), 0.0f);
            for (int hd = 0; hd < H; ++hd) {
                int off = hd * HD;
                for (int t = 0; t < T; ++t) {
                    const float* qt = q.data() + t * D + off;
                    float mx = -1e30f;
                    float sc[256];
                    for (int s = 0; s <= t; ++s) {
                        const float* ks = k.data() + s * D + off;
                        float dot = 0.0f;
                        for (int j = 0; j < HD; ++j) dot += qt[j] * ks[j];
                        sc[s] = dot * att_sc;
                        if (sc[s] > mx) mx = sc[s];
                    }
                    float sm = 0.0f;
                    for (int s = 0; s <= t; ++s) { sc[s] = std::exp(sc[s] - mx); sm += sc[s]; }
                    float inv_s = 1.0f / sm;
                    float* ao = att.data() + t * D + off;
                    for (int s = 0; s <= t; ++s) {
                        float pr = sc[s] * inv_s;
                        const float* vs = v.data() + s * D + off;
                        for (int j = 0; j < HD; ++j) ao[j] += pr * vs[j];
                    }
                }
            }
            x1 = x;
            matmul_nn(att.data(), ly.wo.data(), x1.data(), T, D, D, true);
            do_ln(x1.data(), ly.ln2g.data(), ly.ln2b.data(), h.data());
            matmul_nn(h.data(), ly.w1.data(), pre.data(), T, D, MLP, false);
            for (int t = 0; t < T; ++t)
                for (int j = 0; j < MLP; ++j) {
                    float val = pre[t * MLP + j] + ly.b1[j];
                    act[t * MLP + j] = val > 0.0f ? val : 0.0f;
                }
            x = x1;
            matmul_nn(act.data(), ly.w2.data(), x.data(), T, MLP, D, true);
            for (int t = 0; t < T; ++t)
                for (int j = 0; j < D; ++j) x[t * D + j] += ly.b2[j];
        }
        do_ln(x.data(), lnfg.data(), lnfb.data(), h.data());
        std::vector<float> lg_f(T * V);
        matmul_nn(h.data(), wout.data(), lg_f.data(), T, D, V, false);
        double loss_sum = 0.0;
        if (logits_out) logits_out->resize(T * V);
        for (int t = 0; t < T; ++t) {
            double mx = -1e30;
            for (int j = 0; j < V; ++j) {
                double val = (double)lg_f[t * V + j] + (double)bout[j];
                if (logits_out) (*logits_out)[t * V + j] = val;
                if (val > mx) mx = val;
            }
            double sm = 0.0;
            for (int j = 0; j < V; ++j) sm += std::exp(((double)lg_f[t * V + j] + (double)bout[j]) - mx);
            int tgt = win[t + 1];
            double pr = std::exp(((double)lg_f[t * V + tgt] + (double)bout[tgt]) - mx) / sm;
            loss_sum += -std::log(pr + 1e-9);
        }
        return loss_sum / (double)T;
    }

    double eval_windows(const std::vector<int>& ids, int nw) const {
        int span = (int)ids.size() - cfg.S - 1;
        double tot = 0.0;
        #pragma omp parallel for reduction(+:tot)
        for (int w = 0; w < nw; ++w) {
            int st = (w * 113) % span;
            st -= st % 9;
            tot += forward_window(ids.data() + st, nullptr);
        }
        return tot / (double)nw;
    }

    std::string generate(const std::string& prompt, int max_new, float temp, int top_k, uint64_t seed) const {
        std::vector<int> ids = tok.encode(prompt);
        std::vector<int> out_ids;
        std::mt19937_64 rng(seed);
        std::vector<double> lg;
        for (int step = 0; step < max_new; ++step) {
            std::vector<int> win(cfg.S + 1, 0);
            int start = std::max(0, (int)ids.size() - cfg.S);
            int cnt = (int)ids.size() - start;
            for (int i = 0; i < cnt; ++i) win[cfg.S - cnt + i] = ids[start + i];
            forward_window(win.data(), &lg);
            const double* last = lg.data() + (size_t)(cfg.S - 1) * cfg.V;
            int nxt = 0;
            if (temp <= 0.0f) {
                double best = -1e30;
                for (int j = 0; j < cfg.V; ++j) if (last[j] > best) { best = last[j]; nxt = j; }
            } else {
                std::vector<std::pair<double, int>> scored(cfg.V);
                for (int j = 0; j < cfg.V; ++j) scored[j] = {last[j] / (double)temp, j};
                int k = std::min(cfg.V, std::max(1, top_k));
                std::partial_sort(scored.begin(), scored.begin() + k, scored.end(),
                                  [](auto& a, auto& b) { return a.first > b.first; });
                double mx = scored[0].first;
                std::vector<double> probs(k);
                double sm = 0.0;
                for (int i = 0; i < k; ++i) { probs[i] = std::exp(scored[i].first - mx); sm += probs[i]; }
                std::uniform_real_distribution<double> ud(0.0, sm);
                double r = ud(rng), acc = 0.0;
                nxt = scored[k - 1].second;
                for (int i = 0; i < k; ++i) {
                    acc += probs[i];
                    if (r <= acc) { nxt = scored[i].second; break; }
                }
            }
            ids.push_back(nxt);
            out_ids.push_back(nxt);
        }
        return prompt + tok.decode(out_ids);
    }
};

struct C1000Artifact {
    ArchConfig cfg;
    Tokenizer tok;
    uint8_t flags = 0;
    uint8_t n_levels = 5;
    uint8_t bout_levels = 15;
    uint8_t r_emb = 0, r_pos = 0, r_attn = 0, r_mlp = 0, r_adapt = 0;

    float wts = 1.0f;
    std::vector<float> g_att, g_mlp;
    float s_bout = 0.0f;
    float s_embA = 0.0f, s_embB = 0.0f;
    float s_posA = 0.0f, s_posB = 0.0f;
    float s_qA = 0.0f, s_qB = 0.0f, s_kA = 0.0f, s_kB = 0.0f;
    float s_vA = 0.0f, s_vB = 0.0f, s_oA = 0.0f, s_oB = 0.0f;
    float s_w1A = 0.0f, s_w1B = 0.0f, s_w2A = 0.0f, s_w2B = 0.0f;
    std::vector<float> s_adA, s_adB;

    std::vector<int8_t> q_bout;
    std::vector<int8_t> q_embA, q_embB, q_posA, q_posB;
    std::vector<int8_t> q_qA, q_qB, q_kA, q_kB, q_vA, q_vB, q_oA, q_oB;
    std::vector<int8_t> q_w1A, q_w1B, q_w2A, q_w2B;
    std::vector<std::vector<int8_t>> q_adA, q_adB;

    struct FileInfo { size_t total_bytes = 0, tok_bytes = 0, model_bytes = 0; };

    FileInfo save(const std::string& path) const {
        BufWriter fw;
        fw.bytes("C1K2", 4);
        fw.u16((uint16_t)cfg.V); fw.u16((uint16_t)cfg.L);
        fw.u16((uint16_t)cfg.D); fw.u16((uint16_t)cfg.H);
        fw.u16((uint16_t)cfg.MLP); fw.u16((uint16_t)cfg.S);
        fw.u8(flags);
        fw.u8(n_levels);
        fw.u8(bout_levels);
        fw.u8(r_emb); fw.u8(r_pos); fw.u8(r_attn); fw.u8(r_mlp); fw.u8(r_adapt);
        size_t tok_start = fw.b.size();
        uint16_t nm = (uint16_t)tok.ma.size();
        fw.u16(nm);
        if (nm > 0) {
            uint64_t bitbuf = 0; int nbits = 0;
            auto put10 = [&](int v) {
                bitbuf |= ((uint64_t)(v & 0x3FF) << nbits); nbits += 10;
                while (nbits >= 8) { fw.u8((uint8_t)(bitbuf & 0xFF)); bitbuf >>= 8; nbits -= 8; }
            };
            for (int i = 0; i < nm; ++i) { put10(tok.ma[i]); put10(tok.mb[i]); }
            if (nbits > 0) fw.u8((uint8_t)(bitbuf & 0xFF));
        }
        size_t tok_end = fw.b.size();
        size_t tok_bytes = (nm > 0) ? (tok_end - tok_start) : 0;

        // Scales (raw fp16)
        fw.f16(wts);
        for (int l = 0; l < cfg.L; ++l) fw.f16(g_att[l]);
        for (int l = 0; l < cfg.L; ++l) fw.f16(g_mlp[l]);
        fw.f16(s_bout);
        fw.f16(s_embA); fw.f16(s_embB);
        if (r_pos > 0) { fw.f16(s_posA); fw.f16(s_posB); }
        fw.f16(s_qA); fw.f16(s_qB); fw.f16(s_kA); fw.f16(s_kB);
        fw.f16(s_vA); fw.f16(s_vB); fw.f16(s_oA); fw.f16(s_oB);
        fw.f16(s_w1A); fw.f16(s_w1B); fw.f16(s_w2A); fw.f16(s_w2B);
        if (r_adapt > 0) {
            for (int l = 0; l < cfg.L; ++l) { fw.f16(s_adA[l]); fw.f16(s_adB[l]); }
        }

        // Range-code bout stream
        int boff = (bout_levels - 1) / 2;
        std::vector<uint8_t> bsyms(q_bout.size());
        for (size_t i = 0; i < q_bout.size(); ++i) bsyms[i] = (uint8_t)((int)q_bout[i] + boff);
        auto bcomp = rc_encode(bsyms, bout_levels);
        assert(rc_decode(bcomp.data(), bcomp.size(), bsyms.size(), bout_levels) == bsyms);
        fw.u16((uint16_t)bcomp.size());
        fw.bytes(bcomp.data(), bcomp.size());

        // Range-code all weight factor symbols together
        int off = (n_levels - 1) / 2;
        std::vector<uint8_t> wsyms;
        auto push_q = [&](const std::vector<int8_t>& q) {
            for (int8_t v : q) wsyms.push_back((uint8_t)((int)v + off));
        };
        push_q(q_embA); push_q(q_embB);
        if (r_pos > 0) { push_q(q_posA); push_q(q_posB); }
        push_q(q_qA); push_q(q_qB); push_q(q_kA); push_q(q_kB);
        push_q(q_vA); push_q(q_vB); push_q(q_oA); push_q(q_oB);
        push_q(q_w1A); push_q(q_w1B); push_q(q_w2A); push_q(q_w2B);
        if (r_adapt > 0) {
            for (int l = 0; l < cfg.L; ++l) { push_q(q_adA[l]); push_q(q_adB[l]); }
        }
        auto wcomp = rc_encode(wsyms, n_levels);
        assert(rc_decode(wcomp.data(), wcomp.size(), wsyms.size(), n_levels) == wsyms);
        fw.u32((uint32_t)wcomp.size());
        fw.bytes(wcomp.data(), wcomp.size());

        std::ofstream f(path, std::ios::binary);
        f.write((const char*)fw.b.data(), fw.b.size());
        assert(f.good());
        return {fw.b.size(), tok_bytes, fw.b.size() - tok_bytes};
    }

    FileInfo load(const std::string& path) {
        std::string raw = read_file_str(path);
        assert(raw.size() >= 24 && (raw.substr(0, 4) == "C1K1" || raw.substr(0, 4) == "C1K2"));
        bool is_v2 = (raw.substr(0, 4) == "C1K2");
        BufReader fr((const uint8_t*)raw.data(), raw.size());
        fr.pos = 4;
        cfg.V = fr.u16(); cfg.L = fr.u16(); cfg.D = fr.u16();
        cfg.H = fr.u16(); cfg.MLP = fr.u16(); cfg.S = fr.u16();
        flags = fr.u8();
        n_levels = fr.u8();
        bout_levels = fr.u8();
        r_emb = fr.u8(); r_pos = fr.u8(); r_attn = fr.u8(); r_mlp = fr.u8(); r_adapt = fr.u8();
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
        size_t tok_end = fr.pos;
        size_t tok_bytes = (nm > 0) ? (tok_end - tok_start) : 0;

        wts = fr.f16();
        g_att.resize(cfg.L); g_mlp.resize(cfg.L);
        for (int l = 0; l < cfg.L; ++l) g_att[l] = fr.f16();
        for (int l = 0; l < cfg.L; ++l) g_mlp[l] = fr.f16();
        s_bout = fr.f16();
        s_embA = fr.f16(); s_embB = fr.f16();
        if (r_pos > 0) { s_posA = fr.f16(); s_posB = fr.f16(); }
        s_qA = fr.f16(); s_qB = fr.f16(); s_kA = fr.f16(); s_kB = fr.f16();
        s_vA = fr.f16(); s_vB = fr.f16(); s_oA = fr.f16(); s_oB = fr.f16();
        s_w1A = fr.f16(); s_w1B = fr.f16(); s_w2A = fr.f16(); s_w2B = fr.f16();
        if (r_adapt > 0) {
            s_adA.resize(cfg.L); s_adB.resize(cfg.L);
            for (int l = 0; l < cfg.L; ++l) { s_adA[l] = fr.f16(); s_adB[l] = fr.f16(); }
        }

        uint16_t blen = fr.u16();
        auto bsyms = rc_decode(fr.p + fr.pos, blen, cfg.V, bout_levels);
        fr.pos += blen;
        int boff = (bout_levels - 1) / 2;
        q_bout.resize(cfg.V);
        for (int i = 0; i < cfg.V; ++i) q_bout[i] = (int8_t)((int)bsyms[i] - boff);

        size_t nw = (size_t)cfg.V * r_emb + (size_t)r_emb * cfg.D
                  + (r_pos > 0 ? ((size_t)cfg.S * r_pos + (size_t)r_pos * cfg.D) : 0)
                  + 4 * ((size_t)cfg.D * r_attn + (size_t)r_attn * cfg.D)
                  + 2 * ((size_t)cfg.D * r_mlp + (size_t)r_mlp * cfg.MLP)
                  + (r_adapt > 0 ? (size_t)cfg.L * 2 * (size_t)cfg.D * r_adapt : 0);
        uint32_t wlen = is_v2 ? fr.u32() : (uint32_t)fr.u16();
        assert(fr.pos + wlen == fr.n);
        auto wsyms = rc_decode(fr.p + fr.pos, wlen, nw, n_levels);
        int off = (n_levels - 1) / 2;
        size_t wp = 0;
        auto pull_q = [&](size_t cnt) {
            std::vector<int8_t> out(cnt);
            for (size_t i = 0; i < cnt; ++i) out[i] = (int8_t)((int)wsyms[wp++] - off);
            return out;
        };
        q_embA = pull_q((size_t)cfg.V * r_emb); q_embB = pull_q((size_t)r_emb * cfg.D);
        if (r_pos > 0) { q_posA = pull_q((size_t)cfg.S * r_pos); q_posB = pull_q((size_t)r_pos * cfg.D); }
        q_qA = pull_q((size_t)cfg.D * r_attn); q_qB = pull_q((size_t)r_attn * cfg.D);
        q_kA = pull_q((size_t)cfg.D * r_attn); q_kB = pull_q((size_t)r_attn * cfg.D);
        q_vA = pull_q((size_t)cfg.D * r_attn); q_vB = pull_q((size_t)r_attn * cfg.D);
        q_oA = pull_q((size_t)cfg.D * r_attn); q_oB = pull_q((size_t)r_attn * cfg.D);
        q_w1A = pull_q((size_t)cfg.D * r_mlp); q_w1B = pull_q((size_t)r_mlp * cfg.MLP);
        q_w2A = pull_q((size_t)cfg.MLP * r_mlp); q_w2B = pull_q((size_t)r_mlp * cfg.D);
        if (r_adapt > 0) {
            q_adA.resize(cfg.L); q_adB.resize(cfg.L);
            for (int l = 0; l < cfg.L; ++l) {
                q_adA[l] = pull_q((size_t)cfg.D * r_adapt);
                q_adB[l] = pull_q((size_t)r_adapt * cfg.D);
            }
        }
        assert(wp == nw);
        return {raw.size(), tok_bytes, raw.size() - tok_bytes};
    }

    DenseModel materialize() const {
        DenseModel m;
        m.alloc(cfg);
        m.tok = tok;
        auto deq = [](const std::vector<int8_t>& q, float sc) {
            std::vector<float> f(q.size());
            for (size_t i = 0; i < q.size(); ++i) f[i] = (float)q[i] * sc;
            return f;
        };
        auto deq_lr = [&](const std::vector<int8_t>& qa, float sa,
                          const std::vector<int8_t>& qb, float sb,
                          int R, int rk, int C, float* dst, bool add = false) {
            if (rk == 0) return;
            auto fa = deq(qa, sa);
            auto fb = deq(qb, sb);
            matmul_nn(fa.data(), fb.data(), dst, R, rk, C, add);
        };
        deq_lr(q_embA, s_embA, q_embB, s_embB, cfg.V, r_emb, cfg.D, m.emb.data(), false);
        if (flags & 2) fill_sinusoidal_pos(m.pos.data(), cfg.S, cfg.D, 0.05f);
        if (r_pos > 0) deq_lr(q_posA, s_posA, q_posB, s_posB, cfg.S, r_pos, cfg.D, m.pos.data(), true);
        std::vector<float> wq((size_t)cfg.D * cfg.D), wk((size_t)cfg.D * cfg.D),
                           wv((size_t)cfg.D * cfg.D), wo((size_t)cfg.D * cfg.D);
        std::vector<float> w1((size_t)cfg.D * cfg.MLP), w2((size_t)cfg.MLP * cfg.D);
        deq_lr(q_qA, s_qA, q_qB, s_qB, cfg.D, r_attn, cfg.D, wq.data(), false);
        deq_lr(q_kA, s_kA, q_kB, s_kB, cfg.D, r_attn, cfg.D, wk.data(), false);
        deq_lr(q_vA, s_vA, q_vB, s_vB, cfg.D, r_attn, cfg.D, wv.data(), false);
        deq_lr(q_oA, s_oA, q_oB, s_oB, cfg.D, r_attn, cfg.D, wo.data(), false);
        deq_lr(q_w1A, s_w1A, q_w1B, s_w1B, cfg.D, r_mlp, cfg.MLP, w1.data(), false);
        deq_lr(q_w2A, s_w2A, q_w2B, s_w2B, cfg.MLP, r_mlp, cfg.D, w2.data(), false);

        for (int l = 0; l < cfg.L; ++l) {
            m.layers[l].wq = wq; m.layers[l].wk = wk; m.layers[l].wv = wv;
            m.layers[l].wo.resize(wo.size());
            for (size_t i = 0; i < wo.size(); ++i) m.layers[l].wo[i] = g_att[l] * wo[i];
            if (r_adapt > 0)
                deq_lr(q_adA[l], s_adA[l], q_adB[l], s_adB[l], cfg.D, r_adapt, cfg.D, m.layers[l].wo.data(), true);
            m.layers[l].w1 = w1;
            m.layers[l].w2.resize(w2.size());
            for (size_t i = 0; i < w2.size(); ++i) m.layers[l].w2[i] = g_mlp[l] * w2[i];
        }
        for (int d = 0; d < cfg.D; ++d)
            for (int v = 0; v < cfg.V; ++v)
                m.wout[(size_t)d * cfg.V + v] = wts * m.emb[(size_t)v * cfg.D + d];
        m.bout = deq(q_bout, s_bout);
        return m;
    }
};


struct PeakRAM {
    double vm_hwm_mb = 0.0;
    double ru_maxrss_mb = 0.0;
};

inline PeakRAM measure_peak_ram() {
    PeakRAM r;
    std::ifstream f("/proc/self/status");
    std::string line;
    while (std::getline(f, line)) {
        if (line.rfind("VmHWM:", 0) == 0) {
            long kb = 0;
            if (std::sscanf(line.c_str() + 6, "%ld", &kb) == 1) {
                r.vm_hwm_mb = (double)kb / 1024.0;
            }
            break;
        }
    }
    struct rusage ru{};
    if (getrusage(RUSAGE_SELF, &ru) == 0) {
        r.ru_maxrss_mb = (double)ru.ru_maxrss / 1024.0;
    }
    return r;
}

// Direct compressed factorized inference model: NEVER allocates dense D x D, D x MLP, V x D, or D x V matrices!
struct NativeModel {
    ArchConfig cfg;
    Tokenizer tok;
    uint8_t flags = 0;
    int r_emb = 0, r_pos = 0, r_attn = 0, r_mlp = 0, r_adapt = 0;
    float wts = 1.0f;
    std::vector<float> g_att, g_mlp;

    std::vector<float> bout;
    std::vector<float> embA, embB;   // [V, r_emb], [r_emb, D]
    std::vector<float> posA, posB;   // [S, r_pos], [r_pos, D]
    std::vector<float> sin_pos;      // [S, D] (tiny: 64 * 1024 = 256 KB)
    std::vector<float> qA, qB, kA, kB, vA, vB, oA, oB;
    std::vector<float> w1A, w1B, w2A, w2B;
    std::vector<std::vector<float>> adA, adB;

    static NativeModel from_artifact(const C1000Artifact& art) {
        NativeModel m;
        m.cfg = art.cfg;
        m.tok = art.tok;
        m.flags = art.flags;
        m.r_emb = art.r_emb; m.r_pos = art.r_pos;
        m.r_attn = art.r_attn; m.r_mlp = art.r_mlp; m.r_adapt = art.r_adapt;
        m.wts = art.wts;
        m.g_att = art.g_att;
        m.g_mlp = art.g_mlp;

        auto deq = [](const std::vector<int8_t>& q, float sc) {
            std::vector<float> out(q.size());
            for (size_t i = 0; i < q.size(); ++i) out[i] = (float)q[i] * sc;
            return out;
        };
        m.bout = deq(art.q_bout, art.s_bout);
        m.embA = deq(art.q_embA, art.s_embA);
        m.embB = deq(art.q_embB, art.s_embB);
        if (m.r_pos > 0) {
            m.posA = deq(art.q_posA, art.s_posA);
            m.posB = deq(art.q_posB, art.s_posB);
        }
        m.sin_pos.assign((size_t)m.cfg.S * m.cfg.D, 0.0f);
        if (m.flags & 2) fill_sinusoidal_pos(m.sin_pos.data(), m.cfg.S, m.cfg.D, 0.05f);

        m.qA = deq(art.q_qA, art.s_qA); m.qB = deq(art.q_qB, art.s_qB);
        m.kA = deq(art.q_kA, art.s_kA); m.kB = deq(art.q_kB, art.s_kB);
        m.vA = deq(art.q_vA, art.s_vA); m.vB = deq(art.q_vB, art.s_vB);
        m.oA = deq(art.q_oA, art.s_oA); m.oB = deq(art.q_oB, art.s_oB);
        m.w1A = deq(art.q_w1A, art.s_w1A); m.w1B = deq(art.q_w1B, art.s_w1B);
        m.w2A = deq(art.q_w2A, art.s_w2A); m.w2B = deq(art.q_w2B, art.s_w2B);
        if (m.r_adapt > 0) {
            m.adA.resize(m.cfg.L); m.adB.resize(m.cfg.L);
            for (int l = 0; l < m.cfg.L; ++l) {
                m.adA[l] = deq(art.q_adA[l], art.s_adA[l]);
                m.adB[l] = deq(art.q_adB[l], art.s_adB[l]);
            }
        }
        return m;
    }

    size_t factor_bytes() const {
        size_t n = bout.size() + embA.size() + embB.size() + posA.size() + posB.size() + sin_pos.size()
                 + qA.size() + qB.size() + kA.size() + kB.size() + vA.size() + vB.size() + oA.size() + oB.size()
                 + w1A.size() + w1B.size() + w2A.size() + w2B.size();
        for (const auto& a : adA) n += a.size();
        for (const auto& b : adB) n += b.size();
        return n * sizeof(float);
    }

    double forward_window(const int* win, std::vector<double>* logits_out = nullptr) const {
        const int T = cfg.S, D = cfg.D, H = cfg.H, HD = cfg.HD(), MLP = cfg.MLP, V = cfg.V;
        std::vector<float> x((size_t)T * D, 0.0f), h((size_t)T * D), q((size_t)T * D), k((size_t)T * D),
                           v((size_t)T * D), att((size_t)T * D), x1((size_t)T * D);
        std::vector<float> z_att((size_t)T * std::max(1, r_attn));
        std::vector<float> z_ad((size_t)T * std::max(1, r_adapt));
        std::vector<float> z_mlp((size_t)T * std::max(1, r_mlp));
        std::vector<float> z_emb((size_t)T * std::max(1, r_emb));
        std::vector<float> pre((size_t)T * MLP), act((size_t)T * MLP);

        // Compute x[t] = embA[win[t]] @ embB + sin_pos[t] + posA[t] @ posB directly without materializing V x D
        for (int t = 0; t < T; ++t) {
            float* xr = x.data() + (size_t)t * D;
            const float* sp = sin_pos.data() + (size_t)t * D;
            for (int j = 0; j < D; ++j) xr[j] = sp[j];
            const float* ea = embA.data() + (size_t)win[t] * r_emb;
            for (int r = 0; r < r_emb; ++r) {
                float a = ea[r];
                const float* eb = embB.data() + (size_t)r * D;
                for (int j = 0; j < D; ++j) xr[j] += a * eb[j];
            }
            if (r_pos > 0) {
                const float* pa = posA.data() + (size_t)t * r_pos;
                for (int r = 0; r < r_pos; ++r) {
                    float a = pa[r];
                    const float* pb = posB.data() + (size_t)r * D;
                    for (int j = 0; j < D; ++j) xr[j] += a * pb[j];
                }
            }
        }

        auto do_ln_unit = [&](const float* in, float* out) {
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
        };

        const float att_sc = 1.0f / std::sqrt((float)HD);
        for (int l = 0; l < cfg.L; ++l) {
            do_ln_unit(x.data(), h.data());
            // Factorized Q, K, V: (h @ A) @ B
            matmul_nn(h.data(), qA.data(), z_att.data(), T, D, r_attn, false);
            matmul_nn(z_att.data(), qB.data(), q.data(), T, r_attn, D, false);
            matmul_nn(h.data(), kA.data(), z_att.data(), T, D, r_attn, false);
            matmul_nn(z_att.data(), kB.data(), k.data(), T, r_attn, D, false);
            matmul_nn(h.data(), vA.data(), z_att.data(), T, D, r_attn, false);
            matmul_nn(z_att.data(), vB.data(), v.data(), T, r_attn, D, false);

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

            // O = g_att[l] * ((att @ oA) @ oB) + ((att @ adA[l]) @ adB[l])
            x1 = x;
            matmul_nn(att.data(), oA.data(), z_att.data(), T, D, r_attn, false);
            float ga = g_att[l];
            for (float& z : z_att) z *= ga;
            matmul_nn(z_att.data(), oB.data(), x1.data(), T, r_attn, D, true);
            if (r_adapt > 0) {
                matmul_nn(att.data(), adA[l].data(), z_ad.data(), T, D, r_adapt, false);
                matmul_nn(z_ad.data(), adB[l].data(), x1.data(), T, r_adapt, D, true);
            }

            // MLP: pre = (h @ w1A) @ w1B, act = relu(pre), x = x1 + g_mlp[l] * ((act @ w2A) @ w2B)
            do_ln_unit(x1.data(), h.data());
            matmul_nn(h.data(), w1A.data(), z_mlp.data(), T, D, r_mlp, false);
            matmul_nn(z_mlp.data(), w1B.data(), pre.data(), T, r_mlp, MLP, false);
            for (size_t i = 0; i < pre.size(); ++i) act[i] = pre[i] > 0.0f ? pre[i] : 0.0f;
            x = x1;
            matmul_nn(act.data(), w2A.data(), z_mlp.data(), T, MLP, r_mlp, false);
            float gm = g_mlp[l];
            for (float& z : z_mlp) z *= gm;
            matmul_nn(z_mlp.data(), w2B.data(), x.data(), T, r_mlp, D, true);
        }

        // Tied output head: logits = wts * ((h @ embB^T) @ embA^T) + bout
        do_ln_unit(x.data(), h.data());
        matmul_nt(h.data(), embB.data(), z_emb.data(), T, D, r_emb, false);
        for (float& z : z_emb) z *= wts;
        std::vector<float> lg_f((size_t)T * V);
        matmul_nt(z_emb.data(), embA.data(), lg_f.data(), T, r_emb, V, false);

        double loss_sum = 0.0;
        if (logits_out) logits_out->resize((size_t)T * V);
        for (int t = 0; t < T; ++t) {
            double mx = -1e30;
            for (int j = 0; j < V; ++j) {
                double val = (double)lg_f[(size_t)t * V + j] + (double)bout[j];
                if (logits_out) (*logits_out)[(size_t)t * V + j] = val;
                if (val > mx) mx = val;
            }
            double sm = 0.0;
            for (int j = 0; j < V; ++j) sm += std::exp(((double)lg_f[(size_t)t * V + j] + (double)bout[j]) - mx);
            int tgt = win[t + 1];
            double pr = std::exp(((double)lg_f[(size_t)t * V + tgt] + (double)bout[tgt]) - mx) / sm;
            loss_sum += -std::log(pr + 1e-9);
        }
        return loss_sum / (double)T;
    }

    double eval_windows(const std::vector<int>& ids, int nw) const {
        int span = (int)ids.size() - cfg.S - 1;
        double tot = 0.0;
        #pragma omp parallel for reduction(+:tot)
        for (int w = 0; w < nw; ++w) {
            int st = (w * 113) % span;
            st -= st % 9;
            tot += forward_window(ids.data() + st, nullptr);
        }
        return tot / (double)nw;
    }

    // Return logits for the next token after the given token sequence (up to S tokens)
    std::vector<double> next_logits(const std::vector<int>& ids) const {
        std::vector<int> win(cfg.S + 1, 0);
        int start = std::max(0, (int)ids.size() - cfg.S);
        int cnt = (int)ids.size() - start;
        for (int i = 0; i < cnt; ++i) win[cfg.S - cnt + i] = ids[start + i];
        std::vector<double> lg;
        forward_window(win.data(), &lg);
        const double* last = lg.data() + (size_t)(cfg.S - 1) * cfg.V;
        return std::vector<double>(last, last + cfg.V);
    }

    std::string generate(const std::string& prompt, int max_new, float temp, int top_k, uint64_t seed) const {
        std::vector<int> ids = tok.encode(prompt);
        std::vector<int> out_ids;
        std::mt19937_64 rng(seed);
        for (int step = 0; step < max_new; ++step) {
            std::vector<double> last = next_logits(ids);
            int nxt = 0;
            if (temp <= 0.0f) {
                double best = -1e30;
                for (int j = 0; j < cfg.V; ++j) if (last[j] > best) { best = last[j]; nxt = j; }
            } else {
                std::vector<std::pair<double, int>> scored(cfg.V);
                for (int j = 0; j < cfg.V; ++j) scored[j] = {last[j] / (double)temp, j};
                int k = std::min(cfg.V, std::max(1, top_k));
                std::partial_sort(scored.begin(), scored.begin() + k, scored.end(),
                                  [](auto& a, auto& b) { return a.first > b.first; });
                double mx = scored[0].first;
                std::vector<double> probs(k);
                double sm = 0.0;
                for (int i = 0; i < k; ++i) { probs[i] = std::exp(scored[i].first - mx); sm += probs[i]; }
                std::uniform_real_distribution<double> ud(0.0, sm);
                double r = ud(rng), acc = 0.0;
                nxt = scored[k - 1].second;
                for (int i = 0; i < k; ++i) {
                    acc += probs[i];
                    if (r <= acc) { nxt = scored[i].second; break; }
                }
            }
            ids.push_back(nxt);
            out_ids.push_back(nxt);
        }
        return prompt + tok.decode(out_ids);
    }
};

} // namespace c1k
