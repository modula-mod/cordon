#include "c500k.hpp"
#include "../exp_foundation/foundation.hpp"
#include <chrono>

using namespace c500k;

struct Params {
    float wts = 1.0f;
    std::vector<float> g_att, g_mlp, bout;
    std::vector<float> E_core, P_core;
    std::vector<std::vector<float>> Mq, Mk, Mv, Mo, M1, M2;
    std::vector<float> d_att, d_mlp;
    std::vector<float> Ua, Ub, Uma, Umb;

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
        M1.assign(c.G, std::vector<float>((size_t)R * Rm, 0.0f));
        M2.assign(c.G, std::vector<float>((size_t)Rm * R, 0.0f));
        d_att.assign((size_t)c.L * R, 0.0f);
        d_mlp.assign((size_t)c.L * Rm, 0.0f);
        Ua.assign((size_t)c.D1 * c.R1, 0.0f);
        Ub.assign((size_t)c.D2 * c.R2, 0.0f);
        Uma.assign((size_t)c.M1 * c.Rm1, 0.0f);
        Umb.assign((size_t)c.M2 * c.Rm2, 0.0f);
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
            std::fill(M1[g].begin(), M1[g].end(), 0.0f);
            std::fill(M2[g].begin(), M2[g].end(), 0.0f);
        }
        std::fill(d_att.begin(), d_att.end(), 0.0f);
        std::fill(d_mlp.begin(), d_mlp.end(), 0.0f);
        std::fill(Ua.begin(), Ua.end(), 0.0f);
        std::fill(Ub.begin(), Ub.end(), 0.0f);
        std::fill(Uma.begin(), Uma.end(), 0.0f);
        std::fill(Umb.begin(), Umb.end(), 0.0f);
    }
};

struct AdamBuf {
    std::vector<float> m, v;
    void init(size_t n) { m.assign(n, 0.0f); v.assign(n, 0.0f); }
    void step(std::vector<float>& w, const std::vector<float>& g, float lr, float wd, float b1, float b2, float bc1, float bc2, float inv_scale) {
        const size_t n = w.size();
        for (size_t i = 0; i < n; ++i) {
            float gi = g[i] * inv_scale;
            m[i] = b1 * m[i] + (1.0f - b1) * gi;
            v[i] = b2 * v[i] + (1.0f - b2) * gi * gi;
            float mh = m[i] * bc1;
            float vh = v[i] * bc2;
            w[i] -= lr * (mh / (std::sqrt(vh) + 1e-8f) + wd * w[i]);
        }
    }
};

// Backward for Kronecker D -> R (vectorized over D2)
static void kron_bwd_DtoR(const float* __restrict X, const float* __restrict Ua, const float* __restrict Ub,
                          const float* __restrict dZ, float* __restrict dX,
                          float* __restrict dUa, float* __restrict dUb,
                          int T, int D1, int D2, int R1, int R2, bool add_dX) {
    const int D = D1 * D2, R = R1 * R2;
    std::vector<float> UbT((size_t)R2 * D2);
    for (int d2 = 0; d2 < D2; ++d2)
        for (int r2 = 0; r2 < R2; ++r2) UbT[(size_t)r2 * D2 + d2] = Ub[(size_t)d2 * R2 + r2];

    const int nt = omp_get_max_threads();
    std::vector<std::vector<float>> loc_dUa, loc_dUbT;
    if (dUa) loc_dUa.assign(nt, std::vector<float>((size_t)D1 * R1, 0.0f));
    if (dUb) loc_dUbT.assign(nt, std::vector<float>((size_t)R2 * D2, 0.0f));

    #pragma omp parallel for schedule(static) if(T * D >= 65536)
    for (int t = 0; t < T; ++t) {
        int tid = omp_get_thread_num();
        float dtmp_buf[4096], tmp_buf[4096];
        std::vector<float> dtmp_vec, tmp_vec;
        float* dtmp = ((size_t)D1 * R2 <= 4096) ? dtmp_buf : (dtmp_vec.resize((size_t)D1 * R2), dtmp_vec.data());
        std::memset(dtmp, 0, sizeof(float) * (size_t)D1 * R2);
        const float* xt = X + (size_t)t * D;
        const float* dzt = dZ + (size_t)t * R;
        for (int d1 = 0; d1 < D1; ++d1) {
            const float* uarow = Ua + (size_t)d1 * R1;
            float* dtrow = dtmp + (size_t)d1 * R2;
            for (int r1 = 0; r1 < R1; ++r1) {
                float u = uarow[r1];
                const float* dzrow = dzt + (size_t)r1 * R2;
                for (int r2 = 0; r2 < R2; ++r2) dtrow[r2] += u * dzrow[r2];
            }
        }
        if (dUa) {
            float* tmp = ((size_t)D1 * R2 <= 4096) ? tmp_buf : (tmp_vec.resize((size_t)D1 * R2), tmp_vec.data());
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
            float* du = loc_dUa[tid].data();
            for (int d1 = 0; d1 < D1; ++d1) {
                const float* trow = tmp + (size_t)d1 * R2;
                float* durow = du + (size_t)d1 * R1;
                for (int r1 = 0; r1 < R1; ++r1) {
                    const float* dzrow = dzt + (size_t)r1 * R2;
                    float s = 0.0f;
                    for (int r2 = 0; r2 < R2; ++r2) s += trow[r2] * dzrow[r2];
                    durow[r1] += s;
                }
            }
        }
        float* dxt = dX + (size_t)t * D;
        if (!add_dX) std::memset(dxt, 0, sizeof(float) * D);
        for (int d1 = 0; d1 < D1; ++d1) {
            const float* dtrow = dtmp + (size_t)d1 * R2;
            float* dxrow = dxt + (size_t)d1 * D2;
            for (int r2 = 0; r2 < R2; ++r2) {
                float dtv = dtrow[r2];
                const float* ubtr = UbT.data() + (size_t)r2 * D2;
                for (int d2 = 0; d2 < D2; ++d2) dxrow[d2] += dtv * ubtr[d2];
            }
        }
        if (dUb) {
            float* dut = loc_dUbT[tid].data();
            for (int d1 = 0; d1 < D1; ++d1) {
                const float* xrow = xt + (size_t)d1 * D2;
                const float* dtrow = dtmp + (size_t)d1 * R2;
                for (int r2 = 0; r2 < R2; ++r2) {
                    float dtv = dtrow[r2];
                    float* durow = dut + (size_t)r2 * D2;
                    for (int d2 = 0; d2 < D2; ++d2) durow[d2] += dtv * xrow[d2];
                }
            }
        }
    }
    if (dUa) for (int t = 0; t < nt; ++t) for (size_t i = 0; i < (size_t)D1 * R1; ++i) dUa[i] += loc_dUa[t][i];
    if (dUb) for (int t = 0; t < nt; ++t)
        for (int r2 = 0; r2 < R2; ++r2)
            for (int d2 = 0; d2 < D2; ++d2) dUb[(size_t)d2 * R2 + r2] += loc_dUbT[t][(size_t)r2 * D2 + d2];
}

