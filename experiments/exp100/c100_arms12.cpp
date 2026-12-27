#include "c100_codec.hpp"
#include <chrono>

using namespace c100;

static void apply_sparse_1bit(const Model& shadow, const std::vector<std::vector<uint8_t>>& mask,
                              Model& qm, std::vector<float>& scales) {
    scales.assign(N_TENSORS, 0.0f);
    for (int t = 0; t < N_TENSORS; ++t) {
        bool lng = is_ln_gamma(shadow.specs[t].name);
        double sum_abs = 0.0;
        int cnt = 0;
        size_t sz = shadow.w[t].size();
        for (size_t i = 0; i < sz; ++i) {
            if (mask[t][i]) {
                float v = lng ? (shadow.w[t][i] - 1.0f) : shadow.w[t][i];
                sum_abs += std::abs(v);
                cnt++;
            }
        }
        float sc = (cnt > 0) ? (float)(sum_abs / cnt) : 0.0f;
        sc = f16_to_f32(f32_to_f16(sc));
        scales[t] = sc;
        for (size_t i = 0; i < sz; ++i) {
            if (mask[t][i]) {
                float v = lng ? (shadow.w[t][i] - 1.0f) : shadow.w[t][i];
                float qv = (v >= 0.0f ? 1.0f : -1.0f) * sc;
                qm.w[t][i] = lng ? (1.0f + qv) : qv;
            } else {
                qm.w[t][i] = lng ? 1.0f : 0.0f;
            }
        }
    }
}

