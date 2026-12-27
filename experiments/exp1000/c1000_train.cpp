#include "c1000_common.hpp"
#include <chrono>

using namespace c1k;

struct TrainCfg {
    ArchConfig arch;
    std::string out_path;
    std::string tok_cmodel; // empty => byte-level (V=256)
    std::string train_path = "/workspace/cordon/datasets/prepared/english-books.txt";
    std::string eval_path = "/workspace/cordon/datasets/eval/heldout.txt";
    int n_levels = 5;
    int bout_levels = 15;
    int r_emb = 12, r_pos = 2, r_attn = 6, r_mlp = 5, r_adapt = 0;
    bool sin_pos = true;
    int steps = 3000;
    int batch = 8;
    float lr = 3e-3f;
    float wd = 1e-4f;
    uint64_t seed = 42;
    float qat_frac = 0.45f;
};

struct AdamParam {
    std::vector<float> w, m, v;
    void init(size_t n) { w.assign(n, 0.0f); m.assign(n, 0.0f); v.assign(n, 0.0f); }
    void step(const std::vector<float>& g, float lr, float wd, int t, float gscale) {
        const float b1 = 0.9f, b2 = 0.999f, eps = 1e-8f;
        float bc1 = 1.0f - std::pow(b1, (float)t);
        float bc2 = 1.0f - std::pow(b2, (float)t);
        for (size_t i = 0; i < w.size(); ++i) {
            float gi = g[i] * gscale;
            m[i] = b1 * m[i] + (1.0f - b1) * gi;
            v[i] = b2 * v[i] + (1.0f - b2) * gi * gi;
            float mh = m[i] / bc1;
            float vh = v[i] / bc2;
            w[i] -= lr * (mh / (std::sqrt(vh) + eps) + wd * w[i]);
        }
    }
};

struct FactorParams {
    AdamParam bout;
    AdamParam embA, embB;
    AdamParam posA, posB;
    AdamParam qA, qB, kA, kB, vA, vB, oA, oB;
    AdamParam w1A, w1B, w2A, w2B;
    std::vector<AdamParam> adA, adB;
    AdamParam scalars; // [0]=wts, [1..L]=g_att, [1+L..2L]=g_mlp

    void init(const TrainCfg& tc, const std::vector<int>& train_ids) {
        const auto& c = tc.arch;
        std::mt19937_64 rng(tc.seed);
        std::normal_distribution<float> nd(0.0f, 1.0f);
        auto fill_nd = [&](AdamParam& p, size_t n, float sd) {
            p.init(n);
            for (float& x : p.w) x = nd(rng) * sd;
        };

        // Init bout to empirical log-unigram (centered)
        bout.init(c.V);
        std::vector<double> cnt(c.V, 1.0);
        for (int id : train_ids) if (id >= 0 && id < c.V) cnt[id] += 1.0;
        double tot = 0.0, mean_lp = 0.0;
        for (double x : cnt) tot += x;
        for (int i = 0; i < c.V; ++i) { bout.w[i] = (float)std::log(cnt[i] / tot); mean_lp += bout.w[i]; }
        mean_lp /= c.V;
        for (int i = 0; i < c.V; ++i) bout.w[i] -= (float)mean_lp;

        float sd_emb = std::sqrt(0.06f / std::sqrt((float)std::max(1, tc.r_emb)));
        fill_nd(embA, (size_t)c.V * tc.r_emb, sd_emb);
        fill_nd(embB, (size_t)tc.r_emb * c.D, sd_emb);

        if (tc.r_pos > 0) {
            float sd_pos = std::sqrt(0.02f / std::sqrt((float)tc.r_pos));
            fill_nd(posA, (size_t)c.S * tc.r_pos, sd_pos);
            fill_nd(posB, (size_t)tc.r_pos * c.D, sd_pos);
        }

        float sd_attn = std::sqrt(0.7f / std::sqrt((float)c.D * std::max(1, tc.r_attn)));
        fill_nd(qA, (size_t)c.D * tc.r_attn, sd_attn); fill_nd(qB, (size_t)tc.r_attn * c.D, sd_attn);
        fill_nd(kA, (size_t)c.D * tc.r_attn, sd_attn); fill_nd(kB, (size_t)tc.r_attn * c.D, sd_attn);
        fill_nd(vA, (size_t)c.D * tc.r_attn, sd_attn); fill_nd(vB, (size_t)tc.r_attn * c.D, sd_attn);
        fill_nd(oA, (size_t)c.D * tc.r_attn, sd_attn); fill_nd(oB, (size_t)tc.r_attn * c.D, sd_attn);

        float sd_w1 = std::sqrt(0.7f / std::sqrt((float)c.D * std::max(1, tc.r_mlp)));
        float sd_w2 = std::sqrt(0.7f / std::sqrt((float)c.MLP * std::max(1, tc.r_mlp)));
        fill_nd(w1A, (size_t)c.D * tc.r_mlp, sd_w1); fill_nd(w1B, (size_t)tc.r_mlp * c.MLP, sd_w1);
        fill_nd(w2A, (size_t)c.MLP * tc.r_mlp, sd_w2); fill_nd(w2B, (size_t)tc.r_mlp * c.D, sd_w2);

        if (tc.r_adapt > 0) {
            adA.resize(c.L); adB.resize(c.L);
            float sd_ad = std::sqrt(0.15f / std::sqrt((float)c.D * tc.r_adapt));
            for (int l = 0; l < c.L; ++l) {
                fill_nd(adA[l], (size_t)c.D * tc.r_adapt, sd_ad);
                fill_nd(adB[l], (size_t)tc.r_adapt * c.D, sd_ad);
            }
        }

        scalars.init(1 + 2 * c.L);
        scalars.w[0] = 1.0f; // wts
        float g0 = 1.0f / std::sqrt(2.0f * (float)c.L);
        for (int l = 0; l < c.L; ++l) {
            scalars.w[1 + l] = g0;
            scalars.w[1 + c.L + l] = g0;
        }
    }
};