// Backward for Kronecker R -> D (vectorized over D2)
static void kron_bwd_RtoD(const float* __restrict Z, const float* __restrict Ua, const float* __restrict Ub,
                          const float* __restrict dX, float* __restrict dZ,
                          float* __restrict dUa, float* __restrict dUb,
                          int T, int D1, int D2, int R1, int R2, bool add_dZ) {
    const int D = D1 * D2, R = R1 * R2;
    std::vector<float> UbT((size_t)R2 * D2);
    for (int d2 = 0; d2 < D2; ++d2)
        for (int r2 = 0; r2 < R2; ++r2) UbT[(size_t)r2 * D2 + d2] = Ub[(size_t)d2 * R2 + r2];

    const int nt = omp_get_max_threads();
    std::vector<std::vector<float>> loc_dUa, loc_dUbT;
    if (dUa) loc_dUa.assign(nt, std::vector<float>((size_t)D1 * R1, 0.0f));
    if (dUb) loc_dUbT.assign(nt, std::vector<float>((size_t)R2 * D2, 0.0f));

    #pragma omp parallel for schedule(static) if(T * D >= 65536)
    for (int t = 0; t < T; ++t) {
        int tid = omp_get_thread_num();
        float dtmp_buf[4096], tmp_buf[4096];
        std::vector<float> dtmp_vec, tmp_vec;
        float* dtmp = ((size_t)D1 * R2 <= 4096) ? dtmp_buf : (dtmp_vec.resize((size_t)D1 * R2), dtmp_vec.data());
        const float* dxt = dX + (size_t)t * D;
        const float* zt = Z + (size_t)t * R;
        for (int d1 = 0; d1 < D1; ++d1) {
            const float* dxrow = dxt + (size_t)d1 * D2;
            float* dtrow = dtmp + (size_t)d1 * R2;
            for (int r2 = 0; r2 < R2; ++r2) {
                const float* ubtr = UbT.data() + (size_t)r2 * D2;
                float s = 0.0f;
                for (int d2 = 0; d2 < D2; ++d2) s += dxrow[d2] * ubtr[d2];
                dtrow[r2] = s;
            }
        }
        float* dzt = dZ + (size_t)t * R;
        if (!add_dZ) std::memset(dzt, 0, sizeof(float) * R);
        for (int d1 = 0; d1 < D1; ++d1) {
            const float* uarow = Ua + (size_t)d1 * R1;
            const float* dtrow = dtmp + (size_t)d1 * R2;
            for (int r1 = 0; r1 < R1; ++r1) {
                float u = uarow[r1];
                float* dzrow = dzt + (size_t)r1 * R2;
                for (int r2 = 0; r2 < R2; ++r2) dzrow[r2] += u * dtrow[r2];
            }
        }
        if (dUa) {
            float* du = loc_dUa[tid].data();
            for (int d1 = 0; d1 < D1; ++d1) {
                const float* dtrow = dtmp + (size_t)d1 * R2;
                float* durow = du + (size_t)d1 * R1;
                for (int r1 = 0; r1 < R1; ++r1) {
                    const float* zrow = zt + (size_t)r1 * R2;
                    float s = 0.0f;
                    for (int r2 = 0; r2 < R2; ++r2) s += dtrow[r2] * zrow[r2];
                    durow[r1] += s;
                }
            }
        }
        if (dUb) {
            float* tmp = ((size_t)D1 * R2 <= 4096) ? tmp_buf : (tmp_vec.resize((size_t)D1 * R2), tmp_vec.data());
            std::memset(tmp, 0, sizeof(float) * (size_t)D1 * R2);
            for (int d1 = 0; d1 < D1; ++d1) {
                const float* uarow = Ua + (size_t)d1 * R1;
                float* trow = tmp + (size_t)d1 * R2;
                for (int r1 = 0; r1 < R1; ++r1) {
                    float u = uarow[r1];
                    const float* zrow = zt + (size_t)r1 * R2;
                    for (int r2 = 0; r2 < R2; ++r2) trow[r2] += u * zrow[r2];
                }
            }
            float* dut = loc_dUbT[tid].data();
            for (int d1 = 0; d1 < D1; ++d1) {
                const float* dxrow = dxt + (size_t)d1 * D2;
                const float* trow = tmp + (size_t)d1 * R2;
                for (int r2 = 0; r2 < R2; ++r2) {
                    float tv = trow[r2];
                    float* durow = dut + (size_t)r2 * D2;
                    for (int d2 = 0; d2 < D2; ++d2) durow[d2] += tv * dxrow[d2];
                }
            }
        }
    }
    if (dUa) for (int t = 0; t < nt; ++t) for (size_t i = 0; i < (size_t)D1 * R1; ++i) dUa[i] += loc_dUa[t][i];
    if (dUb) for (int t = 0; t < nt; ++t)
        for (int r2 = 0; r2 < R2; ++r2)
            for (int d2 = 0; d2 < D2; ++d2) dUb[(size_t)d2 * R2 + r2] += loc_dUbT[t][(size_t)r2 * D2 + d2];
}

static void ln_unit_fwd_stats(const float* in, float* out, float* inv_std, int T, int D) {
    const float invD = 1.0f / (float)D;
    #pragma omp parallel for schedule(static) if(T * D >= 65536)
    for (int t = 0; t < T; ++t) {
        const float* ir = in + (size_t)t * D;
        float* orow = out + (size_t)t * D;
        float m = 0.0f; for (int j = 0; j < D; ++j) m += ir[j]; m *= invD;
        float va = 0.0f; for (int j = 0; j < D; ++j) { float d = ir[j] - m; va += d * d; }
        float inv = 1.0f / std::sqrt(va * invD + 1e-5f);
        inv_std[t] = inv;
        for (int j = 0; j < D; ++j) orow[j] = (ir[j] - m) * inv;
    }
}

static void ln_unit_bwd(const float* h, const float* inv_std, const float* dh, float* dx, int T, int D, bool add) {
    const float invD = 1.0f / (float)D;
    #pragma omp parallel for schedule(static) if(T * D >= 65536)
    for (int t = 0; t < T; ++t) {
        const float* hr = h + (size_t)t * D;
        const float* dhr = dh + (size_t)t * D;
        float* dxr = dx + (size_t)t * D;
        float s1 = 0.0f, s2 = 0.0f;
        for (int j = 0; j < D; ++j) { s1 += dhr[j]; s2 += dhr[j] * hr[j]; }
        s1 *= invD; s2 *= invD;
        float inv = inv_std[t];
        if (add) {
            for (int j = 0; j < D; ++j) dxr[j] += (dhr[j] - s1 - hr[j] * s2) * inv;
        } else {
            for (int j = 0; j < D; ++j) dxr[j] = (dhr[j] - s1 - hr[j] * s2) * inv;
        }
    }
}

struct LayerCache {
    std::vector<float> h1, inv1, z_h1, z_q, z_k, z_v;
    std::vector<float> qr, kr, krg, vr, P, attr, attrg, z_att_raw, z_att, z_o_pre;
    std::vector<float> h2, inv2, z_h2, z_m_raw, z_m, act, z_m2, z_mlp_pre;
};

