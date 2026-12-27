#pragma once
#include <algorithm>
#include <cassert>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <numeric>
#include <random>
#include <sstream>
#include <string>
#include <vector>
#include <sys/resource.h>
#include <omp.h>

namespace fnd {

struct PeakRAM {
    double vm_hwm_mb = 0.0;
    double ru_maxrss_mb = 0.0;
};

inline PeakRAM measure_peak_ram() {
    PeakRAM r;
    struct rusage ru{};
    if (getrusage(RUSAGE_SELF, &ru) == 0) {
        r.ru_maxrss_mb = (double)ru.ru_maxrss / 1024.0;
    }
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
    return r;
}

inline std::string read_file_str(const std::string& path) {
    std::ifstream f(path, std::ios::binary);
    if (!f) {
        std::cerr << "ERROR: cannot open file: " << path << "\n";
        std::exit(1);
    }
    std::ostringstream ss;
    ss << f.rdbuf();
    return ss.str();
}

// Exact BPE-768 Tokenizer compatible with exp100/baseline_dense.cmodel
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
        std::vector<int> val(n), prev(n), next(n);
        std::vector<uint8_t> alive(n, 1);
        for (int i = 0; i < n; ++i) {
            val[i] = (unsigned char)text[i];
            prev[i] = i - 1;
            next[i] = (i + 1 < n) ? i + 1 : -1;
        }
        for (int m = 0; m < (int)ma.size(); ++m) {
            int a = ma[m], b = mb[m], nid = 256 + m;
            int p = 0;
            while (p >= 0 && !alive[p]) p = next[p];
            while (p >= 0) {
                int q = next[p];
                if (q >= 0 && val[p] == a && val[q] == b) {
                    val[p] = nid;
                    alive[q] = 0;
                    int r = next[q];
                    next[p] = r;
                    if (r >= 0) prev[r] = p;
                }
                p = next[p];
            }
        }
        std::vector<int> out;
        out.reserve(n / 2 + 1);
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
};

struct Config {
    int32_t V = 768;
    int32_t L = 6;
    int32_t D = 256;
    int32_t H = 8;
    int32_t MLP = 640;
    int32_t S_max = 128;
    float rope_theta = 10000.0f;

    int HD() const { return D / H; }

    int64_t param_count() const {
        int64_t emb = (int64_t)V * D; // tied with lm_head
        int64_t per_l = (int64_t)2 * D + (int64_t)4 * D * D + (int64_t)3 * D * MLP;
        int64_t final_norm = (int64_t)D;
        return emb + (int64_t)L * per_l + final_norm;
    }
};

// AVX-512 friendly stride-1 matmul kernels
// C[M, N] = A[M, K] @ B[K, N]
inline void matmul_nn(const float* __restrict A, const float* __restrict B,
                      float* __restrict C, int M, int K, int N, bool add = false) {
    if (!add) std::memset(C, 0, sizeof(float) * (size_t)M * N);
    for (int i = 0; i < M; ++i) {
        const float* __restrict arow = A + (size_t)i * K;
        float* __restrict crow = C + (size_t)i * N;
        for (int k = 0; k < K; ++k) {
            const float a = arow[k];
            const float* __restrict brow = B + (size_t)k * N;
            for (int j = 0; j < N; ++j) {
                crow[j] += a * brow[j];
            }
        }
    }
}

// C[M, K] += dY[M, N] @ W[K, N]^T
inline void matmul_nt_add(const float* __restrict dY, const float* __restrict W,
                          float* __restrict dX, int M, int K, int N) {
    for (int i = 0; i < M; ++i) {
        const float* __restrict dyrow = dY + (size_t)i * N;
        float* __restrict dxrow = dX + (size_t)i * K;
        for (int k = 0; k < K; ++k) {
            const float* __restrict wrow = W + (size_t)k * N;
            float sum = 0.0f;
            for (int j = 0; j < N; ++j) {
                sum += dyrow[j] * wrow[j];
            }
            dxrow[k] += sum;
        }
    }
}

// dW[K, N] += X[M, K]^T @ dY[M, N]
inline void matmul_tn_add(const float* __restrict X, const float* __restrict dY,
                          float* __restrict dW, int M, int K, int N) {
    for (int i = 0; i < M; ++i) {
        const float* __restrict xrow = X + (size_t)i * K;
        const float* __restrict dyrow = dY + (size_t)i * N;
        for (int k = 0; k < K; ++k) {
            const float x = xrow[k];
            float* __restrict dwrow = dW + (size_t)k * N;
            for (int j = 0; j < N; ++j) {
                dwrow[j] += x * dyrow[j];
            }
        }
    }
}

struct LayerWeights {
    std::vector<float> rms_att; // [D]
    std::vector<float> wq, wk, wv, wo; // [D, D]
    std::vector<float> rms_ffn; // [D]
    std::vector<float> w1, w3;  // [D, MLP] (gate, up)
    std::vector<float> w2;      // [MLP, D] (down)

    void alloc(int D, int MLP) {
        rms_att.assign(D, 1.0f);
        wq.assign((size_t)D * D, 0.0f);
        wk.assign((size_t)D * D, 0.0f);
        wv.assign((size_t)D * D, 0.0f);
        wo.assign((size_t)D * D, 0.0f);
        rms_ffn.assign(D, 1.0f);
        w1.assign((size_t)D * MLP, 0.0f);
        w3.assign((size_t)D * MLP, 0.0f);
        w2.assign((size_t)MLP * D, 0.0f);
    }

