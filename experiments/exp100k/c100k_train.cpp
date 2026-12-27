#include "c100k.hpp"
#include "../exp_foundation/foundation.hpp"
#include <chrono>

using namespace c100k;

struct SparseBasis {
    struct Entry { int row, col; float val; };
    std::vector<Entry> nz;
    int rows = 0, cols = 0;

    void build(const std::vector<float>& M, int r, int c) {
        rows = r; cols = c;
        nz.clear();
        for (int i = 0; i < r; ++i) {
            const float* mr = M.data() + (size_t)i * c;
            for (int j = 0; j < c; ++j) {
                if (mr[j] != 0.0f) nz.push_back({i, j, mr[j]});
            }
        }
    }
    // Y[T, cols] = X[T, rows] @ M[rows, cols]
    void mul_down(const float* __restrict X, float* __restrict Y, int T) const {
        std::memset(Y, 0, sizeof(float) * (size_t)T * cols);
        for (int t = 0; t < T; ++t) {
            const float* xr = X + (size_t)t * rows;
            float* yr = Y + (size_t)t * cols;
            for (const auto& e : nz) yr[e.col] += xr[e.row] * e.val;
        }
    }
    // Y[T, rows] (+)= Z[T, cols] @ M^T[cols, rows]
    void mul_up(const float* __restrict Z, float* __restrict Y, int T, bool add = false) const {
        if (!add) std::memset(Y, 0, sizeof(float) * (size_t)T * rows);
        for (int t = 0; t < T; ++t) {
            const float* zr = Z + (size_t)t * cols;
            float* yr = Y + (size_t)t * rows;
            for (const auto& e : nz) yr[e.row] += zr[e.col] * e.val;
        }
    }
};

struct AdamBuf {
    std::vector<float> m, v;
    void init(size_t n) { m.assign(n, 0.0f); v.assign(n, 0.0f); }
};

static void adam_step(std::vector<float>& w, const std::vector<float>& g, AdamBuf& ab,
                      float lr, float wd, float b1, float b2, float bc1, float bc2, float gscale) {
    const float eps = 1e-8f;
    for (size_t i = 0; i < w.size(); ++i) {
        float gi = g[i] * gscale;
        ab.m[i] = b1 * ab.m[i] + (1.0f - b1) * gi;
        ab.v[i] = b2 * ab.v[i] + (1.0f - b2) * gi * gi;
        float mh = ab.m[i] / bc1;
        float vh = ab.v[i] / bc2;
        w[i] -= lr * (mh / (std::sqrt(vh) + eps) + wd * w[i]);
    }
}

struct Params {
    float wts = 0.0f;
    std::vector<float> g_att, g_mlp, bout;
    std::vector<float> E_core, P_core;
    std::vector<std::vector<float>> Mq, Mk, Mv, Mo, M1, M2;
    std::vector<float> U, Umlp;

    void alloc(const ArchConfig& c) {
        wts = 0.0f;
        g_att.assign(c.L, 0.0f); g_mlp.assign(c.L, 0.0f);
        bout.assign(c.V, 0.0f);
        E_core.assign((size_t)c.V * c.R, 0.0f);
        P_core.assign((size_t)c.S * c.R, 0.0f);
        Mq.resize(c.G); Mk.resize(c.G); Mv.resize(c.G); Mo.resize(c.G);
        M1.resize(c.G); M2.resize(c.G);
        for (int g = 0; g < c.G; ++g) {
            Mq[g].assign((size_t)c.R * c.R, 0.0f);
            Mk[g].assign((size_t)c.R * c.R, 0.0f);
            Mv[g].assign((size_t)c.R * c.R, 0.0f);
            Mo[g].assign((size_t)c.R * c.R, 0.0f);
            M1[g].assign((size_t)c.R * c.R_m, 0.0f);
            M2[g].assign((size_t)c.R_m * c.R, 0.0f);
        }
        U.assign((size_t)c.D * c.R, 0.0f);
        Umlp.assign((size_t)c.MLP * c.R_m, 0.0f);
    }

    void add_from(const Params& o) {
        wts += o.wts;
        auto addv = [](std::vector<float>& a, const std::vector<float>& b) {
            for (size_t i = 0; i < a.size(); ++i) a[i] += b[i];
        };
        addv(g_att, o.g_att); addv(g_mlp, o.g_mlp); addv(bout, o.bout);
        addv(E_core, o.E_core); addv(P_core, o.P_core);
        for (size_t g = 0; g < Mq.size(); ++g) {
            addv(Mq[g], o.Mq[g]); addv(Mk[g], o.Mk[g]); addv(Mv[g], o.Mv[g]);
            addv(Mo[g], o.Mo[g]); addv(M1[g], o.M1[g]); addv(M2[g], o.M2[g]);
        }
    }