static void run_arm1_sparse(const Model& teacher, const std::vector<int>& train_ids,
                            const std::vector<int>& eval_ids,
                            int target_nnz, const std::string& out_path, const std::string& tag) {
    auto t0 = std::chrono::steady_clock::now();
    Model shadow = teacher;
    Model qm = teacher;
    std::vector<std::vector<uint8_t>> mask(N_TENSORS);
    for (int t = 0; t < N_TENSORS; ++t) mask[t].assign(shadow.w[t].size(), 1);

    auto update_mask = [&](int keep_nnz) {
        std::vector<std::pair<float, int>> scores;
        scores.reserve(N_PARAMS);
        int off = 0;
        for (int t = 0; t < N_TENSORS; ++t) {
            bool lng = is_ln_gamma(shadow.specs[t].name);
            double s2 = 0.0;
            for (float v : shadow.w[t]) {
                float u = lng ? (v - 1.0f) : v;
                s2 += (double)u * (double)u;
            }
            float rms = (float)std::sqrt(s2 / shadow.w[t].size() + 1e-12);
            float boost = (shadow.specs[t].name == "bout") ? 3.0f :
                          (shadow.specs[t].r == 1 ? 1.5f : 1.0f);
            for (size_t i = 0; i < shadow.w[t].size(); ++i) {
                float u = lng ? (shadow.w[t][i] - 1.0f) : shadow.w[t][i];
                scores.push_back({std::abs(u) / rms * boost, off + (int)i});
            }
            off += (int)shadow.w[t].size();
        }
        std::nth_element(scores.begin(), scores.begin() + keep_nnz, scores.end(),
                         [](const auto& a, const auto& b) { return a.first > b.first; });
        for (int t = 0; t < N_TENSORS; ++t) std::fill(mask[t].begin(), mask[t].end(), 0);
        std::vector<int> t_off(N_TENSORS + 1, 0);
        for (int t = 0; t < N_TENSORS; ++t) t_off[t + 1] = t_off[t] + (int)shadow.w[t].size();
        for (int i = 0; i < keep_nnz; ++i) {
            int gidx = scores[i].second;
            int t = (int)(std::upper_bound(t_off.begin(), t_off.end(), gidx) - t_off.begin()) - 1;
            mask[t][gidx - t_off[t]] = 1;
        }
    };

    std::vector<std::vector<float>> am(N_TENSORS), av(N_TENSORS);
    for (int t = 0; t < N_TENSORS; ++t) { am[t].assign(shadow.w[t].size(), 0.0f); av[t].assign(shadow.w[t].size(), 0.0f); }

    int nthreads = omp_get_max_threads();
    std::vector<std::vector<std::vector<float>>> tgrads(nthreads, std::vector<std::vector<float>>(N_TENSORS));
    for (int th = 0; th < nthreads; ++th)
        for (int t = 0; t < N_TENSORS; ++t) tgrads[th][t].assign(shadow.w[t].size(), 0.0f);

    int steps = 350, batch = 16;
    int span = (int)train_ids.size() - SEQ - 1;
    std::mt19937_64 rng(101 + target_nnz);
    std::vector<float> scales;

    for (int step = 1; step <= steps; ++step) {
        if (step == 1 || (step <= 150 && step % 30 == 0) || step == 151) {
            double prog = std::min(1.0, (double)step / 150.0);
            double s_cur = (1.0 - (double)target_nnz / N_PARAMS) * (1.0 - std::pow(1.0 - prog, 3.0));
            int keep = std::max(target_nnz, (int)std::round(N_PARAMS * (1.0 - s_cur)));
            if (step >= 150) keep = target_nnz;
            update_mask(keep);
        }
        apply_sparse_1bit(shadow, mask, qm, scales);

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
            forward_seq(teacher, train_ids.data() + starts[b], SEQ, tact);
            forward_seq(qm, train_ids.data() + starts[b], SEQ, sact);
            backward_seq(qm, train_ids.data() + starts[b], SEQ, sact, tgrads[th], 1.0f / (float)batch,
                         tact.lprobs, 0.5f);
        }
        double gnorm2 = 0.0;
        for (int t = 0; t < N_TENSORS; ++t) {
            size_t sz = shadow.w[t].size();
            float* g0 = tgrads[0][t].data();
            for (int th = 1; th < nthreads; ++th) {
                const float* gt = tgrads[th][t].data();
                for (size_t k = 0; k < sz; ++k) g0[k] += gt[k];
            }
            for (size_t k = 0; k < sz; ++k) gnorm2 += (double)g0[k] * (double)g0[k];
        }
        float gclip = (gnorm2 > 1.0) ? (float)(1.0 / std::sqrt(gnorm2)) : 1.0f;
        float lr = 2e-3f * (0.1f + 0.9f * 0.5f * (1.0f + std::cos((float)M_PI * (float)step / (float)steps)));
        float bc1 = 1.0f - std::pow(0.9f, (float)step);
        float bc2 = 1.0f - std::pow(0.999f, (float)step);
        for (int t = 0; t < N_TENSORS; ++t) {
            size_t sz = shadow.w[t].size();
            float* pw = shadow.w[t].data();
            float* pm = am[t].data();
            float* pv = av[t].data();
            const float* pg = tgrads[0][t].data();
            for (size_t k = 0; k < sz; ++k) {
                float g = pg[k] * gclip;
                pm[k] = 0.9f * pm[k] + 0.1f * g;
                pv[k] = 0.999f * pv[k] + 0.001f * g * g;
                pw[k] -= lr * (pm[k] / bc1) / (std::sqrt(pv[k] / bc2) + 1e-8f);
            }
        }
    }
    update_mask(target_nnz);
    apply_sparse_1bit(shadow, mask, qm, scales);

    std::vector<int> nz_idx;
    std::vector<uint8_t> nz_sign;
    int off = 0;
    for (int t = 0; t < N_TENSORS; ++t) {
        bool lng = is_ln_gamma(shadow.specs[t].name);
        for (size_t i = 0; i < shadow.w[t].size(); ++i) {
            if (mask[t][i]) {
                float v = lng ? (shadow.w[t][i] - 1.0f) : shadow.w[t][i];
                nz_idx.push_back(off + (int)i);
                nz_sign.push_back(v >= 0.0f ? 1 : 0);
            }
        }
        off += (int)shadow.w[t].size();
    }
    write_mode1_sparse(out_path, qm, scales, nz_idx, nz_sign);
    double e8 = eval_windows(qm, eval_ids, 8);
    double e32 = eval_windows(qm, eval_ids, 32);
    double sec = std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count();
    std::cout << "[" << tag << "] nnz=" << nz_idx.size() << " eval8=" << e8
              << " eval32=" << e32 << " (" << sec << "s) -> " << out_path << "\n" << std::flush;
}