    void zero() {
        std::fill(rms_att.begin(), rms_att.end(), 0.0f);
        std::fill(wq.begin(), wq.end(), 0.0f);
        std::fill(wk.begin(), wk.end(), 0.0f);
        std::fill(wv.begin(), wv.end(), 0.0f);
        std::fill(wo.begin(), wo.end(), 0.0f);
        std::fill(rms_ffn.begin(), rms_ffn.end(), 0.0f);
        std::fill(w1.begin(), w1.end(), 0.0f);
        std::fill(w3.begin(), w3.end(), 0.0f);
        std::fill(w2.begin(), w2.end(), 0.0f);
    }
};

struct LayerAct {
    std::vector<float> x_in;       // [T, D]
    std::vector<float> inv_rms1;   // [T]
    std::vector<float> xn1;        // [T, D]
    std::vector<float> q, k, v;    // [T, D] (q, k after RoPE)
    std::vector<float> att_probs;  // [H, T, T]
    std::vector<float> att_out;    // [T, D]
    std::vector<float> x_mid;      // [T, D]
    std::vector<float> inv_rms2;   // [T]
    std::vector<float> xn2;        // [T, D]
    std::vector<float> h_gate;     // [T, MLP] (pre-silu)
    std::vector<float> h_up;       // [T, MLP]
    std::vector<float> h_act;      // [T, MLP] (silu(h_gate) * h_up)
    std::vector<uint8_t> drop1;    // [T, D]
    std::vector<uint8_t> drop2;    // [T, D]
};

struct SeqBuffers {
    std::vector<LayerAct> layers;
    std::vector<float> x_final;     // [T, D]
    std::vector<float> inv_rms_f;   // [T]
    std::vector<float> x_norm_f;    // [T, D]
    std::vector<float> logits;      // [T, V]
    // Scratch for backward
    std::vector<float> dx, dx_next, dxn, dq, dk, dv, datt, dh_act, dh_gate, dh_up, dlogits;

    void ensure(const Config& c, int T) {
        if ((int)layers.size() != c.L) layers.resize(c.L);
        const size_t TD = (size_t)T * c.D;
        const size_t TM = (size_t)T * c.MLP;
        const size_t HTT = (size_t)c.H * T * T;
        for (int l = 0; l < c.L; ++l) {
            auto& a = layers[l];
            if (a.x_in.size() < TD) {
                a.x_in.resize(TD); a.inv_rms1.resize(T); a.xn1.resize(TD);
                a.q.resize(TD); a.k.resize(TD); a.v.resize(TD);
                a.att_out.resize(TD); a.x_mid.resize(TD);
                a.inv_rms2.resize(T); a.xn2.resize(TD);
                a.drop1.resize(TD); a.drop2.resize(TD);
            }
            if (a.att_probs.size() < HTT) a.att_probs.resize(HTT);
            if (a.h_gate.size() < TM) {
                a.h_gate.resize(TM); a.h_up.resize(TM); a.h_act.resize(TM);
            }
        }
        if (x_final.size() < TD) {
            x_final.resize(TD); inv_rms_f.resize(T); x_norm_f.resize(TD);
            dx.resize(TD); dx_next.resize(TD); dxn.resize(TD);
            dq.resize(TD); dk.resize(TD); dv.resize(TD); datt.resize(TD);
        }
        if (dh_act.size() < TM) {
            dh_act.resize(TM); dh_gate.resize(TM); dh_up.resize(TM);
        }
        if (logits.size() < (size_t)T * c.V) {
            logits.resize((size_t)T * c.V);
            dlogits.resize((size_t)T * c.V);
        }
    }
};

struct ModelGrads {
    std::vector<float> wte;
    std::vector<LayerWeights> layers;
    std::vector<float> rms_final;

    void alloc(const Config& c) {
        wte.assign((size_t)c.V * c.D, 0.0f);
        layers.resize(c.L);
        for (int l = 0; l < c.L; ++l) layers[l].alloc(c.D, c.MLP);
        rms_final.assign(c.D, 0.0f);
        zero();
    }

    void zero() {
        std::fill(wte.begin(), wte.end(), 0.0f);
        for (auto& l : layers) l.zero();
        std::fill(rms_final.begin(), rms_final.end(), 0.0f);
    }

    void add_from(const ModelGrads& o) {
        for (size_t i = 0; i < wte.size(); ++i) wte[i] += o.wte[i];
        for (size_t l = 0; l < layers.size(); ++l) {
            auto& a = layers[l]; const auto& b = o.layers[l];
            for (size_t i = 0; i < a.rms_att.size(); ++i) a.rms_att[i] += b.rms_att[i];
            for (size_t i = 0; i < a.wq.size(); ++i) a.wq[i] += b.wq[i];
            for (size_t i = 0; i < a.wk.size(); ++i) a.wk[i] += b.wk[i];
            for (size_t i = 0; i < a.wv.size(); ++i) a.wv[i] += b.wv[i];
            for (size_t i = 0; i < a.wo.size(); ++i) a.wo[i] += b.wo[i];
            for (size_t i = 0; i < a.rms_ffn.size(); ++i) a.rms_ffn[i] += b.rms_ffn[i];
            for (size_t i = 0; i < a.w1.size(); ++i) a.w1[i] += b.w1[i];
            for (size_t i = 0; i < a.w3.size(); ++i) a.w3[i] += b.w3[i];
            for (size_t i = 0; i < a.w2.size(); ++i) a.w2[i] += b.w2[i];
        }
        for (size_t i = 0; i < rms_final.size(); ++i) rms_final[i] += o.rms_final[i];
    }
};

