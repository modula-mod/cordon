#pragma once
#include <algorithm>
#include <array>
#include <cassert>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <numeric>
#include <queue>
#include <random>
#include <sstream>
#include <string>
#include <unordered_map>
#include <vector>
#include <omp.h>

namespace c100 {

constexpr int VOCAB = 768;
constexpr int LAYERS = 4;
constexpr int WIDTH = 128;
constexpr int HEADS = 4;
constexpr int HD = WIDTH / HEADS; // 32
constexpr int MLP_DIM = 4 * WIDTH; // 512
constexpr int SEQ = 64;
constexpr int N_TENSORS = 54;
constexpr int N_PARAMS = 996864;

struct TensorSpec {
    std::string name;
    int r, c;
    int size() const { return r * c; }
};

inline std::vector<TensorSpec> medium_specs() {
    std::vector<TensorSpec> s;
    s.push_back({"emb", VOCAB, WIDTH});
    s.push_back({"pos", SEQ, WIDTH});
    for (int l = 0; l < LAYERS; ++l) {
        std::string p = "l" + std::to_string(l) + ".";
        s.push_back({p + "ln1g", 1, WIDTH});
        s.push_back({p + "ln1b", 1, WIDTH});
        s.push_back({p + "wq", WIDTH, WIDTH});
        s.push_back({p + "wk", WIDTH, WIDTH});
        s.push_back({p + "wv", WIDTH, WIDTH});
        s.push_back({p + "wo", WIDTH, WIDTH});
        s.push_back({p + "ln2g", 1, WIDTH});
        s.push_back({p + "ln2b", 1, WIDTH});
        s.push_back({p + "w1", WIDTH, MLP_DIM});
        s.push_back({p + "b1", 1, MLP_DIM});
        s.push_back({p + "w2", MLP_DIM, WIDTH});
        s.push_back({p + "b2", 1, WIDTH});
    }
    s.push_back({"lnfg", 1, WIDTH});
    s.push_back({"lnfb", 1, WIDTH});
    s.push_back({"wout", WIDTH, VOCAB});
    s.push_back({"bout", 1, VOCAB});
    return s;
}

struct Tokenizer {
    std::vector<int> ma, mb;

    std::vector<int> encode(const std::string& text) const {
        // Fast rank-ordered BPE identical to Cordon tok_encode / tok_encode_fast
        int n = (int)text.size();
        if (n == 0) return {};
        // Hash map (a << 16 | b) -> rank
        std::unordered_map<uint32_t, int> rank_map;
        rank_map.reserve(ma.size() * 2 + 16);
        for (int i = 0; i < (int)ma.size(); ++i) {
            uint32_t key = ((uint32_t)ma[i] << 16) | (uint32_t)mb[i];
            rank_map[key] = i;
        }
        std::vector<int> val(n), prev(n), next(n);
        std::vector<uint8_t> alive(n, 1);
        for (int i = 0; i < n; ++i) {
            val[i] = (unsigned char)text[i];
            prev[i] = i - 1;
            next[i] = (i + 1 < n) ? i + 1 : -1;
        }
        struct Item {
            int rank, pos;
            bool operator>(const Item& o) const {
                if (rank != o.rank) return rank > o.rank;
                return pos > o.pos;
            }
        };
        std::priority_queue<Item, std::vector<Item>, std::greater<Item>> pq;
        auto push_pair = [&](int p) {
            if (p < 0 || !alive[p]) return;
            int q = next[p];
            if (q < 0 || !alive[q]) return;
            uint32_t key = ((uint32_t)val[p] << 16) | (uint32_t)val[q];
            auto it = rank_map.find(key);
            if (it != rank_map.end()) pq.push({it->second, p});
        };
        for (int i = 0; i + 1 < n; ++i) push_pair(i);
        while (!pq.empty()) {
            auto it = pq.top(); pq.pop();
            int p = it.pos;
            if (!alive[p]) continue;
            int q = next[p];
            if (q < 0 || !alive[q]) continue;
            uint32_t key = ((uint32_t)val[p] << 16) | (uint32_t)val[q];
            auto f = rank_map.find(key);
            if (f == rank_map.end() || f->second != it.rank) continue;
            // Merge p and q
            val[p] = 256 + it.rank;
            alive[q] = 0;
            int nq = next[q];
            next[p] = nq;
            if (nq >= 0) prev[nq] = p;
            push_pair(prev[p]);
            push_pair(p);
        }
        std::vector<int> out;
        out.reserve(n / 2);
        for (int p = 0; p >= 0; p = next[p]) {
            if (alive[p]) out.push_back(val[p]);
        }
        return out;
    }

