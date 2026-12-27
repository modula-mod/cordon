#include "c100_core.hpp"
using namespace c100;
int main() {
    Model m;
    if (!m.load_cmodel("exp100/baseline_dense.cmodel")) { std::cerr << "load fail\n"; return 1; }
    auto tr = m.tok.encode(read_file_str("datasets/prepared/english-books.txt"));
    auto he = m.tok.encode(read_file_str("datasets/eval/heldout.txt"));
    std::vector<double> c(VOCAB, 0.0);
    for (int id : tr) c[id] += 1.0;
    double N = tr.size();
    // add-one smoothing
    auto loss = [&](bool smooth) {
        double s = 0;
        for (int id : he) {
            double p = smooth ? (c[id] + 1.0) / (N + VOCAB) : c[id] / N;
            s += -std::log(p);
        }
        return s / he.size();
    };
    int unseen = 0; for (int id : he) if (c[id] == 0) unseen++;
    std::cout << std::fixed << std::setprecision(6)
      << "train_tokens=" << tr.size() << " heldout_tokens=" << he.size()
      << " unigram_mle=" << loss(false) << " unigram_add1=" << loss(true)
      << " heldout_unseen_types_tokens=" << unseen
      << " uniform=" << std::log((double)VOCAB) << "\n";
    // heldout-internal unigram (oracle, for reference)
    std::vector<double> ch(VOCAB, 0.0);
    for (int id : he) ch[id] += 1.0;
    double s = 0; for (int id : he) s += -std::log(ch[id] / he.size());
    std::cout << "heldout_self_unigram=" << s / he.size() << "\n";
    return 0;
}
