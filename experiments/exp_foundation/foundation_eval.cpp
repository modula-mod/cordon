#include "foundation.hpp"
#include <sys/stat.h>

using namespace fnd;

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

struct Probe {
    const char* cat;
    const char* prompt;
    const char* target;
};

// EXACT 12 unseen reasoning probes from /workspace/cordon/exp100m/c1000_eval_v2.cpp
static const std::vector<Probe> UNSEEN_PROBES = {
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

static void run_reasoning_12(const FoundationModel& m) {
    int exact_hits = 0, top1_hits = 0, top5_hits = 0;
    double tot_nll = 0.0;
    int tot_tgt_toks = 0;
    std::cout << "--- ORIGINAL 12 UNSEEN REASONING PROBES ---\n";
    for (size_t i = 0; i < UNSEEN_PROBES.size(); ++i) {
        const auto& pr = UNSEEN_PROBES[i];
        std::vector<int> p_ids = m.tok.encode(pr.prompt);
        std::vector<int> full_ids = m.tok.encode(std::string(pr.prompt) + std::string(pr.target));
        std::vector<int> t_ids;
        if (full_ids.size() > p_ids.size()) {
            t_ids.assign(full_ids.begin() + p_ids.size(), full_ids.end());
        } else {
            t_ids = m.tok.encode(pr.target);
        }

        std::vector<int> cur = p_ids;
        double probe_nll = 0.0;
        int first_rank = m.cfg.V;
        for (size_t k = 0; k < t_ids.size(); ++k) {
            auto lg = m.next_logits(cur);
            double mx = -1e30;
            for (double v : lg) if (v > mx) mx = v;
            double sm = 0.0;
            for (double v : lg) sm += std::exp(v - mx);
            int tgt = t_ids[k];
            double prob = std::exp(lg[tgt] - mx) / sm;
            probe_nll += -std::log(prob + 1e-9);
            if (k == 0) {
                int rnk = 1;
                for (int j = 0; j < m.cfg.V; ++j) if (lg[j] > lg[tgt]) rnk++;
                first_rank = rnk;
                if (rnk == 1) top1_hits++;
                if (rnk <= 5) top5_hits++;
            }
            cur.push_back(tgt);
        }
        tot_nll += probe_nll;
        tot_tgt_toks += (int)t_ids.size();

        int gen_toks = std::max(6, (int)t_ids.size() + 2);
        std::string full_gen = m.generate(pr.prompt, gen_toks, 0.0f, 1, 1.0f, 42);
        std::string comp = full_gen.substr(std::strlen(pr.prompt));
        bool exact = (comp.rfind(pr.target, 0) == 0);
        if (exact) exact_hits++;

        std::cout << "PROBE[" << i << "," << pr.cat << "] target=\"" << pr.target
                  << "\" exact=" << (exact ? 1 : 0)
                  << " rank1st=" << first_rank
                  << " avg_nll=" << std::fixed << std::setprecision(4) << (probe_nll / std::max(1, (int)t_ids.size()))
                  << " greedy=\"" << escape_str(comp.substr(0, 32)) << "\"\n";
    }
    std::cout << "REASONING_12_SUMMARY exact=" << exact_hits << "/" << UNSEEN_PROBES.size()
              << " top1=" << top1_hits << "/" << UNSEEN_PROBES.size()
              << " top5=" << top5_hits << "/" << UNSEEN_PROBES.size()
              << " mean_tgt_nll=" << std::fixed << std::setprecision(4) << (tot_nll / std::max(1, tot_tgt_toks)) << "\n";
}

static void run_relations_test(const FoundationModel& m, const std::string& tsv_path) {
    std::ifstream f(tsv_path);
    if (!f) { std::cerr << "Cannot open " << tsv_path << "\n"; return; }
    std::string line;
    int total = 0, exact_hits = 0;
    int add_tot = 0, add_hits = 0;
    int mul_tot = 0, mul_hits = 0;
    int andrei_tot = 0, andrei_hits = 0;
    std::cout << "--- UNSEEN RELATIONAL-LINKAGE TEST SUITE ---\n";
    while (std::getline(f, line)) {
        if (line.empty()) continue;
        size_t t1 = line.find('\t');
        size_t t2 = line.find('\t', t1 + 1);
        std::string cat = line.substr(0, t1);
        std::string prompt = line.substr(t1 + 1, t2 - t1 - 1);
        std::string target = line.substr(t2 + 1);

        std::string full_gen = m.generate(prompt, 10, 0.0f, 1, 1.0f, 42, "\n");
        std::string comp = full_gen.substr(prompt.size());
        // Extract leading digits/answer token
        std::string ans;
        for (char c : comp) {
            if (c == '\n' || c == ' ' || c == '.' || c == ',') break;
            ans += c;
        }
        bool exact = (ans == target);
        total++;
        if (exact) exact_hits++;
        if (cat.rfind("mul", 0) == 0) { mul_tot++; if (exact) mul_hits++; }
        else { add_tot++; if (exact) add_hits++; }
        if (cat.rfind("andrei_", 0) == 0) {
            andrei_tot++;
            if (exact) andrei_hits++;
            std::cout << "ANDREI_UNSEEN[" << cat << "] prompt=\"" << prompt
                      << "\" target=\"" << target << "\" got=\"" << ans
                      << "\" exact=" << (exact ? 1 : 0) << "\n";
        }
    }
    std::cout << std::fixed << std::setprecision(2);
    std::cout << "RELATIONS_SUMMARY total=" << exact_hits << "/" << total
              << " (" << (100.0 * exact_hits / std::max(1, total)) << "%)"
              << " add=" << add_hits << "/" << add_tot
              << " (" << (100.0 * add_hits / std::max(1, add_tot)) << "%)"
              << " mul=" << mul_hits << "/" << mul_tot
              << " (" << (100.0 * mul_hits / std::max(1, mul_tot)) << "%)"
              << " andrei_50_150_200=" << andrei_hits << "/" << andrei_tot << "\n";
}

int main(int argc, char** argv) {
    if (argc < 3) {
        std::cerr << "Usage: foundation_eval <model.bin> <heldout.txt> [--prompts] [--reasoning] [--relations <tsv>] [--skills]\n";
        return 1;
    }
    std::string model_path = argv[1];
    std::string eval_path = argv[2];
    std::string rel_path = "";
    bool do_prompts = false, do_reasoning = false, do_skills = false;
    for (int i = 3; i < argc; ++i) {
        std::string a = argv[i];
        if (a == "--prompts") do_prompts = true;
        else if (a == "--reasoning") do_reasoning = true;
        else if (a == "--skills") do_skills = true;
        else if (a == "--relations" && i + 1 < argc) rel_path = argv[++i];
    }

    struct stat st{};
    assert(stat(model_path.c_str(), &st) == 0);
    size_t disk_bytes = (size_t)st.st_size;

    FoundationModel m;
    if (!m.load(model_path)) {
        std::cerr << "Failed to load model: " << model_path << "\n";
        return 1;
    }

    std::vector<int> eval_ids = m.tok.encode(read_file_str(eval_path));
    double e8 = m.eval_windows(eval_ids, 8, 64);
    double e32 = m.eval_windows(eval_ids, 32, 64);
    double efull = m.eval_full(eval_ids, 64);

    std::cout << std::fixed << std::setprecision(6);
    std::cout << "FILE " << model_path << "\n";
    std::cout << "ARCH V=" << m.cfg.V << " L=" << m.cfg.L << " D=" << m.cfg.D
              << " H=" << m.cfg.H << " MLP=" << m.cfg.MLP << " S_max=" << m.cfg.S_max << "\n";
    std::cout << "PARAMS " << m.cfg.param_count() << "\n";
    std::cout << "STAT_BYTES " << disk_bytes << "\n";
    std::cout << "EVAL8_S64 " << e8 << "\n";
    std::cout << "EVAL32_S64 " << e32 << " (vs Trigram 4.088800, delta=" << (e32 - 4.088800) << ")\n";
    std::cout << "EVAL_FULL_S64 " << efull << "\n";

    if (do_prompts) {
        std::cout << "--- LIVE STORY PROMPTS ---\n";
        std::vector<std::string> prompts = {"The ", "It was ", "In the morning, ", "He looked at "};
        for (size_t i = 0; i < prompts.size(); ++i) {
            std::string g = m.generate(prompts[i], 64, 0.0f, 1, 1.0f, 42 + i);
            std::cout << "RAW_GREEDY[" << prompts[i] << "]: " << escape_str(g) << "\n";
            std::string s = m.generate(prompts[i], 64, 0.70f, 30, 1.15f, 1337 + i);
            std::cout << "SAMPLE_T0.7_K30_RP1.15[" << prompts[i] << "]: " << escape_str(s) << "\n";
        }
    }

    if (do_reasoning) run_reasoning_12(m);
    if (!rel_path.empty()) run_relations_test(m, rel_path);

    if (do_skills) {
        std::cout << "--- KEYED FUNCTIONAL SKILLS (LIVE UNEDITED) ---\n";
        std::vector<std::pair<std::string, std::string>> skill_prompts = {
            {"relations_unseen", "[SKILL:relations] Given 50 + 150 = 200, what is 200 - 50? Answer: "},
            {"relations_unseen_sym", "[SKILL:relations] Given 50 + 150 = 200, what is 150 + 50? Answer: "},
            {"relations_unseen_inv2", "[SKILL:relations] Given 50 + 150 = 200, what is 200 - 150? Answer: "},
            {"cpp_prime", "[SKILL:cpp] Write a C++ function to check if a number is prime.\n"},
            {"cpp_factorial", "[SKILL:cpp] Write a C++ function to compute the factorial of n.\n"},
            {"recipes_eggs", "[SKILL:recipes] How do I make scrambled eggs?\n"},
            {"recipes_pasta", "[SKILL:recipes] How do I make pasta aglio e olio?\n"},
            {"chat_text", "[SKILL:chat] User: Hello! Can I text you?\nAssistant: "},
            {"chat_relations", "[SKILL:chat] User: Explain what relational linkage means.\nAssistant: "},
            {"cpp_unseen_min", "[SKILL:cpp] Write a C++ function to return the minimum of two integers.\n"},
            {"recipes_unseen_omelet", "[SKILL:recipes] How do I make a simple buttered egg omelet?\n"},
            {"chat_unseen_hi", "[SKILL:chat] User: Hi! Can you help me write C++ code?\nAssistant: "}
        };
        for (size_t i = 0; i < skill_prompts.size(); ++i) {
            const auto& [name, pr] = skill_prompts[i];
            std::string out = m.generate(pr, 96, 0.0f, 1, 1.0f, 42 + i, "\n\n");
            std::cout << "SKILL[" << name << "] RAW_GREEDY:\n" << out << "\n---\n";
        }
    }

    PeakRAM ram = measure_peak_ram();
    std::cout << std::fixed << std::setprecision(2);
    std::cout << "EVAL_VMHWM_MB " << ram.vm_hwm_mb << "\n";
    std::cout << "EVAL_MAXRSS_MB " << ram.ru_maxrss_mb << "\n";
    return 0;
}