    std::string decode(const std::vector<int>& ids) const {
        std::vector<std::string> table(256 + ma.size());
        for (int i = 0; i < 256; ++i) table[i] = std::string(1, (char)i);
        for (int i = 0; i < (int)ma.size(); ++i) {
            table[256 + i] = table[ma[i]] + table[mb[i]];
        }
        std::string out;
        for (int id : ids) {
            if (id >= 0 && id < (int)table.size()) out += table[id];
        }
        return out;
    }
};

struct Model {
    Tokenizer tok;
    std::vector<TensorSpec> specs;
    std::vector<std::vector<float>> w; // 54 tensors

    Model() : specs(medium_specs()), w(N_TENSORS) {
        for (int i = 0; i < N_TENSORS; ++i) w[i].assign(specs[i].size(), 0.0f);
    }

    void init_random(uint64_t seed) {
        std::mt19937_64 rng(seed);
        std::normal_distribution<float> nd(0.0f, 1.0f);
        auto fill_norm = [&](int idx, float sc) {
            for (float& x : w[idx]) x = nd(rng) * sc;
        };
        auto fill_val = [&](int idx, float v) {
            std::fill(w[idx].begin(), w[idx].end(), v);
        };
        float xavier = 1.0f / std::sqrt((float)WIDTH);
        float w2sc = 1.0f / std::sqrt(4.0f * WIDTH);
        fill_norm(0, 0.05f); // emb
        fill_norm(1, 0.05f); // pos
        for (int l = 0; l < LAYERS; ++l) {
            int base = 2 + l * 12;
            fill_val(base + 0, 1.0f); // ln1g
            fill_val(base + 1, 0.0f); // ln1b
            fill_norm(base + 2, xavier); // wq
            fill_norm(base + 3, xavier); // wk
            fill_norm(base + 4, xavier); // wv
            fill_norm(base + 5, xavier); // wo
            fill_val(base + 6, 1.0f); // ln2g
            fill_val(base + 7, 0.0f); // ln2b
            fill_norm(base + 8, xavier); // w1
            fill_val(base + 9, 0.0f); // b1
            fill_norm(base + 10, w2sc); // w2
            fill_val(base + 11, 0.0f); // b2
        }
        int end = 2 + LAYERS * 12;
        fill_val(end + 0, 1.0f); // lnfg
        fill_val(end + 1, 0.0f); // lnfb
        fill_norm(end + 2, xavier); // wout
        fill_val(end + 3, 0.0f); // bout
    }

    int find_tensor(const std::string& name) const {
        for (int i = 0; i < N_TENSORS; ++i)
            if (specs[i].name == name) return i;
        return -1;
    }

    // Load CORDON-CMODEL 1 (text) or CORDON-CMODEL-BIN 2 (binary f64)
    bool load_cmodel(const std::string& path) {
        std::ifstream f(path, std::ios::binary);
        if (!f) return false;
        std::string line;
        std::getline(f, line);
        tok.ma.clear(); tok.mb.clear();
        if (line.rfind("CORDON-CMODEL 1", 0) == 0) {
            while (std::getline(f, line)) {
                if (line.rfind("merge ", 0) == 0) {
                    int a, b;
                    std::sscanf(line.c_str() + 6, "%d %d", &a, &b);
                    tok.ma.push_back(a); tok.mb.push_back(b);
                } else if (line.rfind("param ", 0) == 0) {
                    std::istringstream iss(line.substr(6));
                    std::string name; int ndim;
                    iss >> name >> ndim;
                    int tot = 1;
                    for (int k = 0; k < ndim; ++k) { int d; iss >> d; tot *= d; }
                    int idx = find_tensor(name);
                    if (idx >= 0) {
                        w[idx].resize(tot);
                        for (int k = 0; k < tot; ++k) { double v; iss >> v; w[idx][k] = (float)v; }
                    }
                } else if (line == "end") {
                    break;
                }
            }
            return true;
        } else if (line.rfind("CORDON-CMODEL-BIN 2", 0) == 0) {
            std::vector<std::pair<int, std::string>> order;
            while (std::getline(f, line)) {
                if (line == "data") break;
                if (line.rfind("merge ", 0) == 0) {
                    int a, b;
                    std::sscanf(line.c_str() + 6, "%d %d", &a, &b);
                    tok.ma.push_back(a); tok.mb.push_back(b);
                } else if (line.rfind("param ", 0) == 0) {
                    std::istringstream iss(line.substr(6));
                    std::string name; int ndim;
                    iss >> name >> ndim;
                    for (int k = 0; k < ndim; ++k) { int d; iss >> d; }
                    std::string mode; double sc;
                    iss >> mode >> sc;
                    order.push_back({find_tensor(name), mode});
                }
            }
            for (auto& [idx, mode] : order) {
                if (idx < 0 || mode != "f64") return false;
                int n = specs[idx].size();
                std::vector<double> buf(n);
                f.read(reinterpret_cast<char*>(buf.data()), n * sizeof(double));
                for (int k = 0; k < n; ++k) w[idx][k] = (float)buf[k];
            }
            return true;
        }
        return false;
    }

