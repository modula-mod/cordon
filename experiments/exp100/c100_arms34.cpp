#include "c100_codec.hpp"
#include <chrono>

using namespace c100;

struct Arm3Config {
    std::string tag;
    std::string out_path;
    uint64_t seed = 777;
    bool use_prior = true;
    bool tie_wout = true;
    int n_levels = 3; // 3 (ternary) or 5 (quinary)
    int r_emb = 12;
    int r_wout = 2;
    int r_pos = 4;
    int r_attn = 3;
    int r_mlp = 3;
    float kd_alpha = 0.5f;
    int steps = 1000;
};

static void quantize_sym(const std::vector<float>& x, int n_levels,
                         float& scale_out, std::vector<int8_t>& q_out, std::vector<float>& xq_out) {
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
    if (n_levels == 3) {
        float tau = 0.7f * mean_abs;
        double s_nz = 0.0;
        int cnt = 0;
        for (float v : x) {
            if (std::abs(v) > tau) { s_nz += std::abs(v); cnt++; }
        }
        float sc = (cnt > 0) ? (float)(s_nz / (double)cnt) : mean_abs;
        sc = f16_to_f32(f32_to_f16(sc));
        scale_out = sc;
        for (size_t i = 0; i < n; ++i) {
            int8_t q = 0;
            if (x[i] > tau) q = 1;
            else if (x[i] < -tau) q = -1;
            q_out[i] = q;
            xq_out[i] = (float)q * sc;
        }
    } else {
        // 5-level {-2, -1, 0, +1, +2}
        float sc = mean_abs * 0.9f;
        sc = f16_to_f32(f32_to_f16(sc));
        if (sc < 1e-7f) sc = 1e-7f;
        scale_out = sc;
        for (size_t i = 0; i < n; ++i) {
            int q = (int)std::round(x[i] / sc);
            q = std::clamp(q, -2, 2);
            q_out[i] = (int8_t)q;
            xq_out[i] = (float)q * sc;
        }
    }
}

