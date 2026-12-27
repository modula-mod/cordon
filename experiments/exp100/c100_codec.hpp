#pragma once
#include "c100_core.hpp"

namespace c100 {

// Exact IEEE-754 float <-> fp16 (round-to-nearest)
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
        return sign | 0x7BFF; // clamp to max finite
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

inline bool is_ln_gamma(const std::string& name) {
    return name == "lnfg" ||
           (name.size() >= 4 && name.substr(name.size() - 4) == "ln1g") ||
           (name.size() >= 4 && name.substr(name.size() - 4) == "ln2g");
}

// Deterministic SplitMix64 + Box-Muller prior generator for Mode 3
inline void fill_seeded_prior(float* dst, int n, uint64_t seed, int tensor_idx) {
    uint64_t s = seed ^ (0x9E3779B97F4A7C15ULL * (uint64_t)(tensor_idx + 1));
    auto next_u64 = [&]() -> uint64_t {
        s += 0x9E3779B97F4A7C15ULL;
        uint64_t z = s;
        z = (z ^ (z >> 30)) * 0xBF58476D1CE4E5B9ULL;
        z = (z ^ (z >> 27)) * 0x94D049BB133111EBULL;
        return z ^ (z >> 31);
    };
    const double two_pi = 6.28318530717958647692;
    for (int i = 0; i < n; i += 2) {
        double u1 = ((next_u64() >> 11) + 0.5) * (1.0 / 9007199254740992.0);
        double u2 = ((next_u64() >> 11) + 0.5) * (1.0 / 9007199254740992.0);
        double r = std::sqrt(-2.0 * std::log(u1));
        dst[i] = (float)(r * std::cos(two_pi * u2));
        if (i + 1 < n) dst[i + 1] = (float)(r * std::sin(two_pi * u2));
    }
}

struct DecodeStats {
    int mode = 0;
    size_t total_bytes = 0;
    size_t tok_bytes = 0;
    size_t model_bytes = 0;
    int stored_params = 0;
};

// ---------------- MODE 1: Sparse 1-bit + Golomb-Rice ----------------
inline bool write_mode1_sparse(const std::string& path, const Model& m,
                               const std::vector<float>& scales,
                               const std::vector<int>& nz_idx,
                               const std::vector<uint8_t>& nz_sign) {
    // Pick optimal rice_k in 0..14
    int best_k = 6;
    size_t best_bits = SIZE_MAX;
    for (int k = 0; k <= 14; ++k) {
        size_t bits = 0;
        int prev = -1;
        for (int idx : nz_idx) {
            int gap = idx - prev - 1;
            bits += (size_t)(gap >> k) + 1 + (size_t)k + 1;
            prev = idx;
        }
        if (bits < best_bits) { best_bits = bits; best_k = k; }
    }

    BitWriter bw;
    bw.put_bytes("C100", 4);
    bw.put_bits(1, 8); // mode 1
    bw.put_bits(1, 8); // flags: has tokenizer
    write_tokenizer(bw, m.tok);
    bw.flush_byte();
    bw.put_bits((uint64_t)best_k, 8);
    for (int t = 0; t < N_TENSORS; ++t) {
        uint16_t h = f32_to_f16(scales[t]);
        bw.put_bits(h, 16);
    }
    bw.put_bits((uint64_t)nz_idx.size(), 32);
    int prev = -1;
    for (size_t i = 0; i < nz_idx.size(); ++i) {
        int gap = nz_idx[i] - prev - 1;
        int q = gap >> best_k;
        int r = gap & ((1 << best_k) - 1);
        for (int u = 0; u < q; ++u) bw.put_bits(1, 1);
        bw.put_bits(0, 1);
        bw.put_bits((uint64_t)r, best_k);
        bw.put_bits(nz_sign[i] ? 1 : 0, 1);
        prev = nz_idx[i];
    }
    bw.flush_byte();
    std::ofstream f(path, std::ios::binary);
    f.write((const char*)bw.bytes.data(), bw.bytes.size());
    return f.good();
}

// ---------------- MODE 2: Shared-Codebook Block VQ + Huffman ----------------
inline bool write_mode2_vq(const std::string& path, const Model& m,
                           int B, int K,
                           const std::vector<float>& t_scales,
                           float cb_scale,
                           const std::vector<int8_t>& cb_q,
                           const std::vector<int>& tile_idx) {
    BitWriter bw;
    bw.put_bytes("C100", 4);
    bw.put_bits(2, 8); // mode 2
    bw.put_bits(1, 8); // flags: has tokenizer
    write_tokenizer(bw, m.tok);
    bw.flush_byte();
    bw.put_bits((uint64_t)B, 16);
    bw.put_bits((uint64_t)K, 16);
    for (int t = 0; t < N_TENSORS; ++t) bw.put_bits(f32_to_f16(t_scales[t]), 16);
    bw.put_bytes(&cb_scale, 4);
    bw.put_bytes(cb_q.data(), cb_q.size());

    std::vector<uint64_t> counts(K, 0);
    for (int id : tile_idx) counts[id]++;
    HuffTable ht;
    ht.build_from_counts(counts);
    ht.write_table(bw);
    for (int id : tile_idx) ht.encode_sym(bw, id);
    bw.flush_byte();

    std::ofstream f(path, std::ios::binary);
    f.write((const char*)bw.bytes.data(), bw.bytes.size());
    return f.good();
}

// ---------------- MODE 3: Seeded Prior + QAT Low-Rank Residual ----------------
struct Mode3Tensor {
    bool is_2d = false;
    float prior_alpha = 0.0f;
    int rank = 0;
    float scale_a = 0.0f, scale_b = 0.0f;
    std::vector<int8_t> qa, qb; // values in [-L..+L] where n_levels = 2*L+1
    bool store_1d = false;
    float scale_1d = 0.0f;
    std::vector<int8_t> q1d;
};

inline bool write_mode3_prior_lr(const std::string& path, const Model& m,
                                 uint64_t seed, bool tie_wout, float wout_tie_scale,
                                 int n_levels, // 3 (ternary) or 5 (quinary)
                                 const std::vector<Mode3Tensor>& mt) {
    int half = n_levels / 2;
    int tup = (n_levels == 3) ? 4 : 3; // 3^4=81 or 5^3=125
    int K_sym = 1;
    for (int i = 0; i < tup; ++i) K_sym *= n_levels;

    // Collect all quantized symbols into one flat stream
    std::vector<int> raw;
    for (int t = 0; t < N_TENSORS; ++t) {
        if (mt[t].is_2d) {
            for (int8_t v : mt[t].qa) raw.push_back(v + half);
            for (int8_t v : mt[t].qb) raw.push_back(v + half);
        } else if (mt[t].store_1d) {
            for (int8_t v : mt[t].q1d) raw.push_back(v + half);
        }
    }
    while ((int)raw.size() % tup != 0) raw.push_back(half); // pad with 0
    std::vector<int> packed;
    packed.reserve(raw.size() / tup);
    std::vector<uint64_t> counts(K_sym, 0);
    for (size_t i = 0; i < raw.size(); i += tup) {
        int s = 0;
        for (int j = 0; j < tup; ++j) s = s * n_levels + raw[i + j];
        packed.push_back(s);
        counts[s]++;
    }

    BitWriter bw;
    bw.put_bytes("C100", 4);
    bw.put_bits(3, 8); // mode 3
    bw.put_bits(1, 8); // flags: has tokenizer
    write_tokenizer(bw, m.tok);
    bw.flush_byte();
    bw.put_bytes(&seed, 8);
    bw.put_bits(tie_wout ? 1 : 0, 8);
    if (tie_wout) bw.put_bits(f32_to_f16(wout_tie_scale), 16);
    bw.put_bits((uint64_t)n_levels, 8);

    for (int t = 0; t < N_TENSORS; ++t) {
        if (mt[t].is_2d) {
            bw.put_bits(f32_to_f16(mt[t].prior_alpha), 16);
            bw.put_bits((uint64_t)mt[t].rank, 8);
            if (mt[t].rank > 0) {
                bw.put_bits(f32_to_f16(mt[t].scale_a), 16);
                bw.put_bits(f32_to_f16(mt[t].scale_b), 16);
            }
        } else {
            bw.put_bits(mt[t].store_1d ? 1 : 0, 1);
            if (mt[t].store_1d) bw.put_bits(f32_to_f16(mt[t].scale_1d), 16);
        }
    }

    HuffTable ht;
    ht.build_from_counts(counts);
    ht.write_table(bw);
    for (int s : packed) ht.encode_sym(bw, s);
    bw.flush_byte();

    std::ofstream f(path, std::ios::binary);
    f.write((const char*)bw.bytes.data(), bw.bytes.size());
    return f.good();
}

// ---------------- UNIVERSAL STANDALONE DECODER ----------------
inline bool decode_c100(const std::string& path, Model& m, DecodeStats& st) {
    std::ifstream f(path, std::ios::binary);
    if (!f) return false;
    std::vector<uint8_t> buf((std::istreambuf_iterator<char>(f)), std::istreambuf_iterator<char>());
    st.total_bytes = buf.size();
    if (buf.size() < 6 || std::memcmp(buf.data(), "C100", 4) != 0) return false;

    BitReader br(buf.data(), buf.size());
    char magic[4];
    br.get_bytes(magic, 4);
    st.mode = (int)br.get_bits(8);
    int flags = (int)br.get_bits(8);
    size_t pos_before_tok = br.pos;
    if (flags & 1) {
        read_tokenizer(br, m.tok);
        br.align_byte();
    }
    st.tok_bytes = br.pos - pos_before_tok;
    st.model_bytes = st.total_bytes - st.tok_bytes;

    // Initialize default tensors (LN gamma = 1.0, rest = 0.0)
    for (int t = 0; t < N_TENSORS; ++t) {
        float def = is_ln_gamma(m.specs[t].name) ? 1.0f : 0.0f;
        m.w[t].assign(m.specs[t].size(), def);
    }

    if (st.mode == 1) {
        int rice_k = (int)br.get_bits(8);
        std::vector<float> scales(N_TENSORS);
        for (int t = 0; t < N_TENSORS; ++t) scales[t] = f16_to_f32((uint16_t)br.get_bits(16));
        uint32_t nnz = (uint32_t)br.get_bits(32);
        st.stored_params = (int)nnz;
        std::vector<int> t_off(N_TENSORS + 1, 0);
        for (int t = 0; t < N_TENSORS; ++t) t_off[t + 1] = t_off[t] + m.specs[t].size();
        int cur_t = 0;
        int prev = -1;
        for (uint32_t i = 0; i < nnz; ++i) {
            int q = 0;
            while (br.get_bits(1) == 1) q++;
            int r = (int)br.get_bits(rice_k);
            int gap = (q << rice_k) | r;
            int idx = prev + 1 + gap;
            int sgn = (int)br.get_bits(1);
            prev = idx;
            while (cur_t + 1 < N_TENSORS && idx >= t_off[cur_t + 1]) cur_t++;
            int local = idx - t_off[cur_t];
            float val = (sgn ? 1.0f : -1.0f) * scales[cur_t];
            if (is_ln_gamma(m.specs[cur_t].name)) m.w[cur_t][local] = 1.0f + val;
            else m.w[cur_t][local] = val;
        }
        return true;
    } else if (st.mode == 2) {
        int B = (int)br.get_bits(16);
        int K = (int)br.get_bits(16);
        std::vector<float> t_scales(N_TENSORS);
        for (int t = 0; t < N_TENSORS; ++t) t_scales[t] = f16_to_f32((uint16_t)br.get_bits(16));
        float cb_scale = 0.0f;
        br.get_bytes(&cb_scale, 4);
        std::vector<int8_t> cb_q(K * B);
        br.get_bytes(cb_q.data(), cb_q.size());
        HuffTable ht;
        ht.read_table(br);
        int n_tiles = N_PARAMS / B;
        st.stored_params = K * B + n_tiles;
        std::vector<float> flat(N_PARAMS, 0.0f);
        for (int ti = 0; ti < n_tiles; ++ti) {
            int k = ht.decode_sym(br);
            for (int j = 0; j < B; ++j) flat[ti * B + j] = (float)cb_q[k * B + j] * cb_scale;
        }
        int off = 0;
        for (int t = 0; t < N_TENSORS; ++t) {
            int sz = m.specs[t].size();
            bool lng = is_ln_gamma(m.specs[t].name);
            for (int j = 0; j < sz; ++j) {
                float v = flat[off + j] * t_scales[t];
                m.w[t][j] = lng ? (1.0f + v) : v;
            }
            off += sz;
        }
        return true;
    } else if (st.mode == 3) {
        uint64_t seed = 0;
        br.get_bytes(&seed, 8);
        bool tie_wout = (br.get_bits(8) != 0);
        float wout_tie_scale = tie_wout ? f16_to_f32((uint16_t)br.get_bits(16)) : 0.0f;
        int n_levels = (int)br.get_bits(8);
        int half = n_levels / 2;
        int tup = (n_levels == 3) ? 4 : 3;

        struct TMeta {
            bool is_2d = false;
            float prior_alpha = 0.0f;
            int rank = 0;
            float sa = 0.0f, sb = 0.0f;
            bool store_1d = false;
            float s1d = 0.0f;
        };
        std::vector<TMeta> tm(N_TENSORS);
        int total_syms = 0;
        for (int t = 0; t < N_TENSORS; ++t) {
            tm[t].is_2d = (m.specs[t].r > 1);
            if (tm[t].is_2d) {
                tm[t].prior_alpha = f16_to_f32((uint16_t)br.get_bits(16));
                tm[t].rank = (int)br.get_bits(8);
                if (tm[t].rank > 0) {
                    tm[t].sa = f16_to_f32((uint16_t)br.get_bits(16));
                    tm[t].sb = f16_to_f32((uint16_t)br.get_bits(16));
                    total_syms += m.specs[t].r * tm[t].rank + tm[t].rank * m.specs[t].c;
                }
            } else {
                tm[t].store_1d = (br.get_bits(1) != 0);
                if (tm[t].store_1d) {
                    tm[t].s1d = f16_to_f32((uint16_t)br.get_bits(16));
                    total_syms += m.specs[t].size();
                }
            }
        }
        st.stored_params = total_syms;
        HuffTable ht;
        ht.read_table(br);
        int n_packed = (total_syms + tup - 1) / tup;
        std::vector<int8_t> syms;
        syms.reserve(n_packed * tup);
        for (int i = 0; i < n_packed; ++i) {
            int s = ht.decode_sym(br);
            int tmp[4];
            for (int j = tup - 1; j >= 0; --j) { tmp[j] = (s % n_levels) - half; s /= n_levels; }
            for (int j = 0; j < tup; ++j) syms.push_back((int8_t)tmp[j]);
        }
        int cursor = 0;
        for (int t = 0; t < N_TENSORS; ++t) {
            int R = m.specs[t].r, C = m.specs[t].c;
            if (tm[t].is_2d) {
                std::fill(m.w[t].begin(), m.w[t].end(), 0.0f);
                if (tm[t].prior_alpha != 0.0f) {
                    fill_seeded_prior(m.w[t].data(), R * C, seed, t);
                    for (float& x : m.w[t]) x *= tm[t].prior_alpha;
                }
                if (tie_wout && m.specs[t].name == "wout") {
                    // emb is [VOCAB, WIDTH], wout is [WIDTH, VOCAB]
                    for (int d = 0; d < WIDTH; ++d)
                        for (int v = 0; v < VOCAB; ++v)
                            m.w[t][d * VOCAB + v] += wout_tie_scale * m.w[0][v * WIDTH + d];
                }
                int rk = tm[t].rank;
                if (rk > 0) {
                    std::vector<float> A(R * rk), B(rk * C);
                    for (int i = 0; i < R * rk; ++i) A[i] = (float)syms[cursor++] * tm[t].sa;
                    for (int i = 0; i < rk * C; ++i) B[i] = (float)syms[cursor++] * tm[t].sb;
                    matmul_nn(A.data(), B.data(), m.w[t].data(), R, rk, C, true);
                }
            } else if (tm[t].store_1d) {
                bool lng = is_ln_gamma(m.specs[t].name);
                for (int i = 0; i < R * C; ++i) {
                    float v = (float)syms[cursor++] * tm[t].s1d;
                    m.w[t][i] = lng ? (1.0f + v) : v;
                }
            }
        }
        return true;
    }
    return false;
}

} // namespace c100