    // Save CORDON-CMODEL-BIN 2 (f64, no adam state — loads in <15ms in Cordon!)
    bool save_cmodel_bin(const std::string& path, int step = 0) const {
        std::ofstream f(path, std::ios::binary);
        if (!f) return false;
        f << "CORDON-CMODEL-BIN 2\n";
        f << "config vocab=" << VOCAB << " layers=" << LAYERS
          << " width=" << WIDTH << " heads=" << HEADS << " seq=" << SEQ
          << " tied=0 experts=0 topk=2 rope=0\n";
        f << "step " << step << "\n";
        f << "rng 42\n";
        for (int i = 0; i < (int)tok.ma.size(); ++i) {
            f << "merge " << tok.ma[i] << " " << tok.mb[i] << "\n";
        }
        for (int i = 0; i < N_TENSORS; ++i) {
            f << "param " << specs[i].name << " 2 " << specs[i].r << " " << specs[i].c << " f64 0.0\n";
        }
        f << "data\n";
        for (int i = 0; i < N_TENSORS; ++i) {
            int n = specs[i].size();
            std::vector<double> buf(n);
            for (int k = 0; k < n; ++k) buf[k] = (double)w[i][k];
            f.write(reinterpret_cast<const char*>(buf.data()), n * sizeof(double));
        }
        return f.good();
    }
};

inline std::string read_file_str(const std::string& path) {
    std::ifstream f(path, std::ios::binary);
    std::ostringstream ss;
    ss << f.rdbuf();
    return ss.str();
}

// Fast exact forward + backward for one sequence of length T <= SEQ
struct SeqAct {
    float x0[SEQ * WIDTH];
    float h1[LAYERS][SEQ * WIDTH];
    float ln1_mean[LAYERS][SEQ], ln1_inv[LAYERS][SEQ], ln1_xn[LAYERS][SEQ * WIDTH];
    float q[LAYERS][SEQ * WIDTH], k[LAYERS][SEQ * WIDTH], v[LAYERS][SEQ * WIDTH];
    float probs[LAYERS][HEADS * SEQ * SEQ];
    float attn[LAYERS][SEQ * WIDTH];
    float x1[LAYERS][SEQ * WIDTH];
    float ln2_mean[LAYERS][SEQ], ln2_inv[LAYERS][SEQ], ln2_xn[LAYERS][SEQ * WIDTH];
    float h2[LAYERS][SEQ * WIDTH];
    float mlp_pre[LAYERS][SEQ * MLP_DIM];
    float mlp_act[LAYERS][SEQ * MLP_DIM];
    float x2[LAYERS][SEQ * WIDTH];
    float lnf_mean[SEQ], lnf_inv[SEQ], lnf_xn[SEQ * WIDTH];
    float xf[SEQ * WIDTH];
    float logits[SEQ * VOCAB];
    float lprobs[SEQ * VOCAB];
};

inline void matmul_nn(const float* A, const float* B, float* C, int M, int K, int N, bool add = false) {
    if (!add) std::memset(C, 0, sizeof(float) * M * N);
    for (int i = 0; i < M; ++i) {
        const float* arow = A + i * K;
        float* crow = C + i * N;
        for (int k = 0; k < K; ++k) {
            float a = arow[k];
            const float* brow = B + k * N;
            for (int j = 0; j < N; ++j) crow[j] += a * brow[j];
        }
    }
}

// C += A^T * B, where A is [M, K], B is [M, N], C is [K, N]
inline void matmul_tn_add(const float* A, const float* B, float* C, int M, int K, int N) {
    for (int m = 0; m < M; ++m) {
        const float* arow = A + m * K;
        const float* brow = B + m * N;
        for (int i = 0; i < K; ++i) {
            float a = arow[i];
            float* crow = C + i * N;
            for (int j = 0; j < N; ++j) crow[j] += a * brow[j];
        }
    }
}

// C = A * B^T (or add), where A is [M, N], B is [K, N], C is [M, K]
inline void matmul_nt(const float* A, const float* B, float* C, int M, int N, int K, bool add = false) {
    for (int i = 0; i < M; ++i) {
        const float* arow = A + i * N;
        float* crow = C + i * K;
        for (int k = 0; k < K; ++k) {
            const float* brow = B + k * N;
            float s = 0.0f;
            for (int j = 0; j < N; ++j) s += arow[j] * brow[j];
            if (add) crow[k] += s; else crow[k] = s;
        }
    }
}

inline void layernorm_fwd(const float* x, const float* g, const float* b,
                          float* y, float* mean_out, float* inv_out, float* xn_out, int T) {
    const float invD = 1.0f / WIDTH;
    for (int t = 0; t < T; ++t) {
        const float* xr = x + t * WIDTH;
        float m = 0.0f;
        for (int j = 0; j < WIDTH; ++j) m += xr[j];
        m *= invD;
        mean_out[t] = m;
        float v = 0.0f;
        for (int j = 0; j < WIDTH; ++j) { float d = xr[j] - m; v += d * d; }
        v *= invD;
        float inv = 1.0f / std::sqrt(v + 1e-5f);
        inv_out[t] = inv;
        float* xnr = xn_out + t * WIDTH;
        float* yr = y + t * WIDTH;
        for (int j = 0; j < WIDTH; ++j) {
            float xn = (xr[j] - m) * inv;
            xnr[j] = xn;
            yr[j] = xn * g[j] + b[j];
        }
    }
}

inline void layernorm_bwd(const float* dy, const float* xn, const float* inv, const float* g,
                          float* dx, float* dg, float* db, int T, bool add_dx = false) {
    const float invD = 1.0f / WIDTH;
    for (int t = 0; t < T; ++t) {
        const float* dyr = dy + t * WIDTH;
        const float* xnr = xn + t * WIDTH;
        float iv = inv[t];
        float s1 = 0.0f, s2 = 0.0f;
        for (int j = 0; j < WIDTH; ++j) {
            dg[j] += dyr[j] * xnr[j];
            db[j] += dyr[j];
            float dxn = dyr[j] * g[j];
            s1 += dxn;
            s2 += dxn * xnr[j];
        }
        float* dxr = dx + t * WIDTH;
        for (int j = 0; j < WIDTH; ++j) {
            float dxn = dyr[j] * g[j];
            float v = (dxn - (s1 + xnr[j] * s2) * invD) * iv;
            if (add_dx) dxr[j] += v; else dxr[j] = v;
        }
    }
}

// Forward pass returning exact cross-entropy loss (matches Cordon's lm_loss with +1e-9 eps)
inline double forward_seq(const Model& m, const int* window, int T, SeqAct& a) {
    // x0 = emb[id] + pos[t]
    const float* emb = m.w[0].data();
    const float* pos = m.w[1].data();
    for (int t = 0; t < T; ++t) {
        int id = window[t];
        const float* er = emb + id * WIDTH;
        const float* pr = pos + t * WIDTH;
        float* xr = a.x0 + t * WIDTH;
        for (int j = 0; j < WIDTH; ++j) xr[j] = er[j] + pr[j];
    }
    const float scale = 1.0f / std::sqrt((float)HD);
    for (int l = 0; l < LAYERS; ++l) {
        int base = 2 + l * 12;
        const float* xin = (l == 0) ? a.x0 : a.x2[l - 1];
        layernorm_fwd(xin, m.w[base + 0].data(), m.w[base + 1].data(),
                      a.h1[l], a.ln1_mean[l], a.ln1_inv[l], a.ln1_xn[l], T);
        matmul_nn(a.h1[l], m.w[base + 2].data(), a.q[l], T, WIDTH, WIDTH);
        matmul_nn(a.h1[l], m.w[base + 3].data(), a.k[l], T, WIDTH, WIDTH);
        matmul_nn(a.h1[l], m.w[base + 4].data(), a.v[l], T, WIDTH, WIDTH);

        // Multi-head causal attention
        for (int h = 0; h < HEADS; ++h) {
            int hoff = h * HD;
            float* ph = a.probs[l] + h * SEQ * SEQ;
            for (int t = 0; t < T; ++t) {
                const float* qt = a.q[l] + t * WIDTH + hoff;
                float* pt = ph + t * SEQ;
                float mx = -1e30f;
                for (int s = 0; s <= t; ++s) {
                    const float* ks = a.k[l] + s * WIDTH + hoff;
                    float dot = 0.0f;
                    for (int j = 0; j < HD; ++j) dot += qt[j] * ks[j];
                    dot *= scale;
                    pt[s] = dot;
                    if (dot > mx) mx = dot;
                }
                float sum = 0.0f;
                for (int s = 0; s <= t; ++s) { pt[s] = std::exp(pt[s] - mx); sum += pt[s]; }
                float invs = 1.0f / sum;
                for (int s = 0; s <= t; ++s) pt[s] *= invs;
                for (int s = t + 1; s < T; ++s) pt[s] = 0.0f;

                float* out = a.attn[l] + t * WIDTH + hoff;
                for (int j = 0; j < HD; ++j) out[j] = 0.0f;
                for (int s = 0; s <= t; ++s) {
                    float wts = pt[s];
                    const float* vs = a.v[l] + s * WIDTH + hoff;
                    for (int j = 0; j < HD; ++j) out[j] += wts * vs[j];
                }
            }
        }
        // Residual 1: x1 = xin + attn * wo
        std::memcpy(a.x1[l], xin, sizeof(float) * T * WIDTH);
        matmul_nn(a.attn[l], m.w[base + 5].data(), a.x1[l], T, WIDTH, WIDTH, true);

        // LN2 + MLP
        layernorm_fwd(a.x1[l], m.w[base + 6].data(), m.w[base + 7].data(),
                      a.h2[l], a.ln2_mean[l], a.ln2_inv[l], a.ln2_xn[l], T);
        matmul_nn(a.h2[l], m.w[base + 8].data(), a.mlp_pre[l], T, WIDTH, MLP_DIM);
        const float* b1 = m.w[base + 9].data();
        for (int t = 0; t < T; ++t) {
            float* pr = a.mlp_pre[l] + t * MLP_DIM;
            float* ac = a.mlp_act[l] + t * MLP_DIM;
            for (int j = 0; j < MLP_DIM; ++j) {
                float v = pr[j] + b1[j];
                pr[j] = v;
                ac[j] = v > 0.0f ? v : 0.0f;
            }
        }
        // Residual 2: x2 = x1 + mlp_act * w2 + b2
        std::memcpy(a.x2[l], a.x1[l], sizeof(float) * T * WIDTH);
        matmul_nn(a.mlp_act[l], m.w[base + 10].data(), a.x2[l], T, MLP_DIM, WIDTH, true);
        const float* b2 = m.w[base + 11].data();
        for (int t = 0; t < T; ++t) {
            float* xr = a.x2[l] + t * WIDTH;
            for (int j = 0; j < WIDTH; ++j) xr[j] += b2[j];
        }
    }
    int end = 2 + LAYERS * 12;
    layernorm_fwd(a.x2[LAYERS - 1], m.w[end + 0].data(), m.w[end + 1].data(),
                  a.xf, a.lnf_mean, a.lnf_inv, a.lnf_xn, T);
    matmul_nn(a.xf, m.w[end + 2].data(), a.logits, T, WIDTH, VOCAB);
    const float* bout = m.w[end + 3].data();
    double loss = 0.0;
    for (int t = 0; t < T; ++t) {
        float* lr = a.logits + t * VOCAB;
        float* pr = a.lprobs + t * VOCAB;
        float mx = -1e30f;
        for (int j = 0; j < VOCAB; ++j) { lr[j] += bout[j]; if (lr[j] > mx) mx = lr[j]; }
        double sum = 0.0;
        for (int j = 0; j < VOCAB; ++j) { double e = std::exp((double)lr[j] - (double)mx); pr[j] = (float)e; sum += e; }
        double invs = 1.0 / sum;
        for (int j = 0; j < VOCAB; ++j) pr[j] = (float)((double)pr[j] * invs);
        int tgt = window[t + 1];
        loss += -std::log((double)pr[tgt] + 1e-9);
    }
    return loss / (double)T;
}

// Backward pass accumulating gradients into grad (scaled by loss_scale, e.g. 1.0 / batch_size)
// Optional soft_targets [T * VOCAB] for distillation (mix = alpha * KL + (1-alpha) * CE)
inline void backward_seq(const Model& m, const int* window, int T, const SeqAct& a,
                         std::vector<std::vector<float>>& grad, float loss_scale,
                         const float* teacher_probs = nullptr, float kd_alpha = 0.0f) {
    int end = 2 + LAYERS * 12;
    float dlogits[SEQ * VOCAB];
    float invT = loss_scale / (float)T;
    for (int t = 0; t < T; ++t) {
        const float* pr = a.lprobs + t * VOCAB;
        float* dl = dlogits + t * VOCAB;
        int tgt = window[t + 1];
        if (teacher_probs && kd_alpha > 0.0f) {
            const float* tp = teacher_probs + t * VOCAB;
            for (int j = 0; j < VOCAB; ++j) {
                float ce = pr[j] - (j == tgt ? 1.0f : 0.0f);
                float kl = pr[j] - tp[j];
                dl[j] = ((1.0f - kd_alpha) * ce + kd_alpha * kl) * invT;
            }
        } else {
            for (int j = 0; j < VOCAB; ++j) dl[j] = (pr[j] - (j == tgt ? 1.0f : 0.0f)) * invT;
        }
    }
    // bout, wout, dxf
    float* gbout = grad[end + 3].data();
    for (int t = 0; t < T; ++t) {
        const float* dl = dlogits + t * VOCAB;
        for (int j = 0; j < VOCAB; ++j) gbout[j] += dl[j];
    }
    matmul_tn_add(a.xf, dlogits, grad[end + 2].data(), T, WIDTH, VOCAB);
    float dxf[SEQ * WIDTH];
    matmul_nt(dlogits, m.w[end + 2].data(), dxf, T, VOCAB, WIDTH);

    float dx[SEQ * WIDTH];
    layernorm_bwd(dxf, a.lnf_xn, a.lnf_inv, m.w[end + 0].data(),
                  dx, grad[end + 0].data(), grad[end + 1].data(), T, false);

    const float scale = 1.0f / std::sqrt((float)HD);
    float dmlp_act[SEQ * MLP_DIM], dmlp_pre[SEQ * MLP_DIM];
    float dh2[SEQ * WIDTH], dattn[SEQ * WIDTH];
    float dq[SEQ * WIDTH], dk[SEQ * WIDTH], dv[SEQ * WIDTH];
    float dh1[SEQ * WIDTH];

    for (int l = LAYERS - 1; l >= 0; --l) {
        int base = 2 + l * 12;
        // b2, w2
        float* gb2 = grad[base + 11].data();
        for (int t = 0; t < T; ++t) {
            const float* dxr = dx + t * WIDTH;
            for (int j = 0; j < WIDTH; ++j) gb2[j] += dxr[j];
        }
        matmul_tn_add(a.mlp_act[l], dx, grad[base + 10].data(), T, MLP_DIM, WIDTH);
        matmul_nt(dx, m.w[base + 10].data(), dmlp_act, T, WIDTH, MLP_DIM);
        float* gb1 = grad[base + 9].data();
        for (int t = 0; t < T; ++t) {
            const float* pre = a.mlp_pre[l] + t * MLP_DIM;
            const float* da = dmlp_act + t * MLP_DIM;
            float* dp = dmlp_pre + t * MLP_DIM;
            for (int j = 0; j < MLP_DIM; ++j) {
                float v = pre[j] > 0.0f ? da[j] : 0.0f;
                dp[j] = v;
                gb1[j] += v;
            }
        }
        matmul_tn_add(a.h2[l], dmlp_pre, grad[base + 8].data(), T, WIDTH, MLP_DIM);
        matmul_nt(dmlp_pre, m.w[base + 8].data(), dh2, T, MLP_DIM, WIDTH);
        // Residual add into dx (dx is dx1)
        layernorm_bwd(dh2, a.ln2_xn[l], a.ln2_inv[l], m.w[base + 6].data(),
                      dx, grad[base + 6].data(), grad[base + 7].data(), T, true);

        // Attention out projection: x1 = xin + attn * wo
        matmul_tn_add(a.attn[l], dx, grad[base + 5].data(), T, WIDTH, WIDTH);
        matmul_nt(dx, m.w[base + 5].data(), dattn, T, WIDTH, WIDTH);

        std::memset(dq, 0, sizeof(float) * T * WIDTH);
        std::memset(dk, 0, sizeof(float) * T * WIDTH);
        std::memset(dv, 0, sizeof(float) * T * WIDTH);

        for (int h = 0; h < HEADS; ++h) {
            int hoff = h * HD;
            const float* ph = a.probs[l] + h * SEQ * SEQ;
            for (int t = 0; t < T; ++t) {
                const float* da = dattn + t * WIDTH + hoff;
                const float* pt = ph + t * SEQ;
                float dprobs[SEQ];
                float dot_dp = 0.0f;
                for (int s = 0; s <= t; ++s) {
                    const float* vs = a.v[l] + s * WIDTH + hoff;
                    float* dvs = dv + s * WIDTH + hoff;
                    float dp = 0.0f;
                    float wts = pt[s];
                    for (int j = 0; j < HD; ++j) {
                        dp += da[j] * vs[j];
                        dvs[j] += wts * da[j];
                    }
                    dprobs[s] = dp;
                    dot_dp += wts * dp;
                }
                const float* qt = a.q[l] + t * WIDTH + hoff;
                float* dqt = dq + t * WIDTH + hoff;
                for (int s = 0; s <= t; ++s) {
                    float dscore = pt[s] * (dprobs[s] - dot_dp) * scale;
                    const float* ks = a.k[l] + s * WIDTH + hoff;
                    float* dks = dk + s * WIDTH + hoff;
                    for (int j = 0; j < HD; ++j) {
                        dqt[j] += dscore * ks[j];
                        dks[j] += dscore * qt[j];
                    }
                }
            }
        }
        matmul_tn_add(a.h1[l], dq, grad[base + 2].data(), T, WIDTH, WIDTH);
        matmul_tn_add(a.h1[l], dk, grad[base + 3].data(), T, WIDTH, WIDTH);
        matmul_tn_add(a.h1[l], dv, grad[base + 4].data(), T, WIDTH, WIDTH);
        matmul_nt(dq, m.w[base + 2].data(), dh1, T, WIDTH, WIDTH, false);
        matmul_nt(dk, m.w[base + 3].data(), dh1, T, WIDTH, WIDTH, true);
        matmul_nt(dv, m.w[base + 4].data(), dh1, T, WIDTH, WIDTH, true);
        // Residual add into dx (dx becomes dxin)
        layernorm_bwd(dh1, a.ln1_xn[l], a.ln1_inv[l], m.w[base + 0].data(),
                      dx, grad[base + 0].data(), grad[base + 1].data(), T, true);
    }
    // emb and pos
    float* gemb = grad[0].data();
    float* gpos = grad[1].data();
    for (int t = 0; t < T; ++t) {
        int id = window[t];
        const float* dxr = dx + t * WIDTH;
        float* ge = gemb + id * WIDTH;
        float* gp = gpos + t * WIDTH;
        for (int j = 0; j < WIDTH; ++j) { ge[j] += dxr[j]; gp[j] += dxr[j]; }
    }
}

inline double eval_windows(const Model& m, const std::vector<int>& ids, int windows) {
    int span = (int)ids.size() - SEQ - 1;
    double total = 0.0;
    SeqAct act;
    for (int w = 0; w < windows; ++w) {
        int start = 0;
        if (span > 0) {
            start = (w * 113) % span;
            start = start - (start % 9);
        }
        total += forward_seq(m, ids.data() + start, SEQ, act);
    }
    return total / (double)windows;
}

// ============================================================
// Bitstream + Canonical Huffman + Golomb-Rice (0 dependencies)
// ============================================================
struct BitWriter {
    std::vector<uint8_t> bytes;
    uint64_t buf = 0;
    int bits = 0;