struct ActiveWeights {
    std::vector<float> bout, emb, pos;
    std::vector<float> embA, embB, posA, posB;
    std::vector<float> qA, qB, kA, kB, vA, vB, oA, oB;
    std::vector<float> w1A, w1B, w2A, w2B;
    std::vector<std::vector<float>> adA, adB;
    float wts = 1.0f;
    std::vector<float> g_att, g_mlp;
};

struct FactorGrads {
    std::vector<float> bout, emb, pos;
    std::vector<float> embA, embB, posA, posB;
    std::vector<float> qA, qB, kA, kB, vA, vB, oA, oB;
    std::vector<float> w1A, w1B, w2A, w2B;
    std::vector<std::vector<float>> adA, adB;
    std::vector<float> scalars;

    void alloc(const TrainCfg& tc) {
        const auto& c = tc.arch;
        bout.assign(c.V, 0.0f);
        emb.assign((size_t)c.V * c.D, 0.0f);
        pos.assign((size_t)c.S * c.D, 0.0f);
        embA.assign((size_t)c.V * tc.r_emb, 0.0f); embB.assign((size_t)tc.r_emb * c.D, 0.0f);
        posA.assign((size_t)c.S * tc.r_pos, 0.0f); posB.assign((size_t)tc.r_pos * c.D, 0.0f);
        qA.assign((size_t)c.D * tc.r_attn, 0.0f); qB.assign((size_t)tc.r_attn * c.D, 0.0f);
        kA.assign((size_t)c.D * tc.r_attn, 0.0f); kB.assign((size_t)tc.r_attn * c.D, 0.0f);
        vA.assign((size_t)c.D * tc.r_attn, 0.0f); vB.assign((size_t)tc.r_attn * c.D, 0.0f);
        oA.assign((size_t)c.D * tc.r_attn, 0.0f); oB.assign((size_t)tc.r_attn * c.D, 0.0f);
        w1A.assign((size_t)c.D * tc.r_mlp, 0.0f); w1B.assign((size_t)tc.r_mlp * c.MLP, 0.0f);
        w2A.assign((size_t)c.MLP * tc.r_mlp, 0.0f); w2B.assign((size_t)tc.r_mlp * c.D, 0.0f);
        adA.resize(c.L); adB.resize(c.L);
        for (int l = 0; l < c.L; ++l) {
            adA[l].assign((size_t)c.D * tc.r_adapt, 0.0f);
            adB[l].assign((size_t)tc.r_adapt * c.D, 0.0f);
        }
        scalars.assign(1 + 2 * c.L, 0.0f);
    }
    void zero() {
        auto z = [](std::vector<float>& v) { std::fill(v.begin(), v.end(), 0.0f); };
        z(bout); z(emb); z(pos); z(embA); z(embB); z(posA); z(posB);
        z(qA); z(qB); z(kA); z(kB); z(vA); z(vB); z(oA); z(oB);
        z(w1A); z(w1B); z(w2A); z(w2B); z(scalars);
        for (auto& v : adA) z(v);
        for (auto& v : adB) z(v);
    }
    void add_from(const FactorGrads& o) {
        auto a = [](std::vector<float>& d, const std::vector<float>& s) {
            for (size_t i = 0; i < d.size(); ++i) d[i] += s[i];
        };
        a(bout, o.bout); a(emb, o.emb); a(pos, o.pos);
        a(qA, o.qA); a(qB, o.qB); a(kA, o.kA); a(kB, o.kB);
        a(vA, o.vA); a(vB, o.vB); a(oA, o.oA); a(oB, o.oB);
        a(w1A, o.w1A); a(w1B, o.w1B); a(w2A, o.w2A); a(w2B, o.w2B);
        a(scalars, o.scalars);
        for (size_t l = 0; l < adA.size(); ++l) { a(adA[l], o.adA[l]); a(adB[l], o.adB[l]); }
    }
};