struct FoundationModel {
    Config cfg;
    Tokenizer tok;
    std::vector<float> wte; // [V, D]
    std::vector<LayerWeights> layers;
    std::vector<float> rms_final; // [D]
    // RoPE tables: [S_max, HD/2]
    std::vector<float> rope_cos, rope_sin;

    void build_rope() {
        int half = cfg.HD() / 2;
        rope_cos.resize((size_t)cfg.S_max * half);
        rope_sin.resize((size_t)cfg.S_max * half);
        for (int pos = 0; pos < cfg.S_max; ++pos) {
            for (int i = 0; i < half; ++i) {
                float freq = 1.0f / std::pow(cfg.rope_theta, (2.0f * (float)i) / (float)cfg.HD());
                float ang = (float)pos * freq;
                rope_cos[(size_t)pos * half + i] = std::cos(ang);
                rope_sin[(size_t)pos * half + i] = std::sin(ang);
            }
        }
    }

    void init_random(const Config& c, uint64_t seed = 42) {
        cfg = c;
        std::mt19937_64 rng(seed);
        auto fill_norm = [&](std::vector<float>& v, float stdv) {
            std::normal_distribution<float> nd(0.0f, stdv);
            for (float& x : v) x = nd(rng);
        };
        wte.resize((size_t)cfg.V * cfg.D);
        fill_norm(wte, 0.02f);
        layers.resize(cfg.L);
        float res_scale = 0.02f / std::sqrt(2.0f * (float)cfg.L);
        for (int l = 0; l < cfg.L; ++l) {
            layers[l].alloc(cfg.D, cfg.MLP);
            fill_norm(layers[l].wq, 0.02f);
            fill_norm(layers[l].wk, 0.02f);
            fill_norm(layers[l].wv, 0.02f);
            fill_norm(layers[l].wo, res_scale);
            fill_norm(layers[l].w1, 0.02f);
            fill_norm(layers[l].w3, 0.02f);
            fill_norm(layers[l].w2, res_scale);
        }
        rms_final.assign(cfg.D, 1.0f);
        build_rope();
    }

    static void rmsnorm_fwd(const float* x, const float* g, float* y, float* inv_rms, int T, int D) {
        constexpr float eps = 1e-5f;
        for (int t = 0; t < T; ++t) {
            const float* xr = x + (size_t)t * D;
            float* yr = y + (size_t)t * D;
            float ss = 0.0f;
            for (int d = 0; d < D; ++d) ss += xr[d] * xr[d];
            float inv = 1.0f / std::sqrt(ss / (float)D + eps);
            inv_rms[t] = inv;
            for (int d = 0; d < D; ++d) yr[d] = xr[d] * inv * g[d];
        }
    }

    static void rmsnorm_bwd(const float* x, const float* g, const float* inv_rms,
                            const float* dy, float* dx, float* dg, int T, int D) {
        for (int t = 0; t < T; ++t) {
            const float* xr = x + (size_t)t * D;
            const float* dyr = dy + (size_t)t * D;
            float* dxr = dx + (size_t)t * D;
            float inv = inv_rms[t];
            float dot = 0.0f;
            for (int d = 0; d < D; ++d) {
                float s = dyr[d] * g[d];
                dot += s * xr[d];
                dg[d] += dyr[d] * (xr[d] * inv);
            }
            float coeff = (dot * inv * inv) / (float)D;
            for (int d = 0; d < D; ++d) {
                dxr[d] += (dyr[d] * g[d] - xr[d] * coeff) * inv;
            }
        }
    }

    void apply_rope_fwd(float* qk, int T) const {
        int H = cfg.H, HD = cfg.HD(), half = HD / 2, D = cfg.D;
        for (int t = 0; t < T; ++t) {
            const float* cs = rope_cos.data() + (size_t)t * half;
            const float* sn = rope_sin.data() + (size_t)t * half;
            for (int h = 0; h < H; ++h) {
                float* v = qk + (size_t)t * D + h * HD;
                for (int i = 0; i < half; ++i) {
                    float x0 = v[i], x1 = v[i + half];
                    v[i]        = x0 * cs[i] - x1 * sn[i];
                    v[i + half] = x0 * sn[i] + x1 * cs[i];
                }
            }
        }
    }

    void apply_rope_bwd(float* dqk, int T) const {
        int H = cfg.H, HD = cfg.HD(), half = HD / 2, D = cfg.D;
        for (int t = 0; t < T; ++t) {
            const float* cs = rope_cos.data() + (size_t)t * half;
            const float* sn = rope_sin.data() + (size_t)t * half;
            for (int h = 0; h < H; ++h) {
                float* v = dqk + (size_t)t * D + h * HD;
                for (int i = 0; i < half; ++i) {
                    float g0 = v[i], g1 = v[i + half];
                    v[i]        =  g0 * cs[i] + g1 * sn[i];
                    v[i + half] = -g0 * sn[i] + g1 * cs[i];
                }
            }
        }
    }