static double forward_backward_window(const ArchConfig& cfg, const Params& w,
                                      const std::vector<float>& sin_pos,
                                      const int* win, const float* teacher_logits,
                                      float kd_alpha, float kd_temp, bool train_basis,
                                      Params& gr) {
    const int T = cfg.S, D = cfg.D(), H = cfg.H(), HD = cfg.HD(), MLP = cfg.MLP(), V = cfg.V;
    const int R = cfg.R(), Rm = cfg.Rm(), R1 = cfg.R1, R2 = cfg.R2;

    std::vector<float> Gb((size_t)R2 * R2, 0.0f);
    matmul_tn_add(w.Ub.data(), w.Ub.data(), Gb.data(), cfg.D2, R2, R2);

    std::vector<float> z_ep((size_t)T * R);
    for (int t = 0; t < T; ++t)
        for (int r = 0; r < R; ++r)
            z_ep[(size_t)t * R + r] = w.E_core[(size_t)win[t] * R + r] + w.P_core[(size_t)t * R + r];

    std::vector<float> x((size_t)T * D), x1((size_t)T * D);
    kron_fwd_RtoD(z_ep.data(), w.Ua.data(), w.Ub.data(), x.data(), T, cfg.D1, cfg.D2, R1, R2, false);
    for (size_t i = 0; i < x.size(); ++i) x[i] += sin_pos[i];

    std::vector<LayerCache> lc(cfg.L);
    const float att_sc = 1.0f / std::sqrt((float)HD);

    for (int l = 0; l < cfg.L; ++l) {
        int g = cfg.group_of(l);
        auto& c = lc[l];
        c.h1.resize((size_t)T * D); c.inv1.resize(T);
        ln_unit_fwd_stats(x.data(), c.h1.data(), c.inv1.data(), T, D);
        c.z_h1.resize((size_t)T * R);
        kron_fwd_DtoR(c.h1.data(), w.Ua.data(), w.Ub.data(), c.z_h1.data(), T, cfg.D1, cfg.D2, R1, R2);
        c.z_q.resize((size_t)T * R); c.z_k.resize((size_t)T * R); c.z_v.resize((size_t)T * R);
        matmul_nn(c.z_h1.data(), w.Mq[g].data(), c.z_q.data(), T, R, R, false);
        matmul_nn(c.z_h1.data(), w.Mk[g].data(), c.z_k.data(), T, R, R, false);
        matmul_nn(c.z_h1.data(), w.Mv[g].data(), c.z_v.data(), T, R, R, false);

        c.qr.resize((size_t)T * H * R2); c.kr.resize((size_t)T * H * R2);
        c.krg.resize((size_t)T * H * R2); c.vr.resize((size_t)T * H * R2);
        for (int t = 0; t < T; ++t) {
            matmul_nn(w.Ua.data(), c.z_q.data() + (size_t)t * R, c.qr.data() + (size_t)t * H * R2, H, R1, R2, false);
            matmul_nn(w.Ua.data(), c.z_k.data() + (size_t)t * R, c.kr.data() + (size_t)t * H * R2, H, R1, R2, false);
            matmul_nn(w.Ua.data(), c.z_v.data() + (size_t)t * R, c.vr.data() + (size_t)t * H * R2, H, R1, R2, false);
            matmul_nn(c.kr.data() + (size_t)t * H * R2, Gb.data(), c.krg.data() + (size_t)t * H * R2, H, R2, R2, false);
        }

        c.P.assign((size_t)H * T * T, 0.0f);
        c.attr.assign((size_t)T * H * R2, 0.0f);
        #pragma omp parallel for schedule(static)
        for (int hd = 0; hd < H; ++hd) {
            float* Ph = c.P.data() + (size_t)hd * T * T;
            for (int t = 0; t < T; ++t) {
                const float* qt = c.qr.data() + ((size_t)t * H + hd) * R2;
                float* pt = Ph + (size_t)t * T;
                float mx = -1e30f;
                for (int s = 0; s <= t; ++s) {
                    const float* ks = c.krg.data() + ((size_t)s * H + hd) * R2;
                    float dot = 0.0f; for (int r2 = 0; r2 < R2; ++r2) dot += qt[r2] * ks[r2];
                    pt[s] = dot * att_sc; if (pt[s] > mx) mx = pt[s];
                }
                float sm = 0.0f;
                for (int s = 0; s <= t; ++s) { pt[s] = std::exp(pt[s] - mx); sm += pt[s]; }
                float inv_s = 1.0f / sm;
                float* ao = c.attr.data() + ((size_t)t * H + hd) * R2;
                for (int s = 0; s <= t; ++s) {
                    pt[s] *= inv_s;
                    const float* vs = c.vr.data() + ((size_t)s * H + hd) * R2;
                    for (int r2 = 0; r2 < R2; ++r2) ao[r2] += pt[s] * vs[r2];
                }
            }
        }

        c.attrg.resize((size_t)T * H * R2);
        c.z_att_raw.assign((size_t)T * R, 0.0f);
        for (int t = 0; t < T; ++t) {
            matmul_nn(c.attr.data() + (size_t)t * H * R2, Gb.data(), c.attrg.data() + (size_t)t * H * R2, H, R2, R2, false);
            matmul_tn_add(w.Ua.data(), c.attrg.data() + (size_t)t * H * R2, c.z_att_raw.data() + (size_t)t * R, H, R1, R2);
        }

        c.z_att.resize((size_t)T * R);
        const float* dal = w.d_att.data() + (size_t)l * R;
        for (int t = 0; t < T; ++t)
            for (int r = 0; r < R; ++r)
                c.z_att[(size_t)t * R + r] = c.z_att_raw[(size_t)t * R + r] * (1.0f + dal[r]);

        c.z_o_pre.resize((size_t)T * R);
        matmul_nn(c.z_att.data(), w.Mo[g].data(), c.z_o_pre.data(), T, R, R, false);
        std::vector<float> z_o((size_t)T * R);
        float ga = w.g_att[l];
        for (size_t i = 0; i < z_o.size(); ++i) z_o[i] = c.z_o_pre[i] * ga;
        x1 = x;
        kron_fwd_RtoD(z_o.data(), w.Ua.data(), w.Ub.data(), x1.data(), T, cfg.D1, cfg.D2, R1, R2, true);

        // MLP
        c.h2.resize((size_t)T * D); c.inv2.resize(T);
        ln_unit_fwd_stats(x1.data(), c.h2.data(), c.inv2.data(), T, D);
        c.z_h2.resize((size_t)T * R);
        kron_fwd_DtoR(c.h2.data(), w.Ua.data(), w.Ub.data(), c.z_h2.data(), T, cfg.D1, cfg.D2, R1, R2);
        c.z_m_raw.resize((size_t)T * Rm);
        matmul_nn(c.z_h2.data(), w.M1[g].data(), c.z_m_raw.data(), T, R, Rm, false);
        c.z_m.resize((size_t)T * Rm);
        const float* dml = w.d_mlp.data() + (size_t)l * Rm;
        for (int t = 0; t < T; ++t)
            for (int r = 0; r < Rm; ++r)
                c.z_m[(size_t)t * Rm + r] = c.z_m_raw[(size_t)t * Rm + r] * (1.0f + dml[r]);

        c.act.resize((size_t)T * MLP);
        kron_fwd_RtoD(c.z_m.data(), w.Uma.data(), w.Umb.data(), c.act.data(), T, cfg.M1, cfg.M2, cfg.Rm1, cfg.Rm2, false);
        for (size_t i = 0; i < c.act.size(); ++i) if (c.act[i] < 0.0f) c.act[i] = 0.0f;

        c.z_m2.resize((size_t)T * Rm);
        kron_fwd_DtoR(c.act.data(), w.Uma.data(), w.Umb.data(), c.z_m2.data(), T, cfg.M1, cfg.M2, cfg.Rm1, cfg.Rm2);
        c.z_mlp_pre.resize((size_t)T * R);
        matmul_nn(c.z_m2.data(), w.M2[g].data(), c.z_mlp_pre.data(), T, Rm, R, false);
        std::vector<float> z_mo((size_t)T * R);
        float gm = w.g_mlp[l];
        for (size_t i = 0; i < z_mo.size(); ++i) z_mo[i] = c.z_mlp_pre[i] * gm;
        x = x1;
        kron_fwd_RtoD(z_mo.data(), w.Ua.data(), w.Ub.data(), x.data(), T, cfg.D1, cfg.D2, R1, R2, true);
    }

    // Final LN + logits
    std::vector<float> h_fin((size_t)T * D), inv_fin(T), z_fin((size_t)T * R);
    ln_unit_fwd_stats(x.data(), h_fin.data(), inv_fin.data(), T, D);
    kron_fwd_DtoR(h_fin.data(), w.Ua.data(), w.Ub.data(), z_fin.data(), T, cfg.D1, cfg.D2, R1, R2);
    std::vector<float> raw_lg((size_t)T * V);
    matmul_nt(z_fin.data(), w.E_core.data(), raw_lg.data(), T, R, V, false);

    double ce_loss = 0.0;
    std::vector<float> dlogits((size_t)T * V, 0.0f);
    const float invT = 1.0f / (float)T;
    for (int t = 0; t < T; ++t) {
        const float* rl = raw_lg.data() + (size_t)t * V;
        float* dl = dlogits.data() + (size_t)t * V;
        std::vector<float> lg(V), pr(V);
        float mx = -1e30f;
        for (int j = 0; j < V; ++j) { lg[j] = rl[j] * w.wts + w.bout[j]; if (lg[j] > mx) mx = lg[j]; }
        float sm = 0.0f;
        for (int j = 0; j < V; ++j) { pr[j] = std::exp(lg[j] - mx); sm += pr[j]; }
        float inv_s = 1.0f / sm;
        for (int j = 0; j < V; ++j) pr[j] *= inv_s;

        int tgt = win[t + 1];
        ce_loss += -std::log((double)pr[tgt] + 1e-9);
        float ce_w = (teacher_logits != nullptr) ? (1.0f - kd_alpha) : 1.0f;
        for (int j = 0; j < V; ++j) dl[j] = (pr[j] - (j == tgt ? 1.0f : 0.0f)) * ce_w * invT;

        if (teacher_logits != nullptr && kd_alpha > 0.0f) {
            const float* tl = teacher_logits + (size_t)t * V;
            float inv_kt = 1.0f / kd_temp;
            float mxt = -1e30f, mxs = -1e30f;
            for (int j = 0; j < V; ++j) {
                float vt = tl[j] * inv_kt, vs = lg[j] * inv_kt;
                if (vt > mxt) mxt = vt;
                if (vs > mxs) mxs = vs;
            }
            float smt = 0.0f, sms = 0.0f;
            std::vector<float> pt(V), ps(V);
            for (int j = 0; j < V; ++j) {
                pt[j] = std::exp(tl[j] * inv_kt - mxt); smt += pt[j];
                ps[j] = std::exp(lg[j] * inv_kt - mxs); sms += ps[j];
            }
            float kd_sc = kd_alpha * kd_temp * invT;
            for (int j = 0; j < V; ++j) dl[j] += (ps[j] / sms - pt[j] / smt) * kd_sc;
        }
        for (int j = 0; j < V; ++j) {
            gr.bout[j] += dl[j];
            gr.wts += dl[j] * rl[j];
            dl[j] *= w.wts; // now d(raw_lg)
        }
    }

    // Backprop final head: raw_lg = z_fin @ E_core^T
    std::vector<float> dz_fin((size_t)T * R, 0.0f);
    matmul_nn(dlogits.data(), w.E_core.data(), dz_fin.data(), T, V, R, false);
    matmul_tn_add(dlogits.data(), z_fin.data(), gr.E_core.data(), T, V, R);

    std::vector<float> dh((size_t)T * D), dx((size_t)T * D);
    float* pUa = train_basis ? gr.Ua.data() : nullptr;
    float* pUb = train_basis ? gr.Ub.data() : nullptr;
    float* pUma = train_basis ? gr.Uma.data() : nullptr;
    float* pUmb = train_basis ? gr.Umb.data() : nullptr;

    kron_bwd_DtoR(h_fin.data(), w.Ua.data(), w.Ub.data(), dz_fin.data(), dh.data(), pUa, pUb, T, cfg.D1, cfg.D2, R1, R2, false);
    ln_unit_bwd(h_fin.data(), inv_fin.data(), dh.data(), dx.data(), T, D, false);

    std::vector<float> dGb((size_t)R2 * R2, 0.0f);

    for (int l = cfg.L - 1; l >= 0; --l) {
        int g = cfg.group_of(l);
        const auto& c = lc[l];

        // --- MLP backward ---
        // x = x1 + kron_RtoD(g_mlp[l] * z_mlp_pre)
        std::vector<float> z_mo((size_t)T * R), dz_mo((size_t)T * R);
        float gm = w.g_mlp[l];
        for (size_t i = 0; i < z_mo.size(); ++i) z_mo[i] = c.z_mlp_pre[i] * gm;
        kron_bwd_RtoD(z_mo.data(), w.Ua.data(), w.Ub.data(), dx.data(), dz_mo.data(), pUa, pUb, T, cfg.D1, cfg.D2, R1, R2, false);
        float dgm = 0.0f;
        std::vector<float> dz_mlp_pre((size_t)T * R);
        for (size_t i = 0; i < dz_mo.size(); ++i) { dgm += dz_mo[i] * c.z_mlp_pre[i]; dz_mlp_pre[i] = dz_mo[i] * gm; }
        gr.g_mlp[l] += dgm;

        // z_mlp_pre = z_m2 @ M2[g]
        std::vector<float> dz_m2((size_t)T * Rm);
        matmul_nt(dz_mlp_pre.data(), w.M2[g].data(), dz_m2.data(), T, R, Rm, false);
        matmul_tn_add(c.z_m2.data(), dz_mlp_pre.data(), gr.M2[g].data(), T, Rm, R);

        // z_m2 = kron_DtoR(act, Uma, Umb)
        std::vector<float> dact((size_t)T * MLP);
        kron_bwd_DtoR(c.act.data(), w.Uma.data(), w.Umb.data(), dz_m2.data(), dact.data(), pUma, pUmb, T, cfg.M1, cfg.M2, cfg.Rm1, cfg.Rm2, false);
        for (size_t i = 0; i < dact.size(); ++i) if (c.act[i] <= 0.0f) dact[i] = 0.0f;

        // pre = kron_RtoD(z_m, Uma, Umb)
        std::vector<float> dz_m((size_t)T * Rm);
        kron_bwd_RtoD(c.z_m.data(), w.Uma.data(), w.Umb.data(), dact.data(), dz_m.data(), pUma, pUmb, T, cfg.M1, cfg.M2, cfg.Rm1, cfg.Rm2, false);

        // z_m = z_m_raw * (1 + d_mlp[l])
        std::vector<float> dz_m_raw((size_t)T * Rm);
        const float* dml = w.d_mlp.data() + (size_t)l * Rm;
        float* gdml = gr.d_mlp.data() + (size_t)l * Rm;
        for (int t = 0; t < T; ++t) {
            for (int r = 0; r < Rm; ++r) {
                float dzv = dz_m[(size_t)t * Rm + r];
                gdml[r] += dzv * c.z_m_raw[(size_t)t * Rm + r];
                dz_m_raw[(size_t)t * Rm + r] = dzv * (1.0f + dml[r]);
            }
        }

        // z_m_raw = z_h2 @ M1[g]
        std::vector<float> dz_h2((size_t)T * R);
        matmul_nt(dz_m_raw.data(), w.M1[g].data(), dz_h2.data(), T, Rm, R, false);
        matmul_tn_add(c.z_h2.data(), dz_m_raw.data(), gr.M1[g].data(), T, R, Rm);

        kron_bwd_DtoR(c.h2.data(), w.Ua.data(), w.Ub.data(), dz_h2.data(), dh.data(), pUa, pUb, T, cfg.D1, cfg.D2, R1, R2, false);
        ln_unit_bwd(c.h2.data(), c.inv2.data(), dh.data(), dx.data(), T, D, true); // add into dx (residual x1)

        // --- Attention backward ---
        std::vector<float> z_o((size_t)T * R), dz_o((size_t)T * R);
        float ga = w.g_att[l];
        for (size_t i = 0; i < z_o.size(); ++i) z_o[i] = c.z_o_pre[i] * ga;
        kron_bwd_RtoD(z_o.data(), w.Ua.data(), w.Ub.data(), dx.data(), dz_o.data(), pUa, pUb, T, cfg.D1, cfg.D2, R1, R2, false);
        float dga = 0.0f;
        std::vector<float> dz_o_pre((size_t)T * R);
        for (size_t i = 0; i < dz_o.size(); ++i) { dga += dz_o[i] * c.z_o_pre[i]; dz_o_pre[i] = dz_o[i] * ga; }
        gr.g_att[l] += dga;

        // z_o_pre = z_att @ Mo[g]
        std::vector<float> dz_att((size_t)T * R);
        matmul_nt(dz_o_pre.data(), w.Mo[g].data(), dz_att.data(), T, R, R, false);
        matmul_tn_add(c.z_att.data(), dz_o_pre.data(), gr.Mo[g].data(), T, R, R);

        // z_att = z_att_raw * (1 + d_att[l])
        std::vector<float> dz_att_raw((size_t)T * R);
        const float* dal = w.d_att.data() + (size_t)l * R;
        float* gdal = gr.d_att.data() + (size_t)l * R;
        for (int t = 0; t < T; ++t) {
            for (int r = 0; r < R; ++r) {
                float dzv = dz_att[(size_t)t * R + r];
                gdal[r] += dzv * c.z_att_raw[(size_t)t * R + r];
                dz_att_raw[(size_t)t * R + r] = dzv * (1.0f + dal[r]);
            }
        }

        // z_att_raw[t] = Ua^T @ attrg[t], attrg[t] = attr[t] @ Gb
        std::vector<float> dattrg((size_t)T * H * R2), dattr((size_t)T * H * R2);
        for (int t = 0; t < T; ++t) {
            const float* dzr = dz_att_raw.data() + (size_t)t * R;
            float* dag = dattrg.data() + (size_t)t * H * R2;
            matmul_nn(w.Ua.data(), dzr, dag, H, R1, R2, false);
            if (train_basis) {
                // dUa[hd, r1] += sum_r2 attrg[t, hd, r2] * dzr[r1, r2]
                matmul_nt(c.attrg.data() + (size_t)t * H * R2, dzr, gr.Ua.data(), H, R2, R1, true);
                matmul_tn_add(c.attr.data() + (size_t)t * H * R2, dag, dGb.data(), H, R2, R2);
            }
            matmul_nt(dag, Gb.data(), dattr.data() + (size_t)t * H * R2, H, R2, R2, false);
        }

        // Attention backward per head
        std::vector<float> dqr((size_t)T * H * R2, 0.0f), dkrg((size_t)T * H * R2, 0.0f), dvr((size_t)T * H * R2, 0.0f);
        #pragma omp parallel for schedule(static)
        for (int hd = 0; hd < H; ++hd) {
            const float* Ph = c.P.data() + (size_t)hd * T * T;
            for (int t = 0; t < T; ++t) {
                const float* da = dattr.data() + ((size_t)t * H + hd) * R2;
                const float* pt = Ph + (size_t)t * T;
                float dP[256];
                float dot_t = 0.0f;
                for (int s = 0; s <= t; ++s) {
                    const float* vs = c.vr.data() + ((size_t)s * H + hd) * R2;
                    float* dvs = dvr.data() + ((size_t)s * H + hd) * R2;
                    float dp = 0.0f;
                    for (int r2 = 0; r2 < R2; ++r2) {
                        dp += da[r2] * vs[r2];
                        dvs[r2] += pt[s] * da[r2];
                    }
                    dP[s] = dp;
                    dot_t += pt[s] * dp;
                }
                const float* qt = c.qr.data() + ((size_t)t * H + hd) * R2;
                float* dqt = dqr.data() + ((size_t)t * H + hd) * R2;
                for (int s = 0; s <= t; ++s) {
                    float dsc = pt[s] * (dP[s] - dot_t) * att_sc;
                    const float* ks = c.krg.data() + ((size_t)s * H + hd) * R2;
                    float* dks = dkrg.data() + ((size_t)s * H + hd) * R2;
                    for (int r2 = 0; r2 < R2; ++r2) {
                        dqt[r2] += dsc * ks[r2];
                        dks[r2] += dsc * qt[r2];
                    }
                }
            }
        }

        // krg = kr @ Gb; qr = Ua @ z_q; kr = Ua @ z_k; vr = Ua @ z_v
        std::vector<float> dkr((size_t)T * H * R2);
        std::vector<float> dz_q((size_t)T * R, 0.0f), dz_k((size_t)T * R, 0.0f), dz_v((size_t)T * R, 0.0f);
        for (int t = 0; t < T; ++t) {
            const float* dkg = dkrg.data() + (size_t)t * H * R2;
            float* dkt = dkr.data() + (size_t)t * H * R2;
            matmul_nt(dkg, Gb.data(), dkt, H, R2, R2, false);
            if (train_basis) matmul_tn_add(c.kr.data() + (size_t)t * H * R2, dkg, dGb.data(), H, R2, R2);

            const float* dqt = dqr.data() + (size_t)t * H * R2;
            const float* dvt = dvr.data() + (size_t)t * H * R2;
            matmul_tn_add(w.Ua.data(), dqt, dz_q.data() + (size_t)t * R, H, R1, R2);
            matmul_tn_add(w.Ua.data(), dkt, dz_k.data() + (size_t)t * R, H, R1, R2);
            matmul_tn_add(w.Ua.data(), dvt, dz_v.data() + (size_t)t * R, H, R1, R2);
            if (train_basis) {
                matmul_nt(dqt, c.z_q.data() + (size_t)t * R, gr.Ua.data(), H, R2, R1, true);
                matmul_nt(dkt, c.z_k.data() + (size_t)t * R, gr.Ua.data(), H, R2, R1, true);
                matmul_nt(dvt, c.z_v.data() + (size_t)t * R, gr.Ua.data(), H, R2, R1, true);
            }
        }

        // z_q, z_k, z_v = z_h1 @ Mq, Mk, Mv
        std::vector<float> dz_h1((size_t)T * R, 0.0f);
        matmul_nt(dz_q.data(), w.Mq[g].data(), dz_h1.data(), T, R, R, true);
        matmul_nt(dz_k.data(), w.Mk[g].data(), dz_h1.data(), T, R, R, true);
        matmul_nt(dz_v.data(), w.Mv[g].data(), dz_h1.data(), T, R, R, true);
        matmul_tn_add(c.z_h1.data(), dz_q.data(), gr.Mq[g].data(), T, R, R);
        matmul_tn_add(c.z_h1.data(), dz_k.data(), gr.Mk[g].data(), T, R, R);
        matmul_tn_add(c.z_h1.data(), dz_v.data(), gr.Mv[g].data(), T, R, R);

        kron_bwd_DtoR(c.h1.data(), w.Ua.data(), w.Ub.data(), dz_h1.data(), dh.data(), pUa, pUb, T, cfg.D1, cfg.D2, R1, R2, false);
        ln_unit_bwd(c.h1.data(), c.inv1.data(), dh.data(), dx.data(), T, D, true);
    }

    // Gb = Ub^T @ Ub => dUb += Ub @ (dGb + dGb^T)
    if (train_basis) {
        std::vector<float> sym_dGb((size_t)R2 * R2);
        for (int i = 0; i < R2; ++i)
            for (int j = 0; j < R2; ++j)
                sym_dGb[(size_t)i * R2 + j] = dGb[(size_t)i * R2 + j] + dGb[(size_t)j * R2 + i];
        matmul_nn(w.Ub.data(), sym_dGb.data(), gr.Ub.data(), cfg.D2, R2, R2, true);
    }

    // Input embedding backward
    std::vector<float> dz_ep((size_t)T * R);
    kron_bwd_RtoD(z_ep.data(), w.Ua.data(), w.Ub.data(), dx.data(), dz_ep.data(), pUa, pUb, T, cfg.D1, cfg.D2, R1, R2, false);
    for (int t = 0; t < T; ++t) {
        const float* dz = dz_ep.data() + (size_t)t * R;
        float* ge = gr.E_core.data() + (size_t)win[t] * R;
        float* gp = gr.P_core.data() + (size_t)t * R;
        for (int r = 0; r < R; ++r) { ge[r] += dz[r]; gp[r] += dz[r]; }
    }
    return ce_loss / (double)T;
}

