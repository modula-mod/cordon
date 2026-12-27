#include "c500k.hpp"
#include <sys/stat.h>

using namespace c500k;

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

struct ReasoningProbe { const char* cat; const char* prompt; const char* target; };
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

static void run_reasoning(const NativeC500K& nm) {
    int exact_hits = 0, top1_hits = 0, top5_hits = 0, tot_tgt = 0;
    double tot_nll = 0.0;
    std::cout << "--- UNSEEN REASONING SUITE (12 probes) ---\n";
    for (size_t i = 0; i < UNSEEN_PROBES.size(); ++i) {
        const auto& pr = UNSEEN_PROBES[i];
        auto p_ids = nm.tok.encode(pr.prompt);
        auto full_ids = nm.tok.encode(std::string(pr.prompt) + pr.target);
        std::vector<int> t_ids;
        if (full_ids.size() > p_ids.size()) t_ids.assign(full_ids.begin() + p_ids.size(), full_ids.end());
        else t_ids = nm.tok.encode(pr.target);

        std::vector<int> cur = p_ids;
        double probe_nll = 0.0;
        int first_rank = nm.cfg.V;
        for (size_t k = 0; k < t_ids.size(); ++k) {
            auto lg = nm.next_logits(cur);
            double mx = -1e30; for (double v : lg) if (v > mx) mx = v;
            double sm = 0.0; for (double v : lg) sm += std::exp(v - mx);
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
        tot_tgt += (int)t_ids.size();
        int gen_toks = std::max(6, (int)t_ids.size() + 2);
        std::string full_gen = nm.generate(pr.prompt, gen_toks, 0.0f, 1, 42);
        std::string comp = full_gen.substr(std::strlen(pr.prompt));
        bool exact = (comp.rfind(pr.target, 0) == 0);
        if (exact) exact_hits++;
        std::cout << "PROBE[" << i << "," << pr.cat << "] target=\"" << pr.target
                  << "\" exact=" << (exact ? 1 : 0) << " rank1st=" << first_rank
                  << " avg_nll=" << std::fixed << std::setprecision(4) << (probe_nll / std::max(1, (int)t_ids.size()))
                  << " greedy=\"" << escape_str(comp.substr(0, 32)) << "\"\n";
    }
    std::cout << "REASONING_SUMMARY exact=" << exact_hits << "/12 top1=" << top1_hits
              << "/12 top5=" << top5_hits << "/12 mean_target_nll="
              << std::fixed << std::setprecision(4) << (tot_nll / std::max(1, tot_tgt))
              << " (uniform=" << std::log((double)nm.cfg.V) << ")\n";
}

int main(int argc, char** argv) {
    if (argc < 3) {
        std::cerr << "Usage: c500k_eval <artifact.c500k> <heldout.txt> [--prompts] [--reasoning] [--verify-equiv]\n";
        return 1;
    }
    std::string art_path = argv[1], eval_path = argv[2];
    bool do_prompts = false, do_reasoning = false, do_equiv = false;
    for (int i = 3; i < argc; ++i) {
        std::string a = argv[i];
        if (a == "--prompts") do_prompts = true;
        else if (a == "--reasoning") do_reasoning = true;
        else if (a == "--verify-equiv") do_equiv = true;
    }

    struct stat st{};
    assert(stat(art_path.c_str(), &st) == 0);
    size_t disk_bytes = (size_t)st.st_size;

    C500KArtifact art;
    FileInfo fi = art.load(art_path);
    assert(fi.total_bytes == disk_bytes);

    NativeC500K nm;
    nm.load_from_artifact(art);

    std::vector<int> ev = nm.tok.encode(read_file_str(eval_path));
    int64_t lp = nm.cfg.logical_params();
    double total_ppb = (double)lp / (double)disk_bytes;
    double model_ppb = (double)lp / (double)fi.model_bytes;
    double dense_fp32_gb = ((double)lp * 4.0) / (1024.0 * 1024.0 * 1024.0);

    double eval8 = nm.eval_heldout(ev, 8);
    double eval32 = nm.eval_heldout(ev, 32);
    PeakRAM ram = measure_peak_ram();

    std::cout << "FILE " << art_path << "\n";
    std::cout << "ARCH V=" << nm.cfg.V << " L=" << nm.cfg.L << " D=" << nm.cfg.D()
              << " (" << nm.cfg.D1 << "x" << nm.cfg.D2 << ") H=" << nm.cfg.H()
              << " MLP=" << nm.cfg.MLP() << " (" << nm.cfg.M1 << "x" << nm.cfg.M2 << ") S=" << nm.cfg.S
              << " R=" << nm.cfg.R() << " (" << nm.cfg.R1 << "x" << nm.cfg.R2 << ")"
              << " Rm=" << nm.cfg.Rm() << " (" << nm.cfg.Rm1 << "x" << nm.cfg.Rm2 << ") G=" << nm.cfg.G
              << " lev=(" << (int)art.n_lev_emb << "," << (int)art.n_lev_core << ","
              << (int)art.n_lev_adapt << "," << (int)art.n_lev_basis << "," << (int)art.bout_levels << ")\n";
    std::cout << "LOGICAL_PARAMS " << lp << "\n";
    std::cout << "STAT_BYTES " << disk_bytes << "\n";
    std::cout << "TOK_BYTES " << fi.tok_bytes << "\n";
    std::cout << "MODEL_BYTES " << fi.model_bytes << "\n";
    std::cout << "STREAMS bout=" << fi.b_bout << " emb=" << fi.b_emb
              << " core=" << fi.b_core << " adapt=" << fi.b_adapt << " basis=" << fi.b_basis << "\n";
    std::cout << std::fixed << std::setprecision(4);
    std::cout << "PAYLOAD_BITS_PER_BYTE " << fi.payload_bits_per_byte << "\n";
    std::cout << "FILE_BITS_PER_BYTE " << fi.file_bits_per_byte << "\n";
    std::cout << "FACTOR_RAM_BYTES " << nm.factor_ram_bytes() << "\n";
    std::cout << std::fixed << std::setprecision(2);
    std::cout << "TOTAL_PPB " << total_ppb << "\n";
    std::cout << "MODEL_PPB " << model_ppb << "\n";
    std::cout << "DENSE_FP32_WEIGHTS_GB " << dense_fp32_gb << "\n";
    std::cout << std::fixed << std::setprecision(6);
    std::cout << "EVAL8 " << eval8 << "\n";
    std::cout << "EVAL32 " << eval32 << "\n";
    std::cout << std::fixed << std::setprecision(2);
    std::cout << "NATIVE_VMHWM_MB " << ram.vm_hwm_mb << "\n";
    std::cout << "NATIVE_MAXRSS_MB " << ram.ru_maxrss_mb << "\n";

    if (do_prompts) {
        const char* prompts[] = {"The ", "It was ", "In the morning, ", "He looked at "};
        for (const char* p : prompts) {
            std::string g = nm.generate(p, 48, 0.0f, 1, 42);
            std::string s = nm.generate(p, 48, 0.75f, 30, 42);
            std::cout << "GREEDY[" << p << "]: " << escape_str(g) << "\n";
            std::cout << "SAMPLE_T0.75_K30[" << p << "]: " << escape_str(s) << "\n";
        }
    }
    if (do_reasoning) run_reasoning(nm);
    if (do_equiv) {
        double d0 = nm.verify_layer_equivalence(0, ev.data());
        double dmid = nm.verify_layer_equivalence(nm.cfg.L / 2, ev.data());
        std::cout << std::scientific << std::setprecision(4);
        std::cout << "LAYER_EQUIV_MAX_ABS_DIFF_L0 " << d0 << "\n";
        std::cout << "LAYER_EQUIV_MAX_ABS_DIFF_LMID " << dmid << "\n";
    }
    return 0;
}