static void build_active(const TrainCfg& tc, const FactorParams& fp, bool quantize,
                         ActiveWeights& aw, C1000Artifact* art_out = nullptr) {
    const auto& c = tc.arch;
    auto prep = [&](const std::vector<float>& src, int nlev, std::vector<float>& dst,
                    float* sc_out, std::vector<int8_t>* q_out) {
        if (quantize) {
            float sc; std::vector<int8_t> q;
            quantize_sym(src, nlev, sc, q, dst);
            if (sc_out) *sc_out = sc;
            if (q_out) *q_out = std::move(q);
        } else {
            dst = src;
        }
    };
    prep(fp.bout.w, tc.bout_levels, aw.bout, art_out ? &art_out->s_bout : nullptr, art_out ? &art_out->q_bout : nullptr);
    prep(fp.embA.w, tc.n_levels, aw.embA, art_out ? &art_out->s_embA : nullptr, art_out ? &art_out->q_embA : nullptr);
    prep(fp.embB.w, tc.n_levels, aw.embB, art_out ? &art_out->s_embB : nullptr, art_out ? &art_out->q_embB : nullptr);
    if (tc.r_pos > 0) {
        prep(fp.posA.w, tc.n_levels, aw.posA, art_out ? &art_out->s_posA : nullptr, art_out ? &art_out->q_posA : nullptr);
        prep(fp.posB.w, tc.n_levels, aw.posB, art_out ? &art_out->s_posB : nullptr, art_out ? &art_out->q_posB : nullptr);
    }
    prep(fp.qA.w, tc.n_levels, aw.qA, art_out ? &art_out->s_qA : nullptr, art_out ? &art_out->q_qA : nullptr);
    prep(fp.qB.w, tc.n_levels, aw.qB, art_out ? &art_out->s_qB : nullptr, art_out ? &art_out->q_qB : nullptr);
    prep(fp.kA.w, tc.n_levels, aw.kA, art_out ? &art_out->s_kA : nullptr, art_out ? &art_out->q_kA : nullptr);
    prep(fp.kB.w, tc.n_levels, aw.kB, art_out ? &art_out->s_kB : nullptr, art_out ? &art_out->q_kB : nullptr);
    prep(fp.vA.w, tc.n_levels, aw.vA, art_out ? &art_out->s_vA : nullptr, art_out ? &art_out->q_vA : nullptr);
    prep(fp.vB.w, tc.n_levels, aw.vB, art_out ? &art_out->s_vB : nullptr, art_out ? &art_out->q_vB : nullptr);
    prep(fp.oA.w, tc.n_levels, aw.oA, art_out ? &art_out->s_oA : nullptr, art_out ? &art_out->q_oA : nullptr);
    prep(fp.oB.w, tc.n_levels, aw.oB, art_out ? &art_out->s_oB : nullptr, art_out ? &art_out->q_oB : nullptr);
    prep(fp.w1A.w, tc.n_levels, aw.w1A, art_out ? &art_out->s_w1A : nullptr, art_out ? &art_out->q_w1A : nullptr);
    prep(fp.w1B.w, tc.n_levels, aw.w1B, art_out ? &art_out->s_w1B : nullptr, art_out ? &art_out->q_w1B : nullptr);
    prep(fp.w2A.w, tc.n_levels, aw.w2A, art_out ? &art_out->s_w2A : nullptr, art_out ? &art_out->q_w2A : nullptr);
    prep(fp.w2B.w, tc.n_levels, aw.w2B, art_out ? &art_out->s_w2B : nullptr, art_out ? &art_out->q_w2B : nullptr);

    if (tc.r_adapt > 0) {
        aw.adA.resize(c.L); aw.adB.resize(c.L);
        if (art_out) { art_out->s_adA.resize(c.L); art_out->s_adB.resize(c.L); art_out->q_adA.resize(c.L); art_out->q_adB.resize(c.L); }
        for (int l = 0; l < c.L; ++l) {
            prep(fp.adA[l].w, tc.n_levels, aw.adA[l], art_out ? &art_out->s_adA[l] : nullptr, art_out ? &art_out->q_adA[l] : nullptr);
            prep(fp.adB[l].w, tc.n_levels, aw.adB[l], art_out ? &art_out->s_adB[l] : nullptr, art_out ? &art_out->q_adB[l] : nullptr);
        }
    }

    aw.wts = quantize ? round_f16(fp.scalars.w[0]) : fp.scalars.w[0];
    aw.g_att.resize(c.L); aw.g_mlp.resize(c.L);
    for (int l = 0; l < c.L; ++l) {
        aw.g_att[l] = quantize ? round_f16(fp.scalars.w[1 + l]) : fp.scalars.w[1 + l];
        aw.g_mlp[l] = quantize ? round_f16(fp.scalars.w[1 + c.L + l]) : fp.scalars.w[1 + c.L + l];
    }
    if (art_out) {
        art_out->cfg = c;
        art_out->flags = (tc.tok_cmodel.empty() ? 0 : 1) | (tc.sin_pos ? 2 : 0) | 4 | (tc.r_adapt > 0 ? 8 : 0);
        art_out->n_levels = (uint8_t)tc.n_levels;
        art_out->bout_levels = (uint8_t)tc.bout_levels;
        art_out->r_emb = (uint8_t)tc.r_emb;
        art_out->r_pos = (uint8_t)tc.r_pos;
        art_out->r_attn = (uint8_t)tc.r_attn;
        art_out->r_mlp = (uint8_t)tc.r_mlp;
        art_out->r_adapt = (uint8_t)tc.r_adapt;
        art_out->wts = aw.wts;
        art_out->g_att = aw.g_att;
        art_out->g_mlp = aw.g_mlp;
    }

    aw.emb.assign((size_t)c.V * c.D, 0.0f);
    matmul_nn(aw.embA.data(), aw.embB.data(), aw.emb.data(), c.V, tc.r_emb, c.D, false);
    aw.pos.assign((size_t)c.S * c.D, 0.0f);
    if (tc.sin_pos) fill_sinusoidal_pos(aw.pos.data(), c.S, c.D, 0.05f);
    if (tc.r_pos > 0) matmul_nn(aw.posA.data(), aw.posB.data(), aw.pos.data(), c.S, tc.r_pos, c.D, true);
}

// Per-thread scratch for factorized forward + backward
struct SeqWork {
    std::vector<float> x0;
    std::vector<std::vector<float>> h1, ln1_inv, ln1_xn;
    std::vector<std::vector<float>> zq, zk, zv, zo, zad;
    std::vector<std::vector<float>> q, k, v, probs, att, o_raw, x1;
    std::vector<std::vector<float>> h2, ln2_inv, ln2_xn;
    std::vector<std::vector<float>> z1, pre, act, z2, mlp_raw, x2;
    std::vector<float> lnf_inv, lnf_xn, xf, logits;