    void put_bits(uint64_t v, int n) {
        if (n == 0) return;
        v &= (n == 64) ? ~0ULL : ((1ULL << n) - 1ULL);
        buf |= (v << bits);
        bits += n;
        while (bits >= 8) {
            bytes.push_back((uint8_t)(buf & 0xFF));
            buf >>= 8;
            bits -= 8;
        }
    }
    void put_bytes(const void* p, size_t n) {
        flush_byte();
        const uint8_t* b = (const uint8_t*)p;
        bytes.insert(bytes.end(), b, b + n);
    }
    void flush_byte() {
        if (bits > 0) {
            bytes.push_back((uint8_t)(buf & 0xFF));
            buf = 0; bits = 0;
        }
    }
};

struct BitReader {
    const uint8_t* data;
    size_t len;
    size_t pos = 0;
    uint64_t buf = 0;
    int bits = 0;

    BitReader(const uint8_t* d, size_t l) : data(d), len(l) {}

    uint64_t get_bits(int n) {
        if (n == 0) return 0;
        while (bits < n) {
            uint64_t b = (pos < len) ? data[pos++] : 0;
            buf |= (b << bits);
            bits += 8;
        }
        uint64_t mask = (n == 64) ? ~0ULL : ((1ULL << n) - 1ULL);
        uint64_t v = buf & mask;
        buf >>= n;
        bits -= n;
        return v;
    }
    void align_byte() {
        int drop = bits & 7;
        buf >>= drop;
        bits -= drop;
    }
    void get_bytes(void* dst, size_t n) {
        align_byte();
        uint8_t* out = (uint8_t*)dst;
        size_t i = 0;
        while (bits >= 8 && i < n) {
            out[i++] = (uint8_t)(buf & 0xFF);
            buf >>= 8; bits -= 8;
        }
        while (i < n && pos < len) out[i++] = data[pos++];
    }
};

// Canonical Huffman (up to 256 symbols, max code length 15)
struct HuffTable {
    int K = 0;
    std::vector<uint8_t> lens;
    std::vector<uint32_t> codes; // LSB-first reversed for fast put_bits
    // Decode table: (code, len) -> sym
    std::vector<int> first_code, first_sym, count;
    std::vector<int> syms;