static C500KArtifact quantize_and_pack(const ArchConfig& cfg, const Tokenizer& tok, const Params& p,
                                       int n_lev_emb, int n_lev_core, int n_lev_adapt, int n_lev_basis, int bout_levels,
                                       float core_nz_frac, Params* pq_out = nullptr) {
    C500KArtifact a;
    a.cfg = cfg;
    a.tok = tok;
    a.n_lev_emb = (uint8_t)n_lev_emb;
    a.n_lev_core = (uint8_t)n_lev_core;
    a.n_lev_adapt = (uint8_t)n_lev_adapt;
    a.n_lev_basis = (uint8_t)n_lev_basis;
    a.bout_levels = (uint8_t)bout_levels;
    a.wts = round_f16(p.wts);
    a.g_att.resize(cfg.L); a.g_mlp.resize(cfg.L);
    for (int l = 0; l < cfg.L; ++l) { a.g_att[l] = round_f16(p.g_att[l]); a.g_mlp[l] = round_f16(p.g_mlp[l]); }

    Params tmp;
    Params& pq = pq_out ? *pq_out : tmp;
    pq.alloc(cfg);
    pq.wts = a.wts; pq.g_att = a.g_att; pq.g_mlp = a.g_mlp;

    quantize_sym(p.bout, bout_levels, a.s_bout, a.q_bout, pq.bout);
    quantize_sym(p.E_core, n_lev_emb, a.s_E, a.q_E, pq.E_core);
    quantize_sym(p.P_core, n_lev_emb, a.s_P, a.q_P, pq.P_core);

    a.s_Mq.resize(cfg.G); a.s_Mk.resize(cfg.G); a.s_Mv.resize(cfg.G);
    a.s_Mo.resize(cfg.G); a.s_M1.resize(cfg.G); a.s_M2.resize(cfg.G);
    a.q_Mq.resize(cfg.G); a.q_Mk.resize(cfg.G); a.q_Mv.resize(cfg.G);
    a.q_Mo.resize(cfg.G); a.q_M1.resize(cfg.G); a.q_M2.resize(cfg.G);
    for (int g = 0; g < cfg.G; ++g) {
        quantize_sym(p.Mq[g], n_lev_core, a.s_Mq[g], a.q_Mq[g], pq.Mq[g], 0.7f, core_nz_frac);
        quantize_sym(p.Mk[g], n_lev_core, a.s_Mk[g], a.q_Mk[g], pq.Mk[g], 0.7f, core_nz_frac);
        quantize_sym(p.Mv[g], n_lev_core, a.s_Mv[g], a.q_Mv[g], pq.Mv[g], 0.7f, core_nz_frac);
        quantize_sym(p.Mo[g], n_lev_core, a.s_Mo[g], a.q_Mo[g], pq.Mo[g], 0.7f, core_nz_frac);
        quantize_sym(p.M1[g], n_lev_core, a.s_M1[g], a.q_M1[g], pq.M1[g], 0.7f, core_nz_frac);
        quantize_sym(p.M2[g], n_lev_core, a.s_M2[g], a.q_M2[g], pq.M2[g], 0.7f, core_nz_frac);
    }
    quantize_sym(p.d_att, n_lev_adapt, a.s_da, a.q_da, pq.d_att);
    quantize_sym(p.d_mlp, n_lev_adapt, a.s_dm, a.q_dm, pq.d_mlp);
    quantize_sym(p.Ua, n_lev_basis, a.s_Ua, a.q_Ua, pq.Ua);
    quantize_sym(p.Ub, n_lev_basis, a.s_Ub, a.q_Ub, pq.Ub);
    quantize_sym(p.Uma, n_lev_basis, a.s_Uma, a.q_Uma, pq.Uma);
    quantize_sym(p.Umb, n_lev_basis, a.s_Umb, a.q_Umb, pq.Umb);
    return a;
}