    // Forward pass on tokens[0..T-1]. If targets != nullptr, returns mean CE loss over T tokens.
    double forward(const int* tokens, const int* targets, int T, SeqBuffers& buf,
                   float dropout_p = 0.0f, uint64_t drop_seed = 0) const {
        assert(T > 0 && T <= cfg.S_max);
        buf.ensure(cfg, T);
        const int D = cfg.D, H = cfg.H, HD = cfg.HD(), MLP = cfg.MLP, V = cfg.V;
        const float inv_sqrt_hd = 1.0f / std::sqrt((float)HD);

        std::mt19937_64 rng(drop_seed);
        const uint32_t drop_thresh = (dropout_p > 0.0f) ? (uint32_t)(dropout_p * 4294967295.0) : 0;
        const float drop_scale = (dropout_p > 0.0f) ? (1.0f / (1.0f - dropout_p)) : 1.0f;

        // Embedding lookup -> layer 0 x_in
        float* cur = buf.layers[0].x_in.data();
        for (int t = 0; t < T; ++t) {
            std::memcpy(cur + (size_t)t * D, wte.data() + (size_t)tokens[t] * D, sizeof(float) * D);
        }

        for (int l = 0; l < cfg.L; ++l) {
            const auto& lw = layers[l];
            auto& a = buf.layers[l];
            // Pre-attention RMSNorm
            rmsnorm_fwd(a.x_in.data(), lw.rms_att.data(), a.xn1.data(), a.inv_rms1.data(), T, D);
            // Q, K, V
            matmul_nn(a.xn1.data(), lw.wq.data(), a.q.data(), T, D, D);
            matmul_nn(a.xn1.data(), lw.wk.data(), a.k.data(), T, D, D);
            matmul_nn(a.xn1.data(), lw.wv.data(), a.v.data(), T, D, D);
            apply_rope_fwd(a.q.data(), T);
            apply_rope_fwd(a.k.data(), T);

            // Causal Multi-Head Attention
            std::memset(a.att_out.data(), 0, sizeof(float) * (size_t)T * D);
            for (int h = 0; h < H; ++h) {
                float* probs = a.att_probs.data() + (size_t)h * T * T;
                for (int t = 0; t < T; ++t) {
                    const float* qt = a.q.data() + (size_t)t * D + h * HD;
                    float* pr = probs + (size_t)t * T;
                    float mx = -1e30f;
                    for (int s = 0; s <= t; ++s) {
                        const float* ks = a.k.data() + (size_t)s * D + h * HD;
                        float dot = 0.0f;
                        for (int d = 0; d < HD; ++d) dot += qt[d] * ks[d];
                        float sc = dot * inv_sqrt_hd;
                        pr[s] = sc;
                        if (sc > mx) mx = sc;
                    }
                    float sm = 0.0f;
                    for (int s = 0; s <= t; ++s) {
                        pr[s] = std::exp(pr[s] - mx);
                        sm += pr[s];
                    }
                    float inv_sm = 1.0f / sm;
                    for (int s = 0; s <= t; ++s) pr[s] *= inv_sm;
                    for (int s = t + 1; s < T; ++s) pr[s] = 0.0f;

                    float* out_t = a.att_out.data() + (size_t)t * D + h * HD;
                    for (int s = 0; s <= t; ++s) {
                        float p = pr[s];
                        const float* vs = a.v.data() + (size_t)s * D + h * HD;
                        for (int d = 0; d < HD; ++d) out_t[d] += p * vs[d];
                    }
                }
            }

            // Output projection + residual (+ optional dropout)
            matmul_nn(a.att_out.data(), lw.wo.data(), a.x_mid.data(), T, D, D);
            if (dropout_p > 0.0f) {
                for (size_t i = 0; i < (size_t)T * D; ++i) {
                    uint8_t keep = ((uint32_t)rng() >= drop_thresh) ? 1 : 0;
                    a.drop1[i] = keep;
                    a.x_mid[i] = a.x_in[i] + (keep ? a.x_mid[i] * drop_scale : 0.0f);
                }
            } else {
                for (size_t i = 0; i < (size_t)T * D; ++i) a.x_mid[i] += a.x_in[i];
            }

            // Pre-FFN RMSNorm
            rmsnorm_fwd(a.x_mid.data(), lw.rms_ffn.data(), a.xn2.data(), a.inv_rms2.data(), T, D);
            // SwiGLU: gate = xn2 @ w1, up = xn2 @ w3, act = silu(gate) * up
            matmul_nn(a.xn2.data(), lw.w1.data(), a.h_gate.data(), T, D, MLP);
            matmul_nn(a.xn2.data(), lw.w3.data(), a.h_up.data(), T, D, MLP);
            for (size_t i = 0; i < (size_t)T * MLP; ++i) {
                float g = a.h_gate[i];
                float sig = 1.0f / (1.0f + std::exp(-g));
                a.h_act[i] = (g * sig) * a.h_up[i];
            }

            float* x_next = (l + 1 < cfg.L) ? buf.layers[l + 1].x_in.data() : buf.x_final.data();
            matmul_nn(a.h_act.data(), lw.w2.data(), x_next, T, MLP, D);
            if (dropout_p > 0.0f) {
                for (size_t i = 0; i < (size_t)T * D; ++i) {
                    uint8_t keep = ((uint32_t)rng() >= drop_thresh) ? 1 : 0;
                    a.drop2[i] = keep;
                    x_next[i] = a.x_mid[i] + (keep ? x_next[i] * drop_scale : 0.0f);
                }
            } else {
                for (size_t i = 0; i < (size_t)T * D; ++i) x_next[i] += a.x_mid[i];
            }
        }

        // Final RMSNorm + tied LM head (logits[T, V] = x_norm_f[T, D] @ wte[V, D]^T)
        rmsnorm_fwd(buf.x_final.data(), rms_final.data(), buf.x_norm_f.data(), buf.inv_rms_f.data(), T, D);
        for (int t = 0; t < T; ++t) {
            const float* xn = buf.x_norm_f.data() + (size_t)t * D;
            float* lg = buf.logits.data() + (size_t)t * V;
            for (int v = 0; v < V; ++v) {
                const float* wv = wte.data() + (size_t)v * D;
                float dot = 0.0f;
                for (int d = 0; d < D; ++d) dot += xn[d] * wv[d];
                lg[v] = dot;
            }
        }

        if (!targets) return 0.0;
        double loss_sum = 0.0;
        for (int t = 0; t < T; ++t) {
            const float* lg = buf.logits.data() + (size_t)t * V;
            double mx = -1e30;
            for (int v = 0; v < V; ++v) if ((double)lg[v] > mx) mx = (double)lg[v];
            double sm = 0.0;
            for (int v = 0; v < V; ++v) sm += std::exp((double)lg[v] - mx);
            int tgt = targets[t];
            double pr = std::exp((double)lg[tgt] - mx) / sm;
            loss_sum += -std::log(pr + 1e-9);
        }
        return loss_sum / (double)T;
    }