    static uint32_t rev_bits(uint32_t x, int n) {
        uint32_t r = 0;
        for (int i = 0; i < n; ++i) { r = (r << 1) | (x & 1); x >>= 1; }
        return r;
    }

    void build_from_counts(const std::vector<uint64_t>& counts) {
        K = (int)counts.size();
        lens.assign(K, 0);
        // Build Huffman tree (or single-symbol edge case)
        struct Node { uint64_t w; int sym, l, r; };
        std::vector<Node> nodes;
        auto cmp = [&](int a, int b) { return nodes[a].w > nodes[b].w; };
        std::priority_queue<int, std::vector<int>, decltype(cmp)> pq(cmp);
        int active = 0;
        for (int i = 0; i < K; ++i) {
            if (counts[i] > 0) {
                nodes.push_back({counts[i], i, -1, -1});
                pq.push((int)nodes.size() - 1);
                active++;
            }
        }
        if (active == 0) {
            lens[0] = 1;
        } else if (active == 1) {
            lens[nodes[pq.top()].sym] = 1;
        } else {
            while (pq.size() > 1) {
                int a = pq.top(); pq.pop();
                int b = pq.top(); pq.pop();
                nodes.push_back({nodes[a].w + nodes[b].w, -1, a, b});
                pq.push((int)nodes.size() - 1);
            }
            int root = pq.top();
            std::vector<std::pair<int, int>> st = {{root, 0}};
            while (!st.empty()) {
                auto [u, d] = st.back(); st.pop_back();
                if (nodes[u].sym >= 0) {
                    lens[nodes[u].sym] = (uint8_t)std::max(1, d);
                } else {
                    st.push_back({nodes[u].l, d + 1});
                    st.push_back({nodes[u].r, d + 1});
                }
            }
            // Length-limit to 15 via Kraft redistribution if needed
            int maxL = *std::max_element(lens.begin(), lens.end());
            if (maxL > 15) {
                for (auto& l : lens) if (l > 15) l = 15;
                while (true) {
                    uint32_t kraft = 0;
                    for (auto l : lens) if (l > 0) kraft += (1u << (15 - l));
                    if (kraft <= (1u << 15)) break;
                    // Increment longest < 15
                    int best = -1;
                    for (int i = 0; i < K; ++i) {
                        if (lens[i] > 0 && lens[i] < 15) {
                            if (best < 0 || lens[i] > lens[best]) best = i;
                        }
                    }
                    lens[best]++;
                }
            }
        }
        build_canonical();
    }

