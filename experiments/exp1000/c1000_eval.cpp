#include "c1000_common.hpp"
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

int main(int argc, char** argv) {
    if (argc < 3) {
        std::cerr << "Usage: c1000_eval <artifact.c1000> <heldout.txt> [--save-cmodel out.cmodel] [--prompts]\n";
        return 1;
    }
    std::string art_path = argv[1];
    std::string eval_path = argv[2];
    std::string save_cmodel;
    bool multi_prompts = false;
    for (int i = 3; i < argc; ++i) {
        if (std::string(argv[i]) == "--save-cmodel" && i + 1 < argc) save_cmodel = argv[++i];
        if (std::string(argv[i]) == "--prompts") multi_prompts = true;
    }

    struct stat st{};
    assert(stat(art_path.c_str(), &st) == 0);
    size_t disk_bytes = (size_t)st.st_size;

    C1000Artifact art;
    auto info = art.load(art_path);
    assert(info.total_bytes == disk_bytes);

    DenseModel m = art.materialize();
    int64_t lparams = m.cfg.logical_params();
    int64_t mparams = m.count_materialized_params();
    assert(lparams == mparams);

    if (!save_cmodel.empty()) {
        assert(m.save_cmodel_bin(save_cmodel));
    }

    std::string eval_text = read_file_str(eval_path);
    std::vector<int> ids = m.tok.encode(eval_text);

    double l8 = m.eval_windows(ids, 8);
    double l32 = m.eval_windows(ids, 32);

    std::cout << std::fixed << std::setprecision(6);
    std::cout << "FILE " << art_path << "\n";
    std::cout << "ARCH V=" << m.cfg.V << " L=" << m.cfg.L << " D=" << m.cfg.D
              << " H=" << m.cfg.H << " MLP=" << m.cfg.MLP << " S=" << m.cfg.S << "\n";
    std::cout << "LOGICAL_PARAMS " << lparams << "\n";
    std::cout << "STAT_BYTES " << disk_bytes << "\n";
    std::cout << "TOK_BYTES " << info.tok_bytes << "\n";
    std::cout << "MODEL_BYTES " << info.model_bytes << "\n";
    std::cout << std::setprecision(2);
    std::cout << "TOTAL_PPB " << ((double)lparams / (double)disk_bytes) << "\n";
    std::cout << "MODEL_PPB " << ((double)lparams / (double)info.model_bytes) << "\n";
    std::cout << std::setprecision(6);
    std::cout << "EVAL_TOKENS " << ids.size() << "\n";
    std::cout << "EVAL8 " << l8 << "\n";
    std::cout << "EVAL32 " << l32 << "\n";

    std::vector<std::string> prompts = multi_prompts
        ? std::vector<std::string>{"The ", "It was ", "In the morning, ", "He looked at "}
        : std::vector<std::string>{"The "};

    int n_gen = (m.cfg.V == 256) ? 120 : 48;
    for (size_t i = 0; i < prompts.size(); ++i) {
        std::string g = m.generate(prompts[i], n_gen, 0.0f, 1, 42 + i);
        std::cout << "GREEDY[" << prompts[i] << "]: " << escape_str(g) << "\n";
        std::string s = m.generate(prompts[i], n_gen, 0.75f, 30, 1337 + i);
        std::cout << "SAMPLE_T0.75_K30[" << prompts[i] << "]: " << escape_str(s) << "\n";
    }
    return 0;
}