    // Backward pass; accumulates gradients into g (scaled by loss_scale, e.g. 1.0f / (B * T))
    void backward(const int* tokens, const int* targets, int T, SeqBuffers& buf,
                  ModelGrads& g, float loss_scale, float dropout_p = 0.0f) const {
        const int D = cfg.D, H = cfg.H, HD = cfg.HD(), MLP = cfg.MLP, V = cfg.V;
        const float inv_sqrt_hd = 1.0f / std::sqrt((float)HD);
        const float drop_scale = (dropout_p > 0.0f) ? (1.0f / (1.0f - dropout_p)) : 1.0f;

        // Softmax + CE backward -> dlogits[T, V]
        for (int t = 0; t < T; ++t) {
            const float* lg = buf.logits.data() + (size_t)t * V;
            float* dlg = buf.dlogits.data() + (size_t)t * V;
            float mx = -1e30f;
            for (int v = 0; v < V; ++v) if (lg[v] > mx) mx = lg[v];
            float sm = 0.0f;
            for (int v = 0; v < V; ++v) { dlg[v] = std::exp(lg[v] - mx); sm += dlg[v]; }
            float inv_sm = 1.0f / sm;
            for (int v = 0; v < V; ++v) dlg[v] = dlg[v] * inv_sm * loss_scale;
            dlg[targets[t]] -= loss_scale;
        }

        // Tied LM head backward: logits = x_norm_f @ wte^T
        // dxn[T, D] = dlogits[T, V] @ wte[V, D]
        matmul_nn(buf.dlogits.data(), wte.data(), buf.dxn.data(), T, V, D, false);
        // dwte[V, D] += dlogits^T @ x_norm_f
        matmul_tn_add(buf.dlogits.data(), buf.x_norm_f.data(), g.wte.data(), T, V, D);

        // Final RMSNorm backward
        std::memset(buf.dx.data(), 0, sizeof(float) * (size_t)T * D);
        rmsnorm_bwd(buf.x_final.data(), rms_final.data(), buf.inv_rms_f.data(),
                    buf.dxn.data(), buf.dx.data(), g.rms_final.data(), T, D);

        for (int l = cfg.L - 1; l >= 0; --l) {
            const auto& lw = layers[l];
            auto& gl = g.layers[l];
            const auto& a = buf.layers[l];

            // Residual skip from x_mid -> dx_next starts as buf.dx
            std::memcpy(buf.dx_next.data(), buf.dx.data(), sizeof(float) * (size_t)T * D);

            // Apply dropout2 mask to branch grad
            if (dropout_p > 0.0f) {
                for (size_t i = 0; i < (size_t)T * D; ++i) {
                    buf.dx[i] = a.drop2[i] ? buf.dx[i] * drop_scale : 0.0f;
                }
            }

            // FFN down: out = h_act @ w2
            std::memset(buf.dh_act.data(), 0, sizeof(float) * (size_t)T * MLP);
            matmul_nt_add(buf.dx.data(), lw.w2.data(), buf.dh_act.data(), T, MLP, D);
            matmul_tn_add(a.h_act.data(), buf.dx.data(), gl.w2.data(), T, MLP, D);

            // SwiGLU backward
            for (size_t i = 0; i < (size_t)T * MLP; ++i) {
                float gt = a.h_gate[i];
                float sig = 1.0f / (1.0f + std::exp(-gt));
                float silu = gt * sig;
                float dsilu = sig * (1.0f + gt * (1.0f - sig));
                float da = buf.dh_act[i];
                buf.dh_up[i] = da * silu;
                buf.dh_gate[i] = da * a.h_up[i] * dsilu;
            }

            // w1, w3 backward -> dxn
            std::memset(buf.dxn.data(), 0, sizeof(float) * (size_t)T * D);
            matmul_nt_add(buf.dh_gate.data(), lw.w1.data(), buf.dxn.data(), T, D, MLP);
            matmul_tn_add(a.xn2.data(), buf.dh_gate.data(), gl.w1.data(), T, D, MLP);
            matmul_nt_add(buf.dh_up.data(), lw.w3.data(), buf.dxn.data(), T, D, MLP);
            matmul_tn_add(a.xn2.data(), buf.dh_up.data(), gl.w3.data(), T, D, MLP);

            // Pre-FFN RMSNorm backward -> accumulates into dx_next (which is grad wrt x_mid)
            rmsnorm_bwd(a.x_mid.data(), lw.rms_ffn.data(), a.inv_rms2.data(),
                        buf.dxn.data(), buf.dx_next.data(), gl.rms_ffn.data(), T, D);

            // Now buf.dx_next is d(x_mid). Residual skip to x_in:
            std::memcpy(buf.dx.data(), buf.dx_next.data(), sizeof(float) * (size_t)T * D);
            // Branch grad for wo:
            if (dropout_p > 0.0f) {
                for (size_t i = 0; i < (size_t)T * D; ++i) {
                    buf.dx_next[i] = a.drop1[i] ? buf.dx_next[i] * drop_scale : 0.0f;
                }
            }

            // wo backward
            std::memset(buf.datt.data(), 0, sizeof(float) * (size_t)T * D);
            matmul_nt_add(buf.dx_next.data(), lw.wo.data(), buf.datt.data(), T, D, D);
            matmul_tn_add(a.att_out.data(), buf.dx_next.data(), gl.wo.data(), T, D, D);

            // Attention backward
            std::memset(buf.dq.data(), 0, sizeof(float) * (size_t)T * D);
            std::memset(buf.dk.data(), 0, sizeof(float) * (size_t)T * D);
            std::memset(buf.dv.data(), 0, sizeof(float) * (size_t)T * D);

            std::vector<float> dp_row(T);
            for (int h = 0; h < H; ++h) {
                const float* probs = a.att_probs.data() + (size_t)h * T * T;
                for (int t = 0; t < T; ++t) {
                    const float* pr = probs + (size_t)t * T;
                    const float* d_out = buf.datt.data() + (size_t)t * D + h * HD;
                    float dot_pdp = 0.0f;
                    for (int s = 0; s <= t; ++s) {
                        const float* vs = a.v.data() + (size_t)s * D + h * HD;
                        float dp = 0.0f;
                        for (int d = 0; d < HD; ++d) dp += d_out[d] * vs[d];
                        dp_row[s] = dp;
                        dot_pdp += pr[s] * dp;
                        float p = pr[s];
                        float* dvs = buf.dv.data() + (size_t)s * D + h * HD;
                        for (int d = 0; d < HD; ++d) dvs[d] += p * d_out[d];
                    }
                    const float* qt = a.q.data() + (size_t)t * D + h * HD;
                    float* dqt = buf.dq.data() + (size_t)t * D + h * HD;
                    for (int s = 0; s <= t; ++s) {
                        float ds = pr[s] * (dp_row[s] - dot_pdp) * inv_sqrt_hd;
                        const float* ks = a.k.data() + (size_t)s * D + h * HD;
                        float* dks = buf.dk.data() + (size_t)s * D + h * HD;
                        for (int d = 0; d < HD; ++d) {
                            dqt[d] += ds * ks[d];
                            dks[d] += ds * qt[d];
                        }
                    }
                }
            }

            // RoPE backward on dq, dk
            apply_rope_bwd(buf.dq.data(), T);
            apply_rope_bwd(buf.dk.data(), T);

            // wq, wk, wv backward -> dxn
            std::memset(buf.dxn.data(), 0, sizeof(float) * (size_t)T * D);
            matmul_nt_add(buf.dq.data(), lw.wq.data(), buf.dxn.data(), T, D, D);
            matmul_tn_add(a.xn1.data(), buf.dq.data(), gl.wq.data(), T, D, D);
            matmul_nt_add(buf.dk.data(), lw.wk.data(), buf.dxn.data(), T, D, D);
            matmul_tn_add(a.xn1.data(), buf.dk.data(), gl.wk.data(), T, D, D);
            matmul_nt_add(buf.dv.data(), lw.wv.data(), buf.dxn.data(), T, D, D);
            matmul_tn_add(a.xn1.data(), buf.dv.data(), gl.wv.data(), T, D, D);

            // Pre-attention RMSNorm backward -> accumulates into buf.dx (which is grad wrt x_in)
            rmsnorm_bwd(a.x_in.data(), lw.rms_att.data(), a.inv_rms1.data(),
                        buf.dxn.data(), buf.dx.data(), gl.rms_att.data(), T, D);
        }

        // Embedding backward
        for (int t = 0; t < T; ++t) {
            const float* dx_t = buf.dx.data() + (size_t)t * D;
            float* dw = g.wte.data() + (size_t)tokens[t] * D;
            for (int d = 0; d < D; ++d) dw[d] += dx_t[d];
        }
    }

