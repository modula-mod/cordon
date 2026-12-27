#include "cfront.hpp"
#include "../exp_foundation/foundation.hpp"
#include <chrono>

using namespace cfront;

struct Params {
    float wts = 1.0f;
    std::vector<float> g_att, g_mlp, bout;
    std::vector<float> E_core, P_core;
    std::vector<std::vector<float>> Mq, Mk, Mv, Mo, Mup, Mg, Mdn;
    std::vector<float> d_att, d_mlp;
    std::vector<float> U[4], V[4];

    void alloc(const ArchConfig& c) {
        int R = c.R(), Rm = c.Rm();
        g_att.assign(c.L, 0.0f); g_mlp.assign(c.L, 0.0f);
        bout.assign(c.V, 0.0f);
        E_core.assign((size_t)c.V * R, 0.0f);
        P_core.assign((size_t)c.S * R, 0.0f);
        Mq.assign(c.G, std::vector<float>((size_t)R * R, 0.0f));
        Mk.assign(c.G, std::vector<float>((size_t)R * R, 0.0f));
        Mv.assign(c.G, std::vector<float>((size_t)R * R, 0.0f));
        Mo.assign(c.G, std::vector<float>((size_t)R * R, 0.0f));
        Mup.assign(c.G, std::vector<float>((size_t)R * Rm, 0.0f));
        Mg.assign(c.G, std::vector<float>((size_t)R * Rm, 0.0f));
        Mdn.assign(c.G, std::vector<float>((size_t)Rm * R, 0.0f));
        d_att.assign((size_t)c.L * R, 0.0f);
        d_mlp.assign((size_t)c.L * Rm, 0.0f);
        for (int i = 0; i < 4; ++i) {
            U[i].assign((size_t)c.d[i] * c.r[i], 0.0f);
            V[i].assign((size_t)c.m[i] * c.rm[i], 0.0f);
        }
    }

    void zero() {
        wts = 0.0f;
        std::fill(g_att.begin(), g_att.end(), 0.0f);
        std::fill(g_mlp.begin(), g_mlp.end(), 0.0f);
        std::fill(bout.begin(), bout.end(), 0.0f);
        std::fill(E_core.begin(), E_core.end(), 0.0f);
        std::fill(P_core.begin(), P_core.end(), 0.0f);
        for (size_t g = 0; g < Mq.size(); ++g) {
            std::fill(Mq[g].begin(), Mq[g].end(), 0.0f);
            std::fill(Mk[g].begin(), Mk[g].end(), 0.0f);
            std::fill(Mv[g].begin(), Mv[g].end(), 0.0f);
            std::fill(Mo[g].begin(), Mo[g].end(), 0.0f);
            std::fill(Mup[g].begin(), Mup[g].end(), 0.0f);
            std::fill(Mg[g].begin(), Mg[g].end(), 0.0f);
            std::fill(Mdn[g].begin(), Mdn[g].end(), 0.0f);
        }
        std::fill(d_att.begin(), d_att.end(), 0.0f);
        std::fill(d_mlp.begin(), d_mlp.end(), 0.0f);
        for (int i = 0; i < 4; ++i) {
            std::fill(U[i].begin(), U[i].end(), 0.0f);
            std::fill(V[i].begin(), V[i].end(), 0.0f);
        }
    }

    void add_from(const Params& o) {
        wts += o.wts;
        auto addv = [](std::vector<float>& a, const std::vector<float>& b) {
            for (size_t i = 0; i < a.size(); ++i) a[i] += b[i];
        };
        addv(g_att, o.g_att); addv(g_mlp, o.g_mlp); addv(bout, o.bout);
        addv(E_core, o.E_core); addv(P_core, o.P_core);
        for (size_t g = 0; g < Mq.size(); ++g) {
            addv(Mq[g], o.Mq[g]); addv(Mk[g], o.Mk[g]); addv(Mv[g], o.Mv[g]); addv(Mo[g], o.Mo[g]);
            addv(Mup[g], o.Mup[g]); addv(Mg[g], o.Mg[g]); addv(Mdn[g], o.Mdn[g]);
        }
        addv(d_att, o.d_att); addv(d_mlp, o.d_mlp);
        addv(U[0], o.U[0]); addv(V[0], o.V[0]);
    }
};

struct AdamBuf {
    std::vector<float> m, v;
    void init(size_t n) { m.assign(n, 0.0f); v.assign(n, 0.0f); }
    void step(std::vector<float>& w, const std::vector<float>& g, float lr, float wd, float b1, float b2, float bc1, float bc2, float inv_scale) {
        for (size_t i = 0; i < w.size(); ++i) {
            float gi = g[i] * inv_scale;
            m[i] = b1 * m[i] + (1.0f - b1) * gi;
            v[i] = b2 * v[i] + (1.0f - b2) * gi * gi;
            float mh = m[i] * bc1, vh = v[i] * bc2;
            w[i] -= lr * (mh / (std::sqrt(vh) + 1e-8f) + wd * w[i]);
        }
    }
};

static inline void matmul_AT_B_add(const float* A, const float* B, float* C, int M, int K, int N) {
    // A[M, K]^T @ B[M, N] -> C[K, N] (+=)
    for (int m = 0; m < M; ++m) {
        const float* am = A + (size_t)m * K;
        const float* bm = B + (size_t)m * N;
        for (int k = 0; k < K; ++k) {
            float a = am[k];
            float* ck = C + (size_t)k * N;
            for (int j = 0; j < N; ++j) ck[j] += a * bm[j];
        }
    }
}

static inline void matmul_A_BT_add(const float* A, const float* B, float* C, int M, int N, int K, bool zero_first) {
    // A[M, N] @ B[K, N]^T -> C[M, K]
    for (int i = 0; i < M; ++i) {
        const float* ai = A + (size_t)i * N;
        float* ci = C + (size_t)i * K;
        for (int k = 0; k < K; ++k) {
            const float* bk = B + (size_t)k * N;
            float s = 0.0f;
            for (int j = 0; j < N; ++j) s += ai[j] * bk[j];
            if (zero_first) ci[k] = s; else ci[k] += s;
        }
    }
}

static inline void rmsnorm_fwd_cache(const float* z, float* out, float* inv_out, int T, int R) {
    const float invR = 1.0f / (float)R;
    for (int t = 0; t < T; ++t) {
        const float* zr = z + (size_t)t * R;
        float* orow = out + (size_t)t * R;
        float n2 = 0.0f;
        for (int r = 0; r < R; ++r) n2 += zr[r] * zr[r];
        float inv = 1.0f / std::sqrt(n2 * invR + 1e-5f);
        inv_out[t] = inv;
        for (int r = 0; r < R; ++r) orow[r] = zr[r] * inv;
    }
}

static inline void rmsnorm_bwd_add(const float* z, const float* inv_arr, const float* d_out, float* d_z, int T, int R) {
    const float invR = 1.0f / (float)R;
    for (int t = 0; t < T; ++t) {
        const float* zr = z + (size_t)t * R;
        const float* dor = d_out + (size_t)t * R;
        float* dzr = d_z + (size_t)t * R;
        float inv = inv_arr[t];
        float dot = 0.0f;
        for (int r = 0; r < R; ++r) dot += dor[r] * zr[r];
        float coeff = dot * inv * inv * inv * invR;
        for (int r = 0; r < R; ++r) dzr[r] += dor[r] * inv - zr[r] * coeff;
    }
}