static double eval_fp32_params(const ArchConfig& cfg, const Tokenizer& tok, const Params& p, const std::vector<int>& ev, int n_windows) {
    NativeC500K nm;
    nm.cfg = cfg; nm.tok = tok; nm.wts = p.wts;
    nm.g_att = p.g_att; nm.g_mlp = p.g_mlp; nm.bout = p.bout;
    nm.E_core = p.E_core; nm.P_core = p.P_core;
    nm.Mq = p.Mq; nm.Mk = p.Mk; nm.Mv = p.Mv; nm.Mo = p.Mo; nm.M1 = p.M1; nm.M2 = p.M2;
    nm.d_att = p.d_att; nm.d_mlp = p.d_mlp;
    nm.Ua = p.Ua; nm.Ub = p.Ub; nm.Uma = p.Uma; nm.Umb = p.Umb;
    nm.compute_gb();
    nm.sin_pos.resize((size_t)cfg.S * cfg.D());
    fill_sinusoidal_pos(nm.sin_pos.data(), cfg.S, cfg.D(), 0.05f);
    return nm.eval_heldout(ev, n_windows);
}

static void run_grad_check() {
    ArchConfig c;
    c.V = 16; c.L = 2; c.D1 = 4; c.D2 = 8; c.M1 = 8; c.M2 = 8; c.S = 6;
    c.R1 = 2; c.R2 = 2; c.Rm1 = 2; c.Rm2 = 2; c.G = 2;
    Params p, gr; p.alloc(c); gr.alloc(c);
    std::mt19937_64 rng(123);
    std::normal_distribution<float> nd(0.0f, 0.25f);
    p.wts = 0.8f;
    for (int l = 0; l < c.L; ++l) { p.g_att[l] = 0.4f; p.g_mlp[l] = 0.4f; }
    for (float& x : p.bout) x = nd(rng);
    for (float& x : p.E_core) x = nd(rng);
    for (float& x : p.P_core) x = nd(rng);
    for (int g = 0; g < c.G; ++g) {
        for (float& x : p.Mq[g]) x = nd(rng);
        for (float& x : p.Mk[g]) x = nd(rng);
        for (float& x : p.Mv[g]) x = nd(rng);
        for (float& x : p.Mo[g]) x = nd(rng);
        for (float& x : p.M1[g]) x = nd(rng);
        for (float& x : p.M2[g]) x = nd(rng);
    }
    for (float& x : p.d_att) x = nd(rng) * 0.2f;
    for (float& x : p.d_mlp) x = nd(rng) * 0.2f;
    gram_schmidt_cols(p.Ua, c.D1, c.R1, rng);
    gram_schmidt_cols(p.Ub, c.D2, c.R2, rng);
    gram_schmidt_cols(p.Uma, c.M1, c.Rm1, rng);
    gram_schmidt_cols(p.Umb, c.M2, c.Rm2, rng);

    std::vector<float> sin_pos((size_t)c.S * c.D());
    fill_sinusoidal_pos(sin_pos.data(), c.S, c.D(), 0.05f);
    int win[7] = {1, 4, 2, 7, 3, 5, 9};
    gr.zero();
    forward_backward_window(c, p, sin_pos, win, nullptr, 0.0f, 2.0f, true, gr);

    auto check = [&](const char* name, float& val, float ana) {
        float eps = 1e-3f;
        float orig = val;
        Params dummy; dummy.alloc(c);
        val = orig + eps; double lp = forward_backward_window(c, p, sin_pos, win, nullptr, 0.0f, 2.0f, false, dummy);
        val = orig - eps; double lm = forward_backward_window(c, p, sin_pos, win, nullptr, 0.0f, 2.0f, false, dummy);
        val = orig;
        double num = (lp - lm) / (2.0 * eps);
        double rel = std::abs(num - (double)ana) / std::max(1e-5, std::abs(num) + std::abs((double)ana));
        std::cout << "GRAD_CHECK[" << name << "] ana=" << ana << " num=" << num << " rel_err=" << rel << "\n";
        assert(rel < 0.02);
    };
    check("wts", p.wts, gr.wts);
    check("g_att[0]", p.g_att[0], gr.g_att[0]);
    check("g_mlp[1]", p.g_mlp[1], gr.g_mlp[1]);
    check("E_core[4]", p.E_core[4], gr.E_core[4]);
    check("Mq[0][3]", p.Mq[0][3], gr.Mq[0][3]);
    check("M1[1][5]", p.M1[1][5], gr.M1[1][5]);
    check("d_att[2]", p.d_att[2], gr.d_att[2]);
    check("d_mlp[3]", p.d_mlp[3], gr.d_mlp[3]);
    check("Ua[3]", p.Ua[3], gr.Ua[3]);
    check("Ub[5]", p.Ub[5], gr.Ub[5]);
    check("Uma[4]", p.Uma[4], gr.Uma[4]);
    check("Umb[6]", p.Umb[6], gr.Umb[6]);

    // Also test dense equivalence on this small model
    NativeC500K nm;
    nm.cfg = c; nm.wts = p.wts; nm.g_att = p.g_att; nm.g_mlp = p.g_mlp; nm.bout = p.bout;
    nm.E_core = p.E_core; nm.P_core = p.P_core;
    nm.Mq = p.Mq; nm.Mk = p.Mk; nm.Mv = p.Mv; nm.Mo = p.Mo; nm.M1 = p.M1; nm.M2 = p.M2;
    nm.d_att = p.d_att; nm.d_mlp = p.d_mlp;
    nm.Ua = p.Ua; nm.Ub = p.Ub; nm.Uma = p.Uma; nm.Umb = p.Umb;
    nm.compute_gb();
    nm.sin_pos = sin_pos;
    double eq0 = nm.verify_layer_equivalence(0, win);
    double eq1 = nm.verify_layer_equivalence(1, win);
    std::cout << "SMALL_EQUIV L0=" << eq0 << " L1=" << eq1 << "\n";
    assert(eq0 < 1e-5 && eq1 < 1e-5);
    std::cout << "ALL_CHECKS_PASSED\n";
}

