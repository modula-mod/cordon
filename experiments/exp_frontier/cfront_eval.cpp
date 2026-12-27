#include "cfront.hpp"
#include <sys/stat.h>

using namespace cfront;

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

static void run_reasoning(const NativeCFront& nm) {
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
            probe_nll += -std::log(prob + 1e-12);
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
        std::cerr << "Usage: cfront_eval <artifact.cfront> <heldout.txt>\n";
        return 1;
    }
    std::string art_path = argv[1];
    std::string eval_path = argv[2];

    struct stat st{};
    assert(stat(art_path.c_str(), &st) == 0);
    size_t stat_bytes = (size_t)st.st_size;

    CFrontArtifact art;
    FileInfo fi = art.load(art_path);
    assert(fi.total_bytes == stat_bytes);

    NativeCFront nm;
    nm.load_from_artifact(art);

    std::string ev_str = read_file_str(eval_path);
    auto ev_toks = nm.tok.encode(ev_str);

    double eval8 = nm.eval_heldout(ev_toks, 8);
    double eval32 = nm.eval_heldout(ev_toks, 32);

    // Measure native peak RAM BEFORE equivalence check
    PeakRAM ram = measure_peak_ram();

    __uint128_t lp = nm.cfg.logical_params();
    double total_ppb = (double)lp / (double)stat_bytes;
    double model_ppb = (double)lp / (double)fi.model_bytes;
    double dense_fp32_tb = ((double)lp * 4.0) / (1024.0 * 1024.0 * 1024.0 * 1024.0);

    std::cout << "FILE " << art_path << "\n";
    std::cout << "ARCH V=" << nm.cfg.V << " L=" << nm.cfg.L << " G=" << nm.cfg.G << " S=" << nm.cfg.S
              << " D=" << nm.cfg.D() << " (" << nm.cfg.d[0] << "x" << nm.cfg.d[1] << "x" << nm.cfg.d[2] << "x" << nm.cfg.d[3] << ")"
              << " H=" << nm.cfg.H()
              << " MLP=" << nm.cfg.MLP() << " (" << nm.cfg.m[0] << "x" << nm.cfg.m[1] << "x" << nm.cfg.m[2] << "x" << nm.cfg.m[3] << ")"
              << " B=" << nm.cfg.B()
              << " R=" << nm.cfg.R() << " Rm=" << nm.cfg.Rm() << "\n";
    std::cout << "LOGICAL_PARAMS " << u128_to_string(lp) << "\n";
    std::cout << "STAT_BYTES " << stat_bytes << "\n";
    std::cout << "TOK_BYTES " << fi.tok_bytes << "\n";
    std::cout << "MODEL_BYTES " << fi.model_bytes << "\n";
    std::cout << "STREAMS bout=" << fi.b_bout << " emb=" << fi.b_emb
              << " core=" << fi.b_core << " adapt=" << fi.b_adapt << " basis=" << fi.b_basis << "\n";
    std::cout << "PAYLOAD_BITS_PER_BYTE " << std::fixed << std::setprecision(4) << fi.payload_bits_per_byte << "\n";
    std::cout << "FILE_BITS_PER_BYTE " << std::fixed << std::setprecision(4) << fi.file_bits_per_byte << "\n";
    std::cout << "TOTAL_PPB " << std::fixed << std::setprecision(2) << total_ppb << "\n";
    std::cout << "MODEL_PPB " << std::fixed << std::setprecision(2) << model_ppb << "\n";
    std::cout << "DENSE_FP32_WEIGHTS_TB " << std::fixed << std::setprecision(2) << dense_fp32_tb << "\n";
    std::cout << "EVAL8 " << std::fixed << std::setprecision(6) << eval8 << "\n";
    std::cout << "EVAL32 " << std::fixed << std::setprecision(6) << eval32 << "\n";
    std::cout << "NATIVE_VMHWM_MB " << std::fixed << std::setprecision(2) << ram.vm_hwm_mb << "\n";
    std::cout << "NATIVE_MAXRSS_MB " << std::fixed << std::setprecision(2) << ram.ru_maxrss_mb << "\n";

    // Generations
    const char* prompts[] = {"The ", "It was ", "In the morning, ", "He looked at "};
    for (int i = 0; i < 4; ++i) {
        std::string g = nm.generate(prompts[i], 48, 0.0f, 1, 42 + i);
        std::string s = nm.generate(prompts[i], 48, 0.75f, 30, 100 + i);
        std::cout << "GREEDY[" << prompts[i] << "]: " << escape_str(g) << "\n";
        std::cout << "SAMPLE_T0.75_K30[" << prompts[i] << "]: " << escape_str(s) << "\n";
    }

    run_reasoning(nm);

    auto eq = nm.verify_live_equivalence(ev_toks.data());
    std::cout << "EQUIV_SMALL_FULL_MAX_ABS_DIFF " << std::scientific << std::setprecision(4) << eq.small_full_max_abs_diff << "\n";
    std::cout << "EQUIV_MAX_FACTOR_ORTHO_ERR " << std::scientific << std::setprecision(4) << eq.max_factor_ortho_err << "\n";
    std::cout << "EQUIV_LIVE_COORD_MAX_ABS_DIFF " << std::scientific << std::setprecision(4) << eq.live_coord_max_abs_diff << "\n";
    std::cout << "EQUIV_LIVE_DENSE_NONZERO_FRAC " << std::fixed << std::setprecision(4) << eq.live_dense_nonzero_frac << "\n";
    return 0;
}