    // Exact apples-to-apples heldout window evaluation (matches c1000_eval_v2 & ngram_control for S=64)
    double eval_windows(const std::vector<int>& ids, int nw, int S = 64) const {
        int span = (int)ids.size() - S - 1;
        double tot = 0.0;
        #pragma omp parallel reduction(+:tot)
        {
            SeqBuffers buf;
            #pragma omp for schedule(static)
            for (int w = 0; w < nw; ++w) {
                int st = (w * 113) % span;
                st -= st % 9;
                tot += forward(ids.data() + st, ids.data() + st + 1, S, buf, 0.0f, 0);
            }
        }
        return tot / (double)nw;
    }

    // Full non-overlapping heldout evaluation
    double eval_full(const std::vector<int>& ids, int S = 64) const {
        int nw = ((int)ids.size() - 1) / S;
        if (nw <= 0) return 0.0;
        double tot = 0.0;
        #pragma omp parallel reduction(+:tot)
        {
            SeqBuffers buf;
            #pragma omp for schedule(static)
            for (int w = 0; w < nw; ++w) {
                int st = w * S;
                tot += forward(ids.data() + st, ids.data() + st + 1, S, buf, 0.0f, 0);
            }
        }
        return tot / (double)nw;
    }

    // Next-token logits for a context sequence
    std::vector<double> next_logits(const std::vector<int>& ctx) const {
        int len = (int)ctx.size();
        int start = std::max(0, len - cfg.S_max);
        int T = len - start;
        SeqBuffers buf;
        forward(ctx.data() + start, nullptr, T, buf, 0.0f, 0);
        const float* lg = buf.logits.data() + (size_t)(T - 1) * cfg.V;
        std::vector<double> out(cfg.V);
        for (int v = 0; v < cfg.V; ++v) out[v] = (double)lg[v];
        return out;
    }