    void alloc(const TrainCfg& tc) {
        const auto& c = tc.arch;
        const int T = c.S, D = c.D, L = c.L, H = c.H, MLP = c.MLP, V = c.V;
        x0.resize(T * D);
        h1.resize(L); ln1_inv.resize(L); ln1_xn.resize(L);
        zq.resize(L); zk.resize(L); zv.resize(L); zo.resize(L); zad.resize(L);
        q.resize(L); k.resize(L); v.resize(L); probs.resize(L); att.resize(L); o_raw.resize(L); x1.resize(L);
        h2.resize(L); ln2_inv.resize(L); ln2_xn.resize(L);
        z1.resize(L); pre.resize(L); act.resize(L); z2.resize(L); mlp_raw.resize(L); x2.resize(L);
        for (int l = 0; l < L; ++l) {
            h1[l].resize(T * D); ln1_inv[l].resize(T); ln1_xn[l].resize(T * D);
            zq[l].resize(T * tc.r_attn); zk[l].resize(T * tc.r_attn);
            zv[l].resize(T * tc.r_attn); zo[l].resize(T * tc.r_attn);
            if (tc.r_adapt > 0) zad[l].resize(T * tc.r_adapt);
            q[l].resize(T * D); k[l].resize(T * D); v[l].resize(T * D);
            probs[l].resize(H * T * T); att[l].resize(T * D); o_raw[l].resize(T * D); x1[l].resize(T * D);
            h2[l].resize(T * D); ln2_inv[l].resize(T); ln2_xn[l].resize(T * D);
            z1[l].resize(T * tc.r_mlp); pre[l].resize(T * MLP); act[l].resize(T * MLP);
            z2[l].resize(T * tc.r_mlp); mlp_raw[l].resize(T * D); x2[l].resize(T * D);
        }
        lnf_inv.resize(T); lnf_xn.resize(T * D); xf.resize(T * D);
        logits.resize(T * V);
    }
};

static inline void ln_fwd_unit(const float* x, float* y, float* inv_out, float* xn_out, int T, int D) {
    const float invD = 1.0f / D;
    for (int t = 0; t < T; ++t) {
        const float* xr = x + t * D;
        float m = 0.0f;
        for (int j = 0; j < D; ++j) m += xr[j];
        m *= invD;
        float va = 0.0f;
        for (int j = 0; j < D; ++j) { float d = xr[j] - m; va += d * d; }
        float inv = 1.0f / std::sqrt(va * invD + 1e-5f);
        inv_out[t] = inv;
        float* xnr = xn_out + t * D;
        float* yr = y + t * D;
        for (int j = 0; j < D; ++j) {
            float xn = (xr[j] - m) * inv;
            xnr[j] = xn;
            yr[j] = xn; // gamma=1, beta=0
        }
    }
}

static inline void ln_bwd_unit(const float* dy, const float* xn, const float* inv,
                               float* dx, int T, int D, bool add_dx) {
    const float invD = 1.0f / D;
    for (int t = 0; t < T; ++t) {
        const float* dyr = dy + t * D;
        const float* xnr = xn + t * D;
        float iv = inv[t];
        float s1 = 0.0f, s2 = 0.0f;
        for (int j = 0; j < D; ++j) { s1 += dyr[j]; s2 += dyr[j] * xnr[j]; }
        float* dxr = dx + t * D;
        for (int j = 0; j < D; ++j) {
            float v = iv * (dyr[j] - invD * s1 - invD * xnr[j] * s2);
            if (add_dx) dxr[j] += v; else dxr[j] = v;
        }
    }
}