    void build_from_lens(const std::vector<uint8_t>& ls) {
        K = (int)ls.size();
        lens = ls;
        build_canonical();
    }

    void build_canonical() {
        codes.assign(K, 0);
        count.assign(16, 0);
        for (int i = 0; i < K; ++i) if (lens[i] > 0) count[lens[i]]++;
        first_code.assign(16, 0);
        first_sym.assign(16, 0);
        int code = 0, sym_off = 0;
        for (int l = 1; l <= 15; ++l) {
            first_code[l] = code;
            first_sym[l] = sym_off;
            code = (code + count[l]) << 1;
            sym_off += count[l];
        }
        syms.assign(sym_off, 0);
        std::vector<int> next_sym = first_sym;
        std::vector<int> next_code = first_code;
        for (int i = 0; i < K; ++i) {
            int l = lens[i];
            if (l > 0) {
                syms[next_sym[l]++] = i;
                codes[i] = rev_bits((uint32_t)next_code[l]++, l);
            }
        }
    }

    void encode_sym(BitWriter& bw, int s) const {
        bw.put_bits(codes[s], lens[s]);
    }

    int decode_sym(BitReader& br) const {
        int code = 0;
        for (int l = 1; l <= 15; ++l) {
            code = (code << 1) | (int)br.get_bits(1);
            int idx = code - first_code[l];
            if (idx >= 0 && idx < count[l]) {
                return syms[first_sym[l] + idx];
            }
        }
        return 0;
    }