int main(int argc, char** argv) {
    ArchConfig cfg;
    std::string out_path = "/workspace/cordon/exp500k/pandora_500k.c500k";
    std::string train_path = "/workspace/cordon/datasets/prepared/english-books.txt";
    std::string eval_path = "/workspace/cordon/datasets/eval/heldout.txt";
    std::string tok_cmodel = "/workspace/cordon/exp100/baseline_dense.cmodel";
    std::string teacher_path = "/workspace/cordon/exp_foundation/foundation_books.bin";
    int steps = 1200, batch = 4, eval_every = 150, qat_start = 450;
    int n_lev_emb = 5, n_lev_core = 3, n_lev_adapt = 5, n_lev_basis = 9, bout_levels = 31;
    float lr = 0.012f, lr_basis_mult = 0.15f, wd = 0.005f, kd_alpha = 0.7f, kd_temp = 2.0f;
    float core_nz_frac = -1.0f;
    bool train_basis = true, grad_check = false;
    uint64_t seed = 42;

    for (int i = 1; i < argc; ++i) {
        std::string a = argv[i];
        auto next_s = [&]() { assert(i + 1 < argc); return std::string(argv[++i]); };
        if (a == "--grad-check") { grad_check = true; }
        else if (a == "--out") out_path = next_s();
        else if (a == "--train") train_path = next_s();
        else if (a == "--eval") eval_path = next_s();
        else if (a == "--teacher") teacher_path = next_s();
        else if (a == "--L") cfg.L = std::stoi(next_s());
        else if (a == "--D1") cfg.D1 = std::stoi(next_s());
        else if (a == "--D2") cfg.D2 = std::stoi(next_s());
        else if (a == "--M1") cfg.M1 = std::stoi(next_s());
        else if (a == "--M2") cfg.M2 = std::stoi(next_s());
        else if (a == "--S") cfg.S = std::stoi(next_s());
        else if (a == "--R1") cfg.R1 = std::stoi(next_s());
        else if (a == "--R2") cfg.R2 = std::stoi(next_s());
        else if (a == "--Rm1") cfg.Rm1 = std::stoi(next_s());
        else if (a == "--Rm2") cfg.Rm2 = std::stoi(next_s());
        else if (a == "--G") cfg.G = std::stoi(next_s());
        else if (a == "--steps") steps = std::stoi(next_s());
        else if (a == "--batch") batch = std::stoi(next_s());
        else if (a == "--eval-every") eval_every = std::stoi(next_s());
        else if (a == "--qat-start") qat_start = std::stoi(next_s());
        else if (a == "--lr") lr = std::stof(next_s());
        else if (a == "--wd") wd = std::stof(next_s());
        else if (a == "--kd-alpha") kd_alpha = std::stof(next_s());
        else if (a == "--kd-temp") kd_temp = std::stof(next_s());
        else if (a == "--lev-emb") n_lev_emb = std::stoi(next_s());
        else if (a == "--lev-core") n_lev_core = std::stoi(next_s());
        else if (a == "--lev-adapt") n_lev_adapt = std::stoi(next_s());
        else if (a == "--lev-basis") n_lev_basis = std::stoi(next_s());
        else if (a == "--core-nz") core_nz_frac = std::stof(next_s());
        else if (a == "--freeze-basis") train_basis = false;
        else if (a == "--seed") seed = std::stoull(next_s());
    }

    if (grad_check) { run_grad_check(); return 0; }

    fnd::FoundationModel teacher;
    Tokenizer tok;
    bool use_kd = false;
    if (!teacher_path.empty()) {
        assert(teacher.load(teacher_path));
        tok.ma = teacher.tok.ma;
        tok.mb = teacher.tok.mb;
        cfg.V = tok.vocab_size();
        assert(teacher.cfg.V == cfg.V);
        use_kd = true;
        std::cout << "Loaded Foundation teacher from " << teacher_path
                  << " (V=" << teacher.cfg.V << " L=" << teacher.cfg.L << " D=" << teacher.cfg.D << ")\n";
    } else {
        assert(tok.load_merges_from_cmodel(tok_cmodel));
        cfg.V = tok.vocab_size();
    }

    std::vector<int> tr = tok.encode(read_file_str(train_path));
    std::vector<int> ev = tok.encode(read_file_str(eval_path));

    std::cout << "C500K ARCH V=" << cfg.V << " L=" << cfg.L << " D=" << cfg.D()
              << " (" << cfg.D1 << "x" << cfg.D2 << ") H=" << cfg.H()
              << " MLP=" << cfg.MLP() << " (" << cfg.M1 << "x" << cfg.M2 << ") S=" << cfg.S
              << " R=" << cfg.R() << " (" << cfg.R1 << "x" << cfg.R2 << ")"
              << " Rm=" << cfg.Rm() << " (" << cfg.Rm1 << "x" << cfg.Rm2 << ") G=" << cfg.G
              << " logical_params=" << cfg.logical_params() << "\n";
    std::cout << "train_toks=" << tr.size() << " eval_toks=" << ev.size()
              << " omp_threads=" << omp_get_max_threads() << " batch=" << batch
              << " steps=" << steps << " qat_start=" << qat_start << " lr=" << lr
              << " kd=" << (use_kd ? kd_alpha : 0.0f)
              << " lev=(" << n_lev_emb << "," << n_lev_core << "," << n_lev_adapt << "," << n_lev_basis << ")\n" << std::flush;

    Params p; p.alloc(cfg);
    std::mt19937_64 rng(seed);
    std::normal_distribution<float> nd(0.0f, 1.0f);

    // Initialize bout to empirical log-probs
    std::vector<double> cnt(cfg.V, 1.0);
    for (int id : tr) cnt[id] += 1.0;
    double tot = 0.0; for (double c : cnt) tot += c;
    double mean_lp = 0.0;
    for (int v = 0; v < cfg.V; ++v) { p.bout[v] = (float)std::log(cnt[v] / tot); mean_lp += p.bout[v]; }
    mean_lp /= cfg.V;
    for (int v = 0; v < cfg.V; ++v) p.bout[v] -= (float)mean_lp;

    // Because LN(x) has ||h||^2 = D, z_h = h @ U has std sqrt(D / R) per coordinate!
    p.wts = 0.08f;
    float g_init = 0.35f / std::sqrt((float)cfg.L);
    for (int l = 0; l < cfg.L; ++l) { p.g_att[l] = g_init; p.g_mlp[l] = g_init; }

    float e_sc = 1.0f / std::sqrt((float)cfg.R());
    for (float& x : p.E_core) x = nd(rng) * e_sc * 0.5f;
    for (float& x : p.P_core) x = nd(rng) * e_sc * 0.2f;
    float m_sc = 1.0f / std::sqrt((float)cfg.D());
    float m2_sc = 1.0f / std::sqrt(0.5f * (float)cfg.MLP());
    for (int g = 0; g < cfg.G; ++g) {
        for (float& x : p.Mq[g]) x = nd(rng) * m_sc;
        for (float& x : p.Mk[g]) x = nd(rng) * m_sc;
        for (float& x : p.Mv[g]) x = nd(rng) * m_sc;
        for (float& x : p.Mo[g]) x = nd(rng) * m_sc * 0.5f;
        for (float& x : p.M1[g]) x = nd(rng) * m_sc;
        for (float& x : p.M2[g]) x = nd(rng) * m2_sc * 0.5f;
    }
    // Exact orthonormal Kronecker bases
    gram_schmidt_cols(p.Ua, cfg.D1, cfg.R1, rng);
    gram_schmidt_cols(p.Ub, cfg.D2, cfg.R2, rng);
    gram_schmidt_cols(p.Uma, cfg.M1, cfg.Rm1, rng);
    gram_schmidt_cols(p.Umb, cfg.M2, cfg.Rm2, rng);

    std::vector<float> sin_pos((size_t)cfg.S * cfg.D());
    fill_sinusoidal_pos(sin_pos.data(), cfg.S, cfg.D(), 0.05f);

    AdamBuf ab_ga, ab_gm, ab_bout, ab_E, ab_P, ab_da, ab_dm, ab_Ua, ab_Ub, ab_Uma, ab_Umb;
    ab_ga.init(cfg.L); ab_gm.init(cfg.L); ab_bout.init(cfg.V);
    ab_E.init(p.E_core.size()); ab_P.init(p.P_core.size());
    ab_da.init(p.d_att.size()); ab_dm.init(p.d_mlp.size());
    ab_Ua.init(p.Ua.size()); ab_Ub.init(p.Ub.size());
    ab_Uma.init(p.Uma.size()); ab_Umb.init(p.Umb.size());
    float m_wts = 0.0f, v_wts = 0.0f;
    std::vector<AdamBuf> ab_Mq(cfg.G), ab_Mk(cfg.G), ab_Mv(cfg.G), ab_Mo(cfg.G), ab_M1(cfg.G), ab_M2(cfg.G);
    for (int g = 0; g < cfg.G; ++g) {
        ab_Mq[g].init(p.Mq[g].size()); ab_Mk[g].init(p.Mk[g].size());
        ab_Mv[g].init(p.Mv[g].size()); ab_Mo[g].init(p.Mo[g].size());
        ab_M1[g].init(p.M1[g].size()); ab_M2[g].init(p.M2[g].size());
    }

    auto t0 = std::chrono::steady_clock::now();
    double best_eval32 = 1e9;
    int span = (int)tr.size() - cfg.S - 1;
    std::uniform_int_distribution<int> pos_dist(0, span - 1);
    Params gr; gr.alloc(cfg);

    for (int step = 1; step <= steps; ++step) {
        bool do_qat = (step >= qat_start);
        Params pq;
        const Params* w_use = &p;
        if (do_qat) {
            quantize_and_pack(cfg, tok, p, n_lev_emb, n_lev_core, n_lev_adapt, n_lev_basis, bout_levels, core_nz_frac, &pq);
            w_use = &pq;
        }

        gr.zero();
        double batch_ce = 0.0;
        for (int b = 0; b < batch; ++b) {
            int pos = pos_dist(rng);
            const int* win = tr.data() + pos;
            const float* t_lg = nullptr;
            fnd::SeqBuffers tbuf;
            if (use_kd) {
                teacher.forward(win, nullptr, cfg.S, tbuf, 0.0f, 0);
                t_lg = tbuf.logits.data();
            }
            batch_ce += forward_backward_window(cfg, *w_use, sin_pos, win, t_lg, kd_alpha, kd_temp, train_basis, gr);
        }
        batch_ce /= (double)batch;

        // Global grad norm clip
        double gn2 = (double)gr.wts * gr.wts;
        auto acc_n2 = [&](const std::vector<float>& v) { for (float x : v) gn2 += (double)x * x; };
        acc_n2(gr.g_att); acc_n2(gr.g_mlp); acc_n2(gr.bout);
        acc_n2(gr.E_core); acc_n2(gr.P_core); acc_n2(gr.d_att); acc_n2(gr.d_mlp);
        if (train_basis) { acc_n2(gr.Ua); acc_n2(gr.Ub); acc_n2(gr.Uma); acc_n2(gr.Umb); }
        for (int g = 0; g < cfg.G; ++g) {
            acc_n2(gr.Mq[g]); acc_n2(gr.Mk[g]); acc_n2(gr.Mv[g]);
            acc_n2(gr.Mo[g]); acc_n2(gr.M1[g]); acc_n2(gr.M2[g]);
        }
        double gnorm = std::sqrt(gn2) / (double)batch;
        float inv_scale = 1.0f / (float)batch;
        if (gnorm > 1.5) inv_scale *= (float)(1.5 / gnorm);

        // Cosine LR with warmup
        int warmup = std::min(60, steps / 10);
        float cur_lr = lr;
        if (step <= warmup) cur_lr = lr * (float)step / (float)std::max(1, warmup);
        else {
            float prog = (float)(step - warmup) / (float)std::max(1, steps - warmup);
            cur_lr = lr * (0.08f + 0.92f * 0.5f * (1.0f + std::cos(3.14159265f * prog)));
        }
        float b1 = 0.9f, b2 = 0.98f;
        float bc1 = 1.0f / (1.0f - std::pow(b1, (float)step));
        float bc2 = 1.0f / (1.0f - std::pow(b2, (float)step));

        {
            float gw = gr.wts * inv_scale;
            m_wts = b1 * m_wts + (1.0f - b1) * gw;
            v_wts = b2 * v_wts + (1.0f - b2) * gw * gw;
            p.wts -= cur_lr * (m_wts * bc1) / (std::sqrt(v_wts * bc2) + 1e-8f);
        }
        ab_ga.step(p.g_att, gr.g_att, cur_lr, 0.0f, b1, b2, bc1, bc2, inv_scale);
        ab_gm.step(p.g_mlp, gr.g_mlp, cur_lr, 0.0f, b1, b2, bc1, bc2, inv_scale);
        ab_bout.step(p.bout, gr.bout, cur_lr, 0.0f, b1, b2, bc1, bc2, inv_scale);
        ab_E.step(p.E_core, gr.E_core, cur_lr, wd, b1, b2, bc1, bc2, inv_scale);
        ab_P.step(p.P_core, gr.P_core, cur_lr, wd, b1, b2, bc1, bc2, inv_scale);
        ab_da.step(p.d_att, gr.d_att, cur_lr, wd, b1, b2, bc1, bc2, inv_scale);
        ab_dm.step(p.d_mlp, gr.d_mlp, cur_lr, wd, b1, b2, bc1, bc2, inv_scale);
        for (int g = 0; g < cfg.G; ++g) {
            ab_Mq[g].step(p.Mq[g], gr.Mq[g], cur_lr, wd, b1, b2, bc1, bc2, inv_scale);
            ab_Mk[g].step(p.Mk[g], gr.Mk[g], cur_lr, wd, b1, b2, bc1, bc2, inv_scale);
            ab_Mv[g].step(p.Mv[g], gr.Mv[g], cur_lr, wd, b1, b2, bc1, bc2, inv_scale);
            ab_Mo[g].step(p.Mo[g], gr.Mo[g], cur_lr, wd, b1, b2, bc1, bc2, inv_scale);
            ab_M1[g].step(p.M1[g], gr.M1[g], cur_lr, wd, b1, b2, bc1, bc2, inv_scale);
            ab_M2[g].step(p.M2[g], gr.M2[g], cur_lr, wd, b1, b2, bc1, bc2, inv_scale);
        }
        if (train_basis) {
            float blr = cur_lr * lr_basis_mult;
            ab_Ua.step(p.Ua, gr.Ua, blr, wd, b1, b2, bc1, bc2, inv_scale);
            ab_Ub.step(p.Ub, gr.Ub, blr, wd, b1, b2, bc1, bc2, inv_scale);
            ab_Uma.step(p.Uma, gr.Uma, blr, wd, b1, b2, bc1, bc2, inv_scale);
            ab_Umb.step(p.Umb, gr.Umb, blr, wd, b1, b2, bc1, bc2, inv_scale);
        }

        if (step == 1 || step % 25 == 0 || step == steps) {
            double el = std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count();
            std::cout << "step=" << step << "/" << steps
                      << " ce=" << std::fixed << std::setprecision(4) << batch_ce
                      << " lr=" << std::scientific << std::setprecision(2) << cur_lr
                      << " gnorm=" << std::fixed << std::setprecision(2) << gnorm
                      << " qat=" << (do_qat ? 1 : 0)
                      << " elapsed=" << std::setprecision(1) << el << "s ("
                      << std::setprecision(0) << (el * 1000.0 / step) << " ms/step)\n" << std::flush;
        }

        if (step % eval_every == 0 || step == steps || step == qat_start - 1) {
            double fp32_eval32 = eval_fp32_params(cfg, tok, p, ev, 32);
            auto art = quantize_and_pack(cfg, tok, p, n_lev_emb, n_lev_core, n_lev_adapt, n_lev_basis, bout_levels, core_nz_frac);
            std::string tmp_path = out_path + ".tmp";
            FileInfo fi = art.save(tmp_path);
            C500KArtifact reloaded;
            reloaded.load(tmp_path);
            NativeC500K nm;
            nm.load_from_artifact(reloaded);
            double eval8 = nm.eval_heldout(ev, 8);
            double eval32 = nm.eval_heldout(ev, 32);
            double total_ppb = (double)cfg.logical_params() / (double)fi.total_bytes;
            std::cout << "  [EVAL step=" << step << "] bytes=" << fi.total_bytes
                      << " (tok=" << fi.tok_bytes << " bout=" << fi.b_bout << " emb=" << fi.b_emb
                      << " core=" << fi.b_core << " adapt=" << fi.b_adapt << " basis=" << fi.b_basis << ")"
                      << " total_ppb=" << std::fixed << std::setprecision(1) << total_ppb
                      << " fp32_eval32=" << std::setprecision(6) << fp32_eval32
                      << " q_eval8=" << eval8 << " q_eval32=" << eval32
                      << " payload_bpb=" << std::setprecision(3) << fi.payload_bits_per_byte << "\n" << std::flush;
            if (eval32 < best_eval32) {
                best_eval32 = eval32;
                std::rename(tmp_path.c_str(), out_path.c_str());
                std::cout << "  -> Saved new best to " << out_path
                          << " (q_eval32=" << std::setprecision(6) << eval32
                          << ", bytes=" << fi.total_bytes << ", ppb=" << std::setprecision(1) << total_ppb << ")\n" << std::flush;
            } else {
                std::remove(tmp_path.c_str());
            }
        }
    }
    return 0;
}