static void run_arm34(const Model& teacher, const std::vector<int>& train_ids,
                      const std::vector<int>& eval_ids, const Arm3Config& cfg) {
    auto t0 = std::chrono::steady_clock::now();
    Model m;
    m.tok = teacher.tok;

    // Precompute seeded priors for 2D tensors
    std::vector<std::vector<float>> priors(N_TENSORS);
    std::vector<float> prior_alpha(N_TENSORS, 0.0f);
    std::vector<int> ranks(N_TENSORS, 0);
    std::vector<bool> store_1d(N_TENSORS, false);

    // Shadow continuous parameters: A, B for 2D; v1d for stored 1D
    std::vector<std::vector<float>> A(N_TENSORS), B(N_TENSORS), v1d(N_TENSORS);
    std::vector<std::vector<float>> Aq(N_TENSORS), Bq(N_TENSORS), v1dq(N_TENSORS);
    std::vector<std::vector<int8_t>> qA(N_TENSORS), qB(N_TENSORS), q1d(N_TENSORS);
    std::vector<float> sA(N_TENSORS, 0.0f), sB(N_TENSORS, 0.0f), s1d(N_TENSORS, 0.0f);
    float wout_tie_scale = cfg.tie_wout ? 1.0f : 0.0f;

    std::mt19937_64 init_rng(cfg.seed + 1337);
    std::normal_distribution<float> nd(0.0f, 1.0f);

    for (int t = 0; t < N_TENSORS; ++t) {
        const std::string& nm = m.specs[t].name;
        int R = m.specs[t].r, C = m.specs[t].c;
        if (R > 1) {
            int rk = 0;
            if (nm == "emb") rk = cfg.r_emb;
            else if (nm == "wout") rk = cfg.r_wout;
            else if (nm == "pos") rk = cfg.r_pos;
            else if (nm.find(".w1") != std::string::npos || nm.find(".w2") != std::string::npos) rk = cfg.r_mlp;
            else rk = cfg.r_attn;
            ranks[t] = rk;
            if (cfg.use_prior && nm != "emb" && nm != "wout" && nm != "pos") {
                priors[t].resize(R * C);
                fill_seeded_prior(priors[t].data(), R * C, cfg.seed, t);
                prior_alpha[t] = 0.015f; // small full-rank prior
            }
            if (rk > 0) {
                A[t].resize(R * rk);
                B[t].resize(rk * C);
                float std_ab = std::sqrt(0.08f / std::sqrt((float)rk));
                for (float& x : A[t]) x = nd(init_rng) * std_ab;
                for (float& x : B[t]) x = nd(init_rng) * std_ab;
            }
        } else {
            // Store bout and all LayerNorm gammas/betas; keep MLP biases b1/b2 at 0 to save bytes
            if (nm == "bout" || nm.find("ln") != std::string::npos) {
                store_1d[t] = true;
                v1d[t].assign(R * C, 0.0f);
            }
        }
    }

    // AdamW states for A, B, v1d, prior_alpha, wout_tie_scale
    std::vector<std::vector<float>> Am(N_TENSORS), Av(N_TENSORS), Bm(N_TENSORS), Bv(N_TENSORS);
    std::vector<std::vector<float>> v1m(N_TENSORS), v1v(N_TENSORS);
    std::vector<float> pam(N_TENSORS, 0.0f), pav(N_TENSORS, 0.0f);
    float wts_m = 0.0f, wts_v = 0.0f;
    for (int t = 0; t < N_TENSORS; ++t) {
        Am[t].assign(A[t].size(), 0.0f); Av[t].assign(A[t].size(), 0.0f);
        Bm[t].assign(B[t].size(), 0.0f); Bv[t].assign(B[t].size(), 0.0f);
        v1m[t].assign(v1d[t].size(), 0.0f); v1v[t].assign(v1d[t].size(), 0.0f);
    }

    int nthreads = omp_get_max_threads();
    std::vector<std::vector<std::vector<float>>> tgrads(nthreads, std::vector<std::vector<float>>(N_TENSORS));
    for (int th = 0; th < nthreads; ++th)
        for (int t = 0; t < N_TENSORS; ++t) tgrads[th][t].assign(m.specs[t].size(), 0.0f);

    auto materialize = [&](bool quantize) {
        float wts = quantize ? f16_to_f32(f32_to_f16(wout_tie_scale)) : wout_tie_scale;
        for (int t = 0; t < N_TENSORS; ++t) {
            int R = m.specs[t].r, C = m.specs[t].c;
            if (R > 1) {
                std::fill(m.w[t].begin(), m.w[t].end(), 0.0f);
                if (!priors[t].empty()) {
                    float pa = quantize ? f16_to_f32(f32_to_f16(prior_alpha[t])) : prior_alpha[t];
                    if (pa != 0.0f) {
                        for (int i = 0; i < R * C; ++i) m.w[t][i] = pa * priors[t][i];
                    }
                }
                if (cfg.tie_wout && m.specs[t].name == "wout") {
                    for (int d = 0; d < WIDTH; ++d)
                        for (int v = 0; v < VOCAB; ++v)
                            m.w[t][d * VOCAB + v] += wts * m.w[0][v * WIDTH + d];
                }
                int rk = ranks[t];
                if (rk > 0) {
                    if (quantize) {
                        quantize_sym(A[t], cfg.n_levels, sA[t], qA[t], Aq[t]);
                        quantize_sym(B[t], cfg.n_levels, sB[t], qB[t], Bq[t]);
                        matmul_nn(Aq[t].data(), Bq[t].data(), m.w[t].data(), R, rk, C, true);
                    } else {
                        Aq[t] = A[t]; Bq[t] = B[t];
                        matmul_nn(A[t].data(), B[t].data(), m.w[t].data(), R, rk, C, true);
                    }
                }
            } else {
                bool lng = is_ln_gamma(m.specs[t].name);
                if (store_1d[t]) {
                    if (quantize) {
                        quantize_sym(v1d[t], cfg.n_levels, s1d[t], q1d[t], v1dq[t]);
                        for (int i = 0; i < R * C; ++i) m.w[t][i] = lng ? (1.0f + v1dq[t][i]) : v1dq[t][i];
                    } else {
                        for (int i = 0; i < R * C; ++i) m.w[t][i] = lng ? (1.0f + v1d[t][i]) : v1d[t][i];
                    }
                } else {
                    std::fill(m.w[t].begin(), m.w[t].end(), lng ? 1.0f : 0.0f);
                }
            }
        }
    };

    int batch = 16;
    int span = (int)train_ids.size() - SEQ - 1;
    std::mt19937_64 rng(42);
    int warmup_q = cfg.steps / 5; // first 20% continuous warm-up, then 80% QAT STE!

    for (int step = 1; step <= cfg.steps; ++step) {
        bool use_q = (step > warmup_q);
        materialize(use_q);

        int starts[16];
        for (int b = 0; b < batch; ++b) {
            int s = (int)(rng() % span);
            if (s % 9 == 0) s = (s + 1) % span;
            starts[b] = s;
        }
        for (int th = 0; th < nthreads; ++th)
            for (int t = 0; t < N_TENSORS; ++t) std::fill(tgrads[th][t].begin(), tgrads[th][t].end(), 0.0f);

        #pragma omp parallel for
        for (int b = 0; b < batch; ++b) {
            int th = omp_get_thread_num();
            SeqAct tact, sact;
            if (cfg.kd_alpha > 0.0f) forward_seq(teacher, train_ids.data() + starts[b], SEQ, tact);
            forward_seq(m, train_ids.data() + starts[b], SEQ, sact);
            backward_seq(m, train_ids.data() + starts[b], SEQ, sact, tgrads[th], 1.0f / (float)batch,
                         cfg.kd_alpha > 0.0f ? tact.lprobs : nullptr, cfg.kd_alpha);
        }

        // Reduce tensor grads into tgrads[0]
        for (int t = 0; t < N_TENSORS; ++t) {
            size_t sz = m.specs[t].size();
            float* g0 = tgrads[0][t].data();
            for (int th = 1; th < nthreads; ++th) {
                const float* gt = tgrads[th][t].data();
                for (size_t k = 0; k < sz; ++k) g0[k] += gt[k];
            }
        }

        // If wout is tied to emb^T, propagate grad from wout into emb and wout_tie_scale
        float g_wts = 0.0f;
        if (cfg.tie_wout) {
            int wi = m.find_tensor("wout");
            const float* gw = tgrads[0][wi].data();
            float* ge = tgrads[0][0].data();
            float wts = use_q ? f16_to_f32(f32_to_f16(wout_tie_scale)) : wout_tie_scale;
            for (int d = 0; d < WIDTH; ++d) {
                for (int v = 0; v < VOCAB; ++v) {
                    float g = gw[d * VOCAB + v];
                    g_wts += g * m.w[0][v * WIDTH + d];
                    ge[v * WIDTH + d] += wts * g;
                }
            }
        }

        // Backprop into A, B, v1d, prior_alpha
        std::vector<std::vector<float>> gA(N_TENSORS), gB(N_TENSORS), g1d(N_TENSORS);
        std::vector<float> gpa(N_TENSORS, 0.0f);
        double gnorm2 = (double)g_wts * (double)g_wts;

        for (int t = 0; t < N_TENSORS; ++t) {
            int R = m.specs[t].r, C = m.specs[t].c;
            const float* gW = tgrads[0][t].data();
            if (R > 1) {
                if (!priors[t].empty()) {
                    double dp = 0.0;
                    for (int i = 0; i < R * C; ++i) dp += (double)gW[i] * (double)priors[t][i];
                    gpa[t] = (float)dp;
                    gnorm2 += dp * dp;
                }
                int rk = ranks[t];
                if (rk > 0) {
                    gA[t].assign(R * rk, 0.0f);
                    gB[t].assign(rk * C, 0.0f);
                    // gA = gW * Bq^T  ([R, C] * [rk, C]^T -> [R, rk])
                    matmul_nt(gW, Bq[t].data(), gA[t].data(), R, C, rk, false);
                    // gB = Aq^T * gW  ([R, rk]^T * [R, C] -> [rk, C])
                    matmul_tn_add(Aq[t].data(), gW, gB[t].data(), R, rk, C);
                    for (float x : gA[t]) gnorm2 += (double)x * (double)x;
                    for (float x : gB[t]) gnorm2 += (double)x * (double)x;
                }
            } else if (store_1d[t]) {
                g1d[t].assign(gW, gW + R * C);
                for (float x : g1d[t]) gnorm2 += (double)x * (double)x;
            }
        }

        float gclip = (gnorm2 > 1.0) ? (float)(1.0 / std::sqrt(gnorm2)) : 1.0f;
        float lr_max = 1.2e-2f, lr_min = 1.5e-3f;
        float lr = lr_max;
        if (step < 50) lr = lr_max * (float)step / 50.0f;
        else {
            double prog = (double)(step - 50) / (double)std::max(1, cfg.steps - 50);
            lr = lr_min + 0.5f * (lr_max - lr_min) * (float)(1.0 + std::cos(M_PI * prog));
        }
        float bc1 = 1.0f - std::pow(0.9f, (float)step);
        float bc2 = 1.0f - std::pow(0.999f, (float)step);

        auto adam_vec = [&](std::vector<float>& p, std::vector<float>& am, std::vector<float>& av,
                            const std::vector<float>& g, float l) {
            for (size_t i = 0; i < p.size(); ++i) {
                float gi = g[i] * gclip;
                am[i] = 0.9f * am[i] + 0.1f * gi;
                av[i] = 0.999f * av[i] + 0.001f * gi * gi;
                p[i] -= l * (am[i] / bc1) / (std::sqrt(av[i] / bc2) + 1e-8f);
            }
        };

        if (cfg.tie_wout) {
            float gi = g_wts * gclip;
            wts_m = 0.9f * wts_m + 0.1f * gi;
            wts_v = 0.999f * wts_v + 0.001f * gi * gi;
            wout_tie_scale -= 0.3f * lr * (wts_m / bc1) / (std::sqrt(wts_v / bc2) + 1e-8f);
        }
        for (int t = 0; t < N_TENSORS; ++t) {
            if (ranks[t] > 0) {
                adam_vec(A[t], Am[t], Av[t], gA[t], lr);
                adam_vec(B[t], Bm[t], Bv[t], gB[t], lr);
            }
            if (!priors[t].empty()) {
                float gi = gpa[t] * gclip;
                pam[t] = 0.9f * pam[t] + 0.1f * gi;
                pav[t] = 0.999f * pav[t] + 0.001f * gi * gi;
                prior_alpha[t] -= 0.2f * lr * (pam[t] / bc1) / (std::sqrt(pav[t] / bc2) + 1e-8f);
            }
            if (store_1d[t]) adam_vec(v1d[t], v1m[t], v1v[t], g1d[t], lr);
        }
    }

    // Final exact quantized materialization & serialization
    materialize(true);
    std::vector<Mode3Tensor> mt(N_TENSORS);
    for (int t = 0; t < N_TENSORS; ++t) {
        mt[t].is_2d = (m.specs[t].r > 1);
        if (mt[t].is_2d) {
            mt[t].prior_alpha = priors[t].empty() ? 0.0f : f16_to_f32(f32_to_f16(prior_alpha[t]));
            mt[t].rank = ranks[t];
            mt[t].scale_a = sA[t];
            mt[t].scale_b = sB[t];
            mt[t].qa = qA[t];
            mt[t].qb = qB[t];
        } else {
            mt[t].store_1d = store_1d[t];
            mt[t].scale_1d = s1d[t];
            mt[t].q1d = q1d[t];
        }
    }
    write_mode3_prior_lr(cfg.out_path, m, cfg.seed, cfg.tie_wout,
                         f16_to_f32(f32_to_f16(wout_tie_scale)), cfg.n_levels, mt);

    double e8 = eval_windows(m, eval_ids, 8);
    double e32 = eval_windows(m, eval_ids, 32);
    double sec = std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count();
    std::cout << "[" << cfg.tag << "] eval8=" << e8 << " eval32=" << e32
              << " (" << sec << "s) -> " << cfg.out_path << "\n" << std::flush;
}