struct LayerCache {
    std::vector<float> z0, inv1, zh1, zq, zk, zv, qh, kh, vh, probs, ah, zatt, zatt_mod, ztmp_att;
    std::vector<float> z1, inv2, zh2, zu, zg, cu, cg, sig, ca, za, za_mod, ztmp_mlp;
};

static double forward_backward_window(const ArchConfig& cfg, const Params& p,
                                      const int* win, const float* teacher_logits,
                                      float kd_alpha, float kd_temp,
                                      bool do_backward, Params& gr) {
    const int Vv = cfg.V, L = cfg.L, T = cfg.S, R = cfg.R(), Rm = cfg.Rm();
    const int H = cfg.H(), RH = cfg.RH(), Rhd = cfg.Rhd();
    const int B = cfg.B(), RB = cfg.RB(), Rin = cfg.Rin();
    const float att_scale = 1.0f / std::sqrt((float)Rhd);
    const float mlp_scale = 1.0f / std::sqrt((float)Rin);

    std::vector<float> z((size_t)T * R);
    for (int t = 0; t < T; ++t) {
        const float* er = p.E_core.data() + (size_t)win[t] * R;
        const float* pr = p.P_core.data() + (size_t)t * R;
        float* zr = z.data() + (size_t)t * R;
        for (int r = 0; r < R; ++r) zr[r] = er[r] + pr[r];
    }

    const float* U0 = p.U[0].data();
    const float* V0 = p.V[0].data();

    std::vector<LayerCache> lc(L);
    for (int l = 0; l < L; ++l) {
        int g = cfg.group_of(l);
        auto& c = lc[l];
        c.z0 = z;
        c.inv1.resize(T); c.zh1.resize((size_t)T * R);
        rmsnorm_fwd_cache(c.z0.data(), c.zh1.data(), c.inv1.data(), T, R);

        c.zq.resize((size_t)T * R); c.zk.resize((size_t)T * R); c.zv.resize((size_t)T * R);
        NativeCFront::matmul_AB(c.zh1.data(), p.Mq[g].data(), c.zq.data(), T, R, R);
        NativeCFront::matmul_AB(c.zh1.data(), p.Mk[g].data(), c.zk.data(), T, R, R);
        NativeCFront::matmul_AB(c.zh1.data(), p.Mv[g].data(), c.zv.data(), T, R, R);

        c.qh.assign((size_t)T * H * Rhd, 0.0f);
        c.kh.assign((size_t)T * H * Rhd, 0.0f);
        c.vh.assign((size_t)T * H * Rhd, 0.0f);
        for (int t = 0; t < T; ++t) {
            for (int h = 0; h < H; ++h) {
                const float* u0h = U0 + (size_t)h * RH;
                float* qd = c.qh.data() + ((size_t)t * H + h) * Rhd;
                float* kd = c.kh.data() + ((size_t)t * H + h) * Rhd;
                float* vd = c.vh.data() + ((size_t)t * H + h) * Rhd;
                for (int a = 0; a < RH; ++a) {
                    float u = u0h[a];
                    const float* qs = c.zq.data() + ((size_t)t * RH + a) * Rhd;
                    const float* ks = c.zk.data() + ((size_t)t * RH + a) * Rhd;
                    const float* vs = c.zv.data() + ((size_t)t * RH + a) * Rhd;
                    for (int k = 0; k < Rhd; ++k) {
                        qd[k] += u * qs[k]; kd[k] += u * ks[k]; vd[k] += u * vs[k];
                    }
                }
            }
        }

        c.probs.assign((size_t)H * T * T, 0.0f);
        c.ah.assign((size_t)T * H * Rhd, 0.0f);
        for (int h = 0; h < H; ++h) {
            for (int t = 0; t < T; ++t) {
                const float* qt = c.qh.data() + ((size_t)t * H + h) * Rhd;
                float* pr = c.probs.data() + ((size_t)h * T + t) * T;
                float mx = -1e30f;
                for (int s = 0; s <= t; ++s) {
                    const float* ks = c.kh.data() + ((size_t)s * H + h) * Rhd;
                    float dot = 0.0f;
                    for (int k = 0; k < Rhd; ++k) dot += qt[k] * ks[k];
                    pr[s] = dot * att_scale;
                    if (pr[s] > mx) mx = pr[s];
                }
                float sm = 0.0f;
                for (int s = 0; s <= t; ++s) { pr[s] = std::exp(pr[s] - mx); sm += pr[s]; }
                float inv_s = 1.0f / sm;
                float* ao = c.ah.data() + ((size_t)t * H + h) * Rhd;
                for (int s = 0; s <= t; ++s) {
                    pr[s] *= inv_s;
                    const float* vs = c.vh.data() + ((size_t)s * H + h) * Rhd;
                    for (int k = 0; k < Rhd; ++k) ao[k] += pr[s] * vs[k];
                }
            }
        }

        c.zatt.assign((size_t)T * R, 0.0f);
        for (int t = 0; t < T; ++t) {
            for (int h = 0; h < H; ++h) {
                const float* u0h = U0 + (size_t)h * RH;
                const float* asrc = c.ah.data() + ((size_t)t * H + h) * Rhd;
                for (int a = 0; a < RH; ++a) {
                    float u = u0h[a];
                    float* zd = c.zatt.data() + ((size_t)t * RH + a) * Rhd;
                    for (int k = 0; k < Rhd; ++k) zd[k] += u * asrc[k];
                }
            }
        }

        c.zatt_mod.resize((size_t)T * R);
        const float* da = p.d_att.data() + (size_t)l * R;
        for (int t = 0; t < T; ++t)
            for (int r = 0; r < R; ++r)
                c.zatt_mod[(size_t)t * R + r] = c.zatt[(size_t)t * R + r] * (1.0f + da[r]);

        c.ztmp_att.resize((size_t)T * R);
        NativeCFront::matmul_AB(c.zatt_mod.data(), p.Mo[g].data(), c.ztmp_att.data(), T, R, R);

        c.z1.resize((size_t)T * R);
        float ga = p.g_att[l];
        for (size_t i = 0; i < (size_t)T * R; ++i) c.z1[i] = c.z0[i] + ga * c.ztmp_att[i];

        // Pre-MLP RMSNorm
        c.inv2.resize(T); c.zh2.resize((size_t)T * R);
        rmsnorm_fwd_cache(c.z1.data(), c.zh2.data(), c.inv2.data(), T, R);

        c.zu.resize((size_t)T * Rm); c.zg.resize((size_t)T * Rm);
        NativeCFront::matmul_AB(c.zh2.data(), p.Mup[g].data(), c.zu.data(), T, R, Rm);
        NativeCFront::matmul_AB(c.zh2.data(), p.Mg[g].data(), c.zg.data(), T, R, Rm);

        c.cu.assign((size_t)T * B * Rin, 0.0f);
        c.cg.assign((size_t)T * B * Rin, 0.0f);
        c.sig.resize((size_t)T * B);
        c.ca.resize((size_t)T * B * Rin);
        for (int t = 0; t < T; ++t) {
            for (int j = 0; j < B; ++j) {
                const float* v0j = V0 + (size_t)j * RB;
                float* ud = c.cu.data() + ((size_t)t * B + j) * Rin;
                float* gd = c.cg.data() + ((size_t)t * B + j) * Rin;
                for (int a = 0; a < RB; ++a) {
                    float v = v0j[a];
                    const float* us = c.zu.data() + ((size_t)t * RB + a) * Rin;
                    const float* gs = c.zg.data() + ((size_t)t * RB + a) * Rin;
                    for (int k = 0; k < Rin; ++k) { ud[k] += v * us[k]; gd[k] += v * gs[k]; }
                }
                float dot = 0.0f;
                for (int k = 0; k < Rin; ++k) dot += ud[k] * gd[k];
                float sg = 1.0f / (1.0f + std::exp(-dot * mlp_scale));
                c.sig[(size_t)t * B + j] = sg;
                float* ad = c.ca.data() + ((size_t)t * B + j) * Rin;
                for (int k = 0; k < Rin; ++k) ad[k] = sg * ud[k];
            }
        }

        c.za.assign((size_t)T * Rm, 0.0f);
        for (int t = 0; t < T; ++t) {
            for (int j = 0; j < B; ++j) {
                const float* v0j = V0 + (size_t)j * RB;
                const float* asrc = c.ca.data() + ((size_t)t * B + j) * Rin;
                for (int a = 0; a < RB; ++a) {
                    float v = v0j[a];
                    float* zd = c.za.data() + ((size_t)t * RB + a) * Rin;
                    for (int k = 0; k < Rin; ++k) zd[k] += v * asrc[k];
                }
            }
        }

        c.za_mod.resize((size_t)T * Rm);
        const float* dm = p.d_mlp.data() + (size_t)l * Rm;
        for (int t = 0; t < T; ++t)
            for (int r = 0; r < Rm; ++r)
                c.za_mod[(size_t)t * Rm + r] = c.za[(size_t)t * Rm + r] * (1.0f + dm[r]);

        c.ztmp_mlp.resize((size_t)T * R);
        NativeCFront::matmul_AB(c.za_mod.data(), p.Mdn[g].data(), c.ztmp_mlp.data(), T, Rm, R);

        float gm = p.g_mlp[l];
        for (size_t i = 0; i < (size_t)T * R; ++i) z[i] = c.z1[i] + gm * c.ztmp_mlp[i];
    }

    // Final RMSNorm + tied LM head
    std::vector<float> inv_f(T), zh_f((size_t)T * R);
    rmsnorm_fwd_cache(z.data(), zh_f.data(), inv_f.data(), T, R);

    std::vector<float> logits((size_t)T * Vv), d_lg((size_t)T * Vv, 0.0f);
    double ce_loss = 0.0;
    const float invT = 1.0f / (float)T;
    float ce_w = (teacher_logits != nullptr && kd_alpha > 0.0f) ? (1.0f - kd_alpha) : 1.0f;

    for (int t = 0; t < T; ++t) {
        const float* hrow = zh_f.data() + (size_t)t * R;
        float* lrow = logits.data() + (size_t)t * Vv;
        float mx = -1e30f;
        for (int v = 0; v < Vv; ++v) {
            const float* erow = p.E_core.data() + (size_t)v * R;
            float s = 0.0f;
            for (int r = 0; r < R; ++r) s += hrow[r] * erow[r];
            float val = s * p.wts + p.bout[v];
            lrow[v] = val;
            if (val > mx) mx = val;
        }
        double sm = 0.0;
        std::vector<float> ps(Vv);
        for (int v = 0; v < Vv; ++v) { ps[v] = std::exp(lrow[v] - mx); sm += ps[v]; }
        float inv_sm = (float)(1.0 / sm);
        for (int v = 0; v < Vv; ++v) ps[v] *= inv_sm;

        int tgt = win[t + 1];
        ce_loss += -std::log((double)ps[tgt] + 1e-12);

        if (do_backward) {
            float* dl = d_lg.data() + (size_t)t * Vv;
            for (int v = 0; v < Vv; ++v) {
                float gce = ps[v] - (v == tgt ? 1.0f : 0.0f);
                dl[v] = ce_w * gce * invT;
            }
            if (teacher_logits != nullptr && kd_alpha > 0.0f) {
                const float* tl = teacher_logits + (size_t)t * Vv;
                float inv_kt = 1.0f / kd_temp;
                float mxs = -1e30f, mxt = -1e30f;
                for (int v = 0; v < Vv; ++v) {
                    if (lrow[v] * inv_kt > mxs) mxs = lrow[v] * inv_kt;
                    if (tl[v] * inv_kt > mxt) mxt = tl[v] * inv_kt;
                }
                float sms = 0.0f, smt = 0.0f;
                std::vector<float> pst(Vv), ptt(Vv);
                for (int v = 0; v < Vv; ++v) {
                    pst[v] = std::exp(lrow[v] * inv_kt - mxs); sms += pst[v];
                    ptt[v] = std::exp(tl[v] * inv_kt - mxt); smt += ptt[v];
                }
                float isms = 1.0f / sms, ismt = 1.0f / smt;
                for (int v = 0; v < Vv; ++v) {
                    dl[v] += kd_alpha * kd_temp * (pst[v] * isms - ptt[v] * ismt) * invT;
                }
            }
        }
    }

    if (!do_backward) return ce_loss / (double)T;

    // Backward through LM head
    std::vector<float> d_zh_f((size_t)T * R, 0.0f);
    for (int t = 0; t < T; ++t) {
        const float* hrow = zh_f.data() + (size_t)t * R;
        const float* dl = d_lg.data() + (size_t)t * Vv;
        float* dhr = d_zh_f.data() + (size_t)t * R;
        for (int v = 0; v < Vv; ++v) {
            float d = dl[v];
            gr.bout[v] += d;
            const float* erow = p.E_core.data() + (size_t)v * R;
            float* gerow = gr.E_core.data() + (size_t)v * R;
            float dot = 0.0f;
            float dw = d * p.wts;
            for (int r = 0; r < R; ++r) {
                dot += hrow[r] * erow[r];
                dhr[r] += dw * erow[r];
                gerow[r] += dw * hrow[r];
            }
            gr.wts += d * dot;
        }
    }

    std::vector<float> d_z((size_t)T * R, 0.0f);
    rmsnorm_bwd_add(z.data(), inv_f.data(), d_zh_f.data(), d_z.data(), T, R);

    // Scratch buffers for layer backward
    std::vector<float> d_ztmp((size_t)T * R), d_za_mod((size_t)T * Rm), d_za((size_t)T * Rm);
    std::vector<float> d_ca((size_t)T * B * Rin), d_cu((size_t)T * B * Rin), d_cg((size_t)T * B * Rin);
    std::vector<float> d_zu((size_t)T * Rm), d_zg((size_t)T * Rm), d_zh((size_t)T * R);
    std::vector<float> d_zatt_mod((size_t)T * R), d_zatt((size_t)T * R);
    std::vector<float> d_ah((size_t)T * H * Rhd), d_qh((size_t)T * H * Rhd), d_kh((size_t)T * H * Rhd), d_vh((size_t)T * H * Rhd);
    std::vector<float> d_zq((size_t)T * R), d_zk((size_t)T * R), d_zv((size_t)T * R);

    for (int l = L - 1; l >= 0; --l) {
        int g = cfg.group_of(l);
        const auto& c = lc[l];

        // Residual MLP
        float dg_mlp = 0.0f, gm = p.g_mlp[l];
        for (size_t i = 0; i < (size_t)T * R; ++i) {
            dg_mlp += d_z[i] * c.ztmp_mlp[i];
            d_ztmp[i] = gm * d_z[i];
        }
        gr.g_mlp[l] += dg_mlp;

        // Mdn backward
        matmul_AT_B_add(c.za_mod.data(), d_ztmp.data(), gr.Mdn[g].data(), T, Rm, R);
        matmul_A_BT_add(d_ztmp.data(), p.Mdn[g].data(), d_za_mod.data(), T, R, Rm, true);

        // d_mlp mod backward
        const float* dm = p.d_mlp.data() + (size_t)l * Rm;
        float* gdm = gr.d_mlp.data() + (size_t)l * Rm;
        for (int t = 0; t < T; ++t) {
            for (int r = 0; r < Rm; ++r) {
                float dzm = d_za_mod[(size_t)t * Rm + r];
                gdm[r] += dzm * c.za[(size_t)t * Rm + r];
                d_za[(size_t)t * Rm + r] = dzm * (1.0f + dm[r]);
            }
        }

        // V0^T backward -> d_ca and d_V0
        std::fill(d_ca.begin(), d_ca.end(), 0.0f);
        for (int t = 0; t < T; ++t) {
            for (int j = 0; j < B; ++j) {
                const float* v0j = V0 + (size_t)j * RB;
                float* gv0j = gr.V[0].data() + (size_t)j * RB;
                float* dca = d_ca.data() + ((size_t)t * B + j) * Rin;
                const float* ca_src = c.ca.data() + ((size_t)t * B + j) * Rin;
                for (int a = 0; a < RB; ++a) {
                    float v = v0j[a];
                    const float* dza = d_za.data() + ((size_t)t * RB + a) * Rin;
                    float dv = 0.0f;
                    for (int k = 0; k < Rin; ++k) {
                        dca[k] += v * dza[k];
                        dv += dza[k] * ca_src[k];
                    }
                    gv0j[a] += dv;
                }
            }
        }

        // Block-SwiGLU gate backward
        for (int t = 0; t < T; ++t) {
            for (int j = 0; j < B; ++j) {
                const float* dca = d_ca.data() + ((size_t)t * B + j) * Rin;
                const float* cu = c.cu.data() + ((size_t)t * B + j) * Rin;
                const float* cg = c.cg.data() + ((size_t)t * B + j) * Rin;
                float* dcu = d_cu.data() + ((size_t)t * B + j) * Rin;
                float* dcg = d_cg.data() + ((size_t)t * B + j) * Rin;
                float sg = c.sig[(size_t)t * B + j];
                float d_sig = 0.0f;
                for (int k = 0; k < Rin; ++k) d_sig += dca[k] * cu[k];
                float d_dot = d_sig * sg * (1.0f - sg) * mlp_scale;
                for (int k = 0; k < Rin; ++k) {
                    dcu[k] = dca[k] * sg + d_dot * cg[k];
                    dcg[k] = d_dot * cu[k];
                }
            }
        }

        // V0 forward backward -> d_zu, d_zg, d_V0
        std::fill(d_zu.begin(), d_zu.end(), 0.0f);
        std::fill(d_zg.begin(), d_zg.end(), 0.0f);
        for (int t = 0; t < T; ++t) {
            for (int j = 0; j < B; ++j) {
                const float* v0j = V0 + (size_t)j * RB;
                float* gv0j = gr.V[0].data() + (size_t)j * RB;
                const float* dcu = d_cu.data() + ((size_t)t * B + j) * Rin;
                const float* dcg = d_cg.data() + ((size_t)t * B + j) * Rin;
                for (int a = 0; a < RB; ++a) {
                    float v = v0j[a];
                    float* dzu = d_zu.data() + ((size_t)t * RB + a) * Rin;
                    float* dzg = d_zg.data() + ((size_t)t * RB + a) * Rin;
                    const float* zu_s = c.zu.data() + ((size_t)t * RB + a) * Rin;
                    const float* zg_s = c.zg.data() + ((size_t)t * RB + a) * Rin;
                    float dv = 0.0f;
                    for (int k = 0; k < Rin; ++k) {
                        dzu[k] += v * dcu[k];
                        dzg[k] += v * dcg[k];
                        dv += dcu[k] * zu_s[k] + dcg[k] * zg_s[k];
                    }
                    gv0j[a] += dv;
                }
            }
        }

        // Mup, Mg backward -> d_zh
        matmul_AT_B_add(c.zh2.data(), d_zu.data(), gr.Mup[g].data(), T, R, Rm);
        matmul_AT_B_add(c.zh2.data(), d_zg.data(), gr.Mg[g].data(), T, R, Rm);
        matmul_A_BT_add(d_zu.data(), p.Mup[g].data(), d_zh.data(), T, Rm, R, true);
        matmul_A_BT_add(d_zg.data(), p.Mg[g].data(), d_zh.data(), T, Rm, R, false);

        // Pre-MLP RMSNorm backward into d_z (which already holds d_z1 from residual)
        rmsnorm_bwd_add(c.z1.data(), c.inv2.data(), d_zh.data(), d_z.data(), T, R);

        // Residual Attention
        float dg_att = 0.0f, ga = p.g_att[l];
        for (size_t i = 0; i < (size_t)T * R; ++i) {
            dg_att += d_z[i] * c.ztmp_att[i];
            d_ztmp[i] = ga * d_z[i];
        }
        gr.g_att[l] += dg_att;

        // Mo backward
        matmul_AT_B_add(c.zatt_mod.data(), d_ztmp.data(), gr.Mo[g].data(), T, R, R);
        matmul_A_BT_add(d_ztmp.data(), p.Mo[g].data(), d_zatt_mod.data(), T, R, R, true);

        // d_att mod backward
        const float* da = p.d_att.data() + (size_t)l * R;
        float* gda = gr.d_att.data() + (size_t)l * R;
        for (int t = 0; t < T; ++t) {
            for (int r = 0; r < R; ++r) {
                float dzm = d_zatt_mod[(size_t)t * R + r];
                gda[r] += dzm * c.zatt[(size_t)t * R + r];
                d_zatt[(size_t)t * R + r] = dzm * (1.0f + da[r]);
            }
        }

        // U0^T backward -> d_ah and d_U0
        std::fill(d_ah.begin(), d_ah.end(), 0.0f);
        for (int t = 0; t < T; ++t) {
            for (int h = 0; h < H; ++h) {
                const float* u0h = U0 + (size_t)h * RH;
                float* gu0h = gr.U[0].data() + (size_t)h * RH;
                float* dah = d_ah.data() + ((size_t)t * H + h) * Rhd;
                const float* ah_s = c.ah.data() + ((size_t)t * H + h) * Rhd;
                for (int a = 0; a < RH; ++a) {
                    float u = u0h[a];
                    const float* dza = d_zatt.data() + ((size_t)t * RH + a) * Rhd;
                    float du = 0.0f;
                    for (int k = 0; k < Rhd; ++k) {
                        dah[k] += u * dza[k];
                        du += dza[k] * ah_s[k];
                    }
                    gu0h[a] += du;
                }
            }
        }

        // Causal attention backward
        std::fill(d_qh.begin(), d_qh.end(), 0.0f);
        std::fill(d_kh.begin(), d_kh.end(), 0.0f);
        std::fill(d_vh.begin(), d_vh.end(), 0.0f);
        for (int h = 0; h < H; ++h) {
            float dpr[256];
            for (int t = 0; t < T; ++t) {
                const float* dah = d_ah.data() + ((size_t)t * H + h) * Rhd;
                const float* pr = c.probs.data() + ((size_t)h * T + t) * T;
                float sum_pdp = 0.0f;
                for (int s = 0; s <= t; ++s) {
                    const float* vs = c.vh.data() + ((size_t)s * H + h) * Rhd;
                    float* dvs = d_vh.data() + ((size_t)s * H + h) * Rhd;
                    float dp = 0.0f;
                    float prs = pr[s];
                    for (int k = 0; k < Rhd; ++k) {
                        dp += dah[k] * vs[k];
                        dvs[k] += prs * dah[k];
                    }
                    dpr[s] = dp;
                    sum_pdp += prs * dp;
                }
                const float* qt = c.qh.data() + ((size_t)t * H + h) * Rhd;
                float* dqt = d_qh.data() + ((size_t)t * H + h) * Rhd;
                for (int s = 0; s <= t; ++s) {
                    float dsc = pr[s] * (dpr[s] - sum_pdp) * att_scale;
                    const float* ks = c.kh.data() + ((size_t)s * H + h) * Rhd;
                    float* dks = d_kh.data() + ((size_t)s * H + h) * Rhd;
                    for (int k = 0; k < Rhd; ++k) {
                        dqt[k] += dsc * ks[k];
                        dks[k] += dsc * qt[k];
                    }
                }
            }
        }

        // U0 forward backward -> d_zq, d_zk, d_zv, d_U0
        std::fill(d_zq.begin(), d_zq.end(), 0.0f);
        std::fill(d_zk.begin(), d_zk.end(), 0.0f);
        std::fill(d_zv.begin(), d_zv.end(), 0.0f);
        for (int t = 0; t < T; ++t) {
            for (int h = 0; h < H; ++h) {
                const float* u0h = U0 + (size_t)h * RH;
                float* gu0h = gr.U[0].data() + (size_t)h * RH;
                const float* dq = d_qh.data() + ((size_t)t * H + h) * Rhd;
                const float* dk = d_kh.data() + ((size_t)t * H + h) * Rhd;
                const float* dv = d_vh.data() + ((size_t)t * H + h) * Rhd;
                for (int a = 0; a < RH; ++a) {
                    float u = u0h[a];
                    float* dzq = d_zq.data() + ((size_t)t * RH + a) * Rhd;
                    float* dzk = d_zk.data() + ((size_t)t * RH + a) * Rhd;
                    float* dzv = d_zv.data() + ((size_t)t * RH + a) * Rhd;
                    const float* zqs = c.zq.data() + ((size_t)t * RH + a) * Rhd;
                    const float* zks = c.zk.data() + ((size_t)t * RH + a) * Rhd;
                    const float* zvs = c.zv.data() + ((size_t)t * RH + a) * Rhd;
                    float du = 0.0f;
                    for (int k = 0; k < Rhd; ++k) {
                        dzq[k] += u * dq[k]; dzk[k] += u * dk[k]; dzv[k] += u * dv[k];
                        du += dq[k] * zqs[k] + dk[k] * zks[k] + dv[k] * zvs[k];
                    }
                    gu0h[a] += du;
                }
            }
        }

        // Mq, Mk, Mv backward -> d_zh
        matmul_AT_B_add(c.zh1.data(), d_zq.data(), gr.Mq[g].data(), T, R, R);
        matmul_AT_B_add(c.zh1.data(), d_zk.data(), gr.Mk[g].data(), T, R, R);
        matmul_AT_B_add(c.zh1.data(), d_zv.data(), gr.Mv[g].data(), T, R, R);
        matmul_A_BT_add(d_zq.data(), p.Mq[g].data(), d_zh.data(), T, R, R, true);
        matmul_A_BT_add(d_zk.data(), p.Mk[g].data(), d_zh.data(), T, R, R, false);
        matmul_A_BT_add(d_zv.data(), p.Mv[g].data(), d_zh.data(), T, R, R, false);

        // Pre-Attention RMSNorm backward into d_z (which holds d_z0 from residual)
        rmsnorm_bwd_add(c.z0.data(), c.inv1.data(), d_zh.data(), d_z.data(), T, R);
    }

    // Embedding backward
    for (int t = 0; t < T; ++t) {
        const float* dzr = d_z.data() + (size_t)t * R;
        float* ge = gr.E_core.data() + (size_t)win[t] * R;
        float* gp = gr.P_core.data() + (size_t)t * R;
        for (int r = 0; r < R; ++r) { ge[r] += dzr[r]; gp[r] += dzr[r]; }
    }
    return ce_loss / (double)T;
}