static double seq_fwd_bwd(const TrainCfg& tc, const ActiveWeights& aw, const int* win,
                          SeqWork& sw, FactorGrads& fg, bool do_bwd) {
    const auto& c = tc.arch;
    const int T = c.S, D = c.D, L = c.L, H = c.H, HD = c.HD(), MLP = c.MLP, V = c.V;
    const float att_sc = 1.0f / std::sqrt((float)HD);

    for (int t = 0; t < T; ++t) {
        const float* er = aw.emb.data() + (size_t)win[t] * D;
        const float* pr = aw.pos.data() + (size_t)t * D;
        float* xr = sw.x0.data() + (size_t)t * D;
        for (int j = 0; j < D; ++j) xr[j] = er[j] + pr[j];
    }

    const float* cur = sw.x0.data();
    for (int l = 0; l < L; ++l) {
        ln_fwd_unit(cur, sw.h1[l].data(), sw.ln1_inv[l].data(), sw.ln1_xn[l].data(), T, D);
        matmul_nn(sw.h1[l].data(), aw.qA.data(), sw.zq[l].data(), T, D, tc.r_attn);
        matmul_nn(sw.zq[l].data(), aw.qB.data(), sw.q[l].data(), T, tc.r_attn, D);
        matmul_nn(sw.h1[l].data(), aw.kA.data(), sw.zk[l].data(), T, D, tc.r_attn);
        matmul_nn(sw.zk[l].data(), aw.kB.data(), sw.k[l].data(), T, tc.r_attn, D);
        matmul_nn(sw.h1[l].data(), aw.vA.data(), sw.zv[l].data(), T, D, tc.r_attn);
        matmul_nn(sw.zv[l].data(), aw.vB.data(), sw.v[l].data(), T, tc.r_attn, D);

        std::fill(sw.att[l].begin(), sw.att[l].end(), 0.0f);
        for (int hd = 0; hd < H; ++hd) {
            int off = hd * HD;
            float* pr_base = sw.probs[l].data() + hd * T * T;
            for (int t = 0; t < T; ++t) {
                const float* qt = sw.q[l].data() + t * D + off;
                float* pr_row = pr_base + t * T;
                float mx = -1e30f;
                for (int s = 0; s <= t; ++s) {
                    const float* ks = sw.k[l].data() + s * D + off;
                    float dot = 0.0f;
                    for (int j = 0; j < HD; ++j) dot += qt[j] * ks[j];
                    float sc = dot * att_sc;
                    pr_row[s] = sc;
                    if (sc > mx) mx = sc;
                }
                float sm = 0.0f;
                for (int s = 0; s <= t; ++s) { pr_row[s] = std::exp(pr_row[s] - mx); sm += pr_row[s]; }
                float inv_s = 1.0f / sm;
                float* ao = sw.att[l].data() + t * D + off;
                for (int s = 0; s <= t; ++s) {
                    float pr = pr_row[s] * inv_s;
                    pr_row[s] = pr;
                    const float* vs = sw.v[l].data() + s * D + off;
                    for (int j = 0; j < HD; ++j) ao[j] += pr * vs[j];
                }
                for (int s = t + 1; s < T; ++s) pr_row[s] = 0.0f;
            }
        }
        matmul_nn(sw.att[l].data(), aw.oA.data(), sw.zo[l].data(), T, D, tc.r_attn);
        matmul_nn(sw.zo[l].data(), aw.oB.data(), sw.o_raw[l].data(), T, tc.r_attn, D);
        float ga = aw.g_att[l];
        for (int i = 0; i < T * D; ++i) sw.x1[l][i] = cur[i] + ga * sw.o_raw[l][i];
        if (tc.r_adapt > 0) {
            matmul_nn(sw.att[l].data(), aw.adA[l].data(), sw.zad[l].data(), T, D, tc.r_adapt);
            matmul_nn(sw.zad[l].data(), aw.adB[l].data(), sw.x1[l].data(), T, tc.r_adapt, D, true);
        }

        ln_fwd_unit(sw.x1[l].data(), sw.h2[l].data(), sw.ln2_inv[l].data(), sw.ln2_xn[l].data(), T, D);
        matmul_nn(sw.h2[l].data(), aw.w1A.data(), sw.z1[l].data(), T, D, tc.r_mlp);
        matmul_nn(sw.z1[l].data(), aw.w1B.data(), sw.pre[l].data(), T, tc.r_mlp, MLP);
        for (int i = 0; i < T * MLP; ++i) sw.act[l][i] = sw.pre[l][i] > 0.0f ? sw.pre[l][i] : 0.0f;
        matmul_nn(sw.act[l].data(), aw.w2A.data(), sw.z2[l].data(), T, MLP, tc.r_mlp);
        matmul_nn(sw.z2[l].data(), aw.w2B.data(), sw.mlp_raw[l].data(), T, tc.r_mlp, D);
        float gm = aw.g_mlp[l];
        for (int i = 0; i < T * D; ++i) sw.x2[l][i] = sw.x1[l][i] + gm * sw.mlp_raw[l][i];
        cur = sw.x2[l].data();
    }

    ln_fwd_unit(cur, sw.xf.data(), sw.lnf_inv.data(), sw.lnf_xn.data(), T, D);
    // logits = wts * (xf @ emb^T) + bout
    matmul_nt(sw.xf.data(), aw.emb.data(), sw.logits.data(), T, D, V, false);
    double loss_sum = 0.0;
    std::vector<float> dlogits;
    if (do_bwd) dlogits.resize(T * V);
    const float invT = 1.0f / (float)T;
    float d_wts_acc = 0.0f;

    for (int t = 0; t < T; ++t) {
        float* lr = sw.logits.data() + t * V;
        double mx = -1e30;
        for (int j = 0; j < V; ++j) {
            double val = (double)aw.wts * (double)lr[j] + (double)aw.bout[j];
            if (val > mx) mx = val;
        }
        double sm = 0.0;
        for (int j = 0; j < V; ++j) {
            double val = (double)aw.wts * (double)lr[j] + (double)aw.bout[j];
            sm += std::exp(val - mx);
        }
        int tgt = win[t + 1];
        double pr_tgt = std::exp(((double)aw.wts * (double)lr[tgt] + (double)aw.bout[tgt]) - mx) / sm;
        loss_sum += -std::log(pr_tgt + 1e-9);
        if (do_bwd) {
            float* dlr = dlogits.data() + t * V;
            for (int j = 0; j < V; ++j) {
                double val = (double)aw.wts * (double)lr[j] + (double)aw.bout[j];
                float p = (float)(std::exp(val - mx) / sm);
                float g = (p - (j == tgt ? 1.0f : 0.0f)) * invT;
                dlr[j] = g;
                fg.bout[j] += g;
                d_wts_acc += g * lr[j];
            }
        }
    }
    if (!do_bwd) return loss_sum / (double)T;

    fg.scalars[0] += d_wts_acc;
    // dxf = wts * (dlogits @ emb), demb += wts * (dlogits^T @ xf)
    std::vector<float> dxf(T * D, 0.0f);
    for (int i = 0; i < T * V; ++i) dlogits[i] *= aw.wts;
    matmul_nn(dlogits.data(), aw.emb.data(), dxf.data(), T, V, D, false);
    matmul_tn_add(dlogits.data(), sw.xf.data(), fg.emb.data(), T, V, D);

    std::vector<float> dx(T * D, 0.0f), dx1(T * D), dh(T * D);
    std::vector<float> d_mlp_raw(T * D), dz_mlp(T * tc.r_mlp), d_act(T * MLP), d_pre(T * MLP);
    std::vector<float> d_o_raw(T * D), dz_att(T * tc.r_attn), d_att(T * D), dq(T * D), dk(T * D), dv(T * D);
    std::vector<float> dz_ad(T * std::max(1, tc.r_adapt));

    ln_bwd_unit(dxf.data(), sw.lnf_xn.data(), sw.lnf_inv.data(), dx.data(), T, D, false);

    for (int l = L - 1; l >= 0; --l) {
        // MLP residual: x2 = x1 + gm * mlp_raw
        float gm = aw.g_mlp[l];
        float dgm = 0.0f;
        for (int i = 0; i < T * D; ++i) {
            dgm += dx[i] * sw.mlp_raw[l][i];
            d_mlp_raw[i] = gm * dx[i];
        }
        fg.scalars[1 + L + l] += dgm;
        // mlp_raw = z2 @ w2B, z2 = act @ w2A
        matmul_tn_add(sw.z2[l].data(), d_mlp_raw.data(), fg.w2B.data(), T, tc.r_mlp, D);
        matmul_nt(d_mlp_raw.data(), aw.w2B.data(), dz_mlp.data(), T, D, tc.r_mlp, false);
        matmul_tn_add(sw.act[l].data(), dz_mlp.data(), fg.w2A.data(), T, MLP, tc.r_mlp);
        matmul_nt(dz_mlp.data(), aw.w2A.data(), d_act.data(), T, tc.r_mlp, MLP, false);
        for (int i = 0; i < T * MLP; ++i) d_pre[i] = sw.pre[l][i] > 0.0f ? d_act[i] : 0.0f;
        // pre = z1 @ w1B, z1 = h2 @ w1A
        matmul_tn_add(sw.z1[l].data(), d_pre.data(), fg.w1B.data(), T, tc.r_mlp, MLP);
        matmul_nt(d_pre.data(), aw.w1B.data(), dz_mlp.data(), T, MLP, tc.r_mlp, false);
        matmul_tn_add(sw.h2[l].data(), dz_mlp.data(), fg.w1A.data(), T, D, tc.r_mlp);
        matmul_nt(dz_mlp.data(), aw.w1A.data(), dh.data(), T, tc.r_mlp, D, false);

        dx1 = dx;
        ln_bwd_unit(dh.data(), sw.ln2_xn[l].data(), sw.ln2_inv[l].data(), dx1.data(), T, D, true);

        // Attn residual: x1 = x + ga * o_raw (+ adapter)
        float ga = aw.g_att[l];
        float dga = 0.0f;
        for (int i = 0; i < T * D; ++i) {
            dga += dx1[i] * sw.o_raw[l][i];
            d_o_raw[i] = ga * dx1[i];
        }
        fg.scalars[1 + l] += dga;
        matmul_tn_add(sw.zo[l].data(), d_o_raw.data(), fg.oB.data(), T, tc.r_attn, D);
        matmul_nt(d_o_raw.data(), aw.oB.data(), dz_att.data(), T, D, tc.r_attn, false);
        matmul_tn_add(sw.att[l].data(), dz_att.data(), fg.oA.data(), T, D, tc.r_attn);
        matmul_nt(dz_att.data(), aw.oA.data(), d_att.data(), T, tc.r_attn, D, false);

        if (tc.r_adapt > 0) {
            matmul_tn_add(sw.zad[l].data(), dx1.data(), fg.adB[l].data(), T, tc.r_adapt, D);
            matmul_nt(dx1.data(), aw.adB[l].data(), dz_ad.data(), T, D, tc.r_adapt, false);
            matmul_tn_add(sw.att[l].data(), dz_ad.data(), fg.adA[l].data(), T, D, tc.r_adapt);
            matmul_nt(dz_ad.data(), aw.adA[l].data(), d_att.data(), T, tc.r_adapt, D, true);
        }

        // Attention backward
        std::fill(dq.begin(), dq.end(), 0.0f);
        std::fill(dk.begin(), dk.end(), 0.0f);
        std::fill(dv.begin(), dv.end(), 0.0f);
        for (int hd = 0; hd < H; ++hd) {
            int off = hd * HD;
            const float* pr_base = sw.probs[l].data() + hd * T * T;
            for (int t = 0; t < T; ++t) {
                const float* pr_row = pr_base + t * T;
                const float* da = d_att.data() + t * D + off;
                float dp[256];
                float dot_p = 0.0f;
                for (int s = 0; s <= t; ++s) {
                    const float* vs = sw.v[l].data() + s * D + off;
                    float* dvs = dv.data() + s * D + off;
                    float pr = pr_row[s];
                    float d = 0.0f;
                    for (int j = 0; j < HD; ++j) {
                        d += da[j] * vs[j];
                        dvs[j] += pr * da[j];
                    }
                    dp[s] = d;
                    dot_p += pr * d;
                }
                const float* qt = sw.q[l].data() + t * D + off;
                float* dqt = dq.data() + t * D + off;
                for (int s = 0; s <= t; ++s) {
                    float dsc = pr_row[s] * (dp[s] - dot_p) * att_sc;
                    const float* ks = sw.k[l].data() + s * D + off;
                    float* dks = dk.data() + s * D + off;
                    for (int j = 0; j < HD; ++j) {
                        dqt[j] += dsc * ks[j];
                        dks[j] += dsc * qt[j];
                    }
                }
            }
        }
        std::fill(dh.begin(), dh.end(), 0.0f);
        auto bwd_qkv = [&](const std::vector<float>& dY, const std::vector<float>& Z,
                           const std::vector<float>& A, const std::vector<float>& B,
                           std::vector<float>& dA, std::vector<float>& dB) {
            matmul_tn_add(Z.data(), dY.data(), dB.data(), T, tc.r_attn, D);
            matmul_nt(dY.data(), B.data(), dz_att.data(), T, D, tc.r_attn, false);
            matmul_tn_add(sw.h1[l].data(), dz_att.data(), dA.data(), T, D, tc.r_attn);
            matmul_nt(dz_att.data(), A.data(), dh.data(), T, tc.r_attn, D, true);
        };
        bwd_qkv(dq, sw.zq[l], aw.qA, aw.qB, fg.qA, fg.qB);
        bwd_qkv(dk, sw.zk[l], aw.kA, aw.kB, fg.kA, fg.kB);
        bwd_qkv(dv, sw.zv[l], aw.vA, aw.vB, fg.vA, fg.vB);

        dx = dx1;
        ln_bwd_unit(dh.data(), sw.ln1_xn[l].data(), sw.ln1_inv[l].data(), dx.data(), T, D, true);
    }

    for (int t = 0; t < T; ++t) {
        const float* dxr = dx.data() + (size_t)t * D;
        float* der = fg.emb.data() + (size_t)win[t] * D;
        float* dpr = fg.pos.data() + (size_t)t * D;
        for (int j = 0; j < D; ++j) { der[j] += dxr[j]; dpr[j] += dxr[j]; }
    }
    return loss_sum / (double)T;
}