    std::string generate(const std::string& prompt, int max_new, float temp, int top_k,
                         float rep_pen, uint64_t seed, const std::string& stop_str = "") const {
        std::vector<int> ids = tok.encode(prompt);
        if (ids.empty()) ids.push_back(' ');
        std::mt19937_64 rng(seed);
        SeqBuffers buf;
        size_t prompt_len = prompt.size();

        for (int step = 0; step < max_new; ++step) {
            int len = (int)ids.size();
            int start = std::max(0, len - cfg.S_max);
            int T = len - start;
            forward(ids.data() + start, nullptr, T, buf, 0.0f, 0);
            const float* raw = buf.logits.data() + (size_t)(T - 1) * cfg.V;
            std::vector<float> lg(raw, raw + cfg.V);

            // Optional repetition penalty over recent 64 tokens
            if (rep_pen > 1.0f) {
                int rstart = std::max(0, (int)ids.size() - 64);
                for (int i = rstart; i < (int)ids.size(); ++i) {
                    int id = ids[i];
                    if (lg[id] > 0.0f) lg[id] /= rep_pen;
                    else lg[id] *= rep_pen;
                }
            }

            int next_id = 0;
            if (temp <= 1e-5f) {
                float best = -1e30f;
                for (int v = 0; v < cfg.V; ++v) {
                    if (lg[v] > best) { best = lg[v]; next_id = v; }
                }
            } else {
                std::vector<int> idx(cfg.V);
                std::iota(idx.begin(), idx.end(), 0);
                int k = std::clamp(top_k, 1, cfg.V);
                std::partial_sort(idx.begin(), idx.begin() + k, idx.end(),
                                  [&](int a, int b) { return lg[a] > lg[b]; });
                float mx = lg[idx[0]];
                std::vector<double> probs(k);
                double sm = 0.0;
                for (int i = 0; i < k; ++i) {
                    probs[i] = std::exp((double)(lg[idx[i]] - mx) / (double)temp);
                    sm += probs[i];
                }
                std::uniform_real_distribution<double> ud(0.0, sm);
                double r = ud(rng), acc = 0.0;
                next_id = idx[k - 1];
                for (int i = 0; i < k; ++i) {
                    acc += probs[i];
                    if (r <= acc) { next_id = idx[i]; break; }
                }
            }
            ids.push_back(next_id);

            if (!stop_str.empty()) {
                std::string cur = tok.decode(ids);
                if (cur.size() > prompt_len && cur.find(stop_str, prompt_len) != std::string::npos) {
                    size_t pos = cur.find(stop_str, prompt_len);
                    return cur.substr(0, pos);
                }
            }
        }
        return tok.decode(ids);
    }

    bool save(const std::string& path) const {
        std::ofstream f(path, std::ios::binary);
        if (!f) return false;
        const char magic[4] = {'C', 'F', 'N', 'D'};
        int32_t ver = 1;
        f.write(magic, 4);
        f.write((const char*)&ver, 4);
        f.write((const char*)&cfg, sizeof(Config));
        int32_t n_merges = (int32_t)tok.ma.size();
        f.write((const char*)&n_merges, 4);
        for (int i = 0; i < n_merges; ++i) {
            int32_t a = tok.ma[i], b = tok.mb[i];
            f.write((const char*)&a, 4);
            f.write((const char*)&b, 4);
        }
        auto wr = [&](const std::vector<float>& v) {
            f.write((const char*)v.data(), (std::streamsize)(v.size() * sizeof(float)));
        };
        wr(wte);
        for (int l = 0; l < cfg.L; ++l) {
            wr(layers[l].rms_att);
            wr(layers[l].wq); wr(layers[l].wk); wr(layers[l].wv); wr(layers[l].wo);
            wr(layers[l].rms_ffn);
            wr(layers[l].w1); wr(layers[l].w3); wr(layers[l].w2);
        }
        wr(rms_final);
        return (bool)f;
    }

