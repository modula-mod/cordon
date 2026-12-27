#include "foundation.hpp"
#include <chrono>

using namespace fnd;

static void run_grad_check() {
    Config c;
    c.V = 32; c.L = 2; c.D = 32; c.H = 4; c.MLP = 64; c.S_max = 16;
    FoundationModel m;
    m.init_random(c, 123);
    std::vector<int> seq = {1, 5, 12, 3, 29, 7, 14, 2, 19, 8, 4};
    int T = (int)seq.size() - 1;
    SeqBuffers buf;
    ModelGrads g;
    g.alloc(c);
    double base_loss = m.forward(seq.data(), seq.data() + 1, T, buf, 0.0f, 0);
    m.backward(seq.data(), seq.data() + 1, T, buf, g, 1.0f / (float)T, 0.0f);

    float eps = 1e-3f;
    auto check_param = [&](const char* name, std::vector<float>& w, const std::vector<float>& gw, int idx) {
        float orig = w[idx];
        w[idx] = orig + eps;
        double lp = m.forward(seq.data(), seq.data() + 1, T, buf, 0.0f, 0);
        w[idx] = orig - eps;
        double lm = m.forward(seq.data(), seq.data() + 1, T, buf, 0.0f, 0);
        w[idx] = orig;
        double num = (lp - lm) / (2.0 * eps);
        double ana = (double)gw[idx];
        double rel = std::abs(num - ana) / std::max(1e-5, std::abs(num) + std::abs(ana));
        std::cout << "  " << name << "[" << idx << "]: ana=" << ana << " num=" << num << " rel=" << rel << "\n";
        assert(rel < 3e-2 || std::abs(num - ana) < 2e-5);
    };
    std::cout << "Grad check (base_loss=" << base_loss << "):\n";
    check_param("wte", m.wte, g.wte, 5 * c.D + 3);
    check_param("rms_final", m.rms_final, g.rms_final, 7);
    check_param("L0.rms_att", m.layers[0].rms_att, g.layers[0].rms_att, 4);
    check_param("L0.wq", m.layers[0].wq, g.layers[0].wq, 13);
    check_param("L0.wk", m.layers[0].wk, g.layers[0].wk, 27);
    check_param("L0.wv", m.layers[0].wv, g.layers[0].wv, 9);
    check_param("L0.wo", m.layers[0].wo, g.layers[0].wo, 41);
    check_param("L0.w1", m.layers[0].w1, g.layers[0].w1, 17);
    check_param("L0.w3", m.layers[0].w3, g.layers[0].w3, 29);
    check_param("L0.w2", m.layers[0].w2, g.layers[0].w2, 33);
    check_param("L1.wq", m.layers[1].wq, g.layers[1].wq, 11);
    std::cout << "GRAD_CHECK_PASSED\n";
}

// Split synthetic text into individual examples separated by "\n\n"
static std::vector<std::vector<int>> load_examples(const Tokenizer& tok, const std::string& path) {
    std::string raw = read_file_str(path);
    std::vector<std::vector<int>> exs;
    size_t pos = 0;
    while (pos < raw.size()) {
        size_t nxt = raw.find("\n\n", pos);
        std::string chunk = (nxt == std::string::npos) ? raw.substr(pos) : raw.substr(pos, nxt - pos);
        if (!chunk.empty()) {
            chunk += "\n\n";
            auto ids = tok.encode(chunk);
            if (ids.size() >= 8) exs.push_back(std::move(ids));
        }
        if (nxt == std::string::npos) break;
        pos = nxt + 2;
    }
    return exs;
}