    double sq_norm() const {
        double s = (double)wts * wts;
        auto sn = [&](const std::vector<float>& v) { for (float x : v) s += (double)x * x; };
        sn(g_att); sn(g_mlp); sn(bout); sn(E_core); sn(P_core);
        for (size_t g = 0; g < Mq.size(); ++g) {
            sn(Mq[g]); sn(Mk[g]); sn(Mv[g]); sn(Mo[g]); sn(M1[g]); sn(M2[g]);
        }
        return s;
    }
};

struct LayerAct {
    std::vector<float> x_in, inv_std1, h1, z_h1, z_q, z_k, z_v, q, k, v, att_probs, att, z_att, z_o;
    std::vector<float> x1, inv_std2, h2, z_h2, z_m, pre, act, z_a, z_out;
};

static void ln_forward(const float* in, float* out, float* inv_std, int T, int D) {
    const float invD = 1.0f / (float)D;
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

static void ln_backward(const float* dout, const float* out, const float* inv_std, float* din, int T, int D, bool add) {
    const float invD = 1.0f / (float)D;
    for (int t = 0; t < T; ++t) {
        const float* dy = dout + (size_t)t * D;
        const float* y = out + (size_t)t * D;
        float* dx = din + (size_t)t * D;
        float s1 = 0.0f, s2 = 0.0f;
        for (int j = 0; j < D; ++j) { s1 += dy[j]; s2 += dy[j] * y[j]; }
        float c1 = s1 * invD, c2 = s2 * invD;
        float inv = inv_std[t];
        if (add) {
            for (int j = 0; j < D; ++j) dx[j] += (dy[j] - c1 - y[j] * c2) * inv;
        } else {
            for (int j = 0; j < D; ++j) dx[j] = (dy[j] - c1 - y[j] * c2) * inv;
        }
    }
}

static C1K3Artifact quantize_params(const ArchConfig& cfg, const Tokenizer& tok, const Params& p,
                                    int n_lev_emb, int n_lev_core, int n_lev_basis, int bout_levels,
                                    float nz_u, float nz_umlp, Params& pq) {
    C1K3Artifact a;
    a.cfg = cfg; a.tok = tok;
    a.n_lev_emb = (uint8_t)n_lev_emb;
    a.n_lev_core = (uint8_t)n_lev_core;
    a.n_lev_basis = (uint8_t)n_lev_basis;
    a.bout_levels = (uint8_t)bout_levels;

    pq.alloc(cfg);
    a.wts = round_f16(p.wts); pq.wts = a.wts;
    a.g_att.resize(cfg.L); a.g_mlp.resize(cfg.L);
    for (int l = 0; l < cfg.L; ++l) {
        a.g_att[l] = round_f16(p.g_att[l]); pq.g_att[l] = a.g_att[l];
        a.g_mlp[l] = round_f16(p.g_mlp[l]); pq.g_mlp[l] = a.g_mlp[l];
    }
    quantize_sym(p.bout, bout_levels, a.s_bout, a.q_bout, pq.bout);
    quantize_sym(p.E_core, n_lev_emb, a.s_E, a.q_E, pq.E_core);
    quantize_sym(p.P_core, n_lev_emb, a.s_P, a.q_P, pq.P_core);

    a.s_Mq.resize(cfg.G); a.s_Mk.resize(cfg.G); a.s_Mv.resize(cfg.G); a.s_Mo.resize(cfg.G);
    a.s_M1.resize(cfg.G); a.s_M2.resize(cfg.G);
    a.q_Mq.resize(cfg.G); a.q_Mk.resize(cfg.G); a.q_Mv.resize(cfg.G); a.q_Mo.resize(cfg.G);
    a.q_M1.resize(cfg.G); a.q_M2.resize(cfg.G);
    for (int g = 0; g < cfg.G; ++g) {
        quantize_sym(p.Mq[g], n_lev_core, a.s_Mq[g], a.q_Mq[g], pq.Mq[g]);
        quantize_sym(p.Mk[g], n_lev_core, a.s_Mk[g], a.q_Mk[g], pq.Mk[g]);
        quantize_sym(p.Mv[g], n_lev_core, a.s_Mv[g], a.q_Mv[g], pq.Mv[g]);
        quantize_sym(p.Mo[g], n_lev_core, a.s_Mo[g], a.q_Mo[g], pq.Mo[g]);
        quantize_sym(p.M1[g], n_lev_core, a.s_M1[g], a.q_M1[g], pq.M1[g]);
        quantize_sym(p.M2[g], n_lev_core, a.s_M2[g], a.q_M2[g], pq.M2[g]);
    }
    quantize_sym(p.U, n_lev_basis, a.s_U, a.q_U, pq.U, 0.7f, nz_u);
    quantize_sym(p.Umlp, n_lev_basis, a.s_Umlp, a.q_Umlp, pq.Umlp, 0.7f, nz_umlp);
    return a;
}

static double forward_backward_window(const ArchConfig& cfg, const Params& w,
                                      const SparseBasis& spU, const SparseBasis& spUmlp,
                                      const std::vector<float>& sin_pos,
                                      const int* win, const float* teacher_logits,
                                      float kd_alpha, float kd_temp,
                                      Params& gr) {
    const int T = cfg.S, D = cfg.D, H = cfg.H, HD = cfg.HD(), MLP = cfg.MLP, V = cfg.V;
    const int R = cfg.R, Rm = cfg.R_m;
    const float att_sc = 1.0f / std::sqrt((float)HD);

    std::vector<LayerAct> acts(cfg.L);
    std::vector<float> z_ep((size_t)T * R), x((size_t)T * D);
    for (int t = 0; t < T; ++t) {
        const float* er = w.E_core.data() + (size_t)win[t] * R;
        const float* pr = w.P_core.data() + (size_t)t * R;
        float* zr = z_ep.data() + (size_t)t * R;
        for (int r = 0; r < R; ++r) zr[r] = er[r] + pr[r];
    }
    spU.mul_up(z_ep.data(), x.data(), T, false);
    for (size_t i = 0; i < x.size(); ++i) x[i] += sin_pos[i];

    for (int l = 0; l < cfg.L; ++l) {
        int g = cfg.group_of(l);
        auto& a = acts[l];
        a.x_in = x;
        a.inv_std1.resize(T); a.h1.resize((size_t)T * D);
        ln_forward(a.x_in.data(), a.h1.data(), a.inv_std1.data(), T, D);
        a.z_h1.resize((size_t)T * R);
        spU.mul_down(a.h1.data(), a.z_h1.data(), T);

        a.z_q.resize((size_t)T * R); a.z_k.resize((size_t)T * R); a.z_v.resize((size_t)T * R);
        a.q.resize((size_t)T * D); a.k.resize((size_t)T * D); a.v.resize((size_t)T * D);
        matmul_nn(a.z_h1.data(), w.Mq[g].data(), a.z_q.data(), T, R, R, false);
        spU.mul_up(a.z_q.data(), a.q.data(), T, false);
        matmul_nn(a.z_h1.data(), w.Mk[g].data(), a.z_k.data(), T, R, R, false);
        spU.mul_up(a.z_k.data(), a.k.data(), T, false);
        matmul_nn(a.z_h1.data(), w.Mv[g].data(), a.z_v.data(), T, R, R, false);
        spU.mul_up(a.z_v.data(), a.v.data(), T, false);

        a.att_probs.assign((size_t)H * T * T, 0.0f);
        a.att.assign((size_t)T * D, 0.0f);
        for (int hd = 0; hd < H; ++hd) {
            int off = hd * HD;
            float* pr_base = a.att_probs.data() + (size_t)hd * T * T;
            for (int t = 0; t < T; ++t) {
                const float* qt = a.q.data() + (size_t)t * D + off;
                float* pr_row = pr_base + (size_t)t * T;
                float mx = -1e30f;
                for (int s = 0; s <= t; ++s) {
                    const float* ks = a.k.data() + (size_t)s * D + off;
                    float dot = 0.0f; for (int j = 0; j < HD; ++j) dot += qt[j] * ks[j];
                    pr_row[s] = dot * att_sc;
                    if (pr_row[s] > mx) mx = pr_row[s];
                }
                float sm = 0.0f;
                for (int s = 0; s <= t; ++s) { pr_row[s] = std::exp(pr_row[s] - mx); sm += pr_row[s]; }
                float inv_s = 1.0f / sm;
                float* ao = a.att.data() + (size_t)t * D + off;
                for (int s = 0; s <= t; ++s) {
                    pr_row[s] *= inv_s;
                    float pr = pr_row[s];
                    const float* vs = a.v.data() + (size_t)s * D + off;
                    for (int j = 0; j < HD; ++j) ao[j] += pr * vs[j];
                }
            }
        }

        a.z_att.resize((size_t)T * R); a.z_o.resize((size_t)T * R);
        spU.mul_down(a.att.data(), a.z_att.data(), T);
        matmul_nn(a.z_att.data(), w.Mo[g].data(), a.z_o.data(), T, R, R, false);
        a.x1 = a.x_in;
        std::vector<float> z_og(a.z_o.size());
        float ga = w.g_att[l];
        for (size_t i = 0; i < z_og.size(); ++i) z_og[i] = a.z_o[i] * ga;
        spU.mul_up(z_og.data(), a.x1.data(), T, true);

        a.inv_std2.resize(T); a.h2.resize((size_t)T * D);
        ln_forward(a.x1.data(), a.h2.data(), a.inv_std2.data(), T, D);
        a.z_h2.resize((size_t)T * R); a.z_m.resize((size_t)T * Rm);
        a.pre.resize((size_t)T * MLP); a.act.resize((size_t)T * MLP);
        spU.mul_down(a.h2.data(), a.z_h2.data(), T);
        matmul_nn(a.z_h2.data(), w.M1[g].data(), a.z_m.data(), T, R, Rm, false);
        spUmlp.mul_up(a.z_m.data(), a.pre.data(), T, false);
        for (size_t i = 0; i < a.pre.size(); ++i) a.act[i] = a.pre[i] > 0.0f ? a.pre[i] : 0.0f;

        a.z_a.resize((size_t)T * Rm); a.z_out.resize((size_t)T * R);
        spUmlp.mul_down(a.act.data(), a.z_a.data(), T);
        matmul_nn(a.z_a.data(), w.M2[g].data(), a.z_out.data(), T, Rm, R, false);
        x = a.x1;
        std::vector<float> z_mg(a.z_out.size());
        float gm = w.g_mlp[l];
        for (size_t i = 0; i < z_mg.size(); ++i) z_mg[i] = a.z_out[i] * gm;
        spU.mul_up(z_mg.data(), x.data(), T, true);
    }

    std::vector<float> inv_stdf(T), hf((size_t)T * D), z_f((size_t)T * R), raw_lg((size_t)T * V);
    ln_forward(x.data(), hf.data(), inv_stdf.data(), T, D);
    spU.mul_down(hf.data(), z_f.data(), T);
    matmul_nt(z_f.data(), w.E_core.data(), raw_lg.data(), T, R, V, false);

    std::vector<float> dlogits((size_t)T * V, 0.0f);
    double ce_loss = 0.0;
    const float invT = 1.0f / (float)T;
    for (int t = 0; t < T; ++t) {
        const float* rl = raw_lg.data() + (size_t)t * V;
        float* dl = dlogits.data() + (size_t)t * V;
        float mx = -1e30f;
        std::vector<float> lg(V);
        for (int j = 0; j < V; ++j) {
            lg[j] = rl[j] * w.wts + w.bout[j];
            if (lg[j] > mx) mx = lg[j];
        }
        float sm = 0.0f;
        std::vector<float> p(V);
        for (int j = 0; j < V; ++j) { p[j] = std::exp(lg[j] - mx); sm += p[j]; }
        float inv_s = 1.0f / sm;
        for (int j = 0; j < V; ++j) p[j] *= inv_s;

        int tgt = win[t + 1];
        ce_loss += -std::log((double)p[tgt] + 1e-9);

        float ce_w = (teacher_logits != nullptr) ? (1.0f - kd_alpha) : 1.0f;
        for (int j = 0; j < V; ++j) dl[j] = (p[j] - (j == tgt ? 1.0f : 0.0f)) * ce_w * invT;
        if (teacher_logits != nullptr && kd_alpha > 0.0f) {
            const float* tl = teacher_logits + (size_t)t * V;
            float inv_kt = 1.0f / kd_temp;
            float mxt = -1e30f, mxs = -1e30f;
            for (int j = 0; j < V; ++j) {
                if (tl[j] * inv_kt > mxt) mxt = tl[j] * inv_kt;
                if (lg[j] * inv_kt > mxs) mxs = lg[j] * inv_kt;
            }
            float smt = 0.0f, sms = 0.0f;
            std::vector<float> pt(V), ps(V);
            for (int j = 0; j < V; ++j) {
                pt[j] = std::exp(tl[j] * inv_kt - mxt); smt += pt[j];
                ps[j] = std::exp(lg[j] * inv_kt - mxs); sms += ps[j];
            }
            float kscale = kd_alpha * kd_temp * invT;
            for (int j = 0; j < V; ++j) dl[j] += (ps[j] / sms - pt[j] / smt) * kscale;
        }
    }

    for (int t = 0; t < T; ++t) {
        const float* dl = dlogits.data() + (size_t)t * V;
        const float* rl = raw_lg.data() + (size_t)t * V;
        for (int j = 0; j < V; ++j) { gr.bout[j] += dl[j]; gr.wts += dl[j] * rl[j]; }
    }
    std::vector<float> draw((size_t)T * V);
    for (size_t i = 0; i < draw.size(); ++i) draw[i] = dlogits[i] * w.wts;
    std::vector<float> dz_f((size_t)T * R);
    matmul_nn(draw.data(), w.E_core.data(), dz_f.data(), T, V, R, false);
    matmul_tn_add(draw.data(), z_f.data(), gr.E_core.data(), T, V, R);

    std::vector<float> dhf((size_t)T * D), dx((size_t)T * D);
    spU.mul_up(dz_f.data(), dhf.data(), T, false);
    ln_backward(dhf.data(), hf.data(), inv_stdf.data(), dx.data(), T, D, false);

    std::vector<float> dz_tmp((size_t)T * R), dz_m((size_t)T * Rm), dact((size_t)T * MLP), dpre((size_t)T * MLP);
    std::vector<float> dh((size_t)T * D), datt((size_t)T * D), dq((size_t)T * D), dk((size_t)T * D), dv((size_t)T * D);
    std::vector<float> dz_h((size_t)T * R), dx1((size_t)T * D);

    for (int l = cfg.L - 1; l >= 0; --l) {
        int g = cfg.group_of(l);
        const auto& a = acts[l];

        dx1 = dx;
        spU.mul_down(dx.data(), dz_tmp.data(), T);
        float gm = w.g_mlp[l];
        float dgm = 0.0f;
        for (size_t i = 0; i < dz_tmp.size(); ++i) dgm += dz_tmp[i] * a.z_out[i];
        gr.g_mlp[l] += dgm;
        for (float& z : dz_tmp) z *= gm;

        matmul_tn_add(a.z_a.data(), dz_tmp.data(), gr.M2[g].data(), T, Rm, R);
        matmul_nt(dz_tmp.data(), w.M2[g].data(), dz_m.data(), T, R, Rm, false);

        spUmlp.mul_up(dz_m.data(), dact.data(), T, false);
        for (size_t i = 0; i < dpre.size(); ++i) dpre[i] = a.pre[i] > 0.0f ? dact[i] : 0.0f;

        spUmlp.mul_down(dpre.data(), dz_m.data(), T);
        matmul_tn_add(a.z_h2.data(), dz_m.data(), gr.M1[g].data(), T, R, Rm);
        matmul_nt(dz_m.data(), w.M1[g].data(), dz_h.data(), T, Rm, R, false);

        spU.mul_up(dz_h.data(), dh.data(), T, false);
        ln_backward(dh.data(), a.h2.data(), a.inv_std2.data(), dx1.data(), T, D, true);

        dx = dx1;
        spU.mul_down(dx1.data(), dz_tmp.data(), T);
        float ga = w.g_att[l];
        float dga = 0.0f;
        for (size_t i = 0; i < dz_tmp.size(); ++i) dga += dz_tmp[i] * a.z_o[i];
        gr.g_att[l] += dga;
        for (float& z : dz_tmp) z *= ga;

        matmul_tn_add(a.z_att.data(), dz_tmp.data(), gr.Mo[g].data(), T, R, R);
        matmul_nt(dz_tmp.data(), w.Mo[g].data(), dz_h.data(), T, R, R, false);

        spU.mul_up(dz_h.data(), datt.data(), T, false);

        std::fill(dq.begin(), dq.end(), 0.0f);
        std::fill(dk.begin(), dk.end(), 0.0f);
        std::fill(dv.begin(), dv.end(), 0.0f);
        for (int hd = 0; hd < H; ++hd) {
            int off = hd * HD;
            const float* pr_base = a.att_probs.data() + (size_t)hd * T * T;
            for (int t = 0; t < T; ++t) {
                const float* pr_row = pr_base + (size_t)t * T;
                const float* dao = datt.data() + (size_t)t * D + off;
                float dpr[256];
                float dot_p_dp = 0.0f;
                for (int s = 0; s <= t; ++s) {
                    const float* vs = a.v.data() + (size_t)s * D + off;
                    float* dvs = dv.data() + (size_t)s * D + off;
                    float pr = pr_row[s];
                    float dp = 0.0f;
                    for (int j = 0; j < HD; ++j) { dp += dao[j] * vs[j]; dvs[j] += pr * dao[j]; }
                    dpr[s] = dp; dot_p_dp += pr * dp;
                }
                const float* qt = a.q.data() + (size_t)t * D + off;
                float* dqt = dq.data() + (size_t)t * D + off;
                for (int s = 0; s <= t; ++s) {
                    float ds = pr_row[s] * (dpr[s] - dot_p_dp) * att_sc;
                    const float* ks = a.k.data() + (size_t)s * D + off;
                    float* dks = dk.data() + (size_t)s * D + off;
                    for (int j = 0; j < HD; ++j) { dqt[j] += ds * ks[j]; dks[j] += ds * qt[j]; }
                }
            }
        }

        std::fill(dz_h.begin(), dz_h.end(), 0.0f);
        auto back_qkv = [&](const std::vector<float>& dmat, const std::vector<float>& M, std::vector<float>& gM) {
            spU.mul_down(dmat.data(), dz_tmp.data(), T);
            matmul_tn_add(a.z_h1.data(), dz_tmp.data(), gM.data(), T, R, R);
            matmul_nt(dz_tmp.data(), M.data(), dz_h.data(), T, R, R, true);
        };
        back_qkv(dq, w.Mq[g], gr.Mq[g]);
        back_qkv(dk, w.Mk[g], gr.Mk[g]);
        back_qkv(dv, w.Mv[g], gr.Mv[g]);

        spU.mul_up(dz_h.data(), dh.data(), T, false);
        ln_backward(dh.data(), a.h1.data(), a.inv_std1.data(), dx.data(), T, D, true);
    }

    std::vector<float> dz_ep((size_t)T * R);
    spU.mul_down(dx.data(), dz_ep.data(), T);
    for (int t = 0; t < T; ++t) {
        const float* dz = dz_ep.data() + (size_t)t * R;
        float* ge = gr.E_core.data() + (size_t)win[t] * R;
        float* gp = gr.P_core.data() + (size_t)t * R;
        for (int r = 0; r < R; ++r) { ge[r] += dz[r]; gp[r] += dz[r]; }
    }
    return ce_loss / (double)T;
}

int main(int argc, char** argv) {
    ArchConfig cfg;
    std::string out_path = "/workspace/cordon/exp100k/model_100k.c1000";
    std::string train_path = "/workspace/cordon/datasets/prepared/english-books.txt";
    std::string eval_path = "/workspace/cordon/datasets/eval/heldout.txt";
    std::string tok_cmodel = "/workspace/cordon/exp100/baseline_dense.cmodel";
    std::string teacher_path = "";
    int steps = 2000, batch = 4, eval_every = 250, qat_start = 600;
    int n_lev_emb = 5, n_lev_core = 5, n_lev_basis = 3, bout_levels = 31;
    float lr = 0.004f, wd = 0.005f, kd_alpha = 0.7f, kd_temp = 2.0f;
    float nz_u = 0.03f, nz_umlp = 0.015f;
    bool byte_mode = false;
    uint64_t seed = 42;

    for (int i = 1; i < argc; ++i) {
        std::string a = argv[i];
        auto next_s = [&]() { assert(i + 1 < argc); return std::string(argv[++i]); };
        if (a == "--out") out_path = next_s();
        else if (a == "--train") train_path = next_s();
        else if (a == "--eval") eval_path = next_s();
        else if (a == "--teacher") teacher_path = next_s();
        else if (a == "--L") cfg.L = std::stoi(next_s());
        else if (a == "--D") cfg.D = std::stoi(next_s());
        else if (a == "--H") cfg.H = std::stoi(next_s());
        else if (a == "--MLP") cfg.MLP = std::stoi(next_s());
        else if (a == "--S") cfg.S = std::stoi(next_s());
        else if (a == "--R") cfg.R = std::stoi(next_s());
        else if (a == "--Rm") cfg.R_m = std::stoi(next_s());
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
        else if (a == "--nz-u") nz_u = std::stof(next_s());
        else if (a == "--nz-umlp") nz_umlp = std::stof(next_s());
        else if (a == "--byte") byte_mode = true;
        else if (a == "--seed") seed = std::stoull(next_s());
    }

    Tokenizer tok;
    if (!byte_mode) { assert(tok.load_merges_from_cmodel(tok_cmodel)); cfg.V = tok.vocab_size(); }
    else cfg.V = 256;

    std::vector<int> tr = tok.encode(read_file_str(train_path));
    std::vector<int> ev = tok.encode(read_file_str(eval_path));

    fnd::FoundationModel teacher;
    bool use_kd = false;
    if (!teacher_path.empty()) {
        assert(teacher.load(teacher_path));
        assert(teacher.cfg.V == cfg.V);
        use_kd = true;
    }

    std::cout << "C1K3-SPARSE ARCH V=" << cfg.V << " L=" << cfg.L << " D=" << cfg.D << " H=" << cfg.H
              << " MLP=" << cfg.MLP << " S=" << cfg.S << " R=" << cfg.R << " Rm=" << cfg.R_m << " G=" << cfg.G
              << " logical_params=" << cfg.logical_params() << "\n";
    std::cout << "omp=" << omp_get_max_threads() << " batch=" << batch << " steps=" << steps
              << " lr=" << lr << " kd=" << (use_kd ? kd_alpha : 0.0f)
              << " lev=(" << n_lev_emb << "," << n_lev_core << "," << n_lev_basis << ") nz=(" << nz_u << "," << nz_umlp << ")\n";

    Params p; p.alloc(cfg);
    std::mt19937_64 rng(seed);
    std::normal_distribution<float> nd(0.0f, 1.0f);
    std::uniform_real_distribution<float> ud(0.0f, 1.0f);

    std::vector<double> cnt(cfg.V, 1.0);
    for (int id : tr) cnt[id] += 1.0;
    double tot = 0.0; for (double c : cnt) tot += c;
    double mean_lp = 0.0;
    for (int v = 0; v < cfg.V; ++v) { p.bout[v] = (float)std::log(cnt[v] / tot); mean_lp += p.bout[v]; }
    mean_lp /= cfg.V;
    for (int v = 0; v < cfg.V; ++v) p.bout[v] -= (float)mean_lp;

    // Orthonormal sparse ternary basis: U^T U ~ I_R, Umlp^T Umlp ~ I_Rm
    float u_amp = round_f16(1.0f / std::sqrt((float)cfg.D * nz_u));
    for (float& x : p.U) {
        float r = ud(rng);
        if (r < nz_u * 0.5f) x = u_amp;
        else if (r < nz_u) x = -u_amp;
        else x = 0.0f;
    }
    float um_amp = round_f16(1.0f / std::sqrt((float)cfg.MLP * nz_umlp));
    for (float& x : p.Umlp) {
        float r = ud(rng);
        if (r < nz_umlp * 0.5f) x = um_amp;
        else if (r < nz_umlp) x = -um_amp;
        else x = 0.0f;
    }
    // Quantize U and Umlp ONCE so exact sparse ternary basis is used throughout
    {
        float s1, s2; std::vector<int8_t> q1, q2; std::vector<float> uq, umq;
        quantize_sym(p.U, n_lev_basis, s1, q1, uq, 0.7f, nz_u);
        quantize_sym(p.Umlp, n_lev_basis, s2, q2, umq, 0.7f, nz_umlp);
        p.U = uq; p.Umlp = umq;
    }
    SparseBasis spU, spUmlp;
    spU.build(p.U, cfg.D, cfg.R);
    spUmlp.build(p.Umlp, cfg.MLP, cfg.R_m);
    std::cout << "Sparse basis nz: U=" << spU.nz.size() << "/" << p.U.size()
              << " Umlp=" << spUmlp.nz.size() << "/" << p.Umlp.size() << "\n";

    // Clean O(1) initialization matched to orthonormal U
    p.wts = 0.5f;
    float g_init = 0.4f / std::sqrt((float)cfg.L);
    for (int l = 0; l < cfg.L; ++l) { p.g_att[l] = g_init; p.g_mlp[l] = g_init; }
    for (float& x : p.E_core) x = nd(rng) * 0.015f;
    for (float& x : p.P_core) x = nd(rng) * 0.008f;
    // Scale Mq, Mk so q_hd . k_hd / sqrt(HD) ~ O(1)
    float qk_sc = 0.025f;
    float vo_sc = 0.020f;
    float m1_sc = 0.030f;
    float m2_sc = 0.030f;
    for (int g = 0; g < cfg.G; ++g) {
        for (float& x : p.Mq[g]) x = nd(rng) * qk_sc;
        for (float& x : p.Mk[g]) x = nd(rng) * qk_sc;
        for (float& x : p.Mv[g]) x = nd(rng) * vo_sc;
        for (float& x : p.Mo[g]) x = nd(rng) * vo_sc;
        for (float& x : p.M1[g]) x = nd(rng) * m1_sc;
        for (float& x : p.M2[g]) x = nd(rng) * m2_sc;
    }

    std::vector<float> sin_pos((size_t)cfg.S * cfg.D);
    fill_sinusoidal_pos(sin_pos.data(), cfg.S, cfg.D, 0.01f);

    AdamBuf ab_ga, ab_gm, ab_bout, ab_E, ab_P;
    ab_ga.init(cfg.L); ab_gm.init(cfg.L); ab_bout.init(cfg.V);
    ab_E.init(p.E_core.size()); ab_P.init(p.P_core.size());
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

    for (int step = 1; step <= steps; ++step) {
        bool do_qat = (step >= qat_start);
        Params pq;
        const Params* w_use = &p;
        if (do_qat) {
            quantize_params(cfg, tok, p, n_lev_emb, n_lev_core, n_lev_basis, bout_levels, nz_u, nz_umlp, pq);
            w_use = &pq;
        }

        std::vector<int> starts(batch);
        for (int b = 0; b < batch; ++b) starts[b] = pos_dist(rng);

        int n_thr = omp_get_max_threads();
        std::vector<Params> tgr(n_thr);
        for (int t = 0; t < n_thr; ++t) tgr[t].alloc(cfg);
        double batch_ce = 0.0;

        #pragma omp parallel for reduction(+:batch_ce) schedule(dynamic)
        for (int b = 0; b < batch; ++b) {
            int tid = omp_get_thread_num();
            const int* win = tr.data() + starts[b];
            const float* t_lg = nullptr;
            fnd::SeqBuffers tbuf;
            if (use_kd) {
                teacher.forward(win, nullptr, cfg.S, tbuf, 0.0f, 0);
                t_lg = tbuf.logits.data();
            }
            batch_ce += forward_backward_window(cfg, *w_use, spU, spUmlp, sin_pos, win,
                                                t_lg, kd_alpha, kd_temp, tgr[tid]);
        }

        Params gr; gr.alloc(cfg);
        for (int t = 0; t < n_thr; ++t) gr.add_from(tgr[t]);
        float invB = 1.0f / (float)batch;
        double gnorm = std::sqrt(gr.sq_norm()) * invB;
        float clip = (gnorm > 1.0) ? (float)(1.0 / gnorm) : 1.0f;
        float gscale = invB * clip;

        float cur_lr = lr;
        int warmup = std::min(60, steps / 10);
        if (step <= warmup) cur_lr = lr * ((float)step / (float)std::max(1, warmup));
        else {
            double prog = (double)(step - warmup) / (double)std::max(1, steps - warmup);
            cur_lr = lr * (float)(0.05 + 0.95 * 0.5 * (1.0 + std::cos(M_PI * prog)));
        }

        const float b1 = 0.9f, b2 = 0.98f;
        float bc1 = 1.0f - std::pow(b1, (float)step);
        float bc2 = 1.0f - std::pow(b2, (float)step);

        {
            float gw = gr.wts * gscale;
            m_wts = b1 * m_wts + (1.0f - b1) * gw;
            v_wts = b2 * v_wts + (1.0f - b2) * gw * gw;
            p.wts -= cur_lr * (m_wts / bc1) / (std::sqrt(v_wts / bc2) + 1e-8f);
            if (p.wts < 0.05f) p.wts = 0.05f;
        }
        adam_step(p.g_att, gr.g_att, ab_ga, cur_lr, 0.0f, b1, b2, bc1, bc2, gscale);
        adam_step(p.g_mlp, gr.g_mlp, ab_gm, cur_lr, 0.0f, b1, b2, bc1, bc2, gscale);
        adam_step(p.bout, gr.bout, ab_bout, cur_lr, 0.0f, b1, b2, bc1, bc2, gscale);
        adam_step(p.E_core, gr.E_core, ab_E, cur_lr, wd, b1, b2, bc1, bc2, gscale);
        adam_step(p.P_core, gr.P_core, ab_P, cur_lr, wd, b1, b2, bc1, bc2, gscale);
        for (int g = 0; g < cfg.G; ++g) {
            adam_step(p.Mq[g], gr.Mq[g], ab_Mq[g], cur_lr, wd, b1, b2, bc1, bc2, gscale);
            adam_step(p.Mk[g], gr.Mk[g], ab_Mk[g], cur_lr, wd, b1, b2, bc1, bc2, gscale);
            adam_step(p.Mv[g], gr.Mv[g], ab_Mv[g], cur_lr, wd, b1, b2, bc1, bc2, gscale);
            adam_step(p.Mo[g], gr.Mo[g], ab_Mo[g], cur_lr, wd, b1, b2, bc1, bc2, gscale);
            adam_step(p.M1[g], gr.M1[g], ab_M1[g], cur_lr, wd, b1, b2, bc1, bc2, gscale);
            adam_step(p.M2[g], gr.M2[g], ab_M2[g], cur_lr, wd, b1, b2, bc1, bc2, gscale);
        }

        if (step == 1 || step % 50 == 0 || step == steps) {
            double sec = std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count();
            std::cout << "step=" << step << "/" << steps
                      << " ce=" << std::fixed << std::setprecision(4) << (batch_ce / batch)
                      << " wts=" << std::setprecision(3) << p.wts
                      << " lr=" << std::scientific << std::setprecision(2) << cur_lr
                      << " gnorm=" << std::fixed << std::setprecision(2) << gnorm
                      << " qat=" << (do_qat ? 1 : 0)
                      << " elapsed=" << std::setprecision(1) << sec << "s"
                      << " (" << std::setprecision(0) << (sec * 1000.0 / step) << " ms/step)\n" << std::flush;
        }

        if (step % eval_every == 0 || step == steps) {
            Params pq_eval;
            C1K3Artifact art = quantize_params(cfg, tok, p, n_lev_emb, n_lev_core, n_lev_basis, bout_levels, nz_u, nz_umlp, pq_eval);
            std::string tmp_path = out_path + ".tmp";
            FileInfo fi = art.save(tmp_path);
            NativeC1K3 nm;
            nm.load_from_artifact(art);
            double e8 = nm.eval_heldout(ev, 8);
            double e32 = nm.eval_heldout(ev, 32);
            double ppb = (double)cfg.logical_params() / (double)fi.total_bytes;
            std::cout << "  [EVAL step=" << step << "] bytes=" << fi.total_bytes
                      << " (bout=" << fi.b_bout << " emb=" << fi.b_emb << " core=" << fi.b_core
                      << " U=" << fi.b_u << " Umlp=" << fi.b_umlp << ")"
                      << " total_ppb=" << std::fixed << std::setprecision(1) << ppb
                      << " eval8=" << std::setprecision(6) << e8 << " eval32=" << e32 << "\n" << std::flush;
            if (e32 < best_eval32) {
                best_eval32 = e32;
                std::rename(tmp_path.c_str(), out_path.c_str());
                std::cout << "  -> Saved new best to " << out_path << " (eval32=" << e32 << ", bytes=" << fi.total_bytes << ", ppb=" << std::setprecision(1) << ppb << ")\n" << std::flush;
            } else {
                std::remove(tmp_path.c_str());
            }
        }
    }
    return 0;
}
