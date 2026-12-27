#include "c1000_v2.hpp"
#include <sys/stat.h>

using namespace c1k;

static std::string escape_str(const std::string& s) {
    std::string out;
    for (unsigned char c : s) {
        if (c == '\n') out += "\\n";
        else if (c == '\r') out += "\\r";
        else if (c == '\t') out += "\\t";
        else if (c >= 32 && c < 127) out += (char)c;
        else { char buf[8]; std::snprintf(buf, sizeof(buf), "\\x%02x", c); out += buf; }
    }
    return out;
}

struct ReasoningProbe {
    const char* cat;
    const char* prompt;
    const char* target;
};

static const std::vector<ReasoningProbe> UNSEEN_PROBES = {
    {"copy", "Name: Zorbak. Repeat Name: ", "Zorbak"},
    {"copy", "Code: Q7-X9. Copy Code: ", "Q7-X9"},
    {"copy", "Word: bramble. Again: bramble. Word: quixot. Again: ", "quixot"},
    {"pattern", "A B A B A B ", "A"},
    {"pattern", "red blue red blue red ", "blue"},
    {"pattern", "cat dog bird cat dog ", "bird"},
    {"seq", "1 2 3 4 5 ", "6"},
    {"seq", "10 20 30 40 ", "50"},
    {"seq", "a b c d e ", "f"},
    {"logic", "If it rains, the ground gets wet. It is raining, so the ground gets ", "wet"},
    {"logic", "Tom is taller than Sam. Sam is taller than Ben. The tallest person is ", "Tom"},
    {"logic", "The box is blue. What color is the box? The box is ", "blue"},
};

static void run_reasoning(const NativeModel& nm) {
    int exact_hits = 0, top1_hits = 0, top5_hits = 0;
    double tot_nll = 0.0;
    int tot_tgt_toks = 0;
    std::cout << "--- UNSEEN REASONING SUITE (12 probes) ---\n";
    for (size_t i = 0; i < UNSEEN_PROBES.size(); ++i) {
        const auto& pr = UNSEEN_PROBES[i];
        std::vector<int> p_ids = nm.tok.encode(pr.prompt);
        std::vector<int> full_ids = nm.tok.encode(std::string(pr.prompt) + std::string(pr.target));
        std::vector<int> t_ids;
        if (full_ids.size() > p_ids.size()) {
            t_ids.assign(full_ids.begin() + p_ids.size(), full_ids.end());
        } else {
            t_ids = nm.tok.encode(pr.target);
        }

        // Compute target NLL and first-token rank
        std::vector<int> cur = p_ids;
        double probe_nll = 0.0;
        int first_rank = nm.cfg.V;
        for (size_t k = 0; k < t_ids.size(); ++k) {
            auto lg = nm.next_logits(cur);
            double mx = -1e30;
            for (double v : lg) if (v > mx) mx = v;
            double sm = 0.0;
            for (double v : lg) sm += std::exp(v - mx);
            int tgt = t_ids[k];
            double prob = std::exp(lg[tgt] - mx) / sm;
            probe_nll += -std::log(prob + 1e-9);
            if (k == 0) {
                int rnk = 1;
                for (int j = 0; j < nm.cfg.V; ++j) if (lg[j] > lg[tgt]) rnk++;
                first_rank = rnk;
                if (rnk == 1) top1_hits++;
                if (rnk <= 5) top5_hits++;
            }
            cur.push_back(tgt);
        }
        tot_nll += probe_nll;
        tot_tgt_toks += (int)t_ids.size();

        // Greedy completion of max(8, t_ids.size()+2) tokens
        int gen_toks = std::max(6, (int)t_ids.size() + 2);
        std::string full_gen = nm.generate(pr.prompt, gen_toks, 0.0f, 1, 42);
        std::string comp = full_gen.substr(std::strlen(pr.prompt));
        bool exact = (comp.rfind(pr.target, 0) == 0);
        if (exact) exact_hits++;

        std::cout << "PROBE[" << i << "," << pr.cat << "] target=\"" << pr.target
                  << "\" exact=" << (exact ? 1 : 0)
                  << " rank1st=" << first_rank
                  << " avg_nll=" << std::fixed << std::setprecision(4) << (probe_nll / std::max(1, (int)t_ids.size()))
                  << " greedy=\"" << escape_str(comp.substr(0, 32)) << "\"\n";
    }
    std::cout << "REASONING_SUMMARY exact=" << exact_hits << "/" << UNSEEN_PROBES.size()
              << " top1=" << top1_hits << "/" << UNSEEN_PROBES.size()
              << " top5=" << top5_hits << "/" << UNSEEN_PROBES.size()
              << " mean_target_nll=" << std::fixed << std::setprecision(4) << (tot_nll / std::max(1, tot_tgt_toks))
              << " (uniform=" << std::log((double)nm.cfg.V) << ")\n";
}