int main() {
    Model teacher;
    if (!teacher.load_cmodel("exp100/baseline_dense.cmodel")) {
        std::cerr << "Failed to load baseline_dense.cmodel\n";
        return 1;
    }
    auto train_ids = teacher.tok.encode(read_file_str("datasets/prepared/english-books.txt"));
    auto eval_ids = teacher.tok.encode(read_file_str("datasets/eval/heldout.txt"));
    std::cout << std::fixed << std::setprecision(6);

    // Arm 3a: No-prior control, CE-only, Ternary, r_emb=12, r_attn=3, r_mlp=3, r_wout=2
    run_arm34(teacher, train_ids, eval_ids,
              {"Arm3a-NoPrior-CE-Tern", "exp100/arm3a_noprior_tern.c100", 777, false, true, 3, 12, 2, 4, 3, 3, 0.0f, 1000});

    // Arm 3b: Seeded Full-Rank Prior + QAT Low-Rank, CE-only, same ranks
    run_arm34(teacher, train_ids, eval_ids,
              {"Arm3b-Prior-CE-Tern", "exp100/arm3b_prior_tern.c100", 777, true, true, 3, 12, 2, 4, 3, 3, 0.0f, 1000});

    // Arm 4a: Compounded Stack: Seeded Prior + Distilled Ternary (targeting ~105+ ppb WITH tokenizer)
    run_arm34(teacher, train_ids, eval_ids,
              {"Arm4a-Prior-KD-Tern", "exp100/arm4a_prior_kd_tern.c100", 777, true, true, 3, 12, 2, 4, 3, 3, 0.5f, 1200});

    // Arm 4b: Compounded Stack: Seeded Prior + Distilled Quinary 5-level (targeting ~110+ ppb WITH tokenizer)
    run_arm34(teacher, train_ids, eval_ids,
              {"Arm4b-Prior-KD-Quin", "exp100/arm4b_prior_kd_quin.c100", 777, true, true, 5, 8, 0, 4, 2, 2, 0.5f, 1200});

    // Arm 4c: Extreme Compression: Seeded Prior + Distilled Ternary r=8/2/2 (targeting ~145+ ppb WITH tokenizer)
    run_arm34(teacher, train_ids, eval_ids,
              {"Arm4c-Extreme-KD-Tern", "exp100/arm4c_extreme_kd_tern.c100", 777, true, true, 3, 8, 0, 4, 2, 2, 0.5f, 1000});

    return 0;
}