static CFrontArtifact quantize_and_pack(const ArchConfig& cfg, const Tokenizer& tok, const Params& p,
                                        Params& pq, int n_lev_emb, int n_lev_core, int n_lev_adapt,
                                        int n_lev_basis, int bout_levels, float core_nz_frac) {
    CFrontArtifact a;
    a.cfg = cfg; a.tok = tok;
    a.n_lev_emb = (uint8_t)n_lev_emb; a.n_lev_core = (uint8_t)n_lev_core;
    a.n_lev_adapt = (uint8_t)n_lev_adapt; a.n_lev_basis = (uint8_t)n_lev_basis;
    a.bout_levels = (uint8_t)bout_levels;
    a.wts = round_f16(p.wts);
    a.g_att.resize(cfg.L); a.g_mlp.resize(cfg.L);
    for (int l = 0; l < cfg.L; ++l) {
        a.g_att[l] = round_f16(p.g_att[l]);
        a.g_mlp[l] = round_f16(p.g_mlp[l]);
    }
    pq = p;
    pq.wts = a.wts; pq.g_att = a.g_att; pq.g_mlp = a.g_mlp;

    quantize_sym(p.bout, bout_levels, a.s_bout, a.q_bout, pq.bout);
    quantize_sym(p.E_core, n_lev_emb, a.s_E, a.q_E, pq.E_core);
    quantize_sym(p.P_core, n_lev_emb, a.s_P, a.q_P, pq.P_core);

    a.s_Mq.resize(cfg.G); a.s_Mk.resize(cfg.G); a.s_Mv.resize(cfg.G); a.s_Mo.resize(cfg.G);
    a.s_Mup.resize(cfg.G); a.s_Mg.resize(cfg.G); a.s_Mdn.resize(cfg.G);
    a.q_Mq.resize(cfg.G); a.q_Mk.resize(cfg.G); a.q_Mv.resize(cfg.G); a.q_Mo.resize(cfg.G);
    a.q_Mup.resize(cfg.G); a.q_Mg.resize(cfg.G); a.q_Mdn.resize(cfg.G);
    for (int g = 0; g < cfg.G; ++g) {
        quantize_sym(p.Mq[g], n_lev_core, a.s_Mq[g], a.q_Mq[g], pq.Mq[g], 0.7f, core_nz_frac);
        quantize_sym(p.Mk[g], n_lev_core, a.s_Mk[g], a.q_Mk[g], pq.Mk[g], 0.7f, core_nz_frac);
        quantize_sym(p.Mv[g], n_lev_core, a.s_Mv[g], a.q_Mv[g], pq.Mv[g], 0.7f, core_nz_frac);
        quantize_sym(p.Mo[g], n_lev_core, a.s_Mo[g], a.q_Mo[g], pq.Mo[g], 0.7f, core_nz_frac);
        quantize_sym(p.Mup[g], n_lev_core, a.s_Mup[g], a.q_Mup[g], pq.Mup[g], 0.7f, core_nz_frac);
        quantize_sym(p.Mg[g], n_lev_core, a.s_Mg[g], a.q_Mg[g], pq.Mg[g], 0.7f, core_nz_frac);
        quantize_sym(p.Mdn[g], n_lev_core, a.s_Mdn[g], a.q_Mdn[g], pq.Mdn[g], 0.7f, core_nz_frac);
    }
    quantize_sym(p.d_att, n_lev_adapt, a.s_da, a.q_da, pq.d_att);
    quantize_sym(p.d_mlp, n_lev_adapt, a.s_dm, a.q_dm, pq.d_mlp);
    for (int i = 0; i < 4; ++i) {
        quantize_sym(p.U[i], n_lev_basis, a.s_U[i], a.q_U[i], pq.U[i]);
        gram_schmidt_cols_inplace(pq.U[i], cfg.d[i], cfg.r[i]);
        quantize_sym(p.V[i], n_lev_basis, a.s_V[i], a.q_V[i], pq.V[i]);
        gram_schmidt_cols_inplace(pq.V[i], cfg.m[i], cfg.rm[i]);
    }
    return a;
}