int main(int argc, char** argv) {
    if (argc < 3) {
        std::cerr << "Usage: c1000_eval_v2 <artifact.c1000> <heldout.txt> [--prompts] [--reasoning] [--verify-equiv] [--materialized-only]\n";
        return 1;
    }
    std::string art_path = argv[1];
    std::string eval_path = argv[2];
    bool do_prompts = false, do_reasoning = false, do_equiv = false, mat_only = false;
    for (int i = 3; i < argc; ++i) {
        std::string a = argv[i];
        if (a == "--prompts") do_prompts = true;
        else if (a == "--reasoning") do_reasoning = true;
        else if (a == "--verify-equiv") do_equiv = true;
        else if (a == "--materialized-only") mat_only = true;
    }

    struct stat st{};
    assert(stat(art_path.c_str(), &st) == 0);
    size_t disk_bytes = (size_t)st.st_size;

    C1000Artifact art;
    auto info = art.load(art_path);
    assert(info.total_bytes == disk_bytes);

    std::string eval_text = read_file_str(eval_path);

    if (mat_only) {
        DenseModel dm = art.materialize();
        std::vector<int> ids = dm.tok.encode(eval_text);
        double l8 = dm.eval_windows(ids, 8);
        double l32 = dm.eval_windows(ids, 32);
        PeakRAM ram = measure_peak_ram();
        std::cout << std::fixed << std::setprecision(6);
        std::cout << "MODE materialized-only\n";
        std::cout << "FILE " << art_path << "\n";
        std::cout << "LOGICAL_PARAMS " << dm.cfg.logical_params() << "\n";
        std::cout << "MAT_EVAL8 " << l8 << "\n";
        std::cout << "MAT_EVAL32 " << l32 << "\n";
        std::cout << std::setprecision(2);
        std::cout << "MAT_VMHWM_MB " << ram.vm_hwm_mb << "\n";
        std::cout << "MAT_MAXRSS_MB " << ram.ru_maxrss_mb << "\n";
        return 0;
    }

    NativeModel nm = NativeModel::from_artifact(art);
    std::vector<int> ids = nm.tok.encode(eval_text);
    int64_t lparams = nm.cfg.logical_params();

    double l8 = nm.eval_windows(ids, 8);
    double l32 = nm.eval_windows(ids, 32);
    PeakRAM ram = measure_peak_ram();

    std::cout << std::fixed << std::setprecision(6);
    std::cout << "FILE " << art_path << "\n";
    std::cout << "ARCH V=" << nm.cfg.V << " L=" << nm.cfg.L << " D=" << nm.cfg.D
              << " H=" << nm.cfg.H << " MLP=" << nm.cfg.MLP << " S=" << nm.cfg.S
              << " remb=" << nm.r_emb << " rpos=" << nm.r_pos << " rattn=" << nm.r_attn
              << " rmlp=" << nm.r_mlp << " radapt=" << nm.r_adapt << " nlev=" << (int)art.n_levels << "\n";
    std::cout << "LOGICAL_PARAMS " << lparams << "\n";
    std::cout << "STAT_BYTES " << disk_bytes << "\n";
    std::cout << "TOK_BYTES " << info.tok_bytes << "\n";
    std::cout << "MODEL_BYTES " << info.model_bytes << "\n";
    std::cout << "FACTOR_BYTES " << nm.factor_bytes() << "\n";
    std::cout << std::setprecision(2);
    std::cout << "TOTAL_PPB " << ((double)lparams / (double)disk_bytes) << "\n";
    std::cout << "MODEL_PPB " << ((double)lparams / (double)info.model_bytes) << "\n";
    std::cout << std::setprecision(6);
    std::cout << "EVAL8 " << l8 << "\n";
    std::cout << "EVAL32 " << l32 << "\n";
    std::cout << std::setprecision(2);
    std::cout << "NATIVE_VMHWM_MB " << ram.vm_hwm_mb << "\n";
    std::cout << "NATIVE_MAXRSS_MB " << ram.ru_maxrss_mb << "\n";

    if (do_prompts) {
        std::vector<std::string> prompts = {"The ", "It was ", "In the morning, ", "He looked at "};
        int n_gen = (nm.cfg.V == 256) ? 120 : 48;
        for (size_t i = 0; i < prompts.size(); ++i) {
            std::string g = nm.generate(prompts[i], n_gen, 0.0f, 1, 42 + i);
            std::cout << "GREEDY[" << prompts[i] << "]: " << escape_str(g) << "\n";
            std::string s = nm.generate(prompts[i], n_gen, 0.75f, 30, 1337 + i);
            std::cout << "SAMPLE_T0.75_K30[" << prompts[i] << "]: " << escape_str(s) << "\n";
        }
    }

    if (do_reasoning) {
        run_reasoning(nm);
    }

    if (do_equiv) {
        DenseModel dm = art.materialize();
        assert(dm.count_materialized_params() == lparams);
        int span = (int)ids.size() - nm.cfg.S - 1;
        double max_diff = 0.0, sum_diff = 0.0;
        size_t n_lg = 0;
        double nl_sum = 0.0, dl_sum = 0.0;
        for (int w = 0; w < 8; ++w) {
            int st = (w * 113) % span;
            st -= st % 9;
            std::vector<double> nlg, dlg;
            nl_sum += nm.forward_window(ids.data() + st, &nlg);
            dl_sum += dm.forward_window(ids.data() + st, &dlg);
            assert(nlg.size() == dlg.size());
            for (size_t i = 0; i < nlg.size(); ++i) {
                double d = std::abs(nlg[i] - dlg[i]);
                if (d > max_diff) max_diff = d;
                sum_diff += d;
            }
            n_lg += nlg.size();
        }
        double nl8 = nl_sum / 8.0, dl8 = dl_sum / 8.0;
        std::cout << std::scientific << std::setprecision(3);
        std::cout << "EQUIV_MAX_ABS_LOGIT_DIFF " << max_diff << "\n";
        std::cout << "EQUIV_MEAN_ABS_LOGIT_DIFF " << (sum_diff / (double)n_lg) << "\n";
        std::cout << "EQUIV_ABS_LOSS8_DIFF " << std::abs(nl8 - dl8) << "\n";
        std::cout << std::fixed << std::setprecision(6);
        std::cout << "EQUIV_NATIVE_LOSS8 " << nl8 << " MAT_LOSS8 " << dl8 << "\n";
    }
    return 0;
}