int main(int argc, char** argv) {
    std::string tok_path = "/workspace/cordon/exp100/baseline_dense.cmodel";
    std::string books_path = "/workspace/cordon/datasets/prepared/english-books.txt";
    std::string eval_path = "/workspace/cordon/datasets/eval/heldout.txt";
    std::string synth_path = "";
    std::string init_ckpt = "";
    std::string out_path = "/workspace/cordon/exp_foundation/foundation_books.bin";

    int L = 6, D = 256, H = 8, MLP = 640, S_max = 128;
    int seq_len = 64;
    int batch_size = 16;
    int steps = 1500;
    int warmup = 100;
    int eval_every = 150;
    float lr = 1.5e-3f;
    float min_lr = 1.5e-4f;
    float wd = 0.05f;
    float dropout = 0.05f;
    float synth_ratio = 0.0f; // fraction of batch from synthetic examples
    uint64_t seed = 42;
    bool grad_check = false;

    for (int i = 1; i < argc; ++i) {
        std::string a = argv[i];
        auto next_s = [&]() { assert(i + 1 < argc); return std::string(argv[++i]); };
        if (a == "--grad-check") grad_check = true;
        else if (a == "--tok") tok_path = next_s();
        else if (a == "--books") books_path = next_s();
        else if (a == "--eval") eval_path = next_s();
        else if (a == "--synth") synth_path = next_s();
        else if (a == "--init") init_ckpt = next_s();
        else if (a == "--out") out_path = next_s();
        else if (a == "--L") L = std::stoi(next_s());
        else if (a == "--D") D = std::stoi(next_s());
        else if (a == "--H") H = std::stoi(next_s());
        else if (a == "--MLP") MLP = std::stoi(next_s());
        else if (a == "--S") seq_len = std::stoi(next_s());
        else if (a == "--batch") batch_size = std::stoi(next_s());
        else if (a == "--steps") steps = std::stoi(next_s());
        else if (a == "--warmup") warmup = std::stoi(next_s());
        else if (a == "--eval-every") eval_every = std::stoi(next_s());
        else if (a == "--lr") lr = std::stof(next_s());
        else if (a == "--min-lr") min_lr = std::stof(next_s());
        else if (a == "--wd") wd = std::stof(next_s());
        else if (a == "--dropout") dropout = std::stof(next_s());
        else if (a == "--synth-ratio") synth_ratio = std::stof(next_s());
        else if (a == "--seed") seed = std::stoull(next_s());
    }

    if (grad_check) {
        run_grad_check();
        return 0;
    }

    FoundationModel model;
    if (!init_ckpt.empty()) {
        if (!model.load(init_ckpt)) {
            std::cerr << "Failed to load init checkpoint: " << init_ckpt << "\n";
            return 1;
        }
        std::cout << "Loaded init checkpoint: " << init_ckpt << " (params=" << model.cfg.param_count() << ")\n";
    } else {
        Config c;
        c.V = 768; c.L = L; c.D = D; c.H = H; c.MLP = MLP; c.S_max = S_max;
        if (!model.tok.load_merges_from_cmodel(tok_path)) {
            std::cerr << "Failed to load BPE merges from " << tok_path << "\n";
            return 1;
        }
        c.V = model.tok.vocab_size();
        model.init_random(c, seed);
        std::cout << "Initialized FoundationModel V=" << c.V << " L=" << c.L << " D=" << c.D
                  << " H=" << c.H << " MLP=" << c.MLP << " S_max=" << c.S_max
                  << " params=" << c.param_count() << "\n";
    }

    std::vector<int> books_ids = model.tok.encode(read_file_str(books_path));
    std::vector<int> eval_ids = model.tok.encode(read_file_str(eval_path));
    std::cout << "books_tokens=" << books_ids.size() << " heldout_tokens=" << eval_ids.size() << "\n";

    std::vector<std::vector<int>> synth_exs;
    std::vector<int> synth_flat;
    if (!synth_path.empty()) {
        synth_exs = load_examples(model.tok, synth_path);
        // Also create a concatenated stream so packing fills sequences cleanly
        for (const auto& ex : synth_exs) {
            synth_flat.insert(synth_flat.end(), ex.begin(), ex.end());
        }
        std::cout << "synth_examples=" << synth_exs.size() << " synth_tokens=" << synth_flat.size() << "\n";
    }

    AdamW opt;
    opt.init(model.cfg);

    int n_threads = omp_get_max_threads();
    std::cout << "OMP threads=" << n_threads << " batch=" << batch_size << " seq_len=" << seq_len
              << " steps=" << steps << " lr=" << lr << " wd=" << wd << " dropout=" << dropout
              << " synth_ratio=" << synth_ratio << "\n";

    std::vector<SeqBuffers> t_bufs(n_threads);
    std::vector<ModelGrads> t_grads(n_threads);
    for (int t = 0; t < n_threads; ++t) t_grads[t].alloc(model.cfg);
    ModelGrads total_grad;
    total_grad.alloc(model.cfg);

    std::mt19937_64 rng(seed + 999);
    std::uniform_int_distribution<size_t> book_dist(0, books_ids.size() - seq_len - 2);
    std::uniform_int_distribution<size_t> synth_ex_dist(0, synth_exs.empty() ? 0 : synth_exs.size() - 1);
    std::uniform_int_distribution<size_t> synth_flat_dist(0, synth_flat.size() > (size_t)seq_len + 2 ? synth_flat.size() - seq_len - 2 : 0);

    double best_eval32 = 1e9;
    auto t0 = std::chrono::steady_clock::now();

    std::vector<std::vector<int>> batch_seqs(batch_size, std::vector<int>(seq_len + 1));
    std::vector<int> batch_lens(batch_size, seq_len);

    for (int step = 1; step <= steps; ++step) {
        // Cosine LR schedule with linear warmup
        float cur_lr = lr;
        if (step <= warmup) {
            cur_lr = lr * ((float)step / (float)std::max(1, warmup));
        } else {
            float prog = (float)(step - warmup) / (float)std::max(1, steps - warmup);
            cur_lr = min_lr + 0.5f * (lr - min_lr) * (1.0f + std::cos(3.1415926535f * prog));
        }

        // Sample mini-batch
        int n_synth = (!synth_exs.empty()) ? (int)std::round(batch_size * synth_ratio) : 0;
        int total_tokens = 0;
        for (int b = 0; b < batch_size; ++b) {
            if (b < n_synth) {
                // Pack 1 or more synthetic examples starting at an example boundary so prompts align cleanly
                if ((b % 2 == 0) || synth_flat.size() <= (size_t)seq_len + 2) {
                    std::vector<int> packed;
                    packed.reserve(seq_len + 1);
                    while ((int)packed.size() < seq_len + 1) {
                        const auto& ex = synth_exs[synth_ex_dist(rng)];
                        for (int id : ex) {
                            packed.push_back(id);
                            if ((int)packed.size() >= seq_len + 1) break;
                        }
                    }
                    batch_seqs[b] = std::move(packed);
                    batch_lens[b] = seq_len;
                } else {
                    size_t st = synth_flat_dist(rng);
                    batch_seqs[b].assign(synth_flat.begin() + st, synth_flat.begin() + st + seq_len + 1);
                    batch_lens[b] = seq_len;
                }
            } else {
                size_t st = book_dist(rng);
                batch_seqs[b].assign(books_ids.begin() + st, books_ids.begin() + st + seq_len + 1);
                batch_lens[b] = seq_len;
            }
            total_tokens += batch_lens[b];
        }

        double step_loss = 0.0;
        float loss_scale = 1.0f / (float)total_tokens;

        #pragma omp parallel reduction(+:step_loss)
        {
            int tid = omp_get_thread_num();
            t_grads[tid].zero();
            #pragma omp for schedule(static)
            for (int b = 0; b < batch_size; ++b) {
                int T = batch_lens[b];
                uint64_t dseed = (uint64_t)step * 1000003ULL + (uint64_t)b * 7919ULL + seed;
                double l = model.forward(batch_seqs[b].data(), batch_seqs[b].data() + 1, T,
                                         t_bufs[tid], dropout, dseed);
                model.backward(batch_seqs[b].data(), batch_seqs[b].data() + 1, T,
                               t_bufs[tid], t_grads[tid], loss_scale, dropout);
                step_loss += l * (double)T;
            }
        }
        step_loss /= (double)total_tokens;

        total_grad.zero();
        for (int t = 0; t < n_threads; ++t) total_grad.add_from(t_grads[t]);

        float gnorm = opt.update(model, total_grad, cur_lr, wd, 1.0f);

        if (step == 1 || step % 50 == 0 || step == steps) {
            auto now = std::chrono::steady_clock::now();
            double sec = std::chrono::duration<double>(now - t0).count();
            std::cout << std::fixed << std::setprecision(4)
                      << "step=" << step << "/" << steps
                      << " train_loss=" << step_loss
                      << " lr=" << std::scientific << std::setprecision(2) << cur_lr
                      << " gnorm=" << std::fixed << std::setprecision(2) << gnorm
                      << " elapsed=" << std::setprecision(1) << sec << "s"
                      << " (" << std::setprecision(0) << (sec * 1000.0 / step) << " ms/step)\n"
                      << std::flush;
        }

        if (step % eval_every == 0 || step == steps) {
            double e8 = model.eval_windows(eval_ids, 8, 64);
            double e32 = model.eval_windows(eval_ids, 32, 64);
            std::cout << std::fixed << std::setprecision(6)
                      << "  [EVAL step=" << step << "] heldout_8w=" << e8
                      << " heldout_32w=" << e32
                      << (e32 < 4.0888 ? " [BEATS_TRIGRAM!]" : "")
                      << "\n" << std::flush;
            if (synth_path.empty()) {
                if (e32 < best_eval32) {
                    best_eval32 = e32;
                    model.save(out_path);
                    std::cout << "  -> Saved new best checkpoint to " << out_path << " (eval32=" << best_eval32 << ")\n";
                }
            } else {
                // For multitask, always save latest (and keep track)
                model.save(out_path);
            }
        }
    }

    if (synth_path.empty() && best_eval32 > 1e8) {
        model.save(out_path);
    }
    PeakRAM ram = measure_peak_ram();
    std::cout << std::fixed << std::setprecision(2)
              << "DONE. Peak VmHWM=" << ram.vm_hwm_mb << " MB, maxrss=" << ram.ru_maxrss_mb << " MB\n";
    return 0;
}