static void run_grad_check() {
    ArchConfig c;
    c.V = 16; c.L = 2; c.S = 6; c.G = 2;
    c.d[0] = 4; c.d[1] = 4; c.d[2] = 4; c.d[3] = 4;
    c.r[0] = 2; c.r[1] = 2; c.r[2] = 2; c.r[3] = 1;
    c.m[0] = 4; c.m[1] = 4; c.m[2] = 4; c.m[3] = 4;
    c.rm[0] = 2; c.rm[1] = 2; c.rm[2] = 2; c.rm[3] = 1;
    Params p, gr; p.alloc(c); gr.alloc(c);
    std::mt19937_64 rng(123);
    std::normal_distribution<float> nd(0.0f, 0.25f);
    p.wts = 0.8f;
    for (int l = 0; l < c.L; ++l) { p.g_att[l] = 0.4f; p.g_mlp[l] = 0.35f; }
    for (float& x : p.bout) x = nd(rng);
    for (float& x : p.E_core) x = nd(rng);
    for (float& x : p.P_core) x = nd(rng);
    for (int g = 0; g < c.G; ++g) {
        for (float& x : p.Mq[g]) x = nd(rng);
        for (float& x : p.Mk[g]) x = nd(rng);
        for (float& x : p.Mv[g]) x = nd(rng);
        for (float& x : p.Mo[g]) x = nd(rng);
        for (float& x : p.Mup[g]) x = nd(rng);
        for (float& x : p.Mg[g]) x = nd(rng);
        for (float& x : p.Mdn[g]) x = nd(rng);
    }
    for (float& x : p.d_att) x = nd(rng) * 0.2f;
    for (float& x : p.d_mlp) x = nd(rng) * 0.2f;
    for (int i = 0; i < 4; ++i) {
        init_orthonormal_cols(p.U[i], c.d[i], c.r[i], rng);
        init_orthonormal_cols(p.V[i], c.m[i], c.rm[i], rng);
    }

    int win[7] = {1, 4, 2, 7, 3, 5, 9};
    gr.zero();
    forward_backward_window(c, p, win, nullptr, 0.0f, 2.0f, true, gr);

    double max_rel = 0.0;
    auto check = [&](const char* name, float& val, float ana) {
        float eps = 1e-3f, orig = val;
        Params dummy; dummy.alloc(c);
        val = orig + eps; double lp = forward_backward_window(c, p, win, nullptr, 0.0f, 2.0f, false, dummy);
        val = orig - eps; double lm = forward_backward_window(c, p, win, nullptr, 0.0f, 2.0f, false, dummy);
        val = orig;
        double num = (lp - lm) / (2.0 * eps);
        double rel = std::abs(num - ana) / std::max(1e-5, std::abs(num) + std::abs(ana));
        if (rel > max_rel) max_rel = rel;
        std::cout << "  grad[" << name << "] ana=" << ana << " num=" << num << " rel=" << rel << "\n";
    };
    check("wts", p.wts, gr.wts);
    check("g_att[0]", p.g_att[0], gr.g_att[0]);
    check("g_mlp[1]", p.g_mlp[1], gr.g_mlp[1]);
    check("bout[3]", p.bout[3], gr.bout[3]);
    check("E_core[1,2]", p.E_core[1 * c.R() + 2], gr.E_core[1 * c.R() + 2]);
    check("P_core[2,3]", p.P_core[2 * c.R() + 3], gr.P_core[2 * c.R() + 3]);
    check("Mq[0][3]", p.Mq[0][3], gr.Mq[0][3]);
    check("Mk[1][5]", p.Mk[1][5], gr.Mk[1][5]);
    check("Mv[0][7]", p.Mv[0][7], gr.Mv[0][7]);
    check("Mo[1][2]", p.Mo[1][2], gr.Mo[1][2]);
    check("Mup[0][4]", p.Mup[0][4], gr.Mup[0][4]);
    check("Mg[1][6]", p.Mg[1][6], gr.Mg[1][6]);
    check("Mdn[0][5]", p.Mdn[0][5], gr.Mdn[0][5]);
    check("d_att[0,2]", p.d_att[2], gr.d_att[2]);
    check("d_mlp[1,3]", p.d_mlp[c.Rm() + 3], gr.d_mlp[c.Rm() + 3]);
    check("U0[1,0]", p.U[0][2], gr.U[0][2]);
    check("V0[2,1]", p.V[0][5], gr.V[0][5]);
    double eq = NativeCFront::verify_full_materialization_small();
    std::cout << "GRAD_CHECK max_rel=" << max_rel << " SMALL_FULL_EQUIV_MAX_ABS_DIFF=" << std::scientific << eq << "\n";
    assert(max_rel < 2e-2 && eq < 1e-5);
}