    // Store lens as 4 bits per symbol (packed!)
    void write_table(BitWriter& bw) const {
        bw.put_bits((uint64_t)K, 9);
        for (int i = 0; i < K; ++i) bw.put_bits(lens[i], 4);
    }
    void read_table(BitReader& br) {
        K = (int)br.get_bits(9);
        std::vector<uint8_t> ls(K);
        for (int i = 0; i < K; ++i) ls[i] = (uint8_t)br.get_bits(4);
        build_from_lens(ls);
    }
};

// Write/read compact BPE tokenizer (512 merges * 20 bits = 1280 bytes)
inline void write_tokenizer(BitWriter& bw, const Tokenizer& tok) {
    bw.put_bits((uint64_t)tok.ma.size(), 12);
    for (size_t i = 0; i < tok.ma.size(); ++i) {
        bw.put_bits((uint64_t)tok.ma[i], 10);
        bw.put_bits((uint64_t)tok.mb[i], 10);
    }
}
inline void read_tokenizer(BitReader& br, Tokenizer& tok) {
    int nm = (int)br.get_bits(12);
    tok.ma.resize(nm); tok.mb.resize(nm);
    for (int i = 0; i < nm; ++i) {
        tok.ma[i] = (int)br.get_bits(10);
        tok.mb[i] = (int)br.get_bits(10);
    }
}

} // namespace c100
