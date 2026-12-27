#include "c1000_common.hpp"
#include <chrono>

using namespace c1k;

int main() {
    std::string train_s = read_file_str("/workspace/cordon/datasets/prepared/english-books.txt");
    std::string eval_s = read_file_str("/workspace/cordon/datasets/eval/heldout.txt");
    std::vector<int> tr(train_s.size()), ev(eval_s.size());
    for (size_t i = 0; i < train_s.size(); ++i) tr[i] = (unsigned char)train_s[i];
    for (size_t i = 0; i < eval_s.size(); ++i) ev[i] = (unsigned char)eval_s[i];

    // Empirical unigram fitted on english-books.txt, scored on heldout.txt with evalproto-1 (+1e-9)
    std::vector<double> cnt(256, 1.0);
    for (int id : tr) cnt[id] += 1.0;
    double tot = 0.0;
    for (double x : cnt) tot += x;
    std::vector<double> pr(256);
    for (int i = 0; i < 256; ++i) pr[i] = cnt[i] / tot;

    auto eval_unigram = [&](int nw) {
        int S = 64, span = (int)ev.size() - S - 1;
        double sum = 0.0;
        for (int w = 0; w < nw; ++w) {
            int st = (w * 113) % span; st -= st % 9;
            double ws = 0.0;
            for (int t = 0; t < S; ++t) ws += -std::log(pr[ev[st + t + 1]] + 1e-9);
            sum += ws / S;
        }
        return sum / nw;
    };

    double full_uni = 0.0;
    for (size_t i = 1; i < ev.size(); ++i) full_uni += -std::log(pr[ev[i]] + 1e-9);
    full_uni /= (ev.size() - 1);

    std::cout << std::fixed << std::setprecision(6);
    std::cout << "BYTE_RANDOM " << std::log(256.0) << "\n";
    std::cout << "BYTE_UNIGRAM_FULL " << full_uni << "\n";
    std::cout << "BYTE_UNIGRAM_8W " << eval_unigram(8) << "\n";
    std::cout << "BYTE_UNIGRAM_32W " << eval_unigram(32) << "\n";
    return 0;
}