int main(int argc, char** argv) {
    ArchConfig cfg;
    std::string train_path = "/workspace/cordon/datasets/prepared/english-books.txt";
    std::string eval_path = "/workspace/cordon/datasets/eval/heldout.txt";
    std::string teacher_path = "/workspace/cordon/exp_foundation/foundation_books.bin";
    std::string out_path = "/workspace/cordon/exp_frontier/pandora_1b.cfront";
    int steps = 1000, qat_start = 600, eval_every = 200, batch = 8;
    float lr = 0.015f, min_lr = 0.001f, wd = 0.01f, kd_alpha = 0.7f, kd_temp = 2.0f;
    float core_nz_frac = 0.50f;
    int n_lev_emb = 5, n_lev_core = 3, n_lev_adapt = 5, n_lev_basis = 9, bout_levels = 31;
    uint64_t seed = 42;
    bool grad_check = false;

    for (int i = 1; i < argc; ++i) {
        std::string a = argv[i];
        auto next_i = [&]() { return std::atoi(argv[++i]); };
        auto next_f = [&]() { return (float)std::atof(argv[++i]); };
        auto next_s = [&]() { return std::string(argv[++i]); };
        if (a == "--grad-check") grad_check = true;
        else if (a == "--out") out_path = next_s();
        else if (a == "--train") train_path = next_s();
        else if (a == "--eval") eval_path = next_s();
        else if (a == "--teacher") teacher_path = next_s();
        else if (a == "--steps") steps = next_i();
        else if (a == "--qat-start") qat_start = next_i();
        else if (a == "--eval-every") eval_every = next_i();
        else if (a == "--batch") batch = next_i();
        else if (a == "--lr") lr = next_f();
        else if (a == "--min-lr") min_lr = next_f();
        else if (a == "--kd") kd_alpha = next_f();
        else if (a == "--seed") seed = (uint64_t)std::atoll(argv[++i]);
        else if (a == "--L") cfg.L = next_i();
        else if (a == "--G") cfg.G = next_i();
        else if (a == "--d0") cfg.d[0] = next_i();
        else if (a == "--d1") cfg.d[1] = next_i();
        else if (a == "--d2") cfg.d[2] = next_i();
        else if (a == "--d3") cfg.d[3] = next_i();
        else if (a == "--m0") cfg.m[0] = next_i();
        else if (a == "--m1") cfg.m[1] = next_i();
        else if (a == "--m2") cfg.m[2] = next_i();
        else if (a == "--m3") cfg.m[3] = next_i();
    }

    if (grad_check) { run_grad_check(); return 0; }

    fnd::FoundationModel teacher;
    Tokenizer tok;
    assert(teacher.load(teacher_path));
    tok.ma = teacher.tok.ma;
    tok.mb = teacher.tok.mb;
    tok.build_vocab();
    assert(teacher.cfg.V == cfg.V);
    std::cout << "Loaded Foundation teacher from " << teacher_path
              << " (V=" << teacher.cfg.V << " L=" << teacher.cfg.L << " D=" << teacher.cfg.D << ")\n";

    std::string tr_str = read_file_str(train_path);
    std::string ev_str = read_file_str(eval_path);
    auto tr = tok.encode(tr_str);
    auto ev = tok.encode(ev_str);

    std::cout << "CFRONT ARCH V=" << cfg.V << " L=" << cfg.L << " G=" << cfg.G << " S=" << cfg.S
              << " D=" << cfg.D() << " (" << cfg.d[0] << "x" << cfg.d[1] << "x" << cfg.d[2] << "x" << cfg.d[3] << ")"
              << " MLP=" << cfg.MLP() << " (" << cfg.m[0] << "x" << cfg.m[1] << "x" << cfg.m[2] << "x" << cfg.m[3] << ")"
              << " R=" << cfg.R() << " Rm=" << cfg.Rm()
              << " logical_params=" << u128_to_string(cfg.logical_params()) << "\n";
    std::cout << "train_toks=" << tr.size() << " eval_toks=" << ev.size()
              << " omp_threads=" << omp_get_max_threads() << " batch=" << batch
              << " steps=" << steps << " qat_start=" << qat_start << " lr=" << lr
              << " kd=" << kd_alpha << "\n" << std::flush;

    Params p; p.alloc(cfg);
    std::mt19937_64 rng(seed);
    std::normal_distribution<float> nd(0.0f, 1.0f);
    int R = cfg.R(), Rm = cfg.Rm();
    p.wts = 1.0f;
    for (int l = 0; l < cfg.L; ++l) { p.g_att[l] = 0.25f; p.g_mlp[l] = 0.25f; }
    // Initialize bout from training log-unigram frequencies for fast convergence
    std::vector<double> cnt(cfg.V, 1.0);
    for (int id : tr) cnt[id] += 1.0;
    double tot_c = (double)tr.size() + cfg.V;
    double mean_lp = 0.0;
    for (int v = 0; v < cfg.V; ++v) { p.bout[v] = (float)std::log(cnt[v] / tot_c); mean_lp += p.bout[v]; }
    mean_lp /= cfg.V;
    for (int v = 0; v < cfg.V; ++v) p.bout[v] -= (float)mean_lp;

    for (float& x : p.E_core) x = nd(rng) * (0.35f / std::sqrt((float)R));
    for (float& x : p.P_core) x = nd(rng) * (0.15f / std::sqrt((float)R));
    float sc_r = 0.5f / std::sqrt((float)R), sc_rm = 0.5f / std::sqrt((float)Rm);
    for (int g = 0; g < cfg.G; ++g) {
        for (float& x : p.Mq[g]) x = nd(rng) * sc_r;
        for (float& x : p.Mk[g]) x = nd(rng) * sc_r;
        for (float& x : p.Mv[g]) x = nd(rng) * sc_r;
        for (float& x : p.Mo[g]) x = nd(rng) * sc_r * 0.5f;
        for (float& x : p.Mup[g]) x = nd(rng) * sc_r;
        for (float& x : p.Mg[g]) x = nd(rng) * sc_r;
        for (float& x : p.Mdn[g]) x = nd(rng) * sc_rm * 0.5f;
    }
    for (int i = 0; i < 4; ++i) {
        init_orthonormal_cols(p.U[i], cfg.d[i], cfg.r[i], rng);
        init_orthonormal_cols(p.V[i], cfg.m[i], cfg.rm[i], rng);
    }

    // Adam state
    float m_wts = 0, v_wts = 0;
    AdamBuf a_ga, a_gm, a_bout, a_E, a_P, a_da, a_dm, a_U0, a_V0;
    a_ga.init(cfg.L); a_gm.init(cfg.L); a_bout.init(cfg.V);
    a_E.init(p.E_core.size()); a_P.init(p.P_core.size());
    a_da.init(p.d_att.size()); a_dm.init(p.d_mlp.size());
    a_U0.init(p.U[0].size()); a_V0.init(p.V[0].size());
    std::vector<AdamBuf> a_Mq(cfg.G), a_Mk(cfg.G), a_Mv(cfg.G), a_Mo(cfg.G), a_Mup(cfg.G), a_Mg(cfg.G), a_Mdn(cfg.G);
    for (int g = 0; g < cfg.G; ++g) {
        a_Mq[g].init(p.Mq[g].size()); a_Mk[g].init(p.Mk[g].size());
        a_Mv[g].init(p.Mv[g].size()); a_Mo[g].init(p.Mo[g].size());
        a_Mup[g].init(p.Mup[g].size()); a_Mg[g].init(p.Mg[g].size()); a_Mdn[g].init(p.Mdn[g].size());
    }

    double best_eval32 = 1e9;
    auto t0 = std::chrono::steady_clock::now();
    const int max_pos = (int)tr.size() - cfg.S - 2;
    std::uniform_int_distribution<int> pos_dist(0, max_pos);

    Params pq; pq.alloc(cfg);
    int warmup = std::min(60, steps / 10);

    for (int step = 1; step <= steps; ++step) {
        float cur_lr = lr;
        if (step <= warmup) cur_lr = lr * ((float)step / (float)warmup);
        else {
            float prog = (float)(step - warmup) / (float)std::max(1, steps - warmup);
            cur_lr = min_lr + 0.5f * (lr - min_lr) * (1.0f + std::cos(3.14159265f * prog));
        }
        bool use_qat = (step >= qat_start);
        if (use_qat) {
            quantize_and_pack(cfg, tok, p, pq, n_lev_emb, n_lev_core, n_lev_adapt, n_lev_basis, bout_levels, core_nz_frac);
        }
        const Params& active_p = use_qat ? pq : p;

        std::vector<int> bpos(batch);
        for (int b = 0; b < batch; ++b) bpos[b] = pos_dist(rng);

        // Compute teacher logits + student forward/backward in parallel over batch
        Params gr_tot; gr_tot.alloc(cfg); gr_tot.zero();
        double batch_ce = 0.0;

        #pragma omp parallel
        {
            Params gr_loc; gr_loc.alloc(cfg); gr_loc.zero();
            double loc_ce = 0.0;
            fnd::SeqBuffers tbuf;
            #pragma omp for schedule(static)
            for (int b = 0; b < batch; ++b) {
                const int* win = tr.data() + bpos[b];
                teacher.forward(win, nullptr, cfg.S, tbuf, 0.0f, 0);
                loc_ce += forward_backward_window(cfg, active_p, win, tbuf.logits.data(), kd_alpha, kd_temp, true, gr_loc);
            }
            #pragma omp critical
            {
                gr_tot.add_from(gr_loc);
                batch_ce += loc_ce;
            }
        }
        batch_ce /= (double)batch;

        float inv_b = 1.0f / (float)batch;
        // Global gradient norm clip
        double g2 = (double)gr_tot.wts * gr_tot.wts;
        auto acc2 = [&](const std::vector<float>& v) { for (float x : v) g2 += (double)x * x; };
        acc2(gr_tot.g_att); acc2(gr_tot.g_mlp); acc2(gr_tot.bout);
        acc2(gr_tot.E_core); acc2(gr_tot.P_core);
        for (int g = 0; g < cfg.G; ++g) {
            acc2(gr_tot.Mq[g]); acc2(gr_tot.Mk[g]); acc2(gr_tot.Mv[g]); acc2(gr_tot.Mo[g]);
            acc2(gr_tot.Mup[g]); acc2(gr_tot.Mg[g]); acc2(gr_tot.Mdn[g]);
        }
        acc2(gr_tot.d_att); acc2(gr_tot.d_mlp); acc2(gr_tot.U[0]); acc2(gr_tot.V[0]);
        float gnorm = (float)std::sqrt(g2) * inv_b;
        float clip = (gnorm > 2.0f) ? (2.0f / gnorm) : 1.0f;
        float scale = inv_b * clip;

        float b1 = 0.9f, b2 = 0.999f;
        float bc1 = 1.0f / (1.0f - std::pow(b1, (float)step));
        float bc2 = 1.0f / (1.0f - std::pow(b2, (float)step));
        {
            float gw = gr_tot.wts * scale;
            m_wts = b1 * m_wts + (1.0f - b1) * gw;
            v_wts = b2 * v_wts + (1.0f - b2) * gw * gw;
            p.wts -= cur_lr * ((m_wts * bc1) / (std::sqrt(v_wts * bc2) + 1e-8f));
        }
        a_ga.step(p.g_att, gr_tot.g_att, cur_lr, 0.0f, b1, b2, bc1, bc2, scale);
        a_gm.step(p.g_mlp, gr_tot.g_mlp, cur_lr, 0.0f, b1, b2, bc1, bc2, scale);
        a_bout.step(p.bout, gr_tot.bout, cur_lr, 0.0f, b1, b2, bc1, bc2, scale);
        a_E.step(p.E_core, gr_tot.E_core, cur_lr, wd, b1, b2, bc1, bc2, scale);
        a_P.step(p.P_core, gr_tot.P_core, cur_lr, wd, b1, b2, bc1, bc2, scale);
        for (int g = 0; g < cfg.G; ++g) {
            a_Mq[g].step(p.Mq[g], gr_tot.Mq[g], cur_lr, wd, b1, b2, bc1, bc2, scale);
            a_Mk[g].step(p.Mk[g], gr_tot.Mk[g], cur_lr, wd, b1, b2, bc1, bc2, scale);
            a_Mv[g].step(p.Mv[g], gr_tot.Mv[g], cur_lr, wd, b1, b2, bc1, bc2, scale);
            a_Mo[g].step(p.Mo[g], gr_tot.Mo[g], cur_lr, wd, b1, b2, bc1, bc2, scale);
            a_Mup[g].step(p.Mup[g], gr_tot.Mup[g], cur_lr, wd, b1, b2, bc1, bc2, scale);
            a_Mg[g].step(p.Mg[g], gr_tot.Mg[g], cur_lr, wd, b1, b2, bc1, bc2, scale);
            a_Mdn[g].step(p.Mdn[g], gr_tot.Mdn[g], cur_lr, wd, b1, b2, bc1, bc2, scale);
        }
        a_da.step(p.d_att, gr_tot.d_att, cur_lr, 0.0f, b1, b2, bc1, bc2, scale);
        a_dm.step(p.d_mlp, gr_tot.d_mlp, cur_lr, 0.0f, b1, b2, bc1, bc2, scale);
        a_U0.step(p.U[0], gr_tot.U[0], cur_lr * 0.3f, 0.0f, b1, b2, bc1, bc2, scale);
        a_V0.step(p.V[0], gr_tot.V[0], cur_lr * 0.3f, 0.0f, b1, b2, bc1, bc2, scale);
        gram_schmidt_cols_inplace(p.U[0], cfg.d[0], cfg.r[0]);
        gram_schmidt_cols_inplace(p.V[0], cfg.m[0], cfg.rm[0]);

        if (step == 1 || step % 100 == 0 || step == steps) {
            double elapsed = std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count();
            std::cout << "step=" << step << "/" << steps << " ce=" << std::fixed << std::setprecision(4) << batch_ce
                      << " lr=" << std::scientific << std::setprecision(2) << cur_lr
                      << " gnorm=" << std::fixed << std::setprecision(2) << gnorm
                      << " qat=" << (use_qat ? 1 : 0)
                      << " elapsed=" << std::setprecision(1) << elapsed << "s ("
                      << (int)(elapsed * 1000.0 / step) << " ms/step)\n" << std::flush;
        }

        if (step % eval_every == 0 || step == steps || step == qat_start - 1) {
            auto art = quantize_and_pack(cfg, tok, p, pq, n_lev_emb, n_lev_core, n_lev_adapt, n_lev_basis, bout_levels, core_nz_frac);
            std::string tmp_path = out_path + ".tmp";
            FileInfo fi = art.save(tmp_path);
            CFrontArtifact reloaded;
            reloaded.load(tmp_path);
            NativeCFront nm;
            nm.load_from_artifact(reloaded);
            double eval8 = nm.eval_heldout(ev, 8);
            double eval32 = nm.eval_heldout(ev, 32);
            double total_ppb = (double)cfg.logical_params() / (double)fi.total_bytes;
            std::cout << "  [EVAL step=" << step << "] bytes=" << fi.total_bytes
                      << " (tok=" << fi.tok_bytes << " bout=" << fi.b_bout << " emb=" << fi.b_emb
                      << " core=" << fi.b_core << " adapt=" << fi.b_adapt << " basis=" << fi.b_basis << ")"
                      << " total_ppb=" << std::fixed << std::setprecision(2) << (total_ppb / 1e9) << "B"
                      << " q_eval8=" << std::setprecision(6) << eval8 << " q_eval32=" << eval32
                      << " payload_bpb=" << std::setprecision(3) << fi.payload_bits_per_byte << "\n" << std::flush;
            if (eval32 < best_eval32) {
                best_eval32 = eval32;
                std::rename(tmp_path.c_str(), out_path.c_str());
                std::cout << "  -> Saved new best to " << out_path
                          << " (q_eval32=" << std::setprecision(6) << eval32
                          << ", bytes=" << fi.total_bytes << ", total_ppb=" << std::setprecision(2) << (total_ppb / 1e9) << "B)\n" << std::flush;
            } else {
                std::remove(tmp_path.c_str());
            }
        }
    }
    return 0;
}