int main(int argc, char** argv) {
    TrainCfg tc;
    for (int i = 1; i < argc; ++i) {
        std::string a = argv[i];
        auto nxt = [&]() -> std::string { assert(i + 1 < argc); return argv[++i]; };
        if (a == "--out") tc.out_path = nxt();
        else if (a == "--tok") tc.tok_cmodel = nxt();
        else if (a == "--V") tc.arch.V = std::stoi(nxt());
        else if (a == "--L") tc.arch.L = std::stoi(nxt());
        else if (a == "--D") tc.arch.D = std::stoi(nxt());
        else if (a == "--H") tc.arch.H = std::stoi(nxt());
        else if (a == "--MLP") tc.arch.MLP = std::stoi(nxt());
        else if (a == "--S") tc.arch.S = std::stoi(nxt());
        else if (a == "--nlev") tc.n_levels = std::stoi(nxt());
        else if (a == "--blev") tc.bout_levels = std::stoi(nxt());
        else if (a == "--remb") tc.r_emb = std::stoi(nxt());
        else if (a == "--rpos") tc.r_pos = std::stoi(nxt());
        else if (a == "--rattn") tc.r_attn = std::stoi(nxt());
        else if (a == "--rmlp") tc.r_mlp = std::stoi(nxt());
        else if (a == "--radapt") tc.r_adapt = std::stoi(nxt());
        else if (a == "--steps") tc.steps = std::stoi(nxt());
        else if (a == "--batch") tc.batch = std::stoi(nxt());
        else if (a == "--lr") tc.lr = std::stof(nxt());
        else if (a == "--seed") tc.seed = std::stoull(nxt());
        else if (a == "--qat-frac") tc.qat_frac = std::stof(nxt());
    }
    assert(!tc.out_path.empty());

    Tokenizer tok;
    if (!tc.tok_cmodel.empty()) {
        assert(tok.load_merges_from_cmodel(tc.tok_cmodel));
    }
    std::vector<int> train_ids = tok.encode(read_file_str(tc.train_path));
    std::vector<int> eval_ids = tok.encode(read_file_str(tc.eval_path));

    auto t0 = std::chrono::steady_clock::now();
    FactorParams fp;
    fp.init(tc, train_ids);

    int nthreads = omp_get_max_threads();
    std::vector<SeqWork> works(nthreads);
    std::vector<FactorGrads> tgrads(nthreads);
    for (int th = 0; th < nthreads; ++th) { works[th].alloc(tc); tgrads[th].alloc(tc); }
    FactorGrads gsum; gsum.alloc(tc);
    ActiveWeights aw;

    std::mt19937_64 rng(tc.seed + 999);
    int train_span = (int)train_ids.size() - tc.arch.S - 1;
    int eval_span = (int)eval_ids.size() - tc.arch.S - 1;
    int qat_start = (int)(tc.steps * tc.qat_frac);

    double best_eval = 1e9;
    C1000Artifact best_art;
    best_art.tok = tok;

    auto eval_quick = [&](bool quantize, int nw) -> double {
        build_active(tc, fp, quantize, aw);
        double tot = 0.0;
        #pragma omp parallel for reduction(+:tot)
        for (int w = 0; w < nw; ++w) {
            int th = omp_get_thread_num();
            int st = (w * 113) % eval_span;
            st -= st % 9;
            tot += seq_fwd_bwd(tc, aw, eval_ids.data() + st, works[th], tgrads[th], false);
        }
        return tot / (double)nw;
    };

    for (int step = 1; step <= tc.steps; ++step) {
        bool qat = (step >= qat_start);
        build_active(tc, fp, qat, aw);

        std::vector<int> starts(tc.batch);
        for (int b = 0; b < tc.batch; ++b) starts[b] = (int)(rng() % train_span);

        for (int th = 0; th < nthreads; ++th) tgrads[th].zero();
        double bload = 0.0;
        #pragma omp parallel for reduction(+:bload)
        for (int b = 0; b < tc.batch; ++b) {
            int th = omp_get_thread_num();
            bload += seq_fwd_bwd(tc, aw, train_ids.data() + starts[b], works[th], tgrads[th], true);
        }

        gsum.zero();
        for (int th = 0; th < nthreads; ++th) gsum.add_from(tgrads[th]);
        // Chain rule for emb = embA @ embB, pos = posA @ posB
        matmul_nt(gsum.emb.data(), aw.embB.data(), gsum.embA.data(), tc.arch.V, tc.arch.D, tc.r_emb, false);
        matmul_tn_add(aw.embA.data(), gsum.emb.data(), gsum.embB.data(), tc.arch.V, tc.r_emb, tc.arch.D);
        if (tc.r_pos > 0) {
            matmul_nt(gsum.pos.data(), aw.posB.data(), gsum.posA.data(), tc.arch.S, tc.arch.D, tc.r_pos, false);
            matmul_tn_add(aw.posA.data(), gsum.pos.data(), gsum.posB.data(), tc.arch.S, tc.r_pos, tc.arch.D);
        }

        // Global grad norm clipping
        float invB = 1.0f / (float)tc.batch;
        double g2 = 0.0;
        auto acc2 = [&](const std::vector<float>& g) {
            for (float x : g) { double v = (double)x * invB; g2 += v * v; }
        };
        acc2(gsum.bout); acc2(gsum.embA); acc2(gsum.embB);
        if (tc.r_pos > 0) { acc2(gsum.posA); acc2(gsum.posB); }
        acc2(gsum.qA); acc2(gsum.qB); acc2(gsum.kA); acc2(gsum.kB);
        acc2(gsum.vA); acc2(gsum.vB); acc2(gsum.oA); acc2(gsum.oB);
        acc2(gsum.w1A); acc2(gsum.w1B); acc2(gsum.w2A); acc2(gsum.w2B);
        for (int l = 0; l < tc.arch.L; ++l) { acc2(gsum.adA[l]); acc2(gsum.adB[l]); }
        acc2(gsum.scalars);
        float gnorm = (float)std::sqrt(g2);
        float gscale = invB * (gnorm > 1.0f ? (1.0f / gnorm) : 1.0f);

        // Cosine LR with warmup
        float lr_cur;
        int warm = std::min(150, tc.steps / 10);
        if (step <= warm) lr_cur = tc.lr * ((float)step / (float)warm);
        else {
            float prog = (float)(step - warm) / (float)(tc.steps - warm);
            lr_cur = tc.lr * (0.06f + 0.94f * 0.5f * (1.0f + std::cos(3.14159265f * prog)));
        }
        if (qat && step < qat_start + 150) lr_cur *= 0.6f;

        fp.bout.step(gsum.bout, lr_cur, 0.0f, step, gscale);
        fp.embA.step(gsum.embA, lr_cur, tc.wd, step, gscale);
        fp.embB.step(gsum.embB, lr_cur, tc.wd, step, gscale);
        if (tc.r_pos > 0) {
            fp.posA.step(gsum.posA, lr_cur, tc.wd, step, gscale);
            fp.posB.step(gsum.posB, lr_cur, tc.wd, step, gscale);
        }
        fp.qA.step(gsum.qA, lr_cur, tc.wd, step, gscale); fp.qB.step(gsum.qB, lr_cur, tc.wd, step, gscale);
        fp.kA.step(gsum.kA, lr_cur, tc.wd, step, gscale); fp.kB.step(gsum.kB, lr_cur, tc.wd, step, gscale);
        fp.vA.step(gsum.vA, lr_cur, tc.wd, step, gscale); fp.vB.step(gsum.vB, lr_cur, tc.wd, step, gscale);
        fp.oA.step(gsum.oA, lr_cur, tc.wd, step, gscale); fp.oB.step(gsum.oB, lr_cur, tc.wd, step, gscale);
        fp.w1A.step(gsum.w1A, lr_cur, tc.wd, step, gscale); fp.w1B.step(gsum.w1B, lr_cur, tc.wd, step, gscale);
        fp.w2A.step(gsum.w2A, lr_cur, tc.wd, step, gscale); fp.w2B.step(gsum.w2B, lr_cur, tc.wd, step, gscale);
        for (int l = 0; l < tc.arch.L; ++l) {
            if (tc.r_adapt > 0) {
                fp.adA[l].step(gsum.adA[l], lr_cur, tc.wd, step, gscale);
                fp.adB[l].step(gsum.adB[l], lr_cur, tc.wd, step, gscale);
            }
        }
        fp.scalars.step(gsum.scalars, lr_cur * 0.5f, 0.0f, step, gscale);

        int eval_every = std::max(250, tc.steps / 10);
        if (step % eval_every == 0 || step == tc.steps) {
            double ev = eval_quick(true, 32);
            double ev_c = qat ? ev : eval_quick(false, 32);
            double sec = std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count();
            std::cout << "[step " << step << "/" << tc.steps << "] "
                      << (qat ? "QAT" : "CNT")
                      << " train=" << std::fixed << std::setprecision(4) << (bload / tc.batch)
                      << " eval32_c=" << ev_c
                      << " eval32_q=" << ev << " t=" << std::setprecision(1) << sec << "s\n" << std::flush;
            if (ev < best_eval && (qat || step == tc.steps)) {
                best_eval = ev;
                C1000Artifact art;
                art.tok = tok;
                build_active(tc, fp, true, aw, &art);
                best_art = std::move(art);
            }
        }
    }

    auto info = best_art.save(tc.out_path);
    int64_t lp = tc.arch.logical_params();
    std::cout << "SAVED " << tc.out_path
              << " logical_params=" << lp
              << " total_bytes=" << info.total_bytes
              << " tok_bytes=" << info.tok_bytes
              << " model_bytes=" << info.model_bytes
              << " total_ppb=" << std::fixed << std::setprecision(2) << ((double)lp / info.total_bytes)
              << " model_ppb=" << ((double)lp / info.model_bytes)
              << " best_eval32=" << std::setprecision(4) << best_eval << "\n";
    return 0;
}