    bool load(const std::string& path) {
        std::ifstream f(path, std::ios::binary);
        if (!f) return false;
        char magic[4];
        int32_t ver = 0;
        f.read(magic, 4);
        f.read((char*)&ver, 4);
        if (std::memcmp(magic, "CFND", 4) != 0 || ver != 1) return false;
        f.read((char*)&cfg, sizeof(Config));
        int32_t n_merges = 0;
        f.read((char*)&n_merges, 4);
        tok.ma.resize(n_merges);
        tok.mb.resize(n_merges);
        for (int i = 0; i < n_merges; ++i) {
            int32_t a = 0, b = 0;
            f.read((char*)&a, 4);
            f.read((char*)&b, 4);
            tok.ma[i] = a; tok.mb[i] = b;
        }
        auto rd = [&](std::vector<float>& v, size_t n) {
            v.resize(n);
            f.read((char*)v.data(), (std::streamsize)(n * sizeof(float)));
        };
        rd(wte, (size_t)cfg.V * cfg.D);
        layers.resize(cfg.L);
        for (int l = 0; l < cfg.L; ++l) {
            rd(layers[l].rms_att, cfg.D);
            rd(layers[l].wq, (size_t)cfg.D * cfg.D);
            rd(layers[l].wk, (size_t)cfg.D * cfg.D);
            rd(layers[l].wv, (size_t)cfg.D * cfg.D);
            rd(layers[l].wo, (size_t)cfg.D * cfg.D);
            rd(layers[l].rms_ffn, cfg.D);
            rd(layers[l].w1, (size_t)cfg.D * cfg.MLP);
            rd(layers[l].w3, (size_t)cfg.D * cfg.MLP);
            rd(layers[l].w2, (size_t)cfg.MLP * cfg.D);
        }
        rd(rms_final, cfg.D);
        build_rope();
        return (bool)f;
    }
};

struct AdamW {
    ModelGrads m, v;
    int step = 0;
    float beta1 = 0.9f, beta2 = 0.95f, eps = 1e-8f;

    void init(const Config& c) {
        m.alloc(c);
        v.alloc(c);
        step = 0;
    }

    static double sq_norm(const std::vector<float>& x) {
        double s = 0.0;
        for (float f : x) s += (double)f * (double)f;
        return s;
    }

    float update(FoundationModel& model, const ModelGrads& g, float lr, float wd, float clip_norm = 1.0f) {
        step++;
        double tot_sq = sq_norm(g.wte) + sq_norm(g.rms_final);
        for (int l = 0; l < model.cfg.L; ++l) {
            const auto& gl = g.layers[l];
            tot_sq += sq_norm(gl.rms_att) + sq_norm(gl.wq) + sq_norm(gl.wk)
                    + sq_norm(gl.wv) + sq_norm(gl.wo) + sq_norm(gl.rms_ffn)
                    + sq_norm(gl.w1) + sq_norm(gl.w3) + sq_norm(gl.w2);
        }
        float gnorm = (float)std::sqrt(tot_sq);
        float scale = (clip_norm > 0.0f && gnorm > clip_norm) ? (clip_norm / (gnorm + 1e-8f)) : 1.0f;

        float bc1 = 1.0f - std::pow(beta1, (float)step);
        float bc2 = 1.0f - std::pow(beta2, (float)step);
        float step_lr = lr / bc1;
        float inv_sqrt_bc2 = 1.0f / std::sqrt(bc2);

        auto apply = [&](std::vector<float>& w, const std::vector<float>& gw,
                         std::vector<float>& mw, std::vector<float>& vw, float cur_wd) {
            const size_t n = w.size();
            const float decay = 1.0f - lr * cur_wd;
            #pragma omp parallel for schedule(static) if(n >= 16384)
            for (size_t i = 0; i < n; ++i) {
                float gr = gw[i] * scale;
                float mi = beta1 * mw[i] + (1.0f - beta1) * gr;
                float vi = beta2 * vw[i] + (1.0f - beta2) * gr * gr;
                mw[i] = mi;
                vw[i] = vi;
                float denom = std::sqrt(vi) * inv_sqrt_bc2 + eps;
                w[i] = w[i] * decay - step_lr * (mi / denom);
            }
        };

        apply(model.wte, g.wte, m.wte, v.wte, wd);
        apply(model.rms_final, g.rms_final, m.rms_final, v.rms_final, 0.0f);
        for (int l = 0; l < model.cfg.L; ++l) {
            auto& lw = model.layers[l];
            const auto& gl = g.layers[l];
            auto& ml = m.layers[l];
            auto& vl = v.layers[l];
            apply(lw.rms_att, gl.rms_att, ml.rms_att, vl.rms_att, 0.0f);
            apply(lw.wq, gl.wq, ml.wq, vl.wq, wd);
            apply(lw.wk, gl.wk, ml.wk, vl.wk, wd);
            apply(lw.wv, gl.wv, ml.wv, vl.wv, wd);
            apply(lw.wo, gl.wo, ml.wo, vl.wo, wd);
            apply(lw.rms_ffn, gl.rms_ffn, ml.rms_ffn, vl.rms_ffn, 0.0f);
            apply(lw.w1, gl.w1, ml.w1, vl.w1, wd);
            apply(lw.w3, gl.w3, ml.w3, vl.w3, wd);
            apply(lw.w2, gl.w2, ml.w2, vl.w2, wd);
        }
        return gnorm;
    }
};

} // namespace fnd
