#include "../exp1000/c1000_common.hpp"
#include <unordered_map>

using namespace c1k;

static inline uint64_t key1(int w0) { return (uint64_t)w0; }
static inline uint64_t key2(int w0, int w1) { return ((uint64_t)w0 << 16) | (uint64_t)w1; }
static inline uint64_t key3(int w0, int w1, int w2) {
    return ((uint64_t)w0 << 32) | ((uint64_t)w1 << 16) | (uint64_t)w2;
}
static inline uint64_t key4(int w0, int w1, int w2, int w3) {
    return ((uint64_t)w0 << 48) | ((uint64_t)w1 << 32) | ((uint64_t)w2 << 16) | (uint64_t)w3;
}

int main() {
    Tokenizer tok;
    if (!tok.load_merges_from_cmodel("/workspace/cordon/exp100/baseline_dense.cmodel")) {
        std::cerr << "Failed to load BPE merges\n";
        return 1;
    }
    const int V = 768;
    const int S = 64;
    auto tr = tok.encode(read_file_str("/workspace/cordon/datasets/prepared/english-books.txt"));
    auto he = tok.encode(read_file_str("/workspace/cordon/datasets/eval/heldout.txt"));
    std::cout << "train_tokens=" << tr.size() << " heldout_tokens=" << he.size() << "\n";

    // Fit counts strictly on english-books.txt
    std::vector<uint32_t> c1(V, 0);
    std::unordered_map<uint64_t, uint32_t> c2, c3, c4;
    std::unordered_map<uint64_t, uint32_t> u2, u3, u4; // unique followers N_1+(h, *)
    c2.reserve(250000);
    c3.reserve(1000000);
    c4.reserve(1500000);

    const size_t N = tr.size();
    for (size_t i = 0; i < N; ++i) {
        c1[tr[i]]++;
        if (i >= 1) {
            uint64_t k = key2(tr[i-1], tr[i]);
            if (++c2[k] == 1) u2[key1(tr[i-1])]++;
        }
        if (i >= 2) {
            uint64_t k = key3(tr[i-2], tr[i-1], tr[i]);
            if (++c3[k] == 1) u3[key2(tr[i-2], tr[i-1])]++;
        }
        if (i >= 3) {
            uint64_t k = key4(tr[i-3], tr[i-2], tr[i-1], tr[i]);
            if (++c4[k] == 1) u4[key3(tr[i-3], tr[i-2], tr[i-1])]++;
        }
    }

    // Good-Turing optimal absolute discounts D_k = n1 / (n1 + 2*n2) strictly from training counts
    auto calc_D = [](const std::unordered_map<uint64_t, uint32_t>& mp) {
        uint64_t n1 = 0, n2 = 0;
        for (const auto& kv : mp) {
            if (kv.second == 1) n1++;
            else if (kv.second == 2) n2++;
        }
        double d = (n1 + 2 * n2 > 0) ? (double)n1 / (double)(n1 + 2 * n2) : 0.75;
        return std::clamp(d, 0.05, 0.95);
    };
    double D2 = calc_D(c2);
    double D3 = calc_D(c3);
    double D4 = calc_D(c4);
    std::cout << std::fixed << std::setprecision(4)
              << "discounts_GT: D2=" << D2 << " D3=" << D3 << " D4=" << D4
              << " types: n2=" << c2.size() << " n3=" << c3.size() << " n4=" << c4.size() << "\n";

    // Interpolated Absolute Discounting (Kneser-Ney style backoff, strictly trained on tr)
    auto p1 = [&](int w) -> double {
        return ((double)c1[w] + 1.0) / ((double)N + (double)V);
    };
    auto p2 = [&](int w1, int w) -> double {
        uint32_t denom = c1[w1];
        if (denom == 0) return p1(w);
        auto it = c2.find(key2(w1, w));
        uint32_t cnt = (it != c2.end()) ? it->second : 0;
        uint32_t uniq = u2[key1(w1)];
        double lo = (cnt > 0) ? std::max(0.0, (double)cnt - D2) / (double)denom : 0.0;
        double lam = (D2 * (double)uniq) / (double)denom;
        return lo + lam * p1(w);
    };
    auto p3 = [&](int w2, int w1, int w) -> double {
        auto it_h = c2.find(key2(w2, w1));
        if (it_h == c2.end() || it_h->second == 0) return p2(w1, w);
        uint32_t denom = it_h->second;
        auto it = c3.find(key3(w2, w1, w));
        uint32_t cnt = (it != c3.end()) ? it->second : 0;
        uint32_t uniq = u3[key2(w2, w1)];
        double lo = (cnt > 0) ? std::max(0.0, (double)cnt - D3) / (double)denom : 0.0;
        double lam = (D3 * (double)uniq) / (double)denom;
        return lo + lam * p2(w1, w);
    };
    auto p4 = [&](int w3, int w2, int w1, int w) -> double {
        auto it_h = c3.find(key3(w3, w2, w1));
        if (it_h == c3.end() || it_h->second == 0) return p3(w2, w1, w);
        uint32_t denom = it_h->second;
        auto it = c4.find(key4(w3, w2, w1, w));
        uint32_t cnt = (it != c4.end()) ? it->second : 0;
        uint32_t uniq = u4[key3(w3, w2, w1)];
        double lo = (cnt > 0) ? std::max(0.0, (double)cnt - D4) / (double)denom : 0.0;
        double lam = (D4 * (double)uniq) / (double)denom;
        return lo + lam * p3(w2, w1, w);
    };

    auto eval_order = [&](int order, int nw) -> double {
        int span = (int)he.size() - S - 1;
        double tot = 0.0;
        for (int w = 0; w < nw; ++w) {
            int st = (w * 113) % span;
            st -= st % 9;
            const int* win = he.data() + st;
            double wloss = 0.0;
            for (int t = 0; t < S; ++t) {
                int tgt = win[t + 1];
                int eff = std::min(order, t + 2); // win[0..t] gives at most t+1 context tokens
                double pr = 0.0;
                if (eff == 0) pr = 1.0 / (double)V;
                else if (eff == 1) pr = p1(tgt);
                else if (eff == 2) pr = p2(win[t], tgt);
                else if (eff == 3) pr = p3(win[t-1], win[t], tgt);
                else pr = p4(win[t-2], win[t-1], win[t], tgt);
                wloss += -std::log(pr + 1e-9);
            }
            tot += wloss / (double)S;
        }
        return tot / (double)nw;
    };

    auto eval_full = [&](int order) -> double {
        double tot = 0.0;
        for (size_t i = 0; i < he.size(); ++i) {
            int tgt = he[i];
            int eff = std::min(order, (int)i + 1);
            double pr = 0.0;
            if (eff == 0) pr = 1.0 / (double)V;
            else if (eff == 1) pr = p1(tgt);
            else if (eff == 2) pr = p2(he[i-1], tgt);
            else if (eff == 3) pr = p3(he[i-2], he[i-1], tgt);
            else pr = p4(he[i-3], he[i-2], he[i-1], tgt);
            tot += -std::log(pr + 1e-9);
        }
        return tot / (double)he.size();
    };

    std::cout << std::fixed << std::setprecision(6);
    const char* names[5] = {"random", "unigram_add1", "bigram_ad", "trigram_ad", "4gram_ad"};
    for (int ord = 0; ord <= 4; ++ord) {
        std::cout << names[ord]
                  << " eval8=" << eval_order(ord, 8)
                  << " eval32=" << eval_order(ord, 32)
                  << " full=" << eval_full(ord) << "\n";
    }
    return 0;
}