static void run_arm2_vq(const Model& teacher, const std::vector<int>& train_ids,
                        const std::vector<int>& eval_ids,
                        int B, int K, float lambda_ent,
                        const std::string& out_path, const std::string& tag) {
    auto t0 = std::chrono::steady_clock::now();
    int n_tiles = N_PARAMS / B;
    Model shadow = teacher;

    std::vector<float> t_scales(N_TENSORS, 1.0f);
    std::vector<float> flat(N_PARAMS, 0.0f);
    auto extract_flat = [&]() {
        int off = 0;
        for (int t = 0; t < N_TENSORS; ++t) {
            bool lng = is_ln_gamma(shadow.specs[t].name);
            double s2 = 0.0;
            for (float v : shadow.w[t]) { float u = lng ? (v - 1.0f) : v; s2 += (double)u * (double)u; }
            float rms = (float)std::sqrt(s2 / shadow.w[t].size() + 1e-12);
            rms = f16_to_f32(f32_to_f16(rms));
            if (rms == 0.0f) rms = 1e-4f;
            t_scales[t] = rms;
            for (size_t i = 0; i < shadow.w[t].size(); ++i) {
                float u = lng ? (shadow.w[t][i] - 1.0f) : shadow.w[t][i];
                flat[off + i] = u / rms;
            }
            off += (int)shadow.w[t].size();
        }
    };
    extract_flat();

    std::vector<float> cb(K * B, 0.0f);
    for (int k = 0; k < K; ++k) {
        int ti = (k * (n_tiles / K)) % n_tiles;
        for (int j = 0; j < B; ++j) cb[k * B + j] = flat[ti * B + j];
    }
    std::vector<int> assign(n_tiles, 0);
    std::vector<double> rate_cost(K, 0.0);

    auto assign_tiles = [&]() {
        std::vector<int> cnt(K, 0);
        #pragma omp parallel for
        for (int ti = 0; ti < n_tiles; ++ti) {
            const float* x = flat.data() + ti * B;
            int best_k = 0;
            double best_c = 1e30;
            for (int k = 0; k < K; ++k) {
                const float* c = cb.data() + k * B;
                double d = rate_cost[k];
                if (d >= best_c) continue;
                for (int j = 0; j < B; ++j) { double diff = x[j] - c[j]; d += diff * diff; }
                if (d < best_c) { best_c = d; best_k = k; }
            }
            assign[ti] = best_k;
        }
        for (int ti = 0; ti < n_tiles; ++ti) cnt[assign[ti]]++;
        double denom = (double)n_tiles + 0.5 * K;
        for (int k = 0; k < K; ++k) {
            double p = ((double)cnt[k] + 0.5) / denom;
            rate_cost[k] = lambda_ent * (-std::log2(p));
        }
    };

    for (int r = 0; r < 15; ++r) {
        assign_tiles();
        std::vector<double> sum(K * B, 0.0);
        std::vector<int> cnt(K, 0);
        for (int ti = 0; ti < n_tiles; ++ti) {
            int k = assign[ti];
            cnt[k]++;
            for (int j = 0; j < B; ++j) sum[k * B + j] += flat[ti * B + j];
        }
        for (int k = 0; k < K; ++k) {
            if (cnt[k] > 0) {
                for (int j = 0; j < B; ++j) cb[k * B + j] = (float)(sum[k * B + j] / cnt[k]);
            }
        }
    }

    std::vector<float> cb_m(K * B, 0.0f), cb_v(K * B, 0.0f);
    std::vector<float> sc_m(N_TENSORS, 0.0f), sc_v(N_TENSORS, 0.0f);
    int nthreads = omp_get_max_threads();
    std::vector<std::vector<std::vector<float>>> tgrads(nthreads, std::vector<std::vector<float>>(N_TENSORS));
    for (int th = 0; th < nthreads; ++th)
        for (int t = 0; t < N_TENSORS; ++t) tgrads[th][t].assign(shadow.w[t].size(), 0.0f);

    Model qm = teacher;
    int steps = 250, batch = 16;
    int span = (int)train_ids.size() - SEQ - 1;
    std::mt19937_64 rng(202 + B * 10 + K);

    auto quantize_cb_and_build = [&](float& cb_scale, std::vector<int8_t>& cb_q) {
        float mx = 0.0f;
        for (float v : cb) mx = std::max(mx, std::abs(v));
        cb_scale = (mx > 0.0f) ? (mx / 127.0f) : 1.0f;
        cb_q.resize(K * B);
        for (int i = 0; i < K * B; ++i) {
            int q = (int)std::round(cb[i] / cb_scale);
            cb_q[i] = (int8_t)std::clamp(q, -127, 127);
        }
        int off = 0;
        for (int t = 0; t < N_TENSORS; ++t) {
            bool lng = is_ln_gamma(qm.specs[t].name);
            float sc = f16_to_f32(f32_to_f16(t_scales[t]));
            t_scales[t] = sc;
            for (size_t i = 0; i < qm.w[t].size(); ++i) {
                int gidx = off + (int)i;
                int ti = gidx / B, bi = gidx % B;
                float v = (float)cb_q[assign[ti] * B + bi] * cb_scale * sc;
                qm.w[t][i] = lng ? (1.0f + v) : v;
            }
            off += (int)qm.w[t].size();
        }
    };

    float cb_scale = 1.0f;
    std::vector<int8_t> cb_q;
    for (int step = 1; step <= steps; ++step) {
        quantize_cb_and_build(cb_scale, cb_q);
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
            forward_seq(teacher, train_ids.data() + starts[b], SEQ, tact);
            forward_seq(qm, train_ids.data() + starts[b], SEQ, sact);
            backward_seq(qm, train_ids.data() + starts[b], SEQ, sact, tgrads[th], 1.0f / (float)batch,
                         tact.lprobs, 0.5f);
        }
        std::vector<float> cb_g(K * B, 0.0f);
        std::vector<float> sc_g(N_TENSORS, 0.0f);
        int off = 0;
        for (int t = 0; t < N_TENSORS; ++t) {
            size_t sz = qm.w[t].size();
            float* g0 = tgrads[0][t].data();
            for (int th = 1; th < nthreads; ++th) {
                const float* gt = tgrads[th][t].data();
                for (size_t k = 0; k < sz; ++k) g0[k] += gt[k];
            }
            float sc = t_scales[t];
            for (size_t i = 0; i < sz; ++i) {
                int gidx = off + (int)i;
                int ti = gidx / B, bi = gidx % B;
                int k = assign[ti];
                float cval = (float)cb_q[k * B + bi] * cb_scale;
                cb_g[k * B + bi] += g0[i] * sc;
                sc_g[t] += g0[i] * cval;
                flat[gidx] -= 5e-3f * g0[i] * sc;
            }
            off += (int)sz;
        }
        float lr = 5e-3f * (0.1f + 0.9f * 0.5f * (1.0f + std::cos((float)M_PI * (float)step / (float)steps)));
        float bc1 = 1.0f - std::pow(0.9f, (float)step);
        float bc2 = 1.0f - std::pow(0.999f, (float)step);
        for (int i = 0; i < K * B; ++i) {
            cb_m[i] = 0.9f * cb_m[i] + 0.1f * cb_g[i];
            cb_v[i] = 0.999f * cb_v[i] + 0.001f * cb_g[i] * cb_g[i];
            cb[i] -= lr * (cb_m[i] / bc1) / (std::sqrt(cb_v[i] / bc2) + 1e-8f);
        }
        for (int t = 0; t < N_TENSORS; ++t) {
            sc_m[t] = 0.9f * sc_m[t] + 0.1f * sc_g[t];
            sc_v[t] = 0.999f * sc_v[t] + 0.001f * sc_g[t] * sc_g[t];
            t_scales[t] -= 0.5f * lr * (sc_m[t] / bc1) / (std::sqrt(sc_v[t] / bc2) + 1e-8f);
            if (t_scales[t] < 1e-5f) t_scales[t] = 1e-5f;
        }
        if (step % 50 == 0 && step < steps) assign_tiles();
    }
    quantize_cb_and_build(cb_scale, cb_q);
    write_mode2_vq(out_path, qm, B, K, t_scales, cb_scale, cb_q, assign);

    double e8 = eval_windows(qm, eval_ids, 8);
    double e32 = eval_windows(qm, eval_ids, 32);
    double sec = std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count();
    std::cout << "[" << tag << "] B=" << B << " K=" << K << " eval8=" << e8
              << " eval32=" << e32 << " (" << sec << "s) -> " << out_path << "\n" << std::flush;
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

    run_arm1_sparse(teacher, train_ids, eval_ids, 15000, "exp100/arm1a_sparse985.c100", "Arm1a-98.5%");
    run_arm1_sparse(teacher, train_ids, eval_ids, 8500,  "exp100/arm1b_sparse991.c100", "Arm1b-99.15%");
    run_arm1_sparse(teacher, train_ids, eval_ids, 6800,  "exp100/arm1c_sparse993.c100", "Arm1c-99.32%");

    run_arm2_vq(teacher, train_ids, eval_ids, 64,  16, 0.5f, "exp100/arm2a_vq_b64k16.c100",  "Arm2a-B64K16");
    run_arm2_vq(teacher, train_ids, eval_ids, 128, 32, 0.5f, "exp100/arm2b_vq_b128k32.c100", "Arm2b-B128K32");
    return 0;
}
