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

namespace c500k {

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
    double h = 0.0;
    double inv = 1.0 / (double)len;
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
    uint32_t acc = 0;
    for (int i = 0; i < K - 1; ++i) {
        assert(pos + 2 <= len);
        uint16_t f = (uint16_t)data[pos] | ((uint16_t)data[pos + 1] << 8);
        pos += 2;
        freq[i] = f;
        acc += f;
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

// Kronecker projections for U = Ua[D1, R1] (x) Ub[D2, R2] (vectorized over D2)
// Z[T, R1*R2] = X[T, D1*D2] @ U
inline void kron_fwd_DtoR(const float* __restrict X, const float* __restrict Ua, const float* __restrict Ub,
                          float* __restrict Z, int T, int D1, int D2, int R1, int R2) {
    const int D = D1 * D2, R = R1 * R2;
    std::vector<float> UbT((size_t)R2 * D2);
    for (int d2 = 0; d2 < D2; ++d2)
        for (int r2 = 0; r2 < R2; ++r2) UbT[(size_t)r2 * D2 + d2] = Ub[(size_t)d2 * R2 + r2];

    #pragma omp parallel for schedule(static) if(T * D >= 65536)
    for (int t = 0; t < T; ++t) {
        float tmp_buf[4096];
        std::vector<float> tmp_vec;
        float* tmp = ((size_t)D1 * R2 <= 4096) ? tmp_buf : (tmp_vec.resize((size_t)D1 * R2), tmp_vec.data());
        const float* xt = X + (size_t)t * D;
        for (int d1 = 0; d1 < D1; ++d1) {
            const float* xrow = xt + (size_t)d1 * D2;
            float* trow = tmp + (size_t)d1 * R2;
            for (int r2 = 0; r2 < R2; ++r2) {
                const float* ubtr = UbT.data() + (size_t)r2 * D2;
                float s = 0.0f;
                for (int d2 = 0; d2 < D2; ++d2) s += xrow[d2] * ubtr[d2];
                trow[r2] = s;
            }
        }
        float* zt = Z + (size_t)t * R;
        std::memset(zt, 0, sizeof(float) * R);
        for (int d1 = 0; d1 < D1; ++d1) {
            const float* uarow = Ua + (size_t)d1 * R1;
            const float* trow = tmp + (size_t)d1 * R2;
            for (int r1 = 0; r1 < R1; ++r1) {
                float u = uarow[r1];
                float* zrow = zt + (size_t)r1 * R2;
                for (int r2 = 0; r2 < R2; ++r2) zrow[r2] += u * trow[r2];
            }
        }
    }
}

// X[T, D1*D2] (+)= Z[T, R1*R2] @ U^T
inline void kron_fwd_RtoD(const float* __restrict Z, const float* __restrict Ua, const float* __restrict Ub,
                          float* __restrict X, int T, int D1, int D2, int R1, int R2, bool add = false) {
    const int D = D1 * D2, R = R1 * R2;
    std::vector<float> UbT((size_t)R2 * D2);
    for (int d2 = 0; d2 < D2; ++d2)
        for (int r2 = 0; r2 < R2; ++r2) UbT[(size_t)r2 * D2 + d2] = Ub[(size_t)d2 * R2 + r2];

    #pragma omp parallel for schedule(static) if(T * D >= 65536)
    for (int t = 0; t < T; ++t) {
        float tmp_buf[4096];
        std::vector<float> tmp_vec;
        float* tmp = ((size_t)D1 * R2 <= 4096) ? tmp_buf : (tmp_vec.resize((size_t)D1 * R2), tmp_vec.data());
        std::memset(tmp, 0, sizeof(float) * (size_t)D1 * R2);
        const float* zt = Z + (size_t)t * R;
        for (int d1 = 0; d1 < D1; ++d1) {
            const float* uarow = Ua + (size_t)d1 * R1;
            float* trow = tmp + (size_t)d1 * R2;
            for (int r1 = 0; r1 < R1; ++r1) {
                float u = uarow[r1];
                const float* zrow = zt + (size_t)r1 * R2;
                for (int r2 = 0; r2 < R2; ++r2) trow[r2] += u * zrow[r2];
            }
        }
        float* xt = X + (size_t)t * D;
        if (!add) std::memset(xt, 0, sizeof(float) * D);
        for (int d1 = 0; d1 < D1; ++d1) {
            const float* trow = tmp + (size_t)d1 * R2;
            float* xrow = xt + (size_t)d1 * D2;
            for (int r2 = 0; r2 < R2; ++r2) {
                float tv = trow[r2];
                const float* ubtr = UbT.data() + (size_t)r2 * D2;
                for (int d2 = 0; d2 < D2; ++d2) xrow[d2] += tv * ubtr[d2];
            }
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

inline void gram_schmidt_cols(std::vector<float>& M, int rows, int cols, std::mt19937_64& rng) {
    std::normal_distribution<float> nd(0.0f, 1.0f);
    M.resize((size_t)rows * cols);
    for (float& v : M) v = nd(rng);
    for (int c = 0; c < cols; ++c) {
        for (int prev = 0; prev < c; ++prev) {
            double dot = 0.0;
            for (int r = 0; r < rows; ++r) dot += (double)M[(size_t)r * cols + c] * (double)M[(size_t)r * cols + prev];
            for (int r = 0; r < rows; ++r) M[(size_t)r * cols + c] -= (float)(dot * (double)M[(size_t)r * cols + prev]);
        }
        double n2 = 0.0;
        for (int r = 0; r < rows; ++r) { double v = M[(size_t)r * cols + c]; n2 += v * v; }
        double inv = 1.0 / std::sqrt(n2 + 1e-12);
        for (int r = 0; r < rows; ++r) M[(size_t)r * cols + c] = (float)((double)M[(size_t)r * cols + c] * inv);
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
    } else if (n_levels == 5 || n_levels == 7 || n_levels == 9) {
        float sc = round_f16((mean_abs * 1.9f) / (float)max_q);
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
    int V = 768, L = 16, D1 = 64, D2 = 128, M1 = 128, M2 = 256, S = 64;
    int R1 = 8, R2 = 6, Rm1 = 8, Rm2 = 6, G = 4;
    int D() const { return D1 * D2; }
    int H() const { return D1; }
    int HD() const { return D2; }
    int MLP() const { return M1 * M2; }
    int R() const { return R1 * R2; }
    int Rm() const { return Rm1 * Rm2; }
    int group_of(int l) const { return (l * G) / L; }

    int64_t logical_params() const {
        int64_t Dv = D(), Mv = MLP();
        int64_t emb = (int64_t)V * Dv;
        int64_t pos = (int64_t)S * Dv;
        int64_t per_layer = 4LL * Dv * Dv + 2LL * Dv * Mv + 5LL * Dv + Mv;
        int64_t fin = 2LL * Dv + Dv * V + V;
        return emb + pos + (int64_t)L * per_layer + fin;
    }
};

struct FileInfo {
    size_t total_bytes = 0;
    size_t tok_bytes = 0;
    size_t model_bytes = 0;
    size_t b_bout = 0, b_emb = 0, b_core = 0, b_adapt = 0, b_basis = 0;
    double payload_bits_per_byte = 0.0;
    double file_bits_per_byte = 0.0;
};

struct C500KArtifact {
    ArchConfig cfg;
    Tokenizer tok;
    uint8_t n_lev_emb = 5;
    uint8_t n_lev_core = 3;
    uint8_t n_lev_adapt = 5;
    uint8_t n_lev_basis = 9;
    uint8_t bout_levels = 31;

    float wts = 1.0f;
    std::vector<float> g_att, g_mlp;
    float s_bout = 0.0f;
    float s_E = 0.0f, s_P = 0.0f;
    std::vector<float> s_Mq, s_Mk, s_Mv, s_Mo, s_M1, s_M2;
    float s_da = 0.0f, s_dm = 0.0f;
    float s_Ua = 0.0f, s_Ub = 0.0f, s_Uma = 0.0f, s_Umb = 0.0f;

    std::vector<int8_t> q_bout;
    std::vector<int8_t> q_E, q_P;
    std::vector<std::vector<int8_t>> q_Mq, q_Mk, q_Mv, q_Mo, q_M1, q_M2;
    std::vector<int8_t> q_da, q_dm; // [L * R], [L * Rm]
    std::vector<int8_t> q_Ua, q_Ub, q_Uma, q_Umb;

    static void pack_q(const std::vector<int8_t>& q, int n_lev, std::vector<uint8_t>& out) {
        int off = (n_lev - 1) / 2;
        for (int8_t v : q) {
            int s = (int)v + off;
            assert(s >= 0 && s < n_lev);
            out.push_back((uint8_t)s);
        }
    }

    FileInfo save(const std::string& path) const {
        BufWriter fw;
        fw.bytes("C500", 4);
        fw.u16((uint16_t)cfg.V); fw.u16((uint16_t)cfg.L);
        fw.u16((uint16_t)cfg.D1); fw.u16((uint16_t)cfg.D2);
        fw.u16((uint16_t)cfg.M1); fw.u16((uint16_t)cfg.M2);
        fw.u16((uint16_t)cfg.S);
        fw.u8((uint8_t)cfg.R1); fw.u8((uint8_t)cfg.R2);
        fw.u8((uint8_t)cfg.Rm1); fw.u8((uint8_t)cfg.Rm2);
        fw.u8((uint8_t)cfg.G);
        fw.u8(n_lev_emb); fw.u8(n_lev_core); fw.u8(n_lev_adapt); fw.u8(n_lev_basis); fw.u8(bout_levels);

        // Tokenizer merges (packed 10-bit pairs)
        size_t tok_start = fw.b.size();
        uint16_t nm = (uint16_t)tok.ma.size();
        fw.u16(nm);
        if (nm > 0) {
            uint64_t bitbuf = 0; int nbits = 0;
            for (int i = 0; i < nm; ++i) {
                bitbuf |= ((uint64_t)(tok.ma[i] & 0x3FF)) << nbits; nbits += 10;
                bitbuf |= ((uint64_t)(tok.mb[i] & 0x3FF)) << nbits; nbits += 10;
                while (nbits >= 8) { fw.u8((uint8_t)(bitbuf & 0xFF)); bitbuf >>= 8; nbits -= 8; }
            }
            if (nbits > 0) fw.u8((uint8_t)(bitbuf & 0xFF));
        }
        size_t tok_bytes = fw.b.size() - tok_start;

        // Scalars & scales
        fw.f16(wts);
        for (int l = 0; l < cfg.L; ++l) fw.f16(g_att[l]);
        for (int l = 0; l < cfg.L; ++l) fw.f16(g_mlp[l]);
        fw.f16(s_bout); fw.f16(s_E); fw.f16(s_P);
        for (int g = 0; g < cfg.G; ++g) {
            fw.f16(s_Mq[g]); fw.f16(s_Mk[g]); fw.f16(s_Mv[g]);
            fw.f16(s_Mo[g]); fw.f16(s_M1[g]); fw.f16(s_M2[g]);
        }
        fw.f16(s_da); fw.f16(s_dm);
        fw.f16(s_Ua); fw.f16(s_Ub); fw.f16(s_Uma); fw.f16(s_Umb);

        size_t payload_start = fw.b.size();

        auto write_stream = [&](const std::vector<uint8_t>& syms, int K) -> size_t {
            auto enc = rc_encode(syms, K);
            fw.u32((uint32_t)enc.size());
            fw.bytes(enc.data(), enc.size());
            return enc.size();
        };

        std::vector<uint8_t> s1, s2, s3, s4, s5;
        pack_q(q_bout, bout_levels, s1);
        pack_q(q_E, n_lev_emb, s2); pack_q(q_P, n_lev_emb, s2);
        for (int g = 0; g < cfg.G; ++g) {
            pack_q(q_Mq[g], n_lev_core, s3); pack_q(q_Mk[g], n_lev_core, s3);
            pack_q(q_Mv[g], n_lev_core, s3); pack_q(q_Mo[g], n_lev_core, s3);
            pack_q(q_M1[g], n_lev_core, s3); pack_q(q_M2[g], n_lev_core, s3);
        }
        pack_q(q_da, n_lev_adapt, s4); pack_q(q_dm, n_lev_adapt, s4);
        pack_q(q_Ua, n_lev_basis, s5); pack_q(q_Ub, n_lev_basis, s5);
        pack_q(q_Uma, n_lev_basis, s5); pack_q(q_Umb, n_lev_basis, s5);

        FileInfo fi;
        fi.b_bout  = write_stream(s1, bout_levels);
        fi.b_emb   = write_stream(s2, n_lev_emb);
        fi.b_core  = write_stream(s3, n_lev_core);
        fi.b_adapt = write_stream(s4, n_lev_adapt);
        fi.b_basis = write_stream(s5, n_lev_basis);

        fi.total_bytes = fw.b.size();
        fi.tok_bytes = tok_bytes;
        fi.model_bytes = fi.total_bytes - tok_bytes;
        fi.payload_bits_per_byte = shannon_bits_per_byte(fw.b.data() + payload_start, fw.b.size() - payload_start);
        fi.file_bits_per_byte = shannon_bits_per_byte(fw.b.data(), fw.b.size());

        std::ofstream out(path, std::ios::binary);
        assert((bool)out);
        out.write((const char*)fw.b.data(), (std::streamsize)fw.b.size());
        return fi;
    }

    FileInfo load(const std::string& path) {
        std::string raw = read_file_str(path);
        BufReader fr((const uint8_t*)raw.data(), raw.size());
        assert(raw.size() >= 24 && std::memcmp(raw.data(), "C500", 4) == 0);
        fr.pos = 4;
        cfg.V = fr.u16(); cfg.L = fr.u16();
        cfg.D1 = fr.u16(); cfg.D2 = fr.u16();
        cfg.M1 = fr.u16(); cfg.M2 = fr.u16();
        cfg.S = fr.u16();
        cfg.R1 = fr.u8(); cfg.R2 = fr.u8();
        cfg.Rm1 = fr.u8(); cfg.Rm2 = fr.u8();
        cfg.G = fr.u8();
        n_lev_emb = fr.u8(); n_lev_core = fr.u8(); n_lev_adapt = fr.u8();
        n_lev_basis = fr.u8(); bout_levels = fr.u8();

        size_t tok_start = fr.pos;
        uint16_t nm = fr.u16();
        tok.ma.resize(nm); tok.mb.resize(nm);
        if (nm > 0) {
            uint64_t bitbuf = 0; int nbits = 0;
            auto get10 = [&]() -> int {
                while (nbits < 10) { bitbuf |= ((uint64_t)fr.u8()) << nbits; nbits += 8; }
                int v = (int)(bitbuf & 0x3FF); bitbuf >>= 10; nbits -= 10; return v;
            };
            for (int i = 0; i < nm; ++i) { tok.ma[i] = get10(); tok.mb[i] = get10(); }
        }
        size_t tok_bytes = fr.pos - tok_start;

        wts = fr.f16();
        g_att.resize(cfg.L); g_mlp.resize(cfg.L);
        for (int l = 0; l < cfg.L; ++l) g_att[l] = fr.f16();
        for (int l = 0; l < cfg.L; ++l) g_mlp[l] = fr.f16();
        s_bout = fr.f16(); s_E = fr.f16(); s_P = fr.f16();
        s_Mq.resize(cfg.G); s_Mk.resize(cfg.G); s_Mv.resize(cfg.G);
        s_Mo.resize(cfg.G); s_M1.resize(cfg.G); s_M2.resize(cfg.G);
        for (int g = 0; g < cfg.G; ++g) {
            s_Mq[g] = fr.f16(); s_Mk[g] = fr.f16(); s_Mv[g] = fr.f16();
            s_Mo[g] = fr.f16(); s_M1[g] = fr.f16(); s_M2[g] = fr.f16();
        }
        s_da = fr.f16(); s_dm = fr.f16();
        s_Ua = fr.f16(); s_Ub = fr.f16(); s_Uma = fr.f16(); s_Umb = fr.f16();

        size_t payload_start = fr.pos;

        auto read_stream = [&](size_t n_syms, int K, size_t& b_out) -> std::vector<uint8_t> {
            uint32_t sz = fr.u32();
            assert(fr.pos + sz <= fr.n);
            auto dec = rc_decode(fr.p + fr.pos, sz, n_syms, K);
            fr.pos += sz;
            b_out = sz;
            return dec;
        };

        auto unpack = [](const std::vector<uint8_t>& syms, size_t& off, size_t n, int n_lev, std::vector<int8_t>& dst) {
            int bias = (n_lev - 1) / 2;
            dst.resize(n);
            for (size_t i = 0; i < n; ++i) dst[i] = (int8_t)((int)syms[off++] - bias);
        };

        const int R = cfg.R(), Rm = cfg.Rm();
        FileInfo fi;
        auto s1 = read_stream((size_t)cfg.V, bout_levels, fi.b_bout);
        size_t o1 = 0; unpack(s1, o1, cfg.V, bout_levels, q_bout);

        auto s2 = read_stream((size_t)(cfg.V + cfg.S) * R, n_lev_emb, fi.b_emb);
        size_t o2 = 0;
        unpack(s2, o2, (size_t)cfg.V * R, n_lev_emb, q_E);
        unpack(s2, o2, (size_t)cfg.S * R, n_lev_emb, q_P);

        size_t n_core = (size_t)cfg.G * (4ULL * R * R + 2ULL * R * Rm);
        auto s3 = read_stream(n_core, n_lev_core, fi.b_core);
        size_t o3 = 0;
        q_Mq.resize(cfg.G); q_Mk.resize(cfg.G); q_Mv.resize(cfg.G);
        q_Mo.resize(cfg.G); q_M1.resize(cfg.G); q_M2.resize(cfg.G);
        for (int g = 0; g < cfg.G; ++g) {
            unpack(s3, o3, (size_t)R * R, n_lev_core, q_Mq[g]);
            unpack(s3, o3, (size_t)R * R, n_lev_core, q_Mk[g]);
            unpack(s3, o3, (size_t)R * R, n_lev_core, q_Mv[g]);
            unpack(s3, o3, (size_t)R * R, n_lev_core, q_Mo[g]);
            unpack(s3, o3, (size_t)R * Rm, n_lev_core, q_M1[g]);
            unpack(s3, o3, (size_t)Rm * R, n_lev_core, q_M2[g]);
        }

        size_t n_adapt = (size_t)cfg.L * (R + Rm);
        auto s4 = read_stream(n_adapt, n_lev_adapt, fi.b_adapt);
        size_t o4 = 0;
        unpack(s4, o4, (size_t)cfg.L * R, n_lev_adapt, q_da);
        unpack(s4, o4, (size_t)cfg.L * Rm, n_lev_adapt, q_dm);

        size_t n_basis = (size_t)cfg.D1 * cfg.R1 + (size_t)cfg.D2 * cfg.R2
                       + (size_t)cfg.M1 * cfg.Rm1 + (size_t)cfg.M2 * cfg.Rm2;
        auto s5 = read_stream(n_basis, n_lev_basis, fi.b_basis);
        size_t o5 = 0;
        unpack(s5, o5, (size_t)cfg.D1 * cfg.R1, n_lev_basis, q_Ua);
        unpack(s5, o5, (size_t)cfg.D2 * cfg.R2, n_lev_basis, q_Ub);
        unpack(s5, o5, (size_t)cfg.M1 * cfg.Rm1, n_lev_basis, q_Uma);
        unpack(s5, o5, (size_t)cfg.M2 * cfg.Rm2, n_lev_basis, q_Umb);

        assert(fr.pos == fr.n);
        fi.total_bytes = raw.size();
        fi.tok_bytes = tok_bytes;
        fi.model_bytes = fi.total_bytes - tok_bytes;
        fi.payload_bits_per_byte = shannon_bits_per_byte(fr.p + payload_start, fr.n - payload_start);
        fi.file_bits_per_byte = shannon_bits_per_byte(fr.p, fr.n);
        return fi;
    }
};

struct NativeC500K {
    ArchConfig cfg;
    Tokenizer tok;
    float wts = 1.0f;
    std::vector<float> g_att, g_mlp, bout, sin_pos;
    std::vector<float> E_core, P_core;
    std::vector<std::vector<float>> Mq, Mk, Mv, Mo, M1, M2;
    std::vector<float> d_att, d_mlp; // [L*R], [L*Rm] (centered at 1.0: eff = 1.0 + d)
    std::vector<float> Ua, Ub, Uma, Umb, Gb; // Gb = Ub^T @ Ub [R2, R2]

    void compute_gb() {
        Gb.assign((size_t)cfg.R2 * cfg.R2, 0.0f);
        matmul_tn_add(Ub.data(), Ub.data(), Gb.data(), cfg.D2, cfg.R2, cfg.R2);
    }

    void load_from_artifact(const C500KArtifact& a) {
        cfg = a.cfg;
        tok = a.tok;
        wts = a.wts;
        g_att = a.g_att;
        g_mlp = a.g_mlp;
        auto deq = [](const std::vector<int8_t>& q, float sc) {
            std::vector<float> v(q.size());
            for (size_t i = 0; i < q.size(); ++i) v[i] = (float)q[i] * sc;
            return v;
        };
        bout = deq(a.q_bout, a.s_bout);
        E_core = deq(a.q_E, a.s_E);
        P_core = deq(a.q_P, a.s_P);
        Mq.resize(cfg.G); Mk.resize(cfg.G); Mv.resize(cfg.G);
        Mo.resize(cfg.G); M1.resize(cfg.G); M2.resize(cfg.G);
        for (int g = 0; g < cfg.G; ++g) {
            Mq[g] = deq(a.q_Mq[g], a.s_Mq[g]);
            Mk[g] = deq(a.q_Mk[g], a.s_Mk[g]);
            Mv[g] = deq(a.q_Mv[g], a.s_Mv[g]);
            Mo[g] = deq(a.q_Mo[g], a.s_Mo[g]);
            M1[g] = deq(a.q_M1[g], a.s_M1[g]);
            M2[g] = deq(a.q_M2[g], a.s_M2[g]);
        }
        d_att = deq(a.q_da, a.s_da);
        d_mlp = deq(a.q_dm, a.s_dm);
        Ua = deq(a.q_Ua, a.s_Ua);
        Ub = deq(a.q_Ub, a.s_Ub);
        Uma = deq(a.q_Uma, a.s_Uma);
        Umb = deq(a.q_Umb, a.s_Umb);
        compute_gb();
        sin_pos.resize((size_t)cfg.S * cfg.D());
        fill_sinusoidal_pos(sin_pos.data(), cfg.S, cfg.D(), 0.05f);
    }

    size_t factor_ram_bytes() const {
        size_t n = bout.size() + sin_pos.size() + E_core.size() + P_core.size()
                 + d_att.size() + d_mlp.size() + Ua.size() + Ub.size() + Uma.size() + Umb.size() + Gb.size();
        for (int g = 0; g < cfg.G; ++g) {
            n += Mq[g].size() + Mk[g].size() + Mv[g].size() + Mo[g].size() + M1[g].size() + M2[g].size();
        }
        return n * sizeof(float);
    }

    static void do_ln_unit(const float* in, float* out, int T, int D) {
        const float invD = 1.0f / (float)D;
        #pragma omp parallel for schedule(static) if(T * D >= 65536)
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

    // Forward pass on T tokens (T <= S). If win has T+1 tokens, computes CE loss on win[1..T].
    double forward_seq(const int* win, int T, bool compute_loss, std::vector<double>* logits_out = nullptr) const {
        const int D = cfg.D(), H = cfg.H(), HD = cfg.HD(), MLP = cfg.MLP(), V = cfg.V;
        const int R = cfg.R(), Rm = cfg.Rm(), R1 = cfg.R1, R2 = cfg.R2;

        std::vector<float> x((size_t)T * D), h((size_t)T * D), x1((size_t)T * D);
        std::vector<float> pre((size_t)T * MLP), act((size_t)T * MLP);
        std::vector<float> z_ep((size_t)T * R), z_h((size_t)T * R), z_q((size_t)T * R), z_k((size_t)T * R), z_v((size_t)T * R);
        std::vector<float> z_att((size_t)T * R), z_tmp((size_t)T * R), z_m((size_t)T * Rm);
        std::vector<float> qr((size_t)T * H * R2), kr((size_t)T * H * R2), krg((size_t)T * H * R2);
        std::vector<float> vr((size_t)T * H * R2), attr((size_t)T * H * R2), attrg((size_t)T * H * R2);

        for (int t = 0; t < T; ++t) {
            const float* er = E_core.data() + (size_t)win[t] * R;
            const float* pr = P_core.data() + (size_t)t * R;
            float* zr = z_ep.data() + (size_t)t * R;
            for (int r = 0; r < R; ++r) zr[r] = er[r] + pr[r];
        }
        kron_fwd_RtoD(z_ep.data(), Ua.data(), Ub.data(), x.data(), T, cfg.D1, cfg.D2, R1, R2, false);
        for (size_t i = 0; i < x.size(); ++i) x[i] += sin_pos[i];

        const float att_sc = 1.0f / std::sqrt((float)HD);
        for (int l = 0; l < cfg.L; ++l) {
            int g = cfg.group_of(l);
            do_ln_unit(x.data(), h.data(), T, D);
            kron_fwd_DtoR(h.data(), Ua.data(), Ub.data(), z_h.data(), T, cfg.D1, cfg.D2, R1, R2);
            matmul_nn(z_h.data(), Mq[g].data(), z_q.data(), T, R, R, false);
            matmul_nn(z_h.data(), Mk[g].data(), z_k.data(), T, R, R, false);
            matmul_nn(z_h.data(), Mv[g].data(), z_v.data(), T, R, R, false);

            // Compressed head-space projection: q_r[t, hd, r2] = sum_r1 Ua[hd, r1] * z_q[t, r1, r2]
            for (int t = 0; t < T; ++t) {
                matmul_nn(Ua.data(), z_q.data() + (size_t)t * R, qr.data() + (size_t)t * H * R2, H, R1, R2, false);
                matmul_nn(Ua.data(), z_k.data() + (size_t)t * R, kr.data() + (size_t)t * H * R2, H, R1, R2, false);
                matmul_nn(Ua.data(), z_v.data() + (size_t)t * R, vr.data() + (size_t)t * H * R2, H, R1, R2, false);
                matmul_nn(kr.data() + (size_t)t * H * R2, Gb.data(), krg.data() + (size_t)t * H * R2, H, R2, R2, false);
            }

            std::fill(attr.begin(), attr.end(), 0.0f);
            #pragma omp parallel for schedule(static)
            for (int hd = 0; hd < H; ++hd) {
                float sc[256];
                for (int t = 0; t < T; ++t) {
                    const float* qt = qr.data() + ((size_t)t * H + hd) * R2;
                    float mx = -1e30f;
                    for (int s = 0; s <= t; ++s) {
                        const float* ks = krg.data() + ((size_t)s * H + hd) * R2;
                        float dot = 0.0f;
                        for (int r2 = 0; r2 < R2; ++r2) dot += qt[r2] * ks[r2];
                        sc[s] = dot * att_sc;
                        if (sc[s] > mx) mx = sc[s];
                    }
                    float sm = 0.0f;
                    for (int s = 0; s <= t; ++s) { sc[s] = std::exp(sc[s] - mx); sm += sc[s]; }
                    float inv_s = 1.0f / sm;
                    float* ao = attr.data() + ((size_t)t * H + hd) * R2;
                    for (int s = 0; s <= t; ++s) {
                        float pr = sc[s] * inv_s;
                        const float* vs = vr.data() + ((size_t)s * H + hd) * R2;
                        for (int r2 = 0; r2 < R2; ++r2) ao[r2] += pr * vs[r2];
                    }
                }
            }

            // z_att[t, r1, r2'] = sum_{hd, r2} Ua[hd, r1] * attr[t, hd, r2] * Gb[r2, r2']
            std::fill(z_att.begin(), z_att.end(), 0.0f);
            for (int t = 0; t < T; ++t) {
                matmul_nn(attr.data() + (size_t)t * H * R2, Gb.data(), attrg.data() + (size_t)t * H * R2, H, R2, R2, false);
                matmul_tn_add(Ua.data(), attrg.data() + (size_t)t * H * R2, z_att.data() + (size_t)t * R, H, R1, R2);
            }

            // Per-layer channel adapter d_att[l]: z_att *= (1 + d_att[l])
            const float* dal = d_att.data() + (size_t)l * R;
            for (int t = 0; t < T; ++t) {
                float* za = z_att.data() + (size_t)t * R;
                for (int r = 0; r < R; ++r) za[r] *= (1.0f + dal[r]);
            }
            matmul_nn(z_att.data(), Mo[g].data(), z_tmp.data(), T, R, R, false);
            float ga = g_att[l];
            for (float& z : z_tmp) z *= ga;
            x1 = x;
            kron_fwd_RtoD(z_tmp.data(), Ua.data(), Ub.data(), x1.data(), T, cfg.D1, cfg.D2, R1, R2, true);

            // MLP block
            do_ln_unit(x1.data(), h.data(), T, D);
            kron_fwd_DtoR(h.data(), Ua.data(), Ub.data(), z_h.data(), T, cfg.D1, cfg.D2, R1, R2);
            matmul_nn(z_h.data(), M1[g].data(), z_m.data(), T, R, Rm, false);
            const float* dml = d_mlp.data() + (size_t)l * Rm;
            for (int t = 0; t < T; ++t) {
                float* zm = z_m.data() + (size_t)t * Rm;
                for (int r = 0; r < Rm; ++r) zm[r] *= (1.0f + dml[r]);
            }
            kron_fwd_RtoD(z_m.data(), Uma.data(), Umb.data(), pre.data(), T, cfg.M1, cfg.M2, cfg.Rm1, cfg.Rm2, false);
            for (size_t i = 0; i < pre.size(); ++i) act[i] = pre[i] > 0.0f ? pre[i] : 0.0f;
            kron_fwd_DtoR(act.data(), Uma.data(), Umb.data(), z_m.data(), T, cfg.M1, cfg.M2, cfg.Rm1, cfg.Rm2);
            matmul_nn(z_m.data(), M2[g].data(), z_tmp.data(), T, Rm, R, false);
            float gm = g_mlp[l];
            for (float& z : z_tmp) z *= gm;
            x = x1;
            kron_fwd_RtoD(z_tmp.data(), Ua.data(), Ub.data(), x.data(), T, cfg.D1, cfg.D2, R1, R2, true);
        }

        do_ln_unit(x.data(), h.data(), T, D);
        kron_fwd_DtoR(h.data(), Ua.data(), Ub.data(), z_h.data(), T, cfg.D1, cfg.D2, R1, R2);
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
            if (compute_loss) {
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
        }
        return compute_loss ? (loss / (double)T) : 0.0;
    }

    double forward_window(const int* win, std::vector<double>* logits_out = nullptr) const {
        return forward_seq(win, cfg.S, true, logits_out);
    }

    double eval_heldout(const std::vector<int>& toks, int n_windows) const {
        int S = cfg.S;
        int avail = (int)toks.size() - S - 1;
        assert(avail > 0);
        int stride = std::max(1, avail / n_windows);
        double tot = 0.0;
        int cnt = 0;
        for (int w = 0; w < n_windows; ++w) {
            int pos = w * stride;
            if (pos + S + 1 > (int)toks.size()) break;
            tot += forward_window(toks.data() + pos);
            cnt++;
        }
        return tot / (double)std::max(1, cnt);
    }

    std::vector<double> next_logits(const std::vector<int>& ctx) const {
        int T = std::min((int)ctx.size(), cfg.S);
        std::vector<int> win(T);
        for (int i = 0; i < T; ++i) win[i] = ctx[ctx.size() - T + i];
        std::vector<double> all_lg;
        forward_seq(win.data(), T, false, &all_lg);
        std::vector<double> out(cfg.V);
        const double* last = all_lg.data() + (size_t)(T - 1) * cfg.V;
        for (int j = 0; j < cfg.V; ++j) out[j] = last[j];
        return out;
    }

    std::string generate(const std::string& prompt, int max_new, float temp, int top_k, uint64_t seed) const {
        std::vector<int> ids = tok.encode(prompt);
        if (ids.empty()) ids.push_back((int)' ');
        std::mt19937_64 rng(seed);
        for (int step = 0; step < max_new; ++step) {
            auto lg = next_logits(ids);
            int next_id = 0;
            if (temp <= 1e-5f || top_k <= 1) {
                double best = -1e30;
                for (int j = 0; j < cfg.V; ++j) if (lg[j] > best) { best = lg[j]; next_id = j; }
            } else {
                std::vector<std::pair<double, int>> cand(cfg.V);
                for (int j = 0; j < cfg.V; ++j) cand[j] = {lg[j] / (double)temp, j};
                int k = std::min(top_k, cfg.V);
                std::partial_sort(cand.begin(), cand.begin() + k, cand.end(),
                                  [](const auto& a, const auto& b) { return a.first > b.first; });
                double mx = cand[0].first;
                double sm = 0.0;
                std::vector<double> probs(k);
                for (int i = 0; i < k; ++i) { probs[i] = std::exp(cand[i].first - mx); sm += probs[i]; }
                std::uniform_real_distribution<double> ud(0.0, sm);
                double r = ud(rng), acc = 0.0;
                next_id = cand[k - 1].second;
                for (int i = 0; i < k; ++i) {
                    acc += probs[i];
                    if (acc >= r) { next_id = cand[i].second; break; }
                }
            }
            ids.push_back(next_id);
        }
        return tok.decode(ids);
    }

    // Exact native-vs-materialized dense layer equivalence check on T=4 tokens.
    // Explicitly materializes dense U [D, R], Umlp [MLP, Rm], and tile-by-tile dense W_q, W_k, W_v, W_o [D, D],
    // W_1 [D, MLP], W_2 [MLP, D], running standard dense multi-head attention and dense MLP!
    double verify_layer_equivalence(int layer_idx, const int* win) const {
        const int T = 4, D = cfg.D(), H = cfg.H(), HD = cfg.HD(), MLP = cfg.MLP();
        const int R = cfg.R(), Rm = cfg.Rm(), R1 = cfg.R1, R2 = cfg.R2;
        int g = cfg.group_of(layer_idx);

        // Materialize full dense U [D, R] and Umlp [MLP, Rm]
        std::vector<float> U_dense((size_t)D * R);
        for (int d1 = 0; d1 < cfg.D1; ++d1)
            for (int d2 = 0; d2 < cfg.D2; ++d2)
                for (int r1 = 0; r1 < R1; ++r1)
                    for (int r2 = 0; r2 < R2; ++r2)
                        U_dense[(size_t)(d1 * cfg.D2 + d2) * R + (r1 * R2 + r2)] =
                            Ua[(size_t)d1 * R1 + r1] * Ub[(size_t)d2 * R2 + r2];

        std::vector<float> Umlp_dense((size_t)MLP * Rm);
        for (int m1 = 0; m1 < cfg.M1; ++m1)
            for (int m2 = 0; m2 < cfg.M2; ++m2)
                for (int r1 = 0; r1 < cfg.Rm1; ++r1)
                    for (int r2 = 0; r2 < cfg.Rm2; ++r2)
                        Umlp_dense[(size_t)(m1 * cfg.M2 + m2) * Rm + (r1 * cfg.Rm2 + r2)] =
                            Uma[(size_t)m1 * cfg.Rm1 + r1] * Umb[(size_t)m2 * cfg.Rm2 + r2];

        // Dense input x from E_dense[win] + P_dense + sin_pos
        std::vector<float> x_nat((size_t)T * D), x_mat((size_t)T * D), z_ep((size_t)T * R);
        for (int t = 0; t < T; ++t)
            for (int r = 0; r < R; ++r)
                z_ep[(size_t)t * R + r] = E_core[(size_t)win[t] * R + r] + P_core[(size_t)t * R + r];
        kron_fwd_RtoD(z_ep.data(), Ua.data(), Ub.data(), x_nat.data(), T, cfg.D1, cfg.D2, R1, R2, false);
        for (int t = 0; t < T; ++t) {
            for (int j = 0; j < D; ++j) {
                float s = sin_pos[(size_t)t * D + j];
                for (int r = 0; r < R; ++r) s += z_ep[(size_t)t * R + r] * U_dense[(size_t)j * R + r];
                x_mat[(size_t)t * D + j] = s;
                x_nat[(size_t)t * D + j] += sin_pos[(size_t)t * D + j];
            }
        }
        double max_diff = 0.0;
        for (size_t i = 0; i < x_nat.size(); ++i)
            max_diff = std::max(max_diff, (double)std::abs(x_nat[i] - x_mat[i]));

        // Helper: materialize tile of W = A[in_d, r_in] @ M[r_in, r_out] @ B[out_d, r_out]^T and multiply h[T, in_d] @ W
        auto dense_tiled_proj = [&](const float* h_in, int in_d, int out_d,
                                    const float* A, int r_in, const float* M, int r_out,
                                    const float* B, float scale, float* y_out, bool add) {
            if (!add) std::memset(y_out, 0, sizeof(float) * (size_t)T * out_d);
            // AM[in_d, r_out] = A[in_d, r_in] @ M[r_in, r_out]
            std::vector<float> AM((size_t)in_d * r_out);
            matmul_nn(A, M, AM.data(), in_d, r_in, r_out, false);
            const int TILE = 256;
            std::vector<float> W_tile((size_t)in_d * TILE);
            for (int c0 = 0; c0 < out_d; c0 += TILE) {
                int cw = std::min(TILE, out_d - c0);
                // Explicitly materialize dense W[:, c0:c0+cw] = scale * AM @ B[c0:c0+cw, :]^T
                for (int i = 0; i < in_d; ++i) {
                    const float* amr = AM.data() + (size_t)i * r_out;
                    float* wr = W_tile.data() + (size_t)i * cw;
                    for (int c = 0; c < cw; ++c) {
                        const float* br = B + (size_t)(c0 + c) * r_out;
                        float s = 0.0f;
                        for (int r = 0; r < r_out; ++r) s += amr[r] * br[r];
                        wr[c] = s * scale;
                    }
                }
                // Multiply h_in[T, in_d] @ W_tile[in_d, cw]
                for (int t = 0; t < T; ++t) {
                    const float* hr = h_in + (size_t)t * in_d;
                    float* yr = y_out + (size_t)t * out_d + c0;
                    for (int i = 0; i < in_d; ++i) {
                        float hv = hr[i];
                        const float* wr = W_tile.data() + (size_t)i * cw;
                        for (int c = 0; c < cw; ++c) yr[c] += hv * wr[c];
                    }
                }
            }
        };

        // --- Native layer forward ---
        std::vector<float> h_nat((size_t)T * D), z_h((size_t)T * R), z_q((size_t)T * R), z_k((size_t)T * R), z_v((size_t)T * R);
        std::vector<float> qr((size_t)T * H * R2), kr((size_t)T * H * R2), krg((size_t)T * H * R2);
        std::vector<float> vr((size_t)T * H * R2), attr((size_t)T * H * R2), attrg((size_t)T * H * R2);
        std::vector<float> z_att((size_t)T * R), z_tmp((size_t)T * R), z_m((size_t)T * Rm);
        do_ln_unit(x_nat.data(), h_nat.data(), T, D);
        kron_fwd_DtoR(h_nat.data(), Ua.data(), Ub.data(), z_h.data(), T, cfg.D1, cfg.D2, R1, R2);
        matmul_nn(z_h.data(), Mq[g].data(), z_q.data(), T, R, R, false);
        matmul_nn(z_h.data(), Mk[g].data(), z_k.data(), T, R, R, false);
        matmul_nn(z_h.data(), Mv[g].data(), z_v.data(), T, R, R, false);
        for (int t = 0; t < T; ++t) {
            matmul_nn(Ua.data(), z_q.data() + (size_t)t * R, qr.data() + (size_t)t * H * R2, H, R1, R2, false);
            matmul_nn(Ua.data(), z_k.data() + (size_t)t * R, kr.data() + (size_t)t * H * R2, H, R1, R2, false);
            matmul_nn(Ua.data(), z_v.data() + (size_t)t * R, vr.data() + (size_t)t * H * R2, H, R1, R2, false);
            matmul_nn(kr.data() + (size_t)t * H * R2, Gb.data(), krg.data() + (size_t)t * H * R2, H, R2, R2, false);
        }
        const float att_sc = 1.0f / std::sqrt((float)HD);
        std::fill(attr.begin(), attr.end(), 0.0f);
        for (int hd = 0; hd < H; ++hd) {
            float sc[16];
            for (int t = 0; t < T; ++t) {
                const float* qt = qr.data() + ((size_t)t * H + hd) * R2;
                float mx = -1e30f;
                for (int s = 0; s <= t; ++s) {
                    const float* ks = krg.data() + ((size_t)s * H + hd) * R2;
                    float dot = 0.0f; for (int r2 = 0; r2 < R2; ++r2) dot += qt[r2] * ks[r2];
                    sc[s] = dot * att_sc; if (sc[s] > mx) mx = sc[s];
                }
                float sm = 0.0f; for (int s = 0; s <= t; ++s) { sc[s] = std::exp(sc[s] - mx); sm += sc[s]; }
                float* ao = attr.data() + ((size_t)t * H + hd) * R2;
                for (int s = 0; s <= t; ++s) {
                    float pr = sc[s] / sm;
                    const float* vs = vr.data() + ((size_t)s * H + hd) * R2;
                    for (int r2 = 0; r2 < R2; ++r2) ao[r2] += pr * vs[r2];
                }
            }
        }
        std::fill(z_att.begin(), z_att.end(), 0.0f);
        for (int t = 0; t < T; ++t) {
            matmul_nn(attr.data() + (size_t)t * H * R2, Gb.data(), attrg.data() + (size_t)t * H * R2, H, R2, R2, false);
            matmul_tn_add(Ua.data(), attrg.data() + (size_t)t * H * R2, z_att.data() + (size_t)t * R, H, R1, R2);
        }
        const float* dal = d_att.data() + (size_t)layer_idx * R;
        for (int t = 0; t < T; ++t)
            for (int r = 0; r < R; ++r) z_att[(size_t)t * R + r] *= (1.0f + dal[r]);
        matmul_nn(z_att.data(), Mo[g].data(), z_tmp.data(), T, R, R, false);
        for (float& z : z_tmp) z *= g_att[layer_idx];
        std::vector<float> x1_nat = x_nat;
        kron_fwd_RtoD(z_tmp.data(), Ua.data(), Ub.data(), x1_nat.data(), T, cfg.D1, cfg.D2, R1, R2, true);

        // --- Materialized dense attention forward ---
        std::vector<float> h_mat((size_t)T * D), q_d((size_t)T * D), k_d((size_t)T * D), v_d((size_t)T * D), att_d((size_t)T * D, 0.0f);
        do_ln_unit(x_mat.data(), h_mat.data(), T, D);
        dense_tiled_proj(h_mat.data(), D, D, U_dense.data(), R, Mq[g].data(), R, U_dense.data(), 1.0f, q_d.data(), false);
        dense_tiled_proj(h_mat.data(), D, D, U_dense.data(), R, Mk[g].data(), R, U_dense.data(), 1.0f, k_d.data(), false);
        dense_tiled_proj(h_mat.data(), D, D, U_dense.data(), R, Mv[g].data(), R, U_dense.data(), 1.0f, v_d.data(), false);
        for (int hd = 0; hd < H; ++hd) {
            int off = hd * HD;
            float sc[16];
            for (int t = 0; t < T; ++t) {
                const float* qt = q_d.data() + (size_t)t * D + off;
                float mx = -1e30f;
                for (int s = 0; s <= t; ++s) {
                    const float* ks = k_d.data() + (size_t)s * D + off;
                    float dot = 0.0f; for (int j = 0; j < HD; ++j) dot += qt[j] * ks[j];
                    sc[s] = dot * att_sc; if (sc[s] > mx) mx = sc[s];
                }
                float sm = 0.0f; for (int s = 0; s <= t; ++s) { sc[s] = std::exp(sc[s] - mx); sm += sc[s]; }
                float* ao = att_d.data() + (size_t)t * D + off;
                for (int s = 0; s <= t; ++s) {
                    float pr = sc[s] / sm;
                    const float* vs = v_d.data() + (size_t)s * D + off;
                    for (int j = 0; j < HD; ++j) ao[j] += pr * vs[j];
                }
            }
        }
        std::vector<float> Mo_eff((size_t)R * R);
        for (int r = 0; r < R; ++r)
            for (int c = 0; c < R; ++c) Mo_eff[(size_t)r * R + c] = (1.0f + dal[r]) * Mo[g][(size_t)r * R + c];
        std::vector<float> x1_mat = x_mat;
        dense_tiled_proj(att_d.data(), D, D, U_dense.data(), R, Mo_eff.data(), R, U_dense.data(), g_att[layer_idx], x1_mat.data(), true);

        for (size_t i = 0; i < x1_nat.size(); ++i)
            max_diff = std::max(max_diff, (double)std::abs(x1_nat[i] - x1_mat[i]));

        // --- Native MLP forward ---
        std::vector<float> pre_nat((size_t)T * MLP), act_nat((size_t)T * MLP);
        do_ln_unit(x1_nat.data(), h_nat.data(), T, D);
        kron_fwd_DtoR(h_nat.data(), Ua.data(), Ub.data(), z_h.data(), T, cfg.D1, cfg.D2, R1, R2);
        matmul_nn(z_h.data(), M1[g].data(), z_m.data(), T, R, Rm, false);
        const float* dml = d_mlp.data() + (size_t)layer_idx * Rm;
        for (int t = 0; t < T; ++t)
            for (int r = 0; r < Rm; ++r) z_m[(size_t)t * Rm + r] *= (1.0f + dml[r]);
        kron_fwd_RtoD(z_m.data(), Uma.data(), Umb.data(), pre_nat.data(), T, cfg.M1, cfg.M2, cfg.Rm1, cfg.Rm2, false);
        for (size_t i = 0; i < pre_nat.size(); ++i) act_nat[i] = pre_nat[i] > 0.0f ? pre_nat[i] : 0.0f;
        kron_fwd_DtoR(act_nat.data(), Uma.data(), Umb.data(), z_m.data(), T, cfg.M1, cfg.M2, cfg.Rm1, cfg.Rm2);
        matmul_nn(z_m.data(), M2[g].data(), z_tmp.data(), T, Rm, R, false);
        for (float& z : z_tmp) z *= g_mlp[layer_idx];
        std::vector<float> x2_nat = x1_nat;
        kron_fwd_RtoD(z_tmp.data(), Ua.data(), Ub.data(), x2_nat.data(), T, cfg.D1, cfg.D2, R1, R2, true);

        // --- Materialized dense MLP forward ---
        std::vector<float> M1_eff((size_t)R * Rm);
        for (int r = 0; r < R; ++r)
            for (int c = 0; c < Rm; ++c) M1_eff[(size_t)r * Rm + c] = M1[g][(size_t)r * Rm + c] * (1.0f + dml[c]);
        std::vector<float> pre_mat((size_t)T * MLP), act_mat((size_t)T * MLP);
        do_ln_unit(x1_mat.data(), h_mat.data(), T, D);
        dense_tiled_proj(h_mat.data(), D, MLP, U_dense.data(), R, M1_eff.data(), Rm, Umlp_dense.data(), 1.0f, pre_mat.data(), false);
        for (size_t i = 0; i < pre_mat.size(); ++i) act_mat[i] = pre_mat[i] > 0.0f ? pre_mat[i] : 0.0f;
        std::vector<float> x2_mat = x1_mat;
        dense_tiled_proj(act_mat.data(), MLP, D, Umlp_dense.data(), Rm, M2[g].data(), R, U_dense.data(), g_mlp[layer_idx], x2_mat.data(), true);

        for (size_t i = 0; i < x2_nat.size(); ++i)
            max_diff = std::max(max_diff, (double)std::abs(x2_nat[i] - x2_mat[i]));

        return max_diff;
    }
};

} // namespace c500k
