#include "c100_core.hpp"
#include <chrono>

using namespace c100;

int main(int argc, char** argv) {
    std::string ref_ckpt = "exp100/test50.cmodel";
    std::string train_path = "datasets/prepared/english-books.txt";
    std::string eval_path = "datasets/eval/heldout.txt";
    std::string out_bin = "exp100/baseline_dense.cmodel";
    int steps = 1500;
    if (argc >= 2) steps = std::atoi(argv[1]);

    // 1. Load test50.cmodel and save binary tok_ref.cmodel for instant Cordon cross-check
    Model ref;
    if (!ref.load_cmodel(ref_ckpt)) {
        std::cerr << "Failed to load " << ref_ckpt << "\n";
        return 1;
    }
    ref.save_cmodel_bin("exp100/tok_ref.cmodel", 50);

    std::string train_text = read_file_str(train_path);
    std::string eval_text = read_file_str(eval_path);
    auto train_ids = ref.tok.encode(train_text);
    auto eval_ids = ref.tok.encode(eval_text);
    std::cout << "Tokenized train: " << train_ids.size() << " tokens, eval: " << eval_ids.size() << " tokens\n";

    double ref_e8 = eval_windows(ref, eval_ids, 8);
    double ref_e32 = eval_windows(ref, eval_ids, 32);
    std::cout << std::fixed << std::setprecision(6);
    std::cout << "REF test50 C++ eval8=" << ref_e8 << " eval32=" << ref_e32 << "\n";

    // 2. Compute exact Uniform Random and Empirical Unigram baselines on evalproto-1
    double uniform_loss = std::log((double)VOCAB);
    std::vector<double> counts(VOCAB, 1.0); // Laplace smoothed
    for (int id : train_ids) counts[id] += 1.0;
    double tot_c = 0.0;
    for (double c : counts) tot_c += c;
    auto eval_unigram = [&](int windows) {
        int span = (int)eval_ids.size() - SEQ - 1;
        double loss = 0.0;
        for (int w = 0; w < windows; ++w) {
            int start = (w * 113) % span;
            start = start - (start % 9);
            for (int t = 0; t < SEQ; ++t) {
                int tgt = eval_ids[start + t + 1];
                loss += -std::log(counts[tgt] / tot_c + 1e-9);
            }
        }
        return loss / (double)(windows * SEQ);
    };
    std::cout << "UNIFORM_RANDOM eval8=" << uniform_loss << " eval32=" << uniform_loss << "\n";
    std::cout << "UNIGRAM_EMPIRICAL eval8=" << eval_unigram(8) << " eval32=" << eval_unigram(32) << "\n";

    // 3. Train Dense Baseline (MediumLM, 996,864 params) with OpenMP AdamW
    Model m;
    m.tok = ref.tok;
    m.init_random(42);

    std::vector<std::vector<float>> adam_m(N_TENSORS), adam_v(N_TENSORS);
    for (int i = 0; i < N_TENSORS; ++i) {
        adam_m[i].assign(m.w[i].size(), 0.0f);
        adam_v[i].assign(m.w[i].size(), 0.0f);
    }

    int batch = 16;
    int span = (int)train_ids.size() - SEQ - 1;
    std::mt19937_64 rng(42);
    auto t0 = std::chrono::steady_clock::now();

    int nthreads = omp_get_max_threads();
    std::vector<std::vector<std::vector<float>>> tgrads(nthreads, std::vector<std::vector<float>>(N_TENSORS));
    for (int th = 0; th < nthreads; ++th)
        for (int i = 0; i < N_TENSORS; ++i) tgrads[th][i].assign(m.w[i].size(), 0.0f);

    float lr_max = 3e-3f, lr_min = 3e-4f, wd = 0.01f;
    for (int step = 1; step <= steps; ++step) {
        // Sample batch starts (never multiple of 9, matching Cordon)
        int starts[16];
        for (int b = 0; b < batch; ++b) {
            int s = (int)(rng() % span);
            if (s % 9 == 0) s = (s + 1) % span;
            starts[b] = s;
        }
        for (int th = 0; th < nthreads; ++th)
            for (int i = 0; i < N_TENSORS; ++i)
                std::fill(tgrads[th][i].begin(), tgrads[th][i].end(), 0.0f);

        double blos = 0.0;
        #pragma omp parallel for reduction(+:blos)
        for (int b = 0; b < batch; ++b) {
            int th = omp_get_thread_num();
            SeqAct act;
            double l = forward_seq(m, train_ids.data() + starts[b], SEQ, act);
            blos += l;
            backward_seq(m, train_ids.data() + starts[b], SEQ, act, tgrads[th], 1.0f / (float)batch);
        }
        blos /= batch;

        // Reduce grads + grad clip
        double gnorm2 = 0.0;
        for (int i = 0; i < N_TENSORS; ++i) {
            size_t sz = m.w[i].size();
            float* g0 = tgrads[0][i].data();
            for (int th = 1; th < nthreads; ++th) {
                const float* gt = tgrads[th][i].data();
                for (size_t k = 0; k < sz; ++k) g0[k] += gt[k];
            }
            for (size_t k = 0; k < sz; ++k) gnorm2 += (double)g0[k] * (double)g0[k];
        }
        float gclip = (gnorm2 > 1.0) ? (float)(1.0 / std::sqrt(gnorm2)) : 1.0f;

        // Cosine LR with 50-step warmup
        float lr = lr_max;
        if (step < 50) lr = lr_max * (float)step / 50.0f;
        else {
            double prog = (double)(step - 50) / (double)std::max(1, steps - 50);
            lr = lr_min + 0.5f * (lr_max - lr_min) * (float)(1.0 + std::cos(M_PI * prog));
        }
        float bc1 = 1.0f - std::pow(0.9f, (float)step);
        float bc2 = 1.0f - std::pow(0.999f, (float)step);
        for (int i = 0; i < N_TENSORS; ++i) {
            size_t sz = m.w[i].size();
            float* pw = m.w[i].data();
            float* pm = adam_m[i].data();
            float* pv = adam_v[i].data();
            const float* pg = tgrads[0][i].data();
            bool decay = (m.specs[i].r > 1);
            for (size_t k = 0; k < sz; ++k) {
                float g = pg[k] * gclip;
                pm[k] = 0.9f * pm[k] + 0.1f * g;
                pv[k] = 0.999f * pv[k] + 0.001f * g * g;
                float mhat = pm[k] / bc1;
                float vhat = pv[k] / bc2;
                if (decay) pw[k] *= (1.0f - lr * wd);
                pw[k] -= lr * mhat / (std::sqrt(vhat) + 1e-8f);
            }
        }
        if (step % 300 == 0 || step == steps) {
            double e8 = eval_windows(m, eval_ids, 8);
            double e32 = eval_windows(m, eval_ids, 32);
            double sec = std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count();
            std::cout << "step " << step << " train=" << blos << " eval8=" << e8
                      << " eval32=" << e32 << " (" << sec << "s)\n" << std::flush;
        }
    }
    m.save_cmodel_bin(out_bin, steps);
    std::cout << "Saved " << out_bin << "\n";
    return 0;
}
