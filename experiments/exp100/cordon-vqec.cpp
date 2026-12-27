#include <bits/stdc++.h>
#include <thread>
using namespace std;
static vector<string> __cordon_args;
static string cordon_fmt(long long v) { return to_string(v); }
static string cordon_fmt(int v) { return to_string(v); }
static string cordon_fmt(bool v) { return v ? "true" : "false"; }
static string cordon_fmt(const string& v) { return v; }
static string cordon_fmt(const char* v) { return string(v); }
static string cordon_fmt(double v) {
    char buf[64];
    auto r = to_chars(buf, buf + sizeof(buf), v);
    string s(buf, r.ptr);
    if (s.find('.') == string::npos && s.find('e') == string::npos && s.find("inf") == string::npos && s.find("nan") == string::npos) s += ".0";
    return s;
}
template <typename T> static string cordon_fmt(const vector<T>& v) {
    string out = "[";
    for (size_t i = 0; i < v.size(); i++) { if (i) out += ", "; out += cordon_fmt(v[i]); }
    out += "]";
    return out;
}
template <typename... Args> static void cordon_print(Args&&... args) {
    vector<string> parts = {cordon_fmt(args)...};
    for (size_t i = 0; i < parts.size(); i++) { if (i) cout << " "; cout << parts[i]; }
    cout << "\n";
}
template <typename... Args> static void cordon_eprint(Args&&... args) {
    vector<string> parts = {cordon_fmt(args)...};
    for (size_t i = 0; i < parts.size(); i++) { if (i) cerr << " "; cerr << parts[i]; }
    cerr << "\n";
}
static string cordon_read_file(const string& path) {
    ifstream in(path, ios::binary);
    if (!in) { fprintf(stderr, "error: cannot read file: %s\n", path.c_str()); exit(1); }
    stringstream ss; ss << in.rdbuf(); return ss.str();
}
static bool cordon_file_exists(const string& path) { ifstream in(path, ios::binary); return in.good(); }
static string cordon_sha256(const string& input) {
    static const unsigned int K[64] = {
        0x428a2f98, 0x71374491, 0xb5c0fbcf, 0xe9b5dba5, 0x3956c25b, 0x59f111f1, 0x923f82a4, 0xab1c5ed5,
        0xd807aa98, 0x12835b01, 0x243185be, 0x550c7dc3, 0x72be5d74, 0x80deb1fe, 0x9bdc06a7, 0xc19bf174,
        0xe49b69c1, 0xefbe4786, 0x0fc19dc6, 0x240ca1cc, 0x2de92c6f, 0x4a7484aa, 0x5cb0a9dc, 0x76f988da,
        0x983e5152, 0xa831c66d, 0xb00327c8, 0xbf597fc7, 0xc6e00bf3, 0xd5a79147, 0x06ca6351, 0x14292967,
        0x27b70a85, 0x2e1b2138, 0x4d2c6dfc, 0x53380d13, 0x650a7354, 0x766a0abb, 0x81c2c92e, 0x92722c85,
        0xa2bfe8a1, 0xa81a664b, 0xc24b8b70, 0xc76c51a3, 0xd192e819, 0xd6990624, 0xf40e3585, 0x106aa070,
        0x19a4c116, 0x1e376c08, 0x2748774c, 0x34b0bcb5, 0x391c0cb3, 0x4ed8aa4a, 0x5b9cca4f, 0x682e6ff3,
        0x748f82ee, 0x78a5636f, 0x84c87814, 0x8cc70208, 0x90befffa, 0xa4506ceb, 0xbef9a3f7, 0xc67178f2};
    auto rotr = [](unsigned int x, int n) { return (x >> n) | (x << (32 - n)); };
    vector<unsigned char> msg(input.begin(), input.end());
    unsigned long long bitlen = (unsigned long long)msg.size() * 8;
    msg.push_back(0x80);
    while (msg.size() % 64 != 56) msg.push_back(0);
    for (int i = 7; i >= 0; i--) msg.push_back((unsigned char)(bitlen >> (i * 8)));
    unsigned int h[8] = {0x6a09e667, 0xbb67ae85, 0x3c6ef372, 0xa54ff53a, 0x510e527f, 0x9b05688c, 0x1f83d9ab, 0x5be0cd19};
    for (size_t chunk = 0; chunk < msg.size(); chunk += 64) {
        unsigned int w[64];
        for (int i = 0; i < 16; i++)
            w[i] = ((unsigned int)msg[chunk + i * 4] << 24) | ((unsigned int)msg[chunk + i * 4 + 1] << 16) | ((unsigned int)msg[chunk + i * 4 + 2] << 8) | (unsigned int)msg[chunk + i * 4 + 3];
        for (int i = 16; i < 64; i++) {
            unsigned int s0 = rotr(w[i - 15], 7) ^ rotr(w[i - 15], 18) ^ (w[i - 15] >> 3);
            unsigned int s1 = rotr(w[i - 2], 17) ^ rotr(w[i - 2], 19) ^ (w[i - 2] >> 10);
            w[i] = w[i - 16] + s0 + w[i - 7] + s1;
        }
        unsigned int a = h[0], b = h[1], c = h[2], d = h[3], e = h[4], f = h[5], g = h[6], hh = h[7];
        for (int i = 0; i < 64; i++) {
            unsigned int S1 = rotr(e, 6) ^ rotr(e, 11) ^ rotr(e, 25);
            unsigned int ch = (e & f) ^ ((~e) & g);
            unsigned int t1 = hh + S1 + ch + K[i] + w[i];
            unsigned int S0 = rotr(a, 2) ^ rotr(a, 13) ^ rotr(a, 22);
            unsigned int mj = (a & b) ^ (a & c) ^ (b & c);
            unsigned int t2 = S0 + mj;
            hh = g; g = f; f = e; e = d + t1; d = c; c = b; b = a; a = t1 + t2;
        }
        h[0] += a; h[1] += b; h[2] += c; h[3] += d; h[4] += e; h[5] += f; h[6] += g; h[7] += hh;
    }
    const char* hexd = "0123456789abcdef";
    string out;
    for (int i = 0; i < 8; i++)
        for (int s = 28; s >= 0; s -= 4)
            out += hexd[(h[i] >> s) & 0xf];
    return out;
}
static bool cordon_write_file(const string& path, const string& content) {
    ofstream out(path, ios::binary);
    if (!out) return false;
    out << content; return true;
}
static long long cordon_to_i64(const string& s) { try { return stoll(s); } catch (...) { return 0; } }
static double cordon_to_f64(const string& s) { try { return stod(s); } catch (...) { return 0.0; } }
static string cordon_substring(const string& s, long long start, long long len) {
    if (start < 0) start = 0;
    if (start >= (long long)s.size()) return "";
    return s.substr((size_t)start, (size_t)max<long long>(0, len));
}
static string cordon_chr(long long code) { return string(1, (char)code); }
static string cordon_join(const vector<string>& parts, const string& sep) {
    string out;
    for (size_t i = 0; i < parts.size(); i++) { if (i) out += sep; out += parts[i]; }
    return out;
}
static long long cordon_abs(long long v) { return llabs(v); }
static double cordon_abs(double v) { return fabs(v); }
static long long cordon_now_ms() { return (long long)chrono::duration_cast<chrono::milliseconds>(chrono::steady_clock::now().time_since_epoch()).count(); }
static long long cordon_f64_bits(double v) { long long b; memcpy(&b, &v, 8); return b; }
static double cordon_bits_f64(long long b) { double v; memcpy(&v, &b, 8); return v; }
static long long cordon_f64_byte(double v, long long k) { unsigned char b[8]; memcpy(b, &v, 8); return (long long)b[k & 7]; }
static double cordon_bytes_f64(long long a, long long b, long long c, long long d, long long e, long long f, long long g, long long h) { unsigned char bs[8] = {(unsigned char)a, (unsigned char)b, (unsigned char)c, (unsigned char)d, (unsigned char)e, (unsigned char)f, (unsigned char)g, (unsigned char)h}; double v; memcpy(&v, bs, 8); return v; }
static vector<double> cordon_par_matmul(const vector<double>& A, const vector<long long>& ash, const vector<double>& B, const vector<long long>& bsh) { long long m = ash[0], kk = ash[1], n = bsh[1]; vector<double> C((size_t)(m * n), 0.0); unsigned hw = thread::hardware_concurrency(); long long threads = hw == 0 ? 1 : (long long)hw; if (threads > m) threads = m; if (threads < 1) threads = 1; vector<thread> pool; for (long long t = 0; t < threads; t++) { long long r0 = m * t / threads, r1 = m * (t + 1) / threads; pool.emplace_back([&, r0, r1]() { for (long long i = r0; i < r1; i++) for (long long k = 0; k < kk; k++) { double aik = A[(size_t)(i * kk + k)]; for (long long j = 0; j < n; j++) C[(size_t)(i * n + j)] += aik * B[(size_t)(k * n + j)]; } }); } for (auto& th : pool) th.join(); return C; }
static vector<float> cordon_par_matmul_f32(const vector<float>& A, const vector<long long>& ash, const vector<float>& B, const vector<long long>& bsh) { long long m = ash[0], kk = ash[1], n = bsh[1]; vector<float> C((size_t)(m * n), 0.0f); unsigned hw = thread::hardware_concurrency(); long long threads = hw == 0 ? 1 : (long long)hw; if (threads > m) threads = m; if (threads < 1) threads = 1; vector<thread> pool; for (long long t = 0; t < threads; t++) { long long r0 = m * t / threads, r1 = m * (t + 1) / threads; pool.emplace_back([&, r0, r1]() { for (long long i = r0; i < r1; i++) for (long long k = 0; k < kk; k++) { float aik = A[(size_t)(i * kk + k)]; for (long long j = 0; j < n; j++) C[(size_t)(i * n + j)] += aik * B[(size_t)(k * n + j)]; } }); } for (auto& th : pool) th.join(); return C; }
static vector<double> cordon_par_elem2(const vector<double>& A, const vector<double>& B, long long op) { size_t n = A.size(); vector<double> C(n); unsigned hw = thread::hardware_concurrency(); long long threads = hw == 0 ? 1 : (long long)hw; if (threads > 16) threads = 16; vector<thread> pool; for (long long t = 0; t < threads; t++) { size_t r0 = n * (size_t)t / (size_t)threads, r1 = n * (size_t)(t + 1) / (size_t)threads; pool.emplace_back([&, r0, r1]() { for (size_t i = r0; i < r1; i++) { if (op == 1) C[i] = A[i] + B[i]; else if (op == 2) C[i] = A[i] - B[i]; else if (op == 3) C[i] = A[i] * B[i]; else C[i] = A[i] / B[i]; } }); } for (auto& th : pool) th.join(); return C; }
static vector<double> cordon_par_elem1(const vector<double>& A, long long op, double aux) { size_t n = A.size(); vector<double> C(n); unsigned hw = thread::hardware_concurrency(); long long threads = hw == 0 ? 1 : (long long)hw; if (threads > 16) threads = 16; vector<thread> pool; for (long long t = 0; t < threads; t++) { size_t r0 = n * (size_t)t / (size_t)threads, r1 = n * (size_t)(t + 1) / (size_t)threads; pool.emplace_back([&, r0, r1]() { for (size_t i = r0; i < r1; i++) { double d = A[i]; if (op == 16) C[i] = 0.0 - d; else if (op == 6) C[i] = d > 0.0 ? d : 0.0; else if (op == 7) { double e2 = pow(2.718281828459045, d * 2.0); C[i] = (e2 - 1.0) / (e2 + 1.0); } else if (op == 8) C[i] = 1.0 / (1.0 + pow(2.718281828459045, 0.0 - d)); else if (op == 9) C[i] = pow(2.718281828459045, d); else if (op == 10) C[i] = log(d); else C[i] = pow(d, aux); } }); } for (auto& th : pool) th.join(); return C; }
struct TNode;
struct SGD;
struct AdamW;
struct Quant;
struct Tok;
struct HItem;
struct LM;
struct LMLoad;
struct PTensor;
struct PModel;
struct PkHuffTab;
struct PkBitW;
struct PkBitR;
struct PkRd;
struct MemAcct;
struct Observation;
struct Claim;
struct Evidence;
struct Verdict;
struct Knowledge;
struct Identity;
struct Authority;
struct Policy;
struct Budget;
struct Proposal;
struct Decision;
struct Action;
struct Receipt;
struct ModelArtifact;
struct Lineage;
struct MemoryScope;
struct IntelligenceRequest;
struct ECCluster;
struct TNode {
vector<double> data;
vector<long long> shape;
vector<double> grad;
long long op;
long long a;
long long b;
long long c;
double aux;
bool req;
vector<long long> shape2;
};
struct SGD {
vector<long long> params;
double lr;
double momentum;
double wd;
vector<vector<double>> vel;
};
struct AdamW {
vector<long long> params;
double lr;
double wd;
long long steps;
vector<vector<double>> m;
vector<vector<double>> v;
};
struct Quant {
vector<double> data;
double scale;
vector<long long> shape;
};
struct Tok {
vector<long long> ma;
vector<long long> mb;
};
struct HItem {
long long rank;
long long pos;
};
struct LM {
long long vocab;
long long layers;
long long width;
long long heads;
long long seq;
long long tied;
long long experts;
long long topk;
long long rope;
vector<long long> params;
vector<string> names;
Tok tok;
};
struct LMLoad {
LM lm;
long long step;
vector<vector<double>> m;
vector<vector<double>> v;
};
struct PTensor {
string name;
long long rows;
long long cols;
long long bits;
double scale;
long long gsize;
long long huff;
long long vq;
long long vqk;
string payload;
bool resident;
};
struct PModel {
long long vocab;
long long layers;
long long width;
long long heads;
long long seq;
long long tied;
long long bits;
Tok tok;
vector<PTensor> tensors;
string chunkdir;
vector<string> chunkfile;
vector<string> digest;
long long capacity;
long long cache_used;
long long cache_high;
long long tick;
vector<long long> last_used;
vector<bool> pinned;
long long hits;
long long misses;
long long evictions;
long long rejected;
long long loads;
};
struct PkHuffTab {
vector<long long> count;
vector<long long> first;
vector<long long> offset;
vector<long long> sorted;
};
struct PkBitW {
vector<string> parts;
string cur;
long long acc;
long long nbits;
};
struct PkBitR {
string data;
long long pos;
long long bit;
};
struct PkRd {
string data;
long long pos;
};
struct MemAcct {
vector<string> pool_names;
vector<long long> budgets;
vector<long long> used;
vector<long long> high;
long long rejected;
};
struct Observation {
string id;
string source;
string content;
long long observed_ms;
};
struct Claim {
string id;
string subject;
string predicate;
string object;
string proposer;
long long confidence_milli;
};
struct Evidence {
string id;
string claim_id;
string kind;
string content;
string content_sha;
};
struct Verdict {
string claim_id;
string kind;
string reason;
string artifact_sha;
string evaluator;
};
struct Knowledge {
string id;
string subject;
string predicate;
string object;
string status;
long long confidence_milli;
string owner;
string visibility;
long long revision;
string prov_hash;
};
struct Identity {
string name;
string kind;
};
struct Authority {
string name;
long long level;
long long expires_ms;
};
struct Policy {
long long knowledge_min_level;
long long action_min_level;
long long policy_change_min_level;
long long decision_ttl_ms;
};
struct Budget {
long long total;
long long spent;
};
struct Proposal {
string id;
string kind;
string claim_id;
string action_id;
string proposer;
long long uncertainty_milli;
};
struct Decision {
string id;
string proposal_id;
string action_id;
bool approved;
string by;
string reason;
long long expires_ms;
string mac;
};
struct Action {
string id;
string kind;
string payload;
long long cost;
string requester;
};
struct Receipt {
string id;
string action_id;
string decision_id;
string status;
string result_sha;
};
struct ModelArtifact {
string path;
string sha;
string data_sha;
string protocol;
string evaluator;
};
struct Lineage {
string artifact_sha;
string parent_sha;
string prov_sha;
};
struct MemoryScope {
string owner;
string store_path;
string visibility;
};
struct IntelligenceRequest {
string id;
string from_child;
string subject;
string predicate;
};
struct ECCluster {
vector<double> cent;
vector<long long> assign;
long long rounds;
long long changed_last;
double movement_last;
double inertia;
double entropy_bits;
long long live;
};
static vector<TNode> TAPE = vector<TNode>{};
static long long RNG_STATE = 12345;
static double RNG_SPARE = 0.0;
static long long RNG_HAS = 0;
static vector<long long> PROFILE_OPS = vector<long long>{};
static long long LM_AUX = (0 - 1);
static vector<long long> LM_USAGE = vector<long long>{};
static long long LM_TOPK = 0;
static long long LM_KV_MODE = 0;
void t_fail(string msg);
long long numel(const vector<long long>& shape);
vector<double> zeros_arr(long long n);
vector<double> full_arr(long long n, double v);
vector<long long> strides_of(const vector<long long>& shape);
vector<long long> multi_of(long long idx, const vector<long long>& shape);
long long flat_of(const vector<long long>& multi, const vector<long long>& shape);
long long map_index(const vector<long long>& out_multi, const vector<long long>& in_shape);
vector<long long> broadcast_shapes(const vector<long long>& sa, const vector<long long>& sb);
vector<double> broadcast_to(const vector<double>& data, const vector<long long>& shape, const vector<long long>& target);
vector<double> unbroadcast(const vector<double>& g, const vector<long long>& gshape, const vector<long long>& target);
long long new_node(const vector<double>& data, const vector<long long>& shape, long long op, long long a, long long b, double aux, bool req);
long long trng_state();
void trng_set(long long s);
long long t_from(const vector<double>& data, const vector<long long>& shape, bool req);
long long t_zeros(const vector<long long>& shape, bool req);
long long t_full(const vector<long long>& shape, double v, bool req);
long long tparam(const vector<double>& data, const vector<long long>& shape);
void tape_reset();
long long tape_mark();
void tape_rewind(long long mark);
vector<double> tdata_flat(long long t);
vector<double> tgrad(long long t);
double titem(long long t);
void tset_data(long long t, const vector<double>& data);
void tzero_grad();
long long tensor(const vector<vector<double>>& data);
vector<long long> shape(long long t);
vector<vector<double>> tdata(long long t);
long long binop(long long a, long long b, long long op);
long long tadd(long long a, long long b);
long long tsub(long long a, long long b);
long long tmul(long long a, long long b);
long long tdiv(long long a, long long b);
long long unop(long long a, long long op, double aux);
double exp2(double x);
long long tneg(long long a);
long long relu(long long a);
long long ttanh(long long a);
long long tsigmoid(long long a);
long long texp(long long a);
long long tlog(long long a);
long long tpow(long long a, double e);
vector<double> matmul_arr(const vector<double>& x, const vector<long long>& xs, const vector<double>& y, const vector<long long>& ys);
vector<double> transpose_arr(const vector<double>& data, const vector<long long>& s);
long long matmul(long long a, long long b);
long long tsum(long long a);
long long tmean(long long a);
long long ttranspose(long long a);
long long treshape(long long a, const vector<long long>& new_shape);
void acc_grad(long long t, const vector<double>& delta);
void topo_visit(long long t, vector<bool>& visited, vector<long long>& order);
vector<double> neg_arr(const vector<double>& x);
void tbackward(long long loss);
vector<long long> swapped_shape(const vector<long long>& s);
void tseed(long long seed);
double rand_uniform();
double randn();
long long trandn(const vector<long long>& shape, double scale, bool req);
SGD sgd_new(const vector<long long>& params, double lr, double momentum, double wd);
void sgd_step(SGD& o);
AdamW adamw_new(const vector<long long>& params, double lr, double wd);
void adamw_step(AdamW& o);
long long tsum_axis1(long long a);
long long tmax_axis1(long long a);
long long tslice_cols(long long a, long long start, long long width);
long long tconcat_cols(long long a, long long b);
long long tgather_rows(long long a, const vector<long long>& idx);
long long tscatter_add(long long base, const vector<long long>& idx, long long rows);
long long tfused_linear_relu(long long x, long long w, long long bias);
double tround(double x);
Quant tquant_int8(long long t);
long long tdequant(const Quant& q);
void tprofile_report();
vector<string> str_split(string s, long long code);
vector<string> str_words(string s);
string join_f64(const vector<double>& vals);
string join_i64(const vector<long long>& vals);
long long tok_vocab(const Tok& tok);
vector<long long> tok_bytes(string text);
vector<long long> tok_apply(const vector<long long>& ids, long long a, long long b, long long newid);
Tok tok_train_scan(string text, long long merges_wanted);
Tok tok_train(string text, long long merges_wanted);
vector<long long> tok_encode(const Tok& tok, string text);
bool h_less(const HItem& x, const HItem& y);
void heap_push(vector<HItem>& h, const HItem& it);
HItem heap_pop(vector<HItem>& h);
vector<long long> prank_build(const Tok& tok);
long long prank_get(const vector<long long>& tab, long long a, long long b);
vector<long long> tok_encode_fast(const Tok& tok, string text);
void tok_expand(const Tok& tok, long long id, vector<long long>& out);
string tok_decode(const Tok& tok, const vector<long long>& ids);
long long lm_add_param(LM& lm, string name, const vector<long long>& shape, double scale, long long kind);
long long lm_get(const LM& lm, string name);
vector<long long> shape2d(long long r, long long c);
vector<long long> shape1d(long long n);
LM lm_init(long long vocab, long long layers, long long width, long long heads, long long seq, const Tok& tok, long long tied, long long experts, long long topk, long long rope);
long long tconst(double v);
long long lm_ln(const LM& lm, long long x, string gname, string bname);
long long lm_softmax_rows(long long z);
long long lm_mask(long long t);
long long lm_rope(long long x, long long t, long long hd);
long long lm_mlp(const LM& lm, long long h, string p, long long t, long long li);
long long lm_forward(const LM& lm, const vector<long long>& ids);
long long lm_loss(const LM& lm, const vector<long long>& window);
double lm_window_value(const LM& lm, const vector<long long>& window);
double lm_eval_windows(const LM& lm, const vector<long long>& ids, long long windows);
void lm_save(const LM& lm, string path, long long step, const AdamW& opt);
bool lm_starts_with(string s, string prefix);
long long cfg_val(string line, string key);
void lm_bad_ckpt(string path, string why);
void lm_validate_config(string path, long long vocab, long long layers, long long width, long long heads, long long seq);
long long lm_shape_product(string path, string name, const vector<long long>& dims);
LMLoad lm_load(string path);
vector<double> lm_row(long long t, long long r);
long long lm_sample(const vector<double>& logits_row, double temp);
long long lm_sample_topk(const vector<double>& logits_row, double temp, long long topk);
vector<long long> lm_generate(const LM& lm, const vector<long long>& prompt, long long n, double temp);
double lm_eval_ckpt(string ckpt_path, string data_path);
double lm_eval_ckpt_w(string ckpt_path, string data_path, long long windows);
string flag_val(const vector<string>& a, string name);
long long q4_of(double v, double scale);
void lm_save2(const LM& lm, string path, long long step, const AdamW& opt, long long mode);
LMLoad lm_load_bin(string path);
LMLoad lm_load_any(string path);
vector<double> lm_step_cached(const LM& lm, vector<vector<double>>& kc, vector<vector<double>>& vc, long long token, long long pos);
vector<long long> lm_generate_cached(const LM& lm, const vector<long long>& prompt, long long n, double temp);
long long kvq_round(double v);
void kvq_push_row(vector<long long>& store, vector<double>& scales, const vector<double>& row, long long d, long long mode);
vector<double> kvq_unpack(const vector<long long>& store, const vector<double>& scales, long long tcount, long long d, long long mode);
vector<double> lm_step_cached_q(const LM& lm, vector<vector<long long>>& kq, vector<vector<long long>>& vq, vector<vector<double>>& ksc, vector<vector<double>>& vsc, long long token, long long pos, long long mode);
vector<long long> lm_generate_cached_q(const LM& lm, const vector<long long>& prompt, long long n, double temp, long long mode);
void lm_run_infer(const vector<string>& a);
void pk_die(string why);
bool pk_bits_ok(long long bits);
long long pk_expected_len(long long n, long long bits);
string pk_chunk_digest(const PTensor& pt);
long long pk_round(double v);
long long pk_max_level(long long bits);
double pk_clip_abs(const vector<double>& data);
PTensor pk_quantise(const vector<double>& data, long long bits);
PTensor pk_quantise_sm(const vector<double>& data, long long bits, long long smode);
vector<double> pk_sort_abs64(const vector<double>& data);
double pk_clip_scale(const vector<double>& data, long long bits);
PTensor pk_quantise_mode(const vector<double>& data, long long bits, long long mode);
PTensor pk_pack_with_scale(const vector<double>& data, long long bits, double scale);
PTensor pk_quantise_grp(const vector<double>& data, long long bits, long long gsize, double gclip, long long gmean);
long long pk_weights_bytes(const PTensor& pt);
double pk_elem_step(const PTensor& pt, long long idx);
double pk_at(const PTensor& pt, long long idx);
vector<double> pk_row(const PTensor& pt, long long r);
long long pk_find(const PModel& pm, string name);
long long pk_payload_len(const PTensor& pt);
PTensor pk_read_chunk(string path, string want_digest);
bool pk_ensure(PModel& pm, long long idx);
void pk_pin(PModel& pm, string name);
vector<double> pk_matmul(PModel& pm, const vector<double>& a, long long n, string name);
vector<double> pk_add_bias(PModel& pm, const vector<double>& a, long long n, long long d, string name);
vector<double> pk_add(const vector<double>& a, const vector<double>& b);
vector<double> pk_ln(PModel& pm, const vector<double>& x, long long t, long long d, string gname, string bname);
vector<double> pk_softmax_row(const vector<double>& vals, long long start, long long n);
vector<double> pk_forward(PModel& pm, const vector<long long>& ids);
double pk_window_loss(PModel& pm, const vector<long long>& window);
double pk_eval_windows(PModel& pm, const vector<long long>& ids, long long windows);
long long pk_argmax(const vector<double>& vals, long long start, long long n);
vector<long long> pk_generate(PModel& pm, const vector<long long>& prompt, long long n, double temp);
long long pk_pow2(long long n);
void pk_msort(vector<long long>& s, vector<long long>& f, long long lo, long long hi);
vector<long long> pk_huff_lengths(const vector<long long>& freq, long long alpha);
vector<long long> pk_huff_codes(const vector<long long>& lens, long long alpha);
PkHuffTab pk_huff_tab(const vector<long long>& lens, long long alpha);
void pk_bw_put(PkBitW& w, long long code, long long ln);
string pk_bw_done(PkBitW& w);
long long pk_br_bit(PkBitR& r);
long long pk_tab_decode(PkBitR& r, const PkHuffTab& t);
long long pk_rd_byte(PkRd& r);
long long pk_rd_varint(PkRd& r);
string pk_varint_str(long long v);
long long pk_symbol(const PTensor& pt, long long j);
PTensor pk_huff_encode(const PTensor& pt);
string pk_huff_decode(string region, long long bits, long long n);
long long pk_huff_table_bytes(const PTensor& pt);
PModel pk_from_lm(const LM& lm, long long bits);
PModel pk_from_lm_grp(const LM& lm, long long bits, long long gsize, double gclip, long long gmean);
PModel pk_from_lm_mode(const LM& lm, long long bits, long long mode);
PModel pk_from_lm_sm(const LM& lm, long long bits, long long smode);
bool pk_save(const PModel& pm, string path);
long long pk_find_marker(string body, string marker);
PModel pk_parse_header(string hdr, string payload_region);
PModel pk_load(string path);
long long pk_total_params(const PModel& pm);
long long pk_total_payload(const PModel& pm);
MemAcct mem_contract_1gb();
long long mem_pool(const MemAcct& m, string name);
bool mem_charge(MemAcct& m, string name, long long bytes);
void mem_release(MemAcct& m, string name, long long bytes);
long long mem_total_used(const MemAcct& m);
string mem_report(const MemAcct& m);
long long mem_peak_rss_kb();
vector<string> splitc(string s, long long code);
vector<string> words_of(string s);
string field_of(string line, string key);
long long vd_round(double v);
long long vd_bits_for(long long k);
long long vd_pow2(long long e);
void vd_msort(vector<long long>& s, vector<long long>& f, long long lo, long long hi);
vector<long long> vd_huff_lengths(const vector<long long>& freq, long long alpha);
vector<long long> vd_huff_lengths_safe(const vector<long long>& freq, long long alpha);
double vd_entropy(const vector<long long>& freq, long long total);
long long vd_huff_bits(const vector<long long>& freq, const vector<long long>& lens);
bool vd_kraft_ok(const vector<long long>& lens);
vector<double> ec_ratecost(const vector<long long>& counts, long long nblocks, long long nclust, double lambda);
ECCluster ec_cluster(const vector<double>& w, long long blksz, long long nclust, long long maxrounds, double lambda);
vector<double> vd_reconstruct(const vector<double>& cent, const vector<long long>& assign, long long blksz, long long nblocks);
void vd_apply_flat(const LM& lm, const vector<vector<double>>& orig, const vector<double>& w2);
void vd_restore(const LM& lm, const vector<vector<double>>& orig);
vector<double> vd_quant_i8(const vector<double>& cent, vector<long long>& qout);
vector<long long> vd_stage_bytes(const vector<long long>& assign, long long nclust, const vector<long long>& q, string tag);
long long ec_argmax(const vector<double>& vals, long long start, long long n);
long long ec_tf_matches(const LM& lm, const vector<long long>& ids, const vector<long long>& ref_arg, long long nprefix, long long plen);
vector<long long> ec_tf_ref(const LM& lm, const vector<long long>& ids, long long nprefix, long long plen);
void cordon_main();
void t_fail(string msg)
{
cordon_eprint(("tensor error: " + msg));
exit((int)(1));
}
long long numel(const vector<long long>& shape)
{
long long n = 1;
long long i = 0;
while ((i < ((long long)(shape).size())))
{
n = (n * (shape)[i]);
i = (i + 1);
}
return n;
}
vector<double> zeros_arr(long long n)
{
vector<double> out = vector<double>{};
long long i = 0;
while ((i < n))
{
(out).push_back(0.0);
i = (i + 1);
}
return out;
}
vector<double> full_arr(long long n, double v)
{
vector<double> out = vector<double>{};
long long i = 0;
while ((i < n))
{
(out).push_back(v);
i = (i + 1);
}
return out;
}
vector<long long> strides_of(const vector<long long>& shape)
{
vector<long long> st = vector<long long>{};
long long acc = 1;
long long i = (((long long)(shape).size()) - 1);
while ((i >= 0))
{
(st).push_back(0);
i = (i - 1);
}
i = (((long long)(shape).size()) - 1);
while ((i >= 0))
{
(st)[i] = acc;
acc = (acc * (shape)[i]);
i = (i - 1);
}
return st;
}
vector<long long> multi_of(long long idx, const vector<long long>& shape)
{
vector<long long> st = strides_of(shape);
vector<long long> multi = vector<long long>{};
long long i = 0;
long long rem = idx;
while ((i < ((long long)(shape).size())))
{
long long coord = (rem / (st)[i]);
(multi).push_back(coord);
rem = (rem - (coord * (st)[i]));
i = (i + 1);
}
return multi;
}
long long flat_of(const vector<long long>& multi, const vector<long long>& shape)
{
vector<long long> st = strides_of(shape);
long long acc = 0;
long long i = 0;
while ((i < ((long long)(shape).size())))
{
acc = (acc + ((multi)[i] * (st)[i]));
i = (i + 1);
}
return acc;
}
long long map_index(const vector<long long>& out_multi, const vector<long long>& in_shape)
{
long long offset = (((long long)(out_multi).size()) - ((long long)(in_shape).size()));
vector<long long> multi = vector<long long>{};
long long i = 0;
while ((i < ((long long)(in_shape).size())))
{
long long coord = (out_multi)[(offset + i)];
if (((in_shape)[i] == 1))
{
coord = 0;
}
(multi).push_back(coord);
i = (i + 1);
}
return flat_of(multi, in_shape);
}
vector<long long> broadcast_shapes(const vector<long long>& sa, const vector<long long>& sb)
{
vector<long long> out = vector<long long>{};
long long na = ((long long)(sa).size());
long long nb = ((long long)(sb).size());
long long n = na;
if ((nb > n))
{
n = nb;
}
long long i = 0;
while ((i < n))
{
long long da = 1;
long long db = 1;
if ((i < na))
{
da = (sa)[((na - 1) - i)];
}
if ((i < nb))
{
db = (sb)[((nb - 1) - i)];
}
long long d = da;
if ((db > d))
{
d = db;
}
if ((((da != db) && (da != 1)) && (db != 1)))
{
t_fail("shapes cannot broadcast");
}
(out).push_back(0);
i = (i + 1);
}
i = 0;
while ((i < n))
{
long long da2 = 1;
long long db2 = 1;
if ((i < na))
{
da2 = (sa)[((na - 1) - i)];
}
if ((i < nb))
{
db2 = (sb)[((nb - 1) - i)];
}
long long d2 = da2;
if ((db2 > d2))
{
d2 = db2;
}
(out)[((n - 1) - i)] = d2;
i = (i + 1);
}
return out;
}
vector<double> broadcast_to(const vector<double>& data, const vector<long long>& shape, const vector<long long>& target)
{
if ((((long long)(shape).size()) == ((long long)(target).size())))
{
bool same = true;
long long k = 0;
while ((k < ((long long)(shape).size())))
{
if (((shape)[k] != (target)[k]))
{
same = false;
}
k = (k + 1);
}
if (same)
{
return data;
}
}
vector<double> out = vector<double>{};
long long total = numel(target);
long long i = 0;
while ((i < total))
{
vector<long long> multi = multi_of(i, target);
long long src = map_index(multi, shape);
(out).push_back((data)[src]);
i = (i + 1);
}
return out;
}
vector<double> unbroadcast(const vector<double>& g, const vector<long long>& gshape, const vector<long long>& target)
{
vector<double> out = zeros_arr(numel(target));
long long total = numel(gshape);
long long i = 0;
while ((i < total))
{
vector<long long> multi = multi_of(i, gshape);
long long dst = map_index(multi, target);
(out)[dst] = ((out)[dst] + (g)[i]);
i = (i + 1);
}
return out;
}
long long new_node(const vector<double>& data, const vector<long long>& shape, long long op, long long a, long long b, double aux, bool req)
{
TNode node = TNode{.data = data, .shape = shape, .grad = zeros_arr(((long long)(data).size())), .op = op, .a = a, .b = b, .c = (0 - 1), .aux = aux, .req = req, .shape2 = vector<long long>{}};
(TAPE).push_back(node);
if ((((long long)(PROFILE_OPS).size()) == 0))
{
long long z = 0;
while ((z < 32))
{
(PROFILE_OPS).push_back(0);
z = (z + 1);
}
}
if (((op >= 0) && (op < 32)))
{
(PROFILE_OPS)[op] = ((PROFILE_OPS)[op] + 1);
}
return (((long long)(TAPE).size()) - 1);
}
long long trng_state()
{
return RNG_STATE;
}
void trng_set(long long s)
{
RNG_STATE = s;
RNG_HAS = 0;
}
long long t_from(const vector<double>& data, const vector<long long>& shape, bool req)
{
if ((((long long)(data).size()) != numel(shape)))
{
t_fail("data length does not match shape");
}
return new_node(data, shape, 0, (0 - 1), (0 - 1), 0.0, req);
}
long long t_zeros(const vector<long long>& shape, bool req)
{
return t_from(zeros_arr(numel(shape)), shape, req);
}
long long t_full(const vector<long long>& shape, double v, bool req)
{
return t_from(full_arr(numel(shape), v), shape, req);
}
long long tparam(const vector<double>& data, const vector<long long>& shape)
{
return t_from(data, shape, true);
}
void tape_reset()
{
(TAPE).resize((size_t)(0));
}
long long tape_mark()
{
return ((long long)(TAPE).size());
}
void tape_rewind(long long mark)
{
(TAPE).resize((size_t)(mark));
}
vector<double> tdata_flat(long long t)
{
return ((TAPE)[t]).data;
}
vector<double> tgrad(long long t)
{
return ((TAPE)[t]).grad;
}
double titem(long long t)
{
return (((TAPE)[t]).data)[0];
}
void tset_data(long long t, const vector<double>& data)
{
if ((((long long)(data).size()) != ((long long)(((TAPE)[t]).data).size())))
{
t_fail("tset_data: size mismatch");
}
((TAPE)[t]).data = data;
}
void tzero_grad()
{
long long i = 0;
while ((i < ((long long)(TAPE).size())))
{
((TAPE)[i]).grad = zeros_arr(((long long)(((TAPE)[i]).data).size()));
i = (i + 1);
}
}
long long tensor(const vector<vector<double>>& data)
{
long long rows = ((long long)(data).size());
long long cols = 0;
if ((rows > 0))
{
cols = ((long long)((data)[0]).size());
}
vector<double> flat = vector<double>{};
long long i = 0;
while ((i < rows))
{
if ((((long long)((data)[i]).size()) != cols))
{
t_fail("tensor: ragged nested array");
}
long long j = 0;
while ((j < cols))
{
(flat).push_back(((data)[i])[j]);
j = (j + 1);
}
i = (i + 1);
}
vector<long long> shape = vector<long long>{};
(shape).push_back(rows);
(shape).push_back(cols);
return t_from(flat, shape, false);
}
vector<long long> shape(long long t)
{
return ((TAPE)[t]).shape;
}
vector<vector<double>> tdata(long long t)
{
vector<long long> s = ((TAPE)[t]).shape;
vector<double> d = ((TAPE)[t]).data;
vector<vector<double>> out = vector<vector<double>>{};
if ((((long long)(s).size()) == 1))
{
(out).push_back(d);
return out;
}
if ((((long long)(s).size()) == 2))
{
long long i = 0;
while ((i < (s)[0]))
{
vector<double> row = vector<double>{};
long long j = 0;
while ((j < (s)[1]))
{
(row).push_back((d)[((i * (s)[1]) + j)]);
j = (j + 1);
}
(out).push_back(row);
i = (i + 1);
}
return out;
}
if ((((long long)(s).size()) == 0))
{
vector<double> single = vector<double>{};
(single).push_back((d)[0]);
(out).push_back(single);
return out;
}
t_fail("tdata: only ranks 0-2 are supported");
return out;
}
long long binop(long long a, long long b, long long op)
{
vector<long long> sa = ((TAPE)[a]).shape;
vector<long long> sb = ((TAPE)[b]).shape;
vector<long long> out_shape = broadcast_shapes(sa, sb);
vector<double> da = broadcast_to(((TAPE)[a]).data, sa, out_shape);
vector<double> db = broadcast_to(((TAPE)[b]).data, sb, out_shape);
if ((((long long)(da).size()) >= 65536))
{
vector<double> pout = cordon_par_elem2(da, db, op);
bool req2 = (((TAPE)[a]).req || ((TAPE)[b]).req);
return new_node(pout, out_shape, op, a, b, 0.0, req2);
}
vector<double> out = vector<double>{};
long long i = 0;
while ((i < ((long long)(da).size())))
{
if ((op == 1))
{
(out).push_back(((da)[i] + (db)[i]));
}
if ((op == 2))
{
(out).push_back(((da)[i] - (db)[i]));
}
if ((op == 3))
{
(out).push_back(((da)[i] * (db)[i]));
}
if ((op == 4))
{
(out).push_back(((da)[i] / (db)[i]));
}
i = (i + 1);
}
bool req = (((TAPE)[a]).req || ((TAPE)[b]).req);
return new_node(out, out_shape, op, a, b, 0.0, req);
}
long long tadd(long long a, long long b)
{
return binop(a, b, 1);
}
long long tsub(long long a, long long b)
{
return binop(a, b, 2);
}
long long tmul(long long a, long long b)
{
return binop(a, b, 3);
}
long long tdiv(long long a, long long b)
{
return binop(a, b, 4);
}
long long unop(long long a, long long op, double aux)
{
vector<double> d = ((TAPE)[a]).data;
if ((((long long)(d).size()) >= 65536))
{
vector<double> pout = cordon_par_elem1(d, op, aux);
return new_node(pout, ((TAPE)[a]).shape, op, a, (0 - 1), aux, ((TAPE)[a]).req);
}
vector<double> out = vector<double>{};
long long i = 0;
while ((i < ((long long)(d).size())))
{
if ((op == 16))
{
(out).push_back((0.0 - (d)[i]));
}
if ((op == 6))
{
if (((d)[i] > 0.0))
{
(out).push_back((d)[i]);
}
else
{
(out).push_back(0.0);
}
}
if ((op == 7))
{
double e2 = exp2(((d)[i] * 2.0));
(out).push_back(((e2 - 1.0) / (e2 + 1.0)));
}
if ((op == 8))
{
(out).push_back((1.0 / (1.0 + exp2((0.0 - (d)[i])))));
}
if ((op == 9))
{
(out).push_back(exp2((d)[i]));
}
if ((op == 10))
{
(out).push_back(std::log((double)((d)[i])));
}
if ((op == 11))
{
(out).push_back(std::pow((double)((d)[i]), (double)(aux)));
}
i = (i + 1);
}
return new_node(out, ((TAPE)[a]).shape, op, a, (0 - 1), aux, ((TAPE)[a]).req);
}
double exp2(double x)
{
return std::pow((double)(2.718281828459045), (double)(x));
}
long long tneg(long long a)
{
return unop(a, 16, 0.0);
}
long long relu(long long a)
{
return unop(a, 6, 0.0);
}
long long ttanh(long long a)
{
return unop(a, 7, 0.0);
}
long long tsigmoid(long long a)
{
return unop(a, 8, 0.0);
}
long long texp(long long a)
{
return unop(a, 9, 0.0);
}
long long tlog(long long a)
{
return unop(a, 10, 0.0);
}
long long tpow(long long a, double e)
{
return unop(a, 11, e);
}
vector<double> matmul_arr(const vector<double>& x, const vector<long long>& xs, const vector<double>& y, const vector<long long>& ys)
{
if (((((long long)(xs).size()) != 2) || (((long long)(ys).size()) != 2)))
{
t_fail("matmul: 2-D only");
}
if (((xs)[1] != (ys)[0]))
{
t_fail("matmul: inner dimensions do not match");
}
if (((((xs)[0] * (ys)[1]) * (xs)[1]) >= 262144))
{
return cordon_par_matmul(x, xs, y, ys);
}
vector<double> out = vector<double>{};
long long i = 0;
while ((i < (xs)[0]))
{
long long j = 0;
while ((j < (ys)[1]))
{
double acc = 0.0;
long long k = 0;
while ((k < (xs)[1]))
{
acc = (acc + ((x)[((i * (xs)[1]) + k)] * (y)[((k * (ys)[1]) + j)]));
k = (k + 1);
}
(out).push_back(acc);
j = (j + 1);
}
i = (i + 1);
}
return out;
}
vector<double> transpose_arr(const vector<double>& data, const vector<long long>& s)
{
vector<double> out = vector<double>{};
long long j = 0;
while ((j < (s)[1]))
{
long long i = 0;
while ((i < (s)[0]))
{
(out).push_back((data)[((i * (s)[1]) + j)]);
i = (i + 1);
}
j = (j + 1);
}
return out;
}
long long matmul(long long a, long long b)
{
vector<long long> sa = ((TAPE)[a]).shape;
vector<long long> sb = ((TAPE)[b]).shape;
vector<double> out = matmul_arr(((TAPE)[a]).data, sa, ((TAPE)[b]).data, sb);
vector<long long> out_shape = vector<long long>{};
(out_shape).push_back((sa)[0]);
(out_shape).push_back((sb)[1]);
bool req = (((TAPE)[a]).req || ((TAPE)[b]).req);
return new_node(out, out_shape, 5, a, b, 0.0, req);
}
long long tsum(long long a)
{
vector<double> d = ((TAPE)[a]).data;
double acc = 0.0;
long long i = 0;
while ((i < ((long long)(d).size())))
{
acc = (acc + (d)[i]);
i = (i + 1);
}
vector<double> out = vector<double>{};
(out).push_back(acc);
vector<long long> s = vector<long long>{};
(s).push_back(1);
return new_node(out, s, 12, a, (0 - 1), 0.0, ((TAPE)[a]).req);
}
long long tmean(long long a)
{
vector<double> d = ((TAPE)[a]).data;
double acc = 0.0;
long long i = 0;
while ((i < ((long long)(d).size())))
{
acc = (acc + (d)[i]);
i = (i + 1);
}
vector<double> out = vector<double>{};
(out).push_back((acc / (((long long)(d).size()) * 1.0)));
vector<long long> s = vector<long long>{};
(s).push_back(1);
return new_node(out, s, 13, a, (0 - 1), 0.0, ((TAPE)[a]).req);
}
long long ttranspose(long long a)
{
vector<long long> s = ((TAPE)[a]).shape;
if ((((long long)(s).size()) != 2))
{
t_fail("transpose: 2-D only");
}
vector<double> out = transpose_arr(((TAPE)[a]).data, s);
vector<long long> out_shape = vector<long long>{};
(out_shape).push_back((s)[1]);
(out_shape).push_back((s)[0]);
return new_node(out, out_shape, 14, a, (0 - 1), 0.0, ((TAPE)[a]).req);
}
long long treshape(long long a, const vector<long long>& new_shape)
{
if ((numel(new_shape) != ((long long)(((TAPE)[a]).data).size())))
{
t_fail("reshape: element count changes");
}
long long t = new_node(((TAPE)[a]).data, new_shape, 15, a, (0 - 1), 0.0, ((TAPE)[a]).req);
((TAPE)[t]).shape2 = ((TAPE)[a]).shape;
return t;
}
void acc_grad(long long t, const vector<double>& delta)
{
vector<double> g = ((TAPE)[t]).grad;
if ((((long long)(g).size()) >= 65536))
{
((TAPE)[t]).grad = cordon_par_elem2(g, delta, 1);
return;
}
long long i = 0;
while ((i < ((long long)(g).size())))
{
(g)[i] = ((g)[i] + (delta)[i]);
i = (i + 1);
}
((TAPE)[t]).grad = g;
}
void topo_visit(long long t, vector<bool>& visited, vector<long long>& order)
{
if ((visited)[t])
{
return;
}
(visited)[t] = true;
if ((((TAPE)[t]).a >= 0))
{
topo_visit(((TAPE)[t]).a, visited, order);
}
if ((((TAPE)[t]).b >= 0))
{
topo_visit(((TAPE)[t]).b, visited, order);
}
if ((((TAPE)[t]).c >= 0))
{
topo_visit(((TAPE)[t]).c, visited, order);
}
(order).push_back(t);
}
vector<double> neg_arr(const vector<double>& x)
{
vector<double> out = vector<double>{};
long long i = 0;
while ((i < ((long long)(x).size())))
{
(out).push_back((0.0 - (x)[i]));
i = (i + 1);
}
return out;
}
void tbackward(long long loss)
{
vector<bool> visited = vector<bool>{};
long long i = 0;
while ((i < ((long long)(TAPE).size())))
{
(visited).push_back(false);
i = (i + 1);
}
vector<long long> order = vector<long long>{};
topo_visit(loss, visited, order);
((TAPE)[loss]).grad = full_arr(((long long)(((TAPE)[loss]).data).size()), 1.0);
long long oi = (((long long)(order).size()) - 1);
while ((oi >= 0))
{
long long t = (order)[oi];
long long op = ((TAPE)[t]).op;
vector<double> g = ((TAPE)[t]).grad;
long long a = ((TAPE)[t]).a;
long long b = ((TAPE)[t]).b;
if (((op == 1) && (a >= 0)))
{
acc_grad(a, unbroadcast(g, ((TAPE)[t]).shape, ((TAPE)[a]).shape));
acc_grad(b, unbroadcast(g, ((TAPE)[t]).shape, ((TAPE)[b]).shape));
}
if (((op == 2) && (a >= 0)))
{
acc_grad(a, unbroadcast(g, ((TAPE)[t]).shape, ((TAPE)[a]).shape));
acc_grad(b, unbroadcast(neg_arr(g), ((TAPE)[t]).shape, ((TAPE)[b]).shape));
}
if (((op == 3) && (a >= 0)))
{
vector<double> da_bc = broadcast_to(((TAPE)[a]).data, ((TAPE)[a]).shape, ((TAPE)[t]).shape);
vector<double> db_bc = broadcast_to(((TAPE)[b]).data, ((TAPE)[b]).shape, ((TAPE)[t]).shape);
vector<double> ga = vector<double>{};
vector<double> gb = vector<double>{};
long long k = 0;
while ((k < ((long long)(g).size())))
{
(ga).push_back(((g)[k] * (db_bc)[k]));
(gb).push_back(((g)[k] * (da_bc)[k]));
k = (k + 1);
}
acc_grad(a, unbroadcast(ga, ((TAPE)[t]).shape, ((TAPE)[a]).shape));
acc_grad(b, unbroadcast(gb, ((TAPE)[t]).shape, ((TAPE)[b]).shape));
}
if (((op == 4) && (a >= 0)))
{
vector<double> da_bc2 = broadcast_to(((TAPE)[a]).data, ((TAPE)[a]).shape, ((TAPE)[t]).shape);
vector<double> db_bc2 = broadcast_to(((TAPE)[b]).data, ((TAPE)[b]).shape, ((TAPE)[t]).shape);
vector<double> ga2 = vector<double>{};
vector<double> gb2 = vector<double>{};
long long k2 = 0;
while ((k2 < ((long long)(g).size())))
{
(ga2).push_back(((g)[k2] / (db_bc2)[k2]));
(gb2).push_back((0.0 - (((g)[k2] * (da_bc2)[k2]) / ((db_bc2)[k2] * (db_bc2)[k2]))));
k2 = (k2 + 1);
}
acc_grad(a, unbroadcast(ga2, ((TAPE)[t]).shape, ((TAPE)[a]).shape));
acc_grad(b, unbroadcast(gb2, ((TAPE)[t]).shape, ((TAPE)[b]).shape));
}
if (((op == 16) && (a >= 0)))
{
acc_grad(a, neg_arr(g));
}
if (((op == 5) && (a >= 0)))
{
vector<double> ga3 = matmul_arr(g, ((TAPE)[t]).shape, transpose_arr(((TAPE)[b]).data, ((TAPE)[b]).shape), swapped_shape(((TAPE)[b]).shape));
vector<double> gb3 = matmul_arr(transpose_arr(((TAPE)[a]).data, ((TAPE)[a]).shape), swapped_shape(((TAPE)[a]).shape), g, ((TAPE)[t]).shape);
acc_grad(a, ga3);
acc_grad(b, gb3);
}
if (((op == 6) && (a >= 0)))
{
vector<double> ga4 = vector<double>{};
long long k4 = 0;
while ((k4 < ((long long)(g).size())))
{
if (((((TAPE)[a]).data)[k4] > 0.0))
{
(ga4).push_back((g)[k4]);
}
else
{
(ga4).push_back(0.0);
}
k4 = (k4 + 1);
}
acc_grad(a, ga4);
}
if (((op == 7) && (a >= 0)))
{
vector<double> ga5 = vector<double>{};
long long k5 = 0;
while ((k5 < ((long long)(g).size())))
{
double o = (((TAPE)[t]).data)[k5];
(ga5).push_back(((g)[k5] * (1.0 - (o * o))));
k5 = (k5 + 1);
}
acc_grad(a, ga5);
}
if (((op == 8) && (a >= 0)))
{
vector<double> ga6 = vector<double>{};
long long k6 = 0;
while ((k6 < ((long long)(g).size())))
{
double o2 = (((TAPE)[t]).data)[k6];
(ga6).push_back((((g)[k6] * o2) * (1.0 - o2)));
k6 = (k6 + 1);
}
acc_grad(a, ga6);
}
if (((op == 9) && (a >= 0)))
{
vector<double> ga7 = vector<double>{};
long long k7 = 0;
while ((k7 < ((long long)(g).size())))
{
(ga7).push_back(((g)[k7] * (((TAPE)[t]).data)[k7]));
k7 = (k7 + 1);
}
acc_grad(a, ga7);
}
if (((op == 10) && (a >= 0)))
{
vector<double> ga8 = vector<double>{};
long long k8 = 0;
while ((k8 < ((long long)(g).size())))
{
(ga8).push_back(((g)[k8] / (((TAPE)[a]).data)[k8]));
k8 = (k8 + 1);
}
acc_grad(a, ga8);
}
if (((op == 11) && (a >= 0)))
{
vector<double> ga9 = vector<double>{};
long long k9 = 0;
while ((k9 < ((long long)(g).size())))
{
(ga9).push_back((((g)[k9] * ((TAPE)[t]).aux) * std::pow((double)((((TAPE)[a]).data)[k9]), (double)((((TAPE)[t]).aux - 1.0)))));
k9 = (k9 + 1);
}
acc_grad(a, ga9);
}
if (((op == 12) && (a >= 0)))
{
acc_grad(a, full_arr(((long long)(((TAPE)[a]).data).size()), (g)[0]));
}
if (((op == 13) && (a >= 0)))
{
acc_grad(a, full_arr(((long long)(((TAPE)[a]).data).size()), ((g)[0] / (((long long)(((TAPE)[a]).data).size()) * 1.0))));
}
if (((op == 14) && (a >= 0)))
{
acc_grad(a, transpose_arr(g, ((TAPE)[t]).shape));
}
if (((op == 15) && (a >= 0)))
{
acc_grad(a, g);
}
if (((op == 17) && (a >= 0)))
{
acc_grad(a, broadcast_to(g, ((TAPE)[t]).shape, ((TAPE)[a]).shape));
}
if (((op == 18) && (a >= 0)))
{
vector<double> ga10 = zeros_arr(((long long)(((TAPE)[a]).data).size()));
long long cols10 = (((TAPE)[a]).shape)[1];
long long r10 = 0;
while ((r10 < (((TAPE)[a]).shape)[0]))
{
(ga10)[((r10 * cols10) + (((TAPE)[t]).shape2)[r10])] = ((ga10)[((r10 * cols10) + (((TAPE)[t]).shape2)[r10])] + (g)[r10]);
r10 = (r10 + 1);
}
acc_grad(a, ga10);
}
if (((op == 20) && (a >= 0)))
{
vector<double> ga11 = zeros_arr(((long long)(((TAPE)[a]).data).size()));
long long start11 = (((TAPE)[t]).shape2)[0];
long long width11 = (((TAPE)[t]).shape2)[1];
long long full11 = (((TAPE)[a]).shape)[1];
long long r11 = 0;
while ((r11 < (((TAPE)[a]).shape)[0]))
{
long long c11 = 0;
while ((c11 < width11))
{
(ga11)[(((r11 * full11) + start11) + c11)] = (g)[((r11 * width11) + c11)];
c11 = (c11 + 1);
}
r11 = (r11 + 1);
}
acc_grad(a, ga11);
}
if (((op == 22) && (a >= 0)))
{
long long wa = (((TAPE)[a]).shape)[1];
long long wb = (((TAPE)[b]).shape)[1];
long long rows12 = (((TAPE)[a]).shape)[0];
vector<double> ga12 = vector<double>{};
vector<double> gb12 = vector<double>{};
long long r12 = 0;
while ((r12 < rows12))
{
long long c12 = 0;
while ((c12 < wa))
{
(ga12).push_back((g)[((r12 * (wa + wb)) + c12)]);
c12 = (c12 + 1);
}
long long c13 = 0;
while ((c13 < wb))
{
(gb12).push_back((g)[(((r12 * (wa + wb)) + wa) + c13)]);
c13 = (c13 + 1);
}
r12 = (r12 + 1);
}
acc_grad(a, ga12);
acc_grad(b, gb12);
}
if (((op == 30) && (a >= 0)))
{
long long cols30 = (((TAPE)[a]).shape)[1];
vector<double> ga30 = zeros_arr(((long long)(((TAPE)[a]).data).size()));
long long r30 = 0;
while ((r30 < ((long long)(((TAPE)[t]).shape2).size())))
{
long long src30 = (((TAPE)[t]).shape2)[r30];
long long c30 = 0;
while ((c30 < cols30))
{
(ga30)[((src30 * cols30) + c30)] = ((ga30)[((src30 * cols30) + c30)] + (g)[((r30 * cols30) + c30)]);
c30 = (c30 + 1);
}
r30 = (r30 + 1);
}
acc_grad(a, ga30);
}
if (((op == 31) && (a >= 0)))
{
acc_grad(a, g);
long long cols31 = (((TAPE)[b]).shape)[1];
vector<double> gb31 = zeros_arr(((long long)(((TAPE)[b]).data).size()));
long long r31 = 0;
while ((r31 < ((long long)(((TAPE)[t]).shape2).size())))
{
long long dst31 = (((TAPE)[t]).shape2)[r31];
long long c31 = 0;
while ((c31 < cols31))
{
(gb31)[((r31 * cols31) + c31)] = (g)[((dst31 * cols31) + c31)];
c31 = (c31 + 1);
}
r31 = (r31 + 1);
}
acc_grad(b, gb31);
}
if (((op == 21) && (a >= 0)))
{
long long bias = ((TAPE)[t]).c;
vector<double> gz = vector<double>{};
long long k14 = 0;
while ((k14 < ((long long)(g).size())))
{
if (((((TAPE)[t]).data)[k14] > 0.0))
{
(gz).push_back((g)[k14]);
}
else
{
(gz).push_back(0.0);
}
k14 = (k14 + 1);
}
vector<double> gx = matmul_arr(gz, ((TAPE)[t]).shape, transpose_arr(((TAPE)[b]).data, ((TAPE)[b]).shape), swapped_shape(((TAPE)[b]).shape));
vector<double> gw = matmul_arr(transpose_arr(((TAPE)[a]).data, ((TAPE)[a]).shape), swapped_shape(((TAPE)[a]).shape), gz, ((TAPE)[t]).shape);
vector<double> gbias = zeros_arr((((TAPE)[t]).shape)[1]);
long long r14 = 0;
while ((r14 < (((TAPE)[t]).shape)[0]))
{
long long c14 = 0;
while ((c14 < (((TAPE)[t]).shape)[1]))
{
(gbias)[c14] = ((gbias)[c14] + (gz)[((r14 * (((TAPE)[t]).shape)[1]) + c14)]);
c14 = (c14 + 1);
}
r14 = (r14 + 1);
}
acc_grad(a, gx);
acc_grad(b, gw);
if ((bias >= 0))
{
acc_grad(bias, gbias);
}
}
oi = (oi - 1);
}
}
vector<long long> swapped_shape(const vector<long long>& s)
{
vector<long long> out = vector<long long>{};
(out).push_back((s)[1]);
(out).push_back((s)[0]);
return out;
}
void tseed(long long seed)
{
RNG_STATE = seed;
RNG_HAS = 0;
}
double rand_uniform()
{
RNG_STATE = (((RNG_STATE * 1103515245) + 12345) % 2147483648);
if ((RNG_STATE < 0))
{
RNG_STATE = (RNG_STATE + 2147483648);
}
return ((RNG_STATE * 1.0) / 2147483648.0);
}
double randn()
{
if ((RNG_HAS == 1))
{
RNG_HAS = 0;
return RNG_SPARE;
}
double u1 = rand_uniform();
if ((u1 < 0.000000000001))
{
u1 = 0.000000000001;
}
double u2 = rand_uniform();
double r = std::sqrt((double)((0.0 - (2.0 * std::log((double)(u1))))));
double theta = ((2.0 * 3.141592653589793) * u2);
RNG_SPARE = (r * std::sin((double)(theta)));
RNG_HAS = 1;
return (r * std::cos((double)(theta)));
}
long long trandn(const vector<long long>& shape, double scale, bool req)
{
vector<double> data = vector<double>{};
long long i = 0;
while ((i < numel(shape)))
{
(data).push_back((randn() * scale));
i = (i + 1);
}
return t_from(data, shape, req);
}
SGD sgd_new(const vector<long long>& params, double lr, double momentum, double wd)
{
vector<vector<double>> vel = vector<vector<double>>{};
long long i = 0;
while ((i < ((long long)(params).size())))
{
(vel).push_back(zeros_arr(((long long)(((TAPE)[(params)[i]]).data).size())));
i = (i + 1);
}
SGD o = SGD{.params = params, .lr = lr, .momentum = momentum, .wd = wd, .vel = vel};
return o;
}
void sgd_step(SGD& o)
{
long long i = 0;
while ((i < ((long long)((o).params).size())))
{
long long t = ((o).params)[i];
vector<double> data = ((TAPE)[t]).data;
vector<double> grad = ((TAPE)[t]).grad;
vector<double> v = ((o).vel)[i];
vector<double> nd = vector<double>{};
long long k = 0;
while ((k < ((long long)(data).size())))
{
double g = ((grad)[k] + ((o).wd * (data)[k]));
double nv = g;
if (((o).momentum != 0.0))
{
nv = (((o).momentum * (v)[k]) + g);
}
(v)[k] = nv;
(nd).push_back(((data)[k] - ((o).lr * nv)));
k = (k + 1);
}
((o).vel)[i] = v;
tset_data(t, nd);
i = (i + 1);
}
}
AdamW adamw_new(const vector<long long>& params, double lr, double wd)
{
vector<vector<double>> m = vector<vector<double>>{};
vector<vector<double>> v = vector<vector<double>>{};
long long i = 0;
while ((i < ((long long)(params).size())))
{
(m).push_back(zeros_arr(((long long)(((TAPE)[(params)[i]]).data).size())));
(v).push_back(zeros_arr(((long long)(((TAPE)[(params)[i]]).data).size())));
i = (i + 1);
}
AdamW o = AdamW{.params = params, .lr = lr, .wd = wd, .steps = 0, .m = m, .v = v};
return o;
}
void adamw_step(AdamW& o)
{
(o).steps = ((o).steps + 1);
double bc1 = (1.0 - std::pow((double)(0.9), (double)(((o).steps * 1.0))));
double bc2 = (1.0 - std::pow((double)(0.999), (double)(((o).steps * 1.0))));
long long i = 0;
while ((i < ((long long)((o).params).size())))
{
long long t = ((o).params)[i];
vector<double> data = ((TAPE)[t]).data;
vector<double> grad = ((TAPE)[t]).grad;
vector<double> mm = ((o).m)[i];
vector<double> vv = ((o).v)[i];
vector<double> nd = vector<double>{};
long long k = 0;
while ((k < ((long long)(data).size())))
{
double g = ((grad)[k] + ((o).wd * (data)[k]));
(mm)[k] = ((0.9 * (mm)[k]) + (0.1 * g));
(vv)[k] = ((0.999 * (vv)[k]) + ((0.001 * g) * g));
double mhat = ((mm)[k] / bc1);
double vhat = ((vv)[k] / bc2);
(nd).push_back(((data)[k] - (((o).lr * mhat) / (std::sqrt((double)(vhat)) + 0.00000001))));
k = (k + 1);
}
((o).m)[i] = mm;
((o).v)[i] = vv;
tset_data(t, nd);
i = (i + 1);
}
}
long long tsum_axis1(long long a)
{
vector<long long> s = ((TAPE)[a]).shape;
if ((((long long)(s).size()) != 2))
{
t_fail("tsum_axis1: 2-D only");
}
vector<double> out = vector<double>{};
long long r = 0;
while ((r < (s)[0]))
{
double acc = 0.0;
long long c = 0;
while ((c < (s)[1]))
{
acc = (acc + (((TAPE)[a]).data)[((r * (s)[1]) + c)]);
c = (c + 1);
}
(out).push_back(acc);
r = (r + 1);
}
vector<long long> os = vector<long long>{};
(os).push_back((s)[0]);
(os).push_back(1);
return new_node(out, os, 17, a, (0 - 1), 0.0, ((TAPE)[a]).req);
}
long long tmax_axis1(long long a)
{
vector<long long> s = ((TAPE)[a]).shape;
if ((((long long)(s).size()) != 2))
{
t_fail("tmax_axis1: 2-D only");
}
vector<double> out = vector<double>{};
vector<long long> argmax = vector<long long>{};
long long r = 0;
while ((r < (s)[0]))
{
double best = (((TAPE)[a]).data)[(r * (s)[1])];
long long bi = 0;
long long c = 1;
while ((c < (s)[1]))
{
if (((((TAPE)[a]).data)[((r * (s)[1]) + c)] > best))
{
best = (((TAPE)[a]).data)[((r * (s)[1]) + c)];
bi = c;
}
c = (c + 1);
}
(out).push_back(best);
(argmax).push_back(bi);
r = (r + 1);
}
vector<long long> os = vector<long long>{};
(os).push_back((s)[0]);
(os).push_back(1);
long long t = new_node(out, os, 18, a, (0 - 1), 0.0, ((TAPE)[a]).req);
((TAPE)[t]).shape2 = argmax;
return t;
}
long long tslice_cols(long long a, long long start, long long width)
{
vector<long long> s = ((TAPE)[a]).shape;
if ((((long long)(s).size()) != 2))
{
t_fail("tslice_cols: 2-D only");
}
vector<double> out = vector<double>{};
long long r = 0;
while ((r < (s)[0]))
{
long long c = 0;
while ((c < width))
{
(out).push_back((((TAPE)[a]).data)[(((r * (s)[1]) + start) + c)]);
c = (c + 1);
}
r = (r + 1);
}
vector<long long> os = vector<long long>{};
(os).push_back((s)[0]);
(os).push_back(width);
long long t = new_node(out, os, 20, a, (0 - 1), 0.0, ((TAPE)[a]).req);
vector<long long> info = vector<long long>{};
(info).push_back(start);
(info).push_back(width);
((TAPE)[t]).shape2 = info;
return t;
}
long long tconcat_cols(long long a, long long b)
{
vector<long long> sa = ((TAPE)[a]).shape;
vector<long long> sb = ((TAPE)[b]).shape;
if ((((((long long)(sa).size()) != 2) || (((long long)(sb).size()) != 2)) || ((sa)[0] != (sb)[0])))
{
t_fail("tconcat_cols: row counts must match");
}
vector<double> out = vector<double>{};
long long r = 0;
while ((r < (sa)[0]))
{
long long c = 0;
while ((c < (sa)[1]))
{
(out).push_back((((TAPE)[a]).data)[((r * (sa)[1]) + c)]);
c = (c + 1);
}
long long c2 = 0;
while ((c2 < (sb)[1]))
{
(out).push_back((((TAPE)[b]).data)[((r * (sb)[1]) + c2)]);
c2 = (c2 + 1);
}
r = (r + 1);
}
vector<long long> os = vector<long long>{};
(os).push_back((sa)[0]);
(os).push_back(((sa)[1] + (sb)[1]));
bool req = (((TAPE)[a]).req || ((TAPE)[b]).req);
return new_node(out, os, 22, a, b, 0.0, req);
}
long long tgather_rows(long long a, const vector<long long>& idx)
{
vector<long long> s = ((TAPE)[a]).shape;
vector<double> out = vector<double>{};
long long r = 0;
while ((r < ((long long)(idx).size())))
{
long long c = 0;
while ((c < (s)[1]))
{
(out).push_back((((TAPE)[a]).data)[(((idx)[r] * (s)[1]) + c)]);
c = (c + 1);
}
r = (r + 1);
}
vector<long long> os = vector<long long>{};
(os).push_back(((long long)(idx).size()));
(os).push_back((s)[1]);
long long t = new_node(out, os, 30, a, (0 - 1), 0.0, ((TAPE)[a]).req);
((TAPE)[t]).shape2 = idx;
return t;
}
long long tscatter_add(long long base, const vector<long long>& idx, long long rows)
{
vector<long long> s = ((TAPE)[base]).shape;
vector<double> out = vector<double>{};
long long i = 0;
while ((i < ((long long)(((TAPE)[base]).data).size())))
{
(out).push_back((((TAPE)[base]).data)[i]);
i = (i + 1);
}
long long r = 0;
while ((r < ((long long)(idx).size())))
{
long long c = 0;
while ((c < (s)[1]))
{
(out)[(((idx)[r] * (s)[1]) + c)] = ((out)[(((idx)[r] * (s)[1]) + c)] + (((TAPE)[rows]).data)[((r * (s)[1]) + c)]);
c = (c + 1);
}
r = (r + 1);
}
bool req = (((TAPE)[base]).req || ((TAPE)[rows]).req);
long long t = new_node(out, s, 31, base, rows, 0.0, req);
((TAPE)[t]).shape2 = idx;
return t;
}
long long tfused_linear_relu(long long x, long long w, long long bias)
{
vector<double> mm = matmul_arr(((TAPE)[x]).data, ((TAPE)[x]).shape, ((TAPE)[w]).data, ((TAPE)[w]).shape);
long long cols = (((TAPE)[w]).shape)[1];
vector<double> out = vector<double>{};
long long i = 0;
while ((i < ((long long)(mm).size())))
{
double v = ((mm)[i] + (((TAPE)[bias]).data)[(i % cols)]);
if ((v < 0.0))
{
v = 0.0;
}
(out).push_back(v);
i = (i + 1);
}
vector<long long> os = vector<long long>{};
(os).push_back((((TAPE)[x]).shape)[0]);
(os).push_back(cols);
bool req = (((TAPE)[x]).req || ((TAPE)[w]).req);
if (((TAPE)[bias]).req)
{
req = true;
}
long long t = new_node(out, os, 21, x, w, 0.0, req);
((TAPE)[t]).c = bias;
return t;
}
double tround(double x)
{
if ((x >= 0.0))
{
return (((long long)((x + 0.5))) * 1.0);
}
return (((long long)((x - 0.5))) * 1.0);
}
Quant tquant_int8(long long t)
{
vector<double> d = ((TAPE)[t]).data;
double maxabs = 0.0;
long long i = 0;
while ((i < ((long long)(d).size())))
{
if ((cordon_abs((d)[i]) > maxabs))
{
maxabs = cordon_abs((d)[i]);
}
i = (i + 1);
}
double scale = (maxabs / 127.0);
if ((scale == 0.0))
{
scale = 1.0;
}
vector<double> q = vector<double>{};
i = 0;
while ((i < ((long long)(d).size())))
{
double v = tround(((d)[i] / scale));
if ((v > 127.0))
{
v = 127.0;
}
if ((v < (0.0 - 127.0)))
{
v = (0.0 - 127.0);
}
(q).push_back(v);
i = (i + 1);
}
Quant out = Quant{.data = q, .scale = scale, .shape = ((TAPE)[t]).shape};
return out;
}
long long tdequant(const Quant& q)
{
vector<double> d = vector<double>{};
long long i = 0;
while ((i < ((long long)((q).data).size())))
{
(d).push_back((((q).data)[i] * (q).scale));
i = (i + 1);
}
return t_from(d, (q).shape, false);
}
void tprofile_report()
{
vector<string> names = vector<string>{};
(names).push_back("leaf");
(names).push_back("add");
(names).push_back("sub");
(names).push_back("mul");
(names).push_back("div");
(names).push_back("matmul");
(names).push_back("relu");
(names).push_back("tanh");
(names).push_back("sigmoid");
(names).push_back("exp");
(names).push_back("log");
(names).push_back("pow");
(names).push_back("sum");
(names).push_back("mean");
(names).push_back("transpose");
(names).push_back("reshape");
(names).push_back("neg");
(names).push_back("sum_axis1");
(names).push_back("max_axis1");
(names).push_back("?19");
(names).push_back("slice_cols");
(names).push_back("fused_linear_relu");
(names).push_back("concat_cols");
long long i = 0;
long long total = 0;
while ((i < 23))
{
if (((((long long)(PROFILE_OPS).size()) > i) && ((PROFILE_OPS)[i] > 0)))
{
cordon_print((((("profile op " + (names)[i]) + ": ") + to_string((PROFILE_OPS)[i])) + " node(s)"));
total = (total + (PROFILE_OPS)[i]);
}
i = (i + 1);
}
cordon_print(("profile total tape nodes: " + to_string(total)));
}
vector<string> str_split(string s, long long code)
{
vector<string> out = vector<string>{};
string cur = "";
long long i = 0;
while ((i < ((long long)(s).size())))
{
long long c = ((long long)(unsigned char)(s)[i]);
if ((c == code))
{
(out).push_back(cur);
cur = "";
}
else
{
cur = (cur + cordon_chr(c));
}
i = (i + 1);
}
(out).push_back(cur);
return out;
}
vector<string> str_words(string s)
{
vector<string> parts = str_split(s, 32);
vector<string> out = vector<string>{};
long long i = 0;
while ((i < ((long long)(parts).size())))
{
if ((((long long)((parts)[i]).size()) > 0))
{
(out).push_back((parts)[i]);
}
i = (i + 1);
}
return out;
}
string join_f64(const vector<double>& vals)
{
vector<string> parts = vector<string>{};
long long i = 0;
while ((i < ((long long)(vals).size())))
{
(parts).push_back(cordon_fmt((double)((vals)[i])));
i = (i + 1);
}
return cordon_join(parts, " ");
}
string join_i64(const vector<long long>& vals)
{
vector<string> parts = vector<string>{};
long long i = 0;
while ((i < ((long long)(vals).size())))
{
(parts).push_back(to_string((vals)[i]));
i = (i + 1);
}
return cordon_join(parts, " ");
}
long long tok_vocab(const Tok& tok)
{
return (256 + ((long long)((tok).ma).size()));
}
vector<long long> tok_bytes(string text)
{
vector<long long> out = vector<long long>{};
long long i = 0;
while ((i < ((long long)(text).size())))
{
(out).push_back(((long long)(unsigned char)(text)[i]));
i = (i + 1);
}
return out;
}
vector<long long> tok_apply(const vector<long long>& ids, long long a, long long b, long long newid)
{
vector<long long> out = vector<long long>{};
long long i = 0;
while ((i < ((long long)(ids).size())))
{
if (((((i + 1) < ((long long)(ids).size())) && ((ids)[i] == a)) && ((ids)[(i + 1)] == b)))
{
(out).push_back(newid);
i = (i + 2);
}
else
{
(out).push_back((ids)[i]);
i = (i + 1);
}
}
return out;
}
Tok tok_train_scan(string text, long long merges_wanted)
{
vector<long long> ids = tok_bytes(text);
Tok tok = Tok{.ma = vector<long long>{}, .mb = vector<long long>{}};
long long v = ((256 + merges_wanted) + 1);
vector<long long> counts = vector<long long>{};
long long z = 0;
while ((z < (v * v)))
{
(counts).push_back(0);
z = (z + 1);
}
long long m = 0;
while ((m < merges_wanted))
{
vector<long long> touched = vector<long long>{};
long long i = 0;
while (((i + 1) < ((long long)(ids).size())))
{
long long key = (((ids)[i] * v) + (ids)[(i + 1)]);
if (((counts)[key] == 0))
{
(touched).push_back(key);
}
(counts)[key] = ((counts)[key] + 1);
i = (i + 1);
}
long long best_key = (0 - 1);
long long bestc = 1;
long long k = 0;
while ((k < ((long long)(touched).size())))
{
if (((counts)[(touched)[k]] > bestc))
{
bestc = (counts)[(touched)[k]];
best_key = (touched)[k];
}
k = (k + 1);
}
long long r = 0;
while ((r < ((long long)(touched).size())))
{
(counts)[(touched)[r]] = 0;
r = (r + 1);
}
if ((best_key < 0))
{
m = merges_wanted;
}
else
{
long long ba = (best_key / v);
long long bb = (best_key - (ba * v));
((tok).ma).push_back(ba);
((tok).mb).push_back(bb);
ids = tok_apply(ids, ba, bb, ((256 + ((long long)((tok).ma).size())) - 1));
m = (m + 1);
}
}
return tok;
}
Tok tok_train(string text, long long merges_wanted)
{
Tok tok = Tok{.ma = vector<long long>{}, .mb = vector<long long>{}};
if ((merges_wanted <= 0))
{
return tok;
}
vector<long long> val = tok_bytes(text);
long long n = ((long long)(val).size());
if ((n < 2))
{
return tok;
}
long long v = ((256 + merges_wanted) + 1);
long long npairs = (v * v);
vector<long long> counts = vector<long long>{};
vector<long long> head = vector<long long>{};
vector<long long> tail = vector<long long>{};
long long z = 0;
while ((z < npairs))
{
(counts).push_back(0);
(head).push_back((0 - 1));
(tail).push_back((0 - 1));
z = (z + 1);
}
vector<long long> prev = vector<long long>{};
vector<long long> next = vector<long long>{};
vector<long long> oprev = vector<long long>{};
vector<long long> onext = vector<long long>{};
long long i = 0;
while ((i < n))
{
(prev).push_back((i - 1));
if (((i + 1) < n))
{
(next).push_back((i + 1));
}
else
{
(next).push_back((0 - 1));
}
(oprev).push_back((0 - 1));
(onext).push_back((0 - 1));
i = (i + 1);
}
vector<long long> active = vector<long long>{};
i = 0;
while (((i + 1) < n))
{
long long key = (((val)[i] * v) + (val)[(i + 1)]);
if (((counts)[key] == 0))
{
(active).push_back(key);
}
(counts)[key] = ((counts)[key] + 1);
(oprev)[i] = (tail)[key];
if (((tail)[key] >= 0))
{
(onext)[(tail)[key]] = i;
}
else
{
(head)[key] = i;
}
(tail)[key] = i;
i = (i + 1);
}
long long m = 0;
while ((m < merges_wanted))
{
long long best_key = (0 - 1);
long long bestc = 1;
long long best_first = 0;
long long aw = 0;
long long ai = 0;
while ((ai < ((long long)(active).size())))
{
long long k2 = (active)[ai];
if (((counts)[k2] > 0))
{
(active)[aw] = k2;
aw = (aw + 1);
if ((((counts)[k2] > bestc) || ((((counts)[k2] == bestc) && (best_key >= 0)) && ((head)[k2] < best_first))))
{
bestc = (counts)[k2];
best_key = k2;
best_first = (head)[k2];
}
}
ai = (ai + 1);
}
(active).resize((size_t)(aw));
if ((best_key < 0))
{
m = merges_wanted;
}
else
{
long long ba = (best_key / v);
long long bb = (best_key - (ba * v));
long long newid = (256 + m);
((tok).ma).push_back(ba);
((tok).mb).push_back(bb);
vector<long long> sites = vector<long long>{};
long long node = (head)[best_key];
while ((node >= 0))
{
(sites).push_back(node);
node = (onext)[node];
}
long long si = 0;
while ((si < ((long long)(sites).size())))
{
long long s = (sites)[si];
si = (si + 1);
if (((val)[s] == ba))
{
long long j = (next)[s];
if (((j >= 0) && ((val)[j] == bb)))
{
long long pi = (prev)[s];
long long nj = (next)[j];
if ((pi >= 0))
{
long long kpi = (((val)[pi] * v) + ba);
(counts)[kpi] = ((counts)[kpi] - 1);
if (((oprev)[pi] >= 0))
{
(onext)[(oprev)[pi]] = (onext)[pi];
}
else
{
(head)[kpi] = (onext)[pi];
}
if (((onext)[pi] >= 0))
{
(oprev)[(onext)[pi]] = (oprev)[pi];
}
else
{
(tail)[kpi] = (oprev)[pi];
}
}
if ((nj >= 0))
{
long long kj = ((bb * v) + (val)[nj]);
(counts)[kj] = ((counts)[kj] - 1);
if (((oprev)[j] >= 0))
{
(onext)[(oprev)[j]] = (onext)[j];
}
else
{
(head)[kj] = (onext)[j];
}
if (((onext)[j] >= 0))
{
(oprev)[(onext)[j]] = (oprev)[j];
}
else
{
(tail)[kj] = (oprev)[j];
}
}
(counts)[best_key] = ((counts)[best_key] - 1);
if (((oprev)[s] >= 0))
{
(onext)[(oprev)[s]] = (onext)[s];
}
else
{
(head)[best_key] = (onext)[s];
}
if (((onext)[s] >= 0))
{
(oprev)[(onext)[s]] = (oprev)[s];
}
else
{
(tail)[best_key] = (oprev)[s];
}
(val)[s] = newid;
(val)[j] = (0 - 1);
(next)[s] = nj;
if ((nj >= 0))
{
(prev)[nj] = s;
}
if ((pi >= 0))
{
long long nk = (((val)[pi] * v) + newid);
if (((counts)[nk] == 0))
{
(active).push_back(nk);
}
(counts)[nk] = ((counts)[nk] + 1);
(oprev)[pi] = (tail)[nk];
(onext)[pi] = (0 - 1);
if (((tail)[nk] >= 0))
{
(onext)[(tail)[nk]] = pi;
}
else
{
(head)[nk] = pi;
}
(tail)[nk] = pi;
}
if ((nj >= 0))
{
long long nk2 = ((newid * v) + (val)[nj]);
if (((counts)[nk2] == 0))
{
(active).push_back(nk2);
}
(counts)[nk2] = ((counts)[nk2] + 1);
(oprev)[s] = (tail)[nk2];
(onext)[s] = (0 - 1);
if (((tail)[nk2] >= 0))
{
(onext)[(tail)[nk2]] = s;
}
else
{
(head)[nk2] = s;
}
(tail)[nk2] = s;
}
}
}
}
m = (m + 1);
}
}
return tok;
}
vector<long long> tok_encode(const Tok& tok, string text)
{
vector<long long> ids = tok_bytes(text);
long long i = 0;
while ((i < ((long long)((tok).ma).size())))
{
ids = tok_apply(ids, ((tok).ma)[i], ((tok).mb)[i], (256 + i));
i = (i + 1);
}
return ids;
}
bool h_less(const HItem& x, const HItem& y)
{
if (((x).rank != (y).rank))
{
return ((x).rank < (y).rank);
}
return ((x).pos < (y).pos);
}
void heap_push(vector<HItem>& h, const HItem& it)
{
(h).push_back(it);
long long i = (((long long)(h).size()) - 1);
bool done = false;
while (((i > 0) && (!done)))
{
long long p = ((i - 1) / 2);
if (h_less((h)[i], (h)[p]))
{
HItem tmp = (h)[i];
(h)[i] = (h)[p];
(h)[p] = tmp;
i = p;
}
else
{
done = true;
}
}
}
HItem heap_pop(vector<HItem>& h)
{
HItem top = (h)[0];
HItem last = (h)[(((long long)(h).size()) - 1)];
(h).resize((size_t)((((long long)(h).size()) - 1)));
if ((((long long)(h).size()) > 0))
{
(h)[0] = last;
long long d = 0;
bool done = false;
while ((!done))
{
long long l = ((d * 2) + 1);
long long rr = ((d * 2) + 2);
long long smallest = d;
if (((l < ((long long)(h).size())) && h_less((h)[l], (h)[smallest])))
{
smallest = l;
}
if (((rr < ((long long)(h).size())) && h_less((h)[rr], (h)[smallest])))
{
smallest = rr;
}
if ((smallest == d))
{
done = true;
}
else
{
HItem tmp2 = (h)[d];
(h)[d] = (h)[smallest];
(h)[smallest] = tmp2;
d = smallest;
}
}
}
return top;
}
vector<long long> prank_build(const Tok& tok)
{
vector<long long> tab = vector<long long>{};
long long i = 0;
while ((i < 16384))
{
(tab).push_back(0);
i = (i + 1);
}
i = 0;
while ((i < ((long long)((tok).ma).size())))
{
long long key = ((((tok).ma)[i] * 4096) + ((tok).mb)[i]);
long long slot = (key % 16384);
while (((tab)[slot] != 0))
{
slot = ((slot + 1) % 16384);
}
(tab)[slot] = (((key + 1) * 100000) + (i + 1));
i = (i + 1);
}
return tab;
}
long long prank_get(const vector<long long>& tab, long long a, long long b)
{
long long key = ((a * 4096) + b);
long long slot = (key % 16384);
while (((tab)[slot] != 0))
{
long long v = (tab)[slot];
if (((v / 100000) == (key + 1)))
{
return ((v % 100000) - 1);
}
slot = ((slot + 1) % 16384);
}
return (-1);
}
vector<long long> tok_encode_fast(const Tok& tok, string text)
{
vector<long long> tab = prank_build(tok);
vector<long long> ids = tok_bytes(text);
long long n = ((long long)(ids).size());
if (((n < 2) || (((long long)((tok).ma).size()) == 0)))
{
return ids;
}
vector<long long> prev = vector<long long>{};
vector<long long> next = vector<long long>{};
vector<long long> alive = vector<long long>{};
long long i = 0;
while ((i < n))
{
(prev).push_back((i - 1));
if (((i + 1) < n))
{
(next).push_back((i + 1));
}
else
{
(next).push_back((-1));
}
(alive).push_back(1);
i = (i + 1);
}
vector<HItem> heap = vector<HItem>{};
i = 0;
while (((i + 1) < n))
{
long long r = prank_get(tab, (ids)[i], (ids)[(i + 1)]);
if ((r >= 0))
{
heap_push(heap, HItem{.rank = r, .pos = i});
}
i = (i + 1);
}
while ((((long long)(heap).size()) > 0))
{
HItem top = heap_pop(heap);
long long pos = (top).pos;
if (((alive)[pos] == 1))
{
long long j = (next)[pos];
if ((((j >= 0) && ((alive)[j] == 1)) && (prank_get(tab, (ids)[pos], (ids)[j]) == (top).rank)))
{
(ids)[pos] = (256 + (top).rank);
(alive)[j] = 0;
long long nj = (next)[j];
(next)[pos] = nj;
if ((nj >= 0))
{
(prev)[nj] = pos;
}
long long pi = (prev)[pos];
if ((pi >= 0))
{
long long r2 = prank_get(tab, (ids)[pi], (ids)[pos]);
if ((r2 >= 0))
{
heap_push(heap, HItem{.rank = r2, .pos = pi});
}
}
if ((nj >= 0))
{
long long r3 = prank_get(tab, (ids)[pos], (ids)[nj]);
if ((r3 >= 0))
{
heap_push(heap, HItem{.rank = r3, .pos = pos});
}
}
}
}
}
vector<long long> out = vector<long long>{};
i = 0;
long long cur = 0;
long long head = 0;
while (((head < n) && ((alive)[head] == 0)))
{
head = (head + 1);
}
cur = head;
while ((cur >= 0))
{
(out).push_back((ids)[cur]);
cur = (next)[cur];
}
return out;
}
void tok_expand(const Tok& tok, long long id, vector<long long>& out)
{
if ((id < 256))
{
(out).push_back(id);
return;
}
long long m = (id - 256);
tok_expand(tok, ((tok).ma)[m], out);
tok_expand(tok, ((tok).mb)[m], out);
}
string tok_decode(const Tok& tok, const vector<long long>& ids)
{
vector<long long> bytes = vector<long long>{};
long long i = 0;
while ((i < ((long long)(ids).size())))
{
tok_expand(tok, (ids)[i], bytes);
i = (i + 1);
}
vector<string> parts = vector<string>{};
string chunk = "";
long long j = 0;
while ((j < ((long long)(bytes).size())))
{
chunk = (chunk + cordon_chr((bytes)[j]));
if ((((long long)(chunk).size()) >= 512))
{
(parts).push_back(chunk);
chunk = "";
}
j = (j + 1);
}
if ((((long long)(chunk).size()) > 0))
{
(parts).push_back(chunk);
}
return cordon_join(parts, "");
}
long long lm_add_param(LM& lm, string name, const vector<long long>& shape, double scale, long long kind)
{
long long h = 0;
if ((kind == 0))
{
h = trandn(shape, scale, true);
}
if ((kind == 1))
{
h = t_zeros(shape, true);
}
if ((kind == 2))
{
h = t_full(shape, 1.0, true);
}
((lm).params).push_back(h);
((lm).names).push_back(name);
return h;
}
long long lm_get(const LM& lm, string name)
{
long long i = 0;
while ((i < ((long long)((lm).names).size())))
{
if ((((lm).names)[i] == name))
{
return ((lm).params)[i];
}
i = (i + 1);
}
cordon_eprint(("lm: unknown parameter " + name));
exit((int)(1));
return 0;
}
vector<long long> shape2d(long long r, long long c)
{
vector<long long> s = vector<long long>{};
(s).push_back(r);
(s).push_back(c);
return s;
}
vector<long long> shape1d(long long n)
{
vector<long long> s = vector<long long>{};
(s).push_back(1);
(s).push_back(n);
return s;
}
LM lm_init(long long vocab, long long layers, long long width, long long heads, long long seq, const Tok& tok, long long tied, long long experts, long long topk, long long rope)
{
LM lm = LM{.vocab = vocab, .layers = layers, .width = width, .heads = heads, .seq = seq, .tied = tied, .experts = experts, .topk = topk, .rope = rope, .params = vector<long long>{}, .names = vector<string>{}, .tok = tok};
long long d = width;
double xavier = (1.0 / std::sqrt((double)((d * 1.0))));
lm_add_param(lm, "emb", shape2d(vocab, d), 0.05, 0);
if ((rope == 0))
{
lm_add_param(lm, "pos", shape2d(seq, d), 0.05, 0);
}
long long li = 0;
while ((li < layers))
{
string p = (("l" + to_string(li)) + ".");
lm_add_param(lm, (p + "ln1g"), shape1d(d), 0.0, 2);
lm_add_param(lm, (p + "ln1b"), shape1d(d), 0.0, 1);
lm_add_param(lm, (p + "wq"), shape2d(d, d), xavier, 0);
lm_add_param(lm, (p + "wk"), shape2d(d, d), xavier, 0);
lm_add_param(lm, (p + "wv"), shape2d(d, d), xavier, 0);
lm_add_param(lm, (p + "wo"), shape2d(d, d), xavier, 0);
lm_add_param(lm, (p + "ln2g"), shape1d(d), 0.0, 2);
lm_add_param(lm, (p + "ln2b"), shape1d(d), 0.0, 1);
if ((experts > 0))
{
lm_add_param(lm, (p + "router"), shape2d(d, experts), xavier, 0);
lm_add_param(lm, (p + "routerb"), shape1d(experts), 0.0, 1);
long long ei = 0;
while ((ei < experts))
{
string ep = (((p + "e") + to_string(ei)) + ".");
lm_add_param(lm, (ep + "w1"), shape2d(d, (4 * d)), xavier, 0);
lm_add_param(lm, (ep + "b1"), shape1d((4 * d)), 0.0, 1);
lm_add_param(lm, (ep + "w2"), shape2d((4 * d), d), (1.0 / std::sqrt((double)((4.0 * d)))), 0);
lm_add_param(lm, (ep + "b2"), shape1d(d), 0.0, 1);
ei = (ei + 1);
}
}
else
{
lm_add_param(lm, (p + "w1"), shape2d(d, (4 * d)), xavier, 0);
lm_add_param(lm, (p + "b1"), shape1d((4 * d)), 0.0, 1);
lm_add_param(lm, (p + "w2"), shape2d((4 * d), d), (1.0 / std::sqrt((double)((4.0 * d)))), 0);
lm_add_param(lm, (p + "b2"), shape1d(d), 0.0, 1);
}
li = (li + 1);
}
lm_add_param(lm, "lnfg", shape1d(d), 0.0, 2);
lm_add_param(lm, "lnfb", shape1d(d), 0.0, 1);
if ((tied == 0))
{
lm_add_param(lm, "wout", shape2d(d, vocab), xavier, 0);
lm_add_param(lm, "bout", shape1d(vocab), 0.0, 1);
}
return lm;
}
long long tconst(double v)
{
vector<double> data = vector<double>{};
(data).push_back(v);
vector<long long> s = vector<long long>{};
(s).push_back(1);
return t_from(data, s, false);
}
long long lm_ln(const LM& lm, long long x, string gname, string bname)
{
double d = ((((TAPE)[x]).shape)[1] * 1.0);
long long mean = tmul(tsum_axis1(x), tconst((1.0 / d)));
long long xc = tsub(x, mean);
long long varr = tmul(tsum_axis1(tmul(xc, xc)), tconst((1.0 / d)));
long long inv = tpow(tadd(varr, tconst(0.00001)), (0.0 - 0.5));
long long xn = tmul(xc, inv);
return tadd(tmul(xn, lm_get(lm, gname)), lm_get(lm, bname));
}
long long lm_softmax_rows(long long z)
{
long long m = tmax_axis1(z);
long long e = texp(tsub(z, m));
long long s = tsum_axis1(e);
return tdiv(e, s);
}
long long lm_mask(long long t)
{
vector<double> data = vector<double>{};
long long i = 0;
while ((i < t))
{
long long j = 0;
while ((j < t))
{
if ((j > i))
{
(data).push_back((0.0 - 1000000000.0));
}
else
{
(data).push_back(0.0);
}
j = (j + 1);
}
i = (i + 1);
}
return t_from(data, shape2d(t, t), false);
}
long long lm_rope(long long x, long long t, long long hd)
{
long long half = (hd / 2);
vector<double> cdata = vector<double>{};
vector<double> sdata = vector<double>{};
long long pos = 0;
while ((pos < t))
{
long long i = 0;
while ((i < half))
{
double freq = (1.0 / std::pow((double)(10000.0), (double)(((2.0 * (i * 1.0)) / (hd * 1.0)))));
double ang = ((pos * 1.0) * freq);
(cdata).push_back(std::cos((double)(ang)));
(sdata).push_back(std::sin((double)(ang)));
i = (i + 1);
}
pos = (pos + 1);
}
long long ct = t_from(cdata, shape2d(t, half), false);
long long st = t_from(sdata, shape2d(t, half), false);
long long h1 = tslice_cols(x, 0, half);
long long h2 = tslice_cols(x, half, half);
return tconcat_cols(tsub(tmul(h1, ct), tmul(h2, st)), tadd(tmul(h1, st), tmul(h2, ct)));
}
long long lm_mlp(const LM& lm, long long h, string p, long long t, long long li)
{
if (((lm).experts <= 0))
{
long long yd = tadd(matmul(h, lm_get(lm, (p + "w1"))), lm_get(lm, (p + "b1")));
yd = relu(yd);
return tadd(matmul(yd, lm_get(lm, (p + "w2"))), lm_get(lm, (p + "b2")));
}
long long en = (lm).experts;
long long d = (lm).width;
long long rlogits = tadd(matmul(h, lm_get(lm, (p + "router"))), lm_get(lm, (p + "routerb")));
long long probs = lm_softmax_rows(rlogits);
while ((((long long)(LM_USAGE).size()) < ((lm).layers * en)))
{
(LM_USAGE).push_back(0);
}
long long out = t_from(zeros_arr((t * d)), shape2d(t, d), false);
vector<long long> counts = vector<long long>{};
long long e = 0;
while ((e < en))
{
(counts).push_back(0);
e = (e + 1);
}
e = 0;
while ((e < en))
{
vector<long long> idx = vector<long long>{};
long long r = 0;
while ((r < t))
{
double pe = (((TAPE)[probs]).data)[((r * en) + e)];
long long rank = 0;
long long e2 = 0;
while ((e2 < en))
{
double p2 = (((TAPE)[probs]).data)[((r * en) + e2)];
if (((p2 > pe) || ((p2 == pe) && (e2 < e))))
{
rank = (rank + 1);
}
e2 = (e2 + 1);
}
if ((rank < (lm).topk))
{
(idx).push_back(r);
}
r = (r + 1);
}
(counts)[e] = ((long long)(idx).size());
(LM_USAGE)[((li * en) + e)] = ((LM_USAGE)[((li * en) + e)] + ((long long)(idx).size()));
if ((((long long)(idx).size()) > 0))
{
string ep = (((p + "e") + to_string(e)) + ".");
long long gh = tgather_rows(h, idx);
long long eh = tadd(matmul(gh, lm_get(lm, (ep + "w1"))), lm_get(lm, (ep + "b1")));
eh = relu(eh);
eh = tadd(matmul(eh, lm_get(lm, (ep + "w2"))), lm_get(lm, (ep + "b2")));
long long gp = tgather_rows(probs, idx);
long long gate = tslice_cols(gp, e, 1);
out = tscatter_add(out, idx, tmul(eh, gate));
}
e = (e + 1);
}
vector<double> ones = vector<double>{};
long long oi = 0;
while ((oi < t))
{
(ones).push_back(1.0);
oi = (oi + 1);
}
long long prow = tmul(matmul(t_from(ones, shape2d(1, t), false), probs), tconst((1.0 / (t * 1.0))));
vector<double> fdata = vector<double>{};
e = 0;
while ((e < en))
{
(fdata).push_back((((counts)[e] * 1.0) / ((t * (lm).topk) * 1.0)));
e = (e + 1);
}
long long aux = tmul(tsum(tmul(t_from(fdata, shape2d(1, en), false), prow)), tconst((en * 1.0)));
if ((LM_AUX < 0))
{
LM_AUX = aux;
}
else
{
LM_AUX = tadd(LM_AUX, aux);
}
return out;
}
long long lm_forward(const LM& lm, const vector<long long>& ids)
{
long long t = ((long long)(ids).size());
long long v = (lm).vocab;
long long d = (lm).width;
vector<double> oh = zeros_arr((t * v));
long long i = 0;
while ((i < t))
{
(oh)[((i * v) + (ids)[i])] = 1.0;
i = (i + 1);
}
long long oh_t = t_from(oh, shape2d(t, v), false);
long long x = matmul(oh_t, lm_get(lm, "emb"));
if (((lm).rope == 0))
{
x = tadd(x, lm_get(lm, "pos"));
}
LM_AUX = (0 - 1);
long long mask = lm_mask(t);
long long hd = (d / (lm).heads);
double scale = (1.0 / std::sqrt((double)((hd * 1.0))));
long long li = 0;
while ((li < (lm).layers))
{
string p = (("l" + to_string(li)) + ".");
long long h = lm_ln(lm, x, (p + "ln1g"), (p + "ln1b"));
long long q = matmul(h, lm_get(lm, (p + "wq")));
long long k = matmul(h, lm_get(lm, (p + "wk")));
long long vv = matmul(h, lm_get(lm, (p + "wv")));
long long attn = 0;
long long head = 0;
while ((head < (lm).heads))
{
long long qs = tslice_cols(q, (head * hd), hd);
long long ks = tslice_cols(k, (head * hd), hd);
long long vs = tslice_cols(vv, (head * hd), hd);
if (((lm).rope == 1))
{
qs = lm_rope(qs, t, hd);
ks = lm_rope(ks, t, hd);
}
long long scores = tmul(matmul(qs, ttranspose(ks)), tconst(scale));
scores = tadd(scores, mask);
long long probs = lm_softmax_rows(scores);
long long ah = matmul(probs, vs);
if ((head == 0))
{
attn = ah;
}
else
{
attn = tconcat_cols(attn, ah);
}
head = (head + 1);
}
long long attn_out = matmul(attn, lm_get(lm, (p + "wo")));
x = tadd(x, attn_out);
long long h2 = lm_ln(lm, x, (p + "ln2g"), (p + "ln2b"));
long long y = lm_mlp(lm, h2, p, t, li);
x = tadd(x, y);
li = (li + 1);
}
long long xf = lm_ln(lm, x, "lnfg", "lnfb");
if (((lm).tied == 1))
{
return matmul(xf, ttranspose(lm_get(lm, "emb")));
}
return tadd(matmul(xf, lm_get(lm, "wout")), lm_get(lm, "bout"));
}
long long lm_loss(const LM& lm, const vector<long long>& window)
{
vector<long long> inputs = vector<long long>{};
long long i = 0;
while ((i < (lm).seq))
{
(inputs).push_back((window)[i]);
i = (i + 1);
}
long long logits = lm_forward(lm, inputs);
long long probs = lm_softmax_rows(logits);
long long logp = tlog(tadd(probs, tconst(0.000000001)));
vector<double> oh = zeros_arr(((lm).seq * (lm).vocab));
long long j = 0;
while ((j < (lm).seq))
{
(oh)[((j * (lm).vocab) + (window)[(j + 1)])] = 1.0;
j = (j + 1);
}
long long oh_t = t_from(oh, shape2d((lm).seq, (lm).vocab), false);
long long total = tsum(tmul(oh_t, logp));
long long loss = tmul(total, tconst((0.0 - (1.0 / ((lm).seq * 1.0)))));
if ((((lm).experts > 0) && (LM_AUX >= 0)))
{
loss = tadd(loss, tmul(LM_AUX, tconst(0.01)));
}
return loss;
}
double lm_window_value(const LM& lm, const vector<long long>& window)
{
long long mark = tape_mark();
long long loss = lm_loss(lm, window);
double val = titem(loss);
tape_rewind(mark);
return val;
}
double lm_eval_windows(const LM& lm, const vector<long long>& ids, long long windows)
{
double total = 0.0;
long long w = 0;
long long span = ((((long long)(ids).size()) - (lm).seq) - 1);
while ((w < windows))
{
long long start = 0;
if ((span > 0))
{
start = ((w * 113) % span);
start = (start - (start % 9));
}
vector<long long> window = vector<long long>{};
long long i = 0;
while ((i < ((lm).seq + 1)))
{
(window).push_back((ids)[(start + i)]);
i = (i + 1);
}
total = (total + lm_window_value(lm, window));
w = (w + 1);
}
return (total / (windows * 1.0));
}
void lm_save(const LM& lm, string path, long long step, const AdamW& opt)
{
vector<string> lines = vector<string>{};
(lines).push_back("CORDON-CMODEL 1");
(lines).push_back(((((((((((((((((("config vocab=" + to_string((lm).vocab)) + " layers=") + to_string((lm).layers)) + " width=") + to_string((lm).width)) + " heads=") + to_string((lm).heads)) + " seq=") + to_string((lm).seq)) + " tied=") + to_string((lm).tied)) + " experts=") + to_string((lm).experts)) + " topk=") + to_string((lm).topk)) + " rope=") + to_string((lm).rope)));
(lines).push_back(("step " + to_string(step)));
(lines).push_back(("rng " + to_string(trng_state())));
long long m = 0;
while ((m < ((long long)(((lm).tok).ma).size())))
{
(lines).push_back(((("merge " + to_string((((lm).tok).ma)[m])) + " ") + to_string((((lm).tok).mb)[m])));
m = (m + 1);
}
long long i = 0;
while ((i < ((long long)((lm).params).size())))
{
long long p = ((lm).params)[i];
string line = ((((((("param " + ((lm).names)[i]) + " ") + to_string(((long long)(((TAPE)[p]).shape).size()))) + " ") + join_i64(((TAPE)[p]).shape)) + " ") + join_f64(((TAPE)[p]).data));
(lines).push_back(line);
i = (i + 1);
}
if ((((long long)((opt).m).size()) == ((long long)((lm).params).size())))
{
long long j = 0;
while ((j < ((long long)((lm).params).size())))
{
(lines).push_back(((("adam_m " + to_string(j)) + " ") + join_f64(((opt).m)[j])));
(lines).push_back(((("adam_v " + to_string(j)) + " ") + join_f64(((opt).v)[j])));
j = (j + 1);
}
}
(lines).push_back("end");
bool ok = cordon_write_file(path, (cordon_join(lines, "\n") + "\n"));
if ((!ok))
{
cordon_eprint(("lm: cannot write checkpoint " + path));
exit((int)(1));
}
}
bool lm_starts_with(string s, string prefix)
{
if ((((long long)(s).size()) < ((long long)(prefix).size())))
{
return false;
}
return (cordon_substring(s, 0, ((long long)(prefix).size())) == prefix);
}
long long cfg_val(string line, string key)
{
vector<string> words = str_words(line);
long long i = 0;
string prefix = (key + "=");
while ((i < ((long long)(words).size())))
{
if (lm_starts_with((words)[i], prefix))
{
return cordon_to_i64(cordon_substring((words)[i], ((long long)(prefix).size()), (((long long)((words)[i]).size()) - ((long long)(prefix).size()))));
}
i = (i + 1);
}
return 0;
}
void lm_bad_ckpt(string path, string why)
{
cordon_eprint(((("lm: corrupt checkpoint in " + path) + ": ") + why));
exit((int)(1));
}
void lm_validate_config(string path, long long vocab, long long layers, long long width, long long heads, long long seq)
{
if ((vocab <= 0))
{
lm_bad_ckpt(path, "vocab must be positive");
}
if ((width <= 0))
{
lm_bad_ckpt(path, "width must be positive");
}
if ((heads <= 0))
{
lm_bad_ckpt(path, "heads must be positive");
}
if ((seq <= 0))
{
lm_bad_ckpt(path, "seq must be positive");
}
if ((layers < 0))
{
lm_bad_ckpt(path, "layers must not be negative");
}
if (((width % heads) != 0))
{
lm_bad_ckpt(path, ((("width " + to_string(width)) + " is not divisible by heads ") + to_string(heads)));
}
}
long long lm_shape_product(string path, string name, const vector<long long>& dims)
{
long long n = 1;
long long i = 0;
while ((i < ((long long)(dims).size())))
{
if (((dims)[i] <= 0))
{
lm_bad_ckpt(path, (("param " + name) + " has a non-positive shape dimension"));
}
n = (n * (dims)[i]);
if ((n > 1000000000000))
{
lm_bad_ckpt(path, (("param " + name) + " shape is implausibly large"));
}
i = (i + 1);
}
return n;
}
LMLoad lm_load(string path)
{
string content = cordon_read_file(path);
vector<string> lines = str_split(content, 10);
if (((((long long)(lines).size()) == 0) || ((lines)[0] != "CORDON-CMODEL 1")))
{
cordon_eprint((("lm: " + path) + " is not a Cordon .cmodel v1 checkpoint"));
exit((int)(1));
}
long long vocab = 0;
long long layers = 0;
long long width = 0;
long long heads = 0;
long long seq = 0;
long long step = 0;
Tok tok = Tok{.ma = vector<long long>{}, .mb = vector<long long>{}};
LM lm = LM{.vocab = 0, .layers = 0, .width = 0, .heads = 0, .seq = 0, .tied = 0, .experts = 0, .topk = 0, .rope = 0, .params = vector<long long>{}, .names = vector<string>{}, .tok = tok};
vector<vector<double>> mm = vector<vector<double>>{};
vector<vector<double>> vv = vector<vector<double>>{};
bool saw_end = false;
long long li = 1;
while ((li < ((long long)(lines).size())))
{
string line = (lines)[li];
vector<string> words = str_words(line);
if ((((long long)(words).size()) > 0))
{
if (((words)[0] == "end"))
{
saw_end = true;
}
if (((words)[0] == "config"))
{
vocab = cfg_val(line, "vocab");
layers = cfg_val(line, "layers");
width = cfg_val(line, "width");
heads = cfg_val(line, "heads");
seq = cfg_val(line, "seq");
(lm).tied = cfg_val(line, "tied");
(lm).experts = cfg_val(line, "experts");
(lm).topk = cfg_val(line, "topk");
(lm).rope = cfg_val(line, "rope");
}
if (((words)[0] == "step"))
{
if ((((long long)(words).size()) < 2))
{
lm_bad_ckpt(path, "truncated step line");
}
step = cordon_to_i64((words)[1]);
}
if (((words)[0] == "rng"))
{
if ((((long long)(words).size()) < 2))
{
lm_bad_ckpt(path, "truncated rng line");
}
trng_set(cordon_to_i64((words)[1]));
}
if (((words)[0] == "merge"))
{
if ((((long long)(words).size()) < 3))
{
lm_bad_ckpt(path, "truncated merge line");
}
if (((cordon_to_i64((words)[1]) < 0) || (cordon_to_i64((words)[2]) < 0)))
{
lm_bad_ckpt(path, "negative merge id");
}
((tok).ma).push_back(cordon_to_i64((words)[1]));
((tok).mb).push_back(cordon_to_i64((words)[2]));
}
if (((words)[0] == "param"))
{
if ((((long long)(words).size()) < 3))
{
lm_bad_ckpt(path, "truncated param line");
}
long long rank = cordon_to_i64((words)[2]);
if (((rank < 1) || (rank > 8)))
{
lm_bad_ckpt(path, ((("param " + (words)[1]) + " has implausible rank ") + to_string(rank)));
}
if ((((long long)(words).size()) < (3 + rank)))
{
lm_bad_ckpt(path, (("param " + (words)[1]) + " shape is truncated"));
}
vector<long long> pshape = vector<long long>{};
long long w = 0;
while ((w < rank))
{
(pshape).push_back(cordon_to_i64((words)[(3 + w)]));
w = (w + 1);
}
long long nvals = lm_shape_product(path, (words)[1], pshape);
if ((((((long long)(words).size()) - 3) - rank) != nvals))
{
lm_bad_ckpt(path, (((((("param " + (words)[1]) + " declares shape product ") + to_string(nvals)) + " but carries ") + to_string(((((long long)(words).size()) - 3) - rank))) + " values"));
}
vector<double> dvals = vector<double>{};
long long di = (3 + rank);
while ((di < ((long long)(words).size())))
{
(dvals).push_back(cordon_to_f64((words)[di]));
di = (di + 1);
}
long long h = tparam(dvals, pshape);
((lm).params).push_back(h);
((lm).names).push_back((words)[1]);
}
if ((((words)[0] == "adam_m") || ((words)[0] == "adam_v")))
{
if ((((long long)(words).size()) < 2))
{
lm_bad_ckpt(path, (("truncated " + (words)[0]) + " line"));
}
long long aidx = cordon_to_i64((words)[1]);
if (((aidx < 0) || (aidx >= ((long long)((lm).params).size()))))
{
lm_bad_ckpt(path, ((((words)[0] + " index ") + to_string(aidx)) + " is out of range"));
}
vector<double> vals = vector<double>{};
long long w2 = 2;
while ((w2 < ((long long)(words).size())))
{
(vals).push_back(cordon_to_f64((words)[w2]));
w2 = (w2 + 1);
}
if ((((long long)(vals).size()) != ((long long)(((TAPE)[((lm).params)[aidx]]).data).size())))
{
lm_bad_ckpt(path, ((words)[0] + " value count does not match its param"));
}
if (((words)[0] == "adam_m"))
{
while ((((long long)(mm).size()) <= aidx))
{
vector<double> empty = vector<double>{};
(mm).push_back(empty);
}
(mm)[aidx] = vals;
}
else
{
while ((((long long)(vv).size()) <= aidx))
{
vector<double> empty2 = vector<double>{};
(vv).push_back(empty2);
}
(vv)[aidx] = vals;
}
}
}
li = (li + 1);
}
if ((!saw_end))
{
lm_bad_ckpt(path, "missing end line (truncated checkpoint?)");
}
lm_validate_config(path, vocab, layers, width, heads, seq);
long long mgi = 0;
while ((mgi < ((long long)((tok).ma).size())))
{
if (((((tok).ma)[mgi] >= vocab) || (((tok).mb)[mgi] >= vocab)))
{
lm_bad_ckpt(path, "merge id out of range for the declared vocab");
}
mgi = (mgi + 1);
}
if ((((long long)(mm).size()) != ((long long)(vv).size())))
{
lm_bad_ckpt(path, "optimizer state carries mismatched adam_m/adam_v");
}
if (((((long long)(mm).size()) > 0) && (((long long)(mm).size()) != ((long long)((lm).params).size()))))
{
lm_bad_ckpt(path, "optimizer state is incomplete");
}
long long ai2 = 0;
while ((ai2 < ((long long)(mm).size())))
{
if (((((long long)((mm)[ai2]).size()) != ((long long)(((TAPE)[((lm).params)[ai2]]).data).size())) || (((long long)((vv)[ai2]).size()) != ((long long)(((TAPE)[((lm).params)[ai2]]).data).size()))))
{
lm_bad_ckpt(path, "optimizer state does not match param shapes");
}
ai2 = (ai2 + 1);
}
(lm).vocab = vocab;
(lm).layers = layers;
(lm).width = width;
(lm).heads = heads;
(lm).seq = seq;
(lm).tok = tok;
LMLoad out = LMLoad{.lm = lm, .step = step, .m = mm, .v = vv};
return out;
}
vector<double> lm_row(long long t, long long r)
{
long long cols = (((TAPE)[t]).shape)[1];
vector<double> out = vector<double>{};
long long i = 0;
while ((i < cols))
{
(out).push_back((((TAPE)[t]).data)[((r * cols) + i)]);
i = (i + 1);
}
return out;
}
long long lm_sample(const vector<double>& logits_row, double temp)
{
if ((temp <= 0.0))
{
long long best = 0;
long long i = 1;
while ((i < ((long long)(logits_row).size())))
{
if (((logits_row)[i] > (logits_row)[best]))
{
best = i;
}
i = (i + 1);
}
return best;
}
double mx = (logits_row)[0];
long long j = 1;
while ((j < ((long long)(logits_row).size())))
{
if (((logits_row)[j] > mx))
{
mx = (logits_row)[j];
}
j = (j + 1);
}
double total = 0.0;
vector<double> exps = vector<double>{};
long long k = 0;
while ((k < ((long long)(logits_row).size())))
{
double e = std::pow((double)(2.718281828459045), (double)((((logits_row)[k] - mx) / temp)));
(exps).push_back(e);
total = (total + e);
k = (k + 1);
}
double draw = (rand_uniform() * total);
double acc = 0.0;
long long idx = 0;
long long picked = (((long long)(logits_row).size()) - 1);
bool done = false;
while (((idx < ((long long)(exps).size())) && (!done)))
{
acc = (acc + (exps)[idx]);
if ((draw < acc))
{
picked = idx;
done = true;
}
idx = (idx + 1);
}
return picked;
}
long long lm_sample_topk(const vector<double>& logits_row, double temp, long long topk)
{
if ((((topk <= 0) || (topk >= ((long long)(logits_row).size()))) || (temp <= 0.0)))
{
return lm_sample(logits_row, temp);
}
vector<bool> kept = vector<bool>{};
long long z = 0;
while ((z < ((long long)(logits_row).size())))
{
(kept).push_back(false);
z = (z + 1);
}
long long s = 0;
while ((s < topk))
{
long long best = (0 - 1);
long long i = 0;
while ((i < ((long long)(logits_row).size())))
{
if ((!(kept)[i]))
{
if (((best < 0) || ((logits_row)[i] > (logits_row)[best])))
{
best = i;
}
}
i = (i + 1);
}
(kept)[best] = true;
s = (s + 1);
}
double mx = (logits_row)[0];
long long j = 1;
while ((j < ((long long)(logits_row).size())))
{
if (((logits_row)[j] > mx))
{
mx = (logits_row)[j];
}
j = (j + 1);
}
double total = 0.0;
vector<double> exps = vector<double>{};
long long k = 0;
while ((k < ((long long)(logits_row).size())))
{
double e = 0.0;
if ((kept)[k])
{
e = std::pow((double)(2.718281828459045), (double)((((logits_row)[k] - mx) / temp)));
total = (total + e);
}
(exps).push_back(e);
k = (k + 1);
}
double draw = (rand_uniform() * total);
double acc = 0.0;
long long idx = 0;
long long picked = (((long long)(logits_row).size()) - 1);
bool done = false;
while (((idx < ((long long)(exps).size())) && (!done)))
{
acc = (acc + (exps)[idx]);
if ((draw < acc))
{
picked = idx;
done = true;
}
idx = (idx + 1);
}
return picked;
}
vector<long long> lm_generate(const LM& lm, const vector<long long>& prompt, long long n, double temp)
{
vector<long long> window = vector<long long>{};
long long i = 0;
while ((i < (lm).seq))
{
(window).push_back(0);
i = (i + 1);
}
long long p = 0;
while ((p < ((long long)(prompt).size())))
{
long long w2 = 1;
while ((w2 < (lm).seq))
{
(window)[(w2 - 1)] = (window)[w2];
w2 = (w2 + 1);
}
(window)[((lm).seq - 1)] = (prompt)[p];
p = (p + 1);
}
vector<long long> out = vector<long long>{};
long long step = 0;
while ((step < n))
{
long long mark = tape_mark();
long long logits = lm_forward(lm, window);
vector<double> row = lm_row(logits, ((lm).seq - 1));
tape_rewind(mark);
long long next = lm_sample_topk(row, temp, LM_TOPK);
(out).push_back(next);
long long w3 = 1;
while ((w3 < (lm).seq))
{
(window)[(w3 - 1)] = (window)[w3];
w3 = (w3 + 1);
}
(window)[((lm).seq - 1)] = next;
step = (step + 1);
}
return out;
}
double lm_eval_ckpt(string ckpt_path, string data_path)
{
return lm_eval_ckpt_w(ckpt_path, data_path, 8);
}
double lm_eval_ckpt_w(string ckpt_path, string data_path, long long windows)
{
LMLoad loaded = lm_load_any(ckpt_path);
string corpus = cordon_read_file(data_path);
vector<long long> ids = tok_encode_fast(((loaded).lm).tok, corpus);
return lm_eval_windows((loaded).lm, ids, windows);
}
string flag_val(const vector<string>& a, string name)
{
long long i = 0;
while (((i + 1) < ((long long)(a).size())))
{
if (((a)[i] == name))
{
return (a)[(i + 1)];
}
i = (i + 1);
}
return "";
}
long long q4_of(double v, double scale)
{
double x = (v / scale);
long long q = 0;
if ((x >= 0.0))
{
q = ((long long)((x + 0.5)));
}
else
{
q = (0 - ((long long)(((0.0 - x) + 0.5))));
}
if ((q > 7))
{
q = 7;
}
if ((q < (0 - 8)))
{
q = (0 - 8);
}
return (q + 8);
}
void lm_save2(const LM& lm, string path, long long step, const AdamW& opt, long long mode)
{
if ((mode == 0))
{
lm_save(lm, path, step, opt);
return;
}
vector<double> scales = vector<double>{};
long long i = 0;
while ((i < ((long long)((lm).params).size())))
{
if ((mode == 2))
{
Quant q = tquant_int8(((lm).params)[i]);
(scales).push_back((q).scale);
}
else
{
if ((mode == 3))
{
vector<double> dd = ((TAPE)[((lm).params)[i]]).data;
double mx = 0.0;
long long mi = 0;
while ((mi < ((long long)(dd).size())))
{
double av = (dd)[mi];
if ((av < 0.0))
{
av = (0.0 - av);
}
if ((av > mx))
{
mx = av;
}
mi = (mi + 1);
}
if ((mx == 0.0))
{
mx = 1.0;
}
(scales).push_back((mx / 7.0));
}
else
{
(scales).push_back(0.0);
}
}
i = (i + 1);
}
vector<string> lines = vector<string>{};
(lines).push_back("CORDON-CMODEL-BIN 2");
(lines).push_back(((((((((((((((((("config vocab=" + to_string((lm).vocab)) + " layers=") + to_string((lm).layers)) + " width=") + to_string((lm).width)) + " heads=") + to_string((lm).heads)) + " seq=") + to_string((lm).seq)) + " tied=") + to_string((lm).tied)) + " experts=") + to_string((lm).experts)) + " topk=") + to_string((lm).topk)) + " rope=") + to_string((lm).rope)));
(lines).push_back(("step " + to_string(step)));
(lines).push_back(("rng " + to_string(trng_state())));
long long m = 0;
while ((m < ((long long)(((lm).tok).ma).size())))
{
(lines).push_back(((("merge " + to_string((((lm).tok).ma)[m])) + " ") + to_string((((lm).tok).mb)[m])));
m = (m + 1);
}
long long p = 0;
while ((p < ((long long)((lm).params).size())))
{
long long h = ((lm).params)[p];
string mode_s = "f64";
if ((mode == 2))
{
mode_s = "i8";
}
if ((mode == 3))
{
mode_s = "i4";
}
(lines).push_back(((((((((("param " + ((lm).names)[p]) + " ") + to_string(((long long)(((TAPE)[h]).shape).size()))) + " ") + join_i64(((TAPE)[h]).shape)) + " ") + mode_s) + " ") + cordon_fmt((double)((scales)[p]))));
p = (p + 1);
}
bool with_adam = false;
if (((mode == 1) && (((long long)((opt).m).size()) == ((long long)((lm).params).size()))))
{
with_adam = true;
long long j = 0;
while ((j < ((long long)((lm).params).size())))
{
(lines).push_back(("adam_m " + to_string(j)));
(lines).push_back(("adam_v " + to_string(j)));
j = (j + 1);
}
}
(lines).push_back("data");
vector<string> parts = vector<string>{};
long long p2 = 0;
while ((p2 < ((long long)((lm).params).size())))
{
vector<double> data = ((TAPE)[((lm).params)[p2]]).data;
long long k = 0;
if ((mode == 3))
{
double sc = (scales)[p2];
while ((k < ((long long)(data).size())))
{
long long q0 = q4_of((data)[k], sc);
long long q1 = 8;
if (((k + 1) < ((long long)(data).size())))
{
q1 = q4_of((data)[(k + 1)], sc);
}
(parts).push_back(cordon_chr(((q0 * 16) + q1)));
k = (k + 2);
}
}
else
{
if ((mode == 2))
{
Quant qq = tquant_int8(((lm).params)[p2]);
while ((k < ((long long)((qq).data).size())))
{
(parts).push_back(cordon_chr((((long long)(((qq).data)[k])) + 127)));
k = (k + 1);
}
}
else
{
while ((k < ((long long)(data).size())))
{
long long b = 0;
while ((b < 8))
{
(parts).push_back(cordon_chr(cordon_f64_byte((data)[k], b)));
b = (b + 1);
}
k = (k + 1);
}
}
}
p2 = (p2 + 1);
}
if (with_adam)
{
long long a2 = 0;
while ((a2 < ((long long)((lm).params).size())))
{
vector<double> src = ((opt).m)[a2];
long long k2 = 0;
while ((k2 < ((long long)(src).size())))
{
long long b2 = 0;
while ((b2 < 8))
{
(parts).push_back(cordon_chr(cordon_f64_byte((src)[k2], b2)));
b2 = (b2 + 1);
}
k2 = (k2 + 1);
}
src = ((opt).v)[a2];
long long k3 = 0;
while ((k3 < ((long long)(src).size())))
{
long long b3 = 0;
while ((b3 < 8))
{
(parts).push_back(cordon_chr(cordon_f64_byte((src)[k3], b3)));
b3 = (b3 + 1);
}
k3 = (k3 + 1);
}
a2 = (a2 + 1);
}
}
bool ok = cordon_write_file(path, ((cordon_join(lines, "\n") + "\n") + cordon_join(parts, "")));
if ((!ok))
{
cordon_eprint(("lm: cannot write checkpoint " + path));
exit((int)(1));
}
}
LMLoad lm_load_bin(string path)
{
string content = cordon_read_file(path);
if ((!lm_starts_with(content, "CORDON-CMODEL-BIN 2\n")))
{
cordon_eprint((("lm: " + path) + " is not a Cordon .cmodel v2 binary checkpoint"));
exit((int)(1));
}
long long payload_start = (0 - 1);
long long pos = 0;
long long line_start = 0;
while (((pos < ((long long)(content).size())) && (payload_start < 0)))
{
if ((((long long)(unsigned char)(content)[pos]) == 10))
{
string line = cordon_substring(content, line_start, (pos - line_start));
if ((line == "data"))
{
payload_start = (pos + 1);
}
line_start = (pos + 1);
}
pos = (pos + 1);
}
if ((payload_start < 0))
{
cordon_eprint(("lm: corrupt binary checkpoint (no data section) in " + path));
exit((int)(1));
}
string header = cordon_substring(content, 0, payload_start);
vector<string> lines = str_split(header, 10);
Tok tok = Tok{.ma = vector<long long>{}, .mb = vector<long long>{}};
LM lm = LM{.vocab = 0, .layers = 0, .width = 0, .heads = 0, .seq = 0, .tied = 0, .experts = 0, .topk = 0, .rope = 0, .params = vector<long long>{}, .names = vector<string>{}, .tok = tok};
long long step = 0;
vector<string> p_modes = vector<string>{};
vector<double> p_scales = vector<double>{};
vector<long long> adam_idx = vector<long long>{};
vector<string> adam_kind = vector<string>{};
long long li = 1;
while ((li < ((long long)(lines).size())))
{
string line = (lines)[li];
vector<string> words = str_words(line);
if ((((long long)(words).size()) > 0))
{
if (((words)[0] == "config"))
{
(lm).vocab = cfg_val(line, "vocab");
(lm).layers = cfg_val(line, "layers");
(lm).width = cfg_val(line, "width");
(lm).heads = cfg_val(line, "heads");
(lm).seq = cfg_val(line, "seq");
(lm).tied = cfg_val(line, "tied");
(lm).experts = cfg_val(line, "experts");
(lm).topk = cfg_val(line, "topk");
(lm).rope = cfg_val(line, "rope");
}
if (((words)[0] == "step"))
{
if ((((long long)(words).size()) < 2))
{
lm_bad_ckpt(path, "truncated step line");
}
step = cordon_to_i64((words)[1]);
}
if (((words)[0] == "rng"))
{
if ((((long long)(words).size()) < 2))
{
lm_bad_ckpt(path, "truncated rng line");
}
trng_set(cordon_to_i64((words)[1]));
}
if (((words)[0] == "merge"))
{
if ((((long long)(words).size()) < 3))
{
lm_bad_ckpt(path, "truncated merge line");
}
if (((cordon_to_i64((words)[1]) < 0) || (cordon_to_i64((words)[2]) < 0)))
{
lm_bad_ckpt(path, "negative merge id");
}
((tok).ma).push_back(cordon_to_i64((words)[1]));
((tok).mb).push_back(cordon_to_i64((words)[2]));
}
if (((words)[0] == "param"))
{
if ((((long long)(words).size()) < 3))
{
lm_bad_ckpt(path, "truncated param line");
}
long long rank = cordon_to_i64((words)[2]);
if (((rank < 1) || (rank > 8)))
{
lm_bad_ckpt(path, ((("param " + (words)[1]) + " has implausible rank ") + to_string(rank)));
}
if ((((long long)(words).size()) < (5 + rank)))
{
lm_bad_ckpt(path, (("param " + (words)[1]) + " header is truncated"));
}
vector<long long> pshape = vector<long long>{};
long long w = 0;
while ((w < rank))
{
(pshape).push_back(cordon_to_i64((words)[(3 + w)]));
w = (w + 1);
}
string pmode = (words)[(3 + rank)];
if ((((pmode != "f64") && (pmode != "i8")) && (pmode != "i4")))
{
lm_bad_ckpt(path, ((("param " + (words)[1]) + " has unknown payload mode ") + pmode));
}
long long pcount = lm_shape_product(path, (words)[1], pshape);
(p_modes).push_back(pmode);
(p_scales).push_back(cordon_to_f64((words)[(4 + rank)]));
((lm).names).push_back((words)[1]);
vector<double> marker = vector<double>{};
(marker).push_back(rank);
long long dw = 0;
while ((dw < rank))
{
(marker).push_back(((pshape)[dw] * 1.0));
dw = (dw + 1);
}
long long mh = t_from(marker, shape1d(((long long)(marker).size())), false);
((lm).params).push_back(mh);
}
if ((((words)[0] == "adam_m") || ((words)[0] == "adam_v")))
{
if ((((long long)(words).size()) < 2))
{
lm_bad_ckpt(path, (("truncated " + (words)[0]) + " line"));
}
(adam_idx).push_back(cordon_to_i64((words)[1]));
(adam_kind).push_back((words)[0]);
}
}
li = (li + 1);
}
(lm).tok = tok;
long long cur = payload_start;
long long pi = 0;
while ((pi < ((long long)((lm).params).size())))
{
vector<double> marker = tdata_flat(((lm).params)[pi]);
long long rank = ((long long)((marker)[0]));
vector<long long> pshape = vector<long long>{};
long long n = 1;
long long dw2 = 0;
while ((dw2 < rank))
{
long long dim = ((long long)((marker)[(1 + dw2)]));
(pshape).push_back(dim);
n = (n * dim);
dw2 = (dw2 + 1);
}
long long need = (8 * n);
if (((p_modes)[pi] == "i8"))
{
need = n;
}
if (((p_modes)[pi] == "i4"))
{
need = ((n + 1) / 2);
}
if (((cur + need) > ((long long)(content).size())))
{
lm_bad_ckpt(path, ("payload truncated at param " + ((lm).names)[pi]));
}
vector<double> vals = vector<double>{};
long long k = 0;
if (((p_modes)[pi] == "i4"))
{
long long bytes_n = ((n + 1) / 2);
long long bi = 0;
while ((bi < bytes_n))
{
long long byte = ((long long)(unsigned char)(content)[cur]);
cur = (cur + 1);
long long hi = (byte / 16);
long long lo = (byte - (hi * 16));
if ((((long long)(vals).size()) < n))
{
(vals).push_back((((hi - 8) * 1.0) * (p_scales)[pi]));
}
if ((((long long)(vals).size()) < n))
{
(vals).push_back((((lo - 8) * 1.0) * (p_scales)[pi]));
}
bi = (bi + 1);
}
}
else
{
if (((p_modes)[pi] == "i8"))
{
while ((k < n))
{
long long byte = ((long long)(unsigned char)(content)[cur]);
cur = (cur + 1);
(vals).push_back((((byte - 127) * 1.0) * (p_scales)[pi]));
k = (k + 1);
}
}
else
{
while ((k < n))
{
double v = cordon_bytes_f64(((long long)(unsigned char)(content)[cur]), ((long long)(unsigned char)(content)[(cur + 1)]), ((long long)(unsigned char)(content)[(cur + 2)]), ((long long)(unsigned char)(content)[(cur + 3)]), ((long long)(unsigned char)(content)[(cur + 4)]), ((long long)(unsigned char)(content)[(cur + 5)]), ((long long)(unsigned char)(content)[(cur + 6)]), ((long long)(unsigned char)(content)[(cur + 7)]));
cur = (cur + 8);
(vals).push_back(v);
k = (k + 1);
}
}
}
((lm).params)[pi] = tparam(vals, pshape);
pi = (pi + 1);
}
vector<vector<double>> mm = vector<vector<double>>{};
vector<vector<double>> vv = vector<vector<double>>{};
long long ai = 0;
while ((ai < ((long long)(adam_idx).size())))
{
long long pidx = (adam_idx)[ai];
if (((pidx < 0) || (pidx >= ((long long)((lm).params).size()))))
{
lm_bad_ckpt(path, (("adam index " + to_string(pidx)) + " is out of range"));
}
long long n2 = ((long long)(((TAPE)[((lm).params)[pidx]]).data).size());
if (((cur + (8 * n2)) > ((long long)(content).size())))
{
lm_bad_ckpt(path, "payload truncated in optimizer state");
}
vector<double> vals2 = vector<double>{};
long long k2 = 0;
while ((k2 < n2))
{
double v2 = cordon_bytes_f64(((long long)(unsigned char)(content)[cur]), ((long long)(unsigned char)(content)[(cur + 1)]), ((long long)(unsigned char)(content)[(cur + 2)]), ((long long)(unsigned char)(content)[(cur + 3)]), ((long long)(unsigned char)(content)[(cur + 4)]), ((long long)(unsigned char)(content)[(cur + 5)]), ((long long)(unsigned char)(content)[(cur + 6)]), ((long long)(unsigned char)(content)[(cur + 7)]));
cur = (cur + 8);
(vals2).push_back(v2);
k2 = (k2 + 1);
}
if (((adam_kind)[ai] == "adam_m"))
{
while ((((long long)(mm).size()) <= pidx))
{
vector<double> e1 = vector<double>{};
(mm).push_back(e1);
}
(mm)[pidx] = vals2;
}
else
{
while ((((long long)(vv).size()) <= pidx))
{
vector<double> e2 = vector<double>{};
(vv).push_back(e2);
}
(vv)[pidx] = vals2;
}
ai = (ai + 1);
}
lm_validate_config(path, (lm).vocab, (lm).layers, (lm).width, (lm).heads, (lm).seq);
long long mgi2 = 0;
while ((mgi2 < ((long long)((tok).ma).size())))
{
if (((((tok).ma)[mgi2] >= (lm).vocab) || (((tok).mb)[mgi2] >= (lm).vocab)))
{
lm_bad_ckpt(path, "merge id out of range for the declared vocab");
}
mgi2 = (mgi2 + 1);
}
if ((((long long)(mm).size()) != ((long long)(vv).size())))
{
lm_bad_ckpt(path, "optimizer state carries mismatched adam_m/adam_v");
}
if (((((long long)(mm).size()) > 0) && (((long long)(mm).size()) != ((long long)((lm).params).size()))))
{
lm_bad_ckpt(path, "optimizer state is incomplete");
}
long long ai3 = 0;
while ((ai3 < ((long long)(mm).size())))
{
if (((((long long)((mm)[ai3]).size()) != ((long long)(((TAPE)[((lm).params)[ai3]]).data).size())) || (((long long)((vv)[ai3]).size()) != ((long long)(((TAPE)[((lm).params)[ai3]]).data).size()))))
{
lm_bad_ckpt(path, "optimizer state does not match param shapes");
}
ai3 = (ai3 + 1);
}
LMLoad out = LMLoad{.lm = lm, .step = step, .m = mm, .v = vv};
return out;
}
LMLoad lm_load_any(string path)
{
string content = cordon_read_file(path);
vector<string> lines = str_split(content, 10);
if (((((long long)(lines).size()) > 0) && ((lines)[0] == "CORDON-CMODEL-BIN 2")))
{
return lm_load_bin(path);
}
return lm_load(path);
}
vector<double> lm_step_cached(const LM& lm, vector<vector<double>>& kc, vector<vector<double>>& vc, long long token, long long pos)
{
long long d = (lm).width;
long long mark = tape_mark();
vector<double> xrow = vector<double>{};
vector<double> emb = tdata_flat(lm_get(lm, "emb"));
vector<double> posd = tdata_flat(lm_get(lm, "pos"));
long long j = 0;
while ((j < d))
{
(xrow).push_back(((emb)[((token * d) + j)] + (posd)[((pos * d) + j)]));
j = (j + 1);
}
long long x = t_from(xrow, shape2d(1, d), false);
long long hd = (d / (lm).heads);
double scale = (1.0 / std::sqrt((double)((hd * 1.0))));
long long li = 0;
while ((li < (lm).layers))
{
string p = (("l" + to_string(li)) + ".");
long long h = lm_ln(lm, x, (p + "ln1g"), (p + "ln1b"));
long long q = matmul(h, lm_get(lm, (p + "wq")));
long long k = matmul(h, lm_get(lm, (p + "wk")));
long long v = matmul(h, lm_get(lm, (p + "wv")));
vector<double> kd = tdata_flat(k);
vector<double> vd = tdata_flat(v);
long long a1 = 0;
while ((a1 < d))
{
((kc)[li]).push_back((kd)[a1]);
((vc)[li]).push_back((vd)[a1]);
a1 = (a1 + 1);
}
long long tcount = (pos + 1);
long long kt = t_from((kc)[li], shape2d(tcount, d), false);
long long vt = t_from((vc)[li], shape2d(tcount, d), false);
long long attn = 0;
long long head = 0;
while ((head < (lm).heads))
{
long long qs = tslice_cols(q, (head * hd), hd);
long long ks = tslice_cols(kt, (head * hd), hd);
long long vs = tslice_cols(vt, (head * hd), hd);
long long scores = tmul(matmul(qs, ttranspose(ks)), tconst(scale));
long long probs = lm_softmax_rows(scores);
long long ah = matmul(probs, vs);
if ((head == 0))
{
attn = ah;
}
else
{
attn = tconcat_cols(attn, ah);
}
head = (head + 1);
}
x = tadd(x, matmul(attn, lm_get(lm, (p + "wo"))));
long long h2 = lm_ln(lm, x, (p + "ln2g"), (p + "ln2b"));
long long y = tadd(matmul(h2, lm_get(lm, (p + "w1"))), lm_get(lm, (p + "b1")));
y = relu(y);
y = tadd(matmul(y, lm_get(lm, (p + "w2"))), lm_get(lm, (p + "b2")));
x = tadd(x, y);
li = (li + 1);
}
long long xf = lm_ln(lm, x, "lnfg", "lnfb");
long long logits = 0;
if (((lm).tied == 1))
{
logits = matmul(xf, ttranspose(lm_get(lm, "emb")));
}
else
{
logits = tadd(matmul(xf, lm_get(lm, "wout")), lm_get(lm, "bout"));
}
vector<double> row = tdata_flat(logits);
tape_rewind(mark);
return row;
}
vector<long long> lm_generate_cached(const LM& lm, const vector<long long>& prompt, long long n, double temp)
{
vector<vector<double>> kc = vector<vector<double>>{};
vector<vector<double>> vc = vector<vector<double>>{};
long long li = 0;
while ((li < (lm).layers))
{
vector<double> e1 = vector<double>{};
vector<double> e2 = vector<double>{};
(kc).push_back(e1);
(vc).push_back(e2);
li = (li + 1);
}
vector<long long> all = vector<long long>{};
long long start = 0;
if ((((long long)(prompt).size()) > (lm).seq))
{
start = (((long long)(prompt).size()) - (lm).seq);
}
long long i = start;
while ((i < ((long long)(prompt).size())))
{
(all).push_back((prompt)[i]);
i = (i + 1);
}
if ((((long long)(all).size()) == 0))
{
(all).push_back(0);
}
vector<double> row = vector<double>{};
long long pos = 0;
while ((pos < ((long long)(all).size())))
{
row = lm_step_cached(lm, kc, vc, (all)[pos], pos);
pos = (pos + 1);
}
vector<long long> out = vector<long long>{};
long long step = 0;
while ((step < n))
{
long long next = lm_sample_topk(row, temp, LM_TOPK);
(out).push_back(next);
(all).push_back(next);
step = (step + 1);
if ((step < n))
{
if ((((long long)(all).size()) > (lm).seq))
{
vector<long long> nall = vector<long long>{};
long long s2 = (((long long)(all).size()) - (lm).seq);
long long a4 = s2;
while ((a4 < ((long long)(all).size())))
{
(nall).push_back((all)[a4]);
a4 = (a4 + 1);
}
all = nall;
long long li2 = 0;
while ((li2 < (lm).layers))
{
vector<double> f1 = vector<double>{};
vector<double> f2 = vector<double>{};
(kc)[li2] = f1;
(vc)[li2] = f2;
li2 = (li2 + 1);
}
pos = 0;
while ((pos < ((long long)(all).size())))
{
row = lm_step_cached(lm, kc, vc, (all)[pos], pos);
pos = (pos + 1);
}
}
else
{
row = lm_step_cached(lm, kc, vc, next, (((long long)(all).size()) - 1));
}
}
}
return out;
}
long long kvq_round(double v)
{
if ((v >= 0.0))
{
return ((long long)((v + 0.5)));
}
return (0 - ((long long)(((0.0 - v) + 0.5))));
}
void kvq_push_row(vector<long long>& store, vector<double>& scales, const vector<double>& row, long long d, long long mode)
{
double maxabs = 0.0;
long long j = 0;
while ((j < d))
{
if ((cordon_abs((row)[j]) > maxabs))
{
maxabs = cordon_abs((row)[j]);
}
j = (j + 1);
}
double levels = 127.0;
if ((mode == 4))
{
levels = 7.0;
}
double scale = (maxabs / levels);
if ((scale == 0.0))
{
scale = 1.0;
}
(scales).push_back(scale);
if ((mode == 8))
{
j = 0;
while ((j < d))
{
long long q = kvq_round(((row)[j] / scale));
if ((q > 127))
{
q = 127;
}
if ((q < (0 - 127)))
{
q = (0 - 127);
}
(store).push_back((q + 128));
j = (j + 1);
}
}
else
{
j = 0;
while (((j + 1) < d))
{
long long q1 = kvq_round(((row)[j] / scale));
if ((q1 > 7))
{
q1 = 7;
}
if ((q1 < (0 - 7)))
{
q1 = (0 - 7);
}
long long q2 = kvq_round(((row)[(j + 1)] / scale));
if ((q2 > 7))
{
q2 = 7;
}
if ((q2 < (0 - 7)))
{
q2 = (0 - 7);
}
(store).push_back(((q1 + 7) + ((q2 + 7) * 16)));
j = (j + 2);
}
if ((j < d))
{
long long q3 = kvq_round(((row)[j] / scale));
if ((q3 > 7))
{
q3 = 7;
}
if ((q3 < (0 - 7)))
{
q3 = (0 - 7);
}
(store).push_back((q3 + 7));
}
}
}
vector<double> kvq_unpack(const vector<long long>& store, const vector<double>& scales, long long tcount, long long d, long long mode)
{
vector<double> out = vector<double>{};
long long t = 0;
while ((t < tcount))
{
double scale = (scales)[t];
if ((mode == 8))
{
long long j = 0;
while ((j < d))
{
(out).push_back(((((store)[((t * d) + j)] - 128) * 1.0) * scale));
j = (j + 1);
}
}
else
{
long long half = ((d + 1) / 2);
long long j2 = 0;
while ((j2 < d))
{
long long byte = (store)[((t * half) + (j2 / 2))];
long long nib = 0;
if (((j2 % 2) == 0))
{
nib = (byte % 16);
}
else
{
nib = (byte / 16);
}
(out).push_back((((nib - 7) * 1.0) * scale));
j2 = (j2 + 1);
}
}
t = (t + 1);
}
return out;
}
vector<double> lm_step_cached_q(const LM& lm, vector<vector<long long>>& kq, vector<vector<long long>>& vq, vector<vector<double>>& ksc, vector<vector<double>>& vsc, long long token, long long pos, long long mode)
{
long long d = (lm).width;
long long mark = tape_mark();
vector<double> xrow = vector<double>{};
vector<double> emb = tdata_flat(lm_get(lm, "emb"));
vector<double> posd = tdata_flat(lm_get(lm, "pos"));
long long j = 0;
while ((j < d))
{
(xrow).push_back(((emb)[((token * d) + j)] + (posd)[((pos * d) + j)]));
j = (j + 1);
}
long long x = t_from(xrow, shape2d(1, d), false);
long long hd = (d / (lm).heads);
double scale = (1.0 / std::sqrt((double)((hd * 1.0))));
long long li = 0;
while ((li < (lm).layers))
{
string p = (("l" + to_string(li)) + ".");
long long h = lm_ln(lm, x, (p + "ln1g"), (p + "ln1b"));
long long q = matmul(h, lm_get(lm, (p + "wq")));
long long k = matmul(h, lm_get(lm, (p + "wk")));
long long v = matmul(h, lm_get(lm, (p + "wv")));
vector<double> kd = tdata_flat(k);
vector<double> vd = tdata_flat(v);
kvq_push_row((kq)[li], (ksc)[li], kd, d, mode);
kvq_push_row((vq)[li], (vsc)[li], vd, d, mode);
long long tcount = (pos + 1);
long long kt = t_from(kvq_unpack((kq)[li], (ksc)[li], tcount, d, mode), shape2d(tcount, d), false);
long long vt = t_from(kvq_unpack((vq)[li], (vsc)[li], tcount, d, mode), shape2d(tcount, d), false);
long long attn = 0;
long long head = 0;
while ((head < (lm).heads))
{
long long qs = tslice_cols(q, (head * hd), hd);
long long ks = tslice_cols(kt, (head * hd), hd);
long long vs = tslice_cols(vt, (head * hd), hd);
long long scores = tmul(matmul(qs, ttranspose(ks)), tconst(scale));
long long probs = lm_softmax_rows(scores);
long long ah = matmul(probs, vs);
if ((head == 0))
{
attn = ah;
}
else
{
attn = tconcat_cols(attn, ah);
}
head = (head + 1);
}
x = tadd(x, matmul(attn, lm_get(lm, (p + "wo"))));
long long h2 = lm_ln(lm, x, (p + "ln2g"), (p + "ln2b"));
long long y = tadd(matmul(h2, lm_get(lm, (p + "w1"))), lm_get(lm, (p + "b1")));
y = relu(y);
y = tadd(matmul(y, lm_get(lm, (p + "w2"))), lm_get(lm, (p + "b2")));
x = tadd(x, y);
li = (li + 1);
}
long long xf = lm_ln(lm, x, "lnfg", "lnfb");
long long logits = 0;
if (((lm).tied == 1))
{
logits = matmul(xf, ttranspose(lm_get(lm, "emb")));
}
else
{
logits = tadd(matmul(xf, lm_get(lm, "wout")), lm_get(lm, "bout"));
}
vector<double> row = tdata_flat(logits);
tape_rewind(mark);
return row;
}
vector<long long> lm_generate_cached_q(const LM& lm, const vector<long long>& prompt, long long n, double temp, long long mode)
{
vector<vector<long long>> kq = vector<vector<long long>>{};
vector<vector<long long>> vq = vector<vector<long long>>{};
vector<vector<double>> ksc = vector<vector<double>>{};
vector<vector<double>> vsc = vector<vector<double>>{};
long long li = 0;
while ((li < (lm).layers))
{
vector<long long> e1 = vector<long long>{};
vector<long long> e2 = vector<long long>{};
vector<double> e3 = vector<double>{};
vector<double> e4 = vector<double>{};
(kq).push_back(e1);
(vq).push_back(e2);
(ksc).push_back(e3);
(vsc).push_back(e4);
li = (li + 1);
}
vector<long long> all = vector<long long>{};
long long start = 0;
if ((((long long)(prompt).size()) > (lm).seq))
{
start = (((long long)(prompt).size()) - (lm).seq);
}
long long i = start;
while ((i < ((long long)(prompt).size())))
{
(all).push_back((prompt)[i]);
i = (i + 1);
}
if ((((long long)(all).size()) == 0))
{
(all).push_back(0);
}
vector<double> row = vector<double>{};
long long pos = 0;
while ((pos < ((long long)(all).size())))
{
row = lm_step_cached_q(lm, kq, vq, ksc, vsc, (all)[pos], pos, mode);
pos = (pos + 1);
}
vector<long long> out = vector<long long>{};
long long step = 0;
while ((step < n))
{
long long next = lm_sample_topk(row, temp, LM_TOPK);
(out).push_back(next);
(all).push_back(next);
step = (step + 1);
if ((step < n))
{
if ((((long long)(all).size()) > (lm).seq))
{
vector<long long> nall = vector<long long>{};
long long s2 = (((long long)(all).size()) - (lm).seq);
long long a4 = s2;
while ((a4 < ((long long)(all).size())))
{
(nall).push_back((all)[a4]);
a4 = (a4 + 1);
}
all = nall;
long long li2 = 0;
while ((li2 < (lm).layers))
{
vector<long long> f1 = vector<long long>{};
vector<long long> f2 = vector<long long>{};
vector<double> f3 = vector<double>{};
vector<double> f4 = vector<double>{};
(kq)[li2] = f1;
(vq)[li2] = f2;
(ksc)[li2] = f3;
(vsc)[li2] = f4;
li2 = (li2 + 1);
}
pos = 0;
while ((pos < ((long long)(all).size())))
{
row = lm_step_cached_q(lm, kq, vq, ksc, vsc, (all)[pos], pos, mode);
pos = (pos + 1);
}
}
else
{
row = lm_step_cached_q(lm, kq, vq, ksc, vsc, next, (((long long)(all).size()) - 1), mode);
}
}
}
return out;
}
void lm_run_infer(const vector<string>& a)
{
string ckpt = flag_val(a, "--ckpt");
if ((ckpt == ""))
{
cordon_eprint("infer: --ckpt <model.cmodel> is required");
exit((int)(2));
}
string prompt = flag_val(a, "--prompt");
if ((prompt == ""))
{
prompt = "modula is";
}
long long gen_n = 40;
string gen_flag = flag_val(a, "--gen");
if ((gen_flag != ""))
{
gen_n = cordon_to_i64(gen_flag);
}
double temp = 0.0;
string temp_flag = flag_val(a, "--temp");
if ((temp_flag != ""))
{
temp = cordon_to_f64(temp_flag);
}
string topk_flag = flag_val(a, "--topk");
if ((topk_flag != ""))
{
LM_TOPK = cordon_to_i64(topk_flag);
}
string kv_flag = flag_val(a, "--kv");
if ((kv_flag != ""))
{
LM_KV_MODE = cordon_to_i64(kv_flag);
}
LMLoad loaded = lm_load_any(ckpt);
LM lm = (loaded).lm;
vector<long long> pids = tok_encode((lm).tok, prompt);
long long t0 = cordon_now_ms();
vector<long long> out = vector<long long>{};
if ((((flag_val(a, "--no-cache") == "1") || ((lm).experts > 0)) || ((lm).rope == 1)))
{
out = lm_generate(lm, pids, gen_n, temp);
cordon_print("mode: uncached (full window forward per token)");
}
else
{
if (((LM_KV_MODE == 8) || (LM_KV_MODE == 4)))
{
out = lm_generate_cached_q(lm, pids, gen_n, temp, LM_KV_MODE);
cordon_print((("mode: kv-cache (int" + to_string(LM_KV_MODE)) + "-quantised)"));
}
else
{
out = lm_generate_cached(lm, pids, gen_n, temp);
cordon_print("mode: kv-cache");
}
}
long long dt = (cordon_now_ms() - t0);
if ((LM_TOPK > 0))
{
cordon_print(("topk: " + to_string(LM_TOPK)));
}
cordon_print(("GENERATED: " + tok_decode((lm).tok, out)));
double per = 0.0;
if ((gen_n > 0))
{
per = ((dt * 1.0) / (gen_n * 1.0));
}
cordon_print((((((("infer: " + to_string(gen_n)) + " tokens in ") + to_string(dt)) + " ms (") + cordon_fmt((double)(per))) + " ms/token)"));
}
void pk_die(string why)
{
cordon_eprint(("packed: corrupt artifact: " + why));
exit((int)(1));
}
bool pk_bits_ok(long long bits)
{
return ((((bits == 1) || (bits == 2)) || (bits == 4)) || (bits == 8));
}
long long pk_expected_len(long long n, long long bits)
{
if ((bits == 8))
{
return n;
}
if ((bits == 4))
{
return ((n + 1) / 2);
}
if ((bits == 2))
{
return ((n + 3) / 4);
}
return ((n + 7) / 8);
}
string pk_chunk_digest(const PTensor& pt)
{
string meta = ((((((((((((pt).name + "|") + to_string((pt).rows)) + "|") + to_string((pt).cols)) + "|") + to_string((pt).bits)) + "|") + cordon_fmt((double)((pt).scale))) + "|") + to_string(((long long)((pt).payload).size()))) + "|");
return cordon_sha256((meta + (pt).payload));
}
long long pk_round(double v)
{
if ((v >= 0.0))
{
return ((long long)((v + 0.5)));
}
return (0 - ((long long)(((0.0 - v) + 0.5))));
}
long long pk_max_level(long long bits)
{
if ((bits == 8))
{
return 127;
}
if ((bits == 2))
{
return 1;
}
if ((bits == 1))
{
return 1;
}
return 7;
}
double pk_clip_abs(const vector<double>& data)
{
double mx = 0.0;
long long i = 0;
while ((i < ((long long)(data).size())))
{
double av = (data)[i];
if ((av < 0.0))
{
av = (0.0 - av);
}
if ((av > mx))
{
mx = av;
}
i = (i + 1);
}
if (((mx == 0.0) || (((long long)(data).size()) == 0)))
{
return mx;
}
vector<long long> bins = vector<long long>{};
long long b = 0;
while ((b < 4096))
{
(bins).push_back(0);
b = (b + 1);
}
i = 0;
while ((i < ((long long)(data).size())))
{
double av2 = (data)[i];
if ((av2 < 0.0))
{
av2 = (0.0 - av2);
}
long long idx = ((long long)(((av2 / mx) * 4095.0)));
if ((idx > 4095))
{
idx = 4095;
}
(bins)[idx] = ((bins)[idx] + 1);
i = (i + 1);
}
double target = (0.999 * (((long long)(data).size()) * 1.0));
long long cum = 0;
b = 0;
while ((b < 4096))
{
cum = (cum + (bins)[b]);
if (((cum * 1.0) >= target))
{
return ((((b + 1) * 1.0) * mx) / 4096.0);
}
b = (b + 1);
}
return mx;
}
PTensor pk_quantise(const vector<double>& data, long long bits)
{
return pk_quantise_sm(data, bits, 0);
}
PTensor pk_quantise_sm(const vector<double>& data, long long bits, long long smode)
{
if ((!pk_bits_ok(bits)))
{
pk_die(("pk_quantise: unsupported bit width " + to_string(bits)));
}
double mx = 0.0;
double sumabs = 0.0;
long long i = 0;
while ((i < ((long long)(data).size())))
{
double av = (data)[i];
if ((av < 0.0))
{
av = (0.0 - av);
}
sumabs = (sumabs + av);
if ((av > mx))
{
mx = av;
}
i = (i + 1);
}
double scale = 1.0;
if ((smode == 1))
{
if ((((long long)(data).size()) > 0))
{
scale = ((sumabs / (((long long)(data).size()) * 1.0)) / (pk_max_level(bits) * 1.0));
}
}
else
{
if ((smode == 2))
{
scale = (pk_clip_abs(data) / (pk_max_level(bits) * 1.0));
}
else
{
if ((bits == 8))
{
scale = (mx / 127.0);
}
else
{
if ((bits == 2))
{
scale = mx;
}
else
{
if ((bits == 1))
{
if ((((long long)(data).size()) > 0))
{
scale = (sumabs / (((long long)(data).size()) * 1.0));
}
}
else
{
scale = (mx / 7.0);
}
}
}
}
}
if ((scale == 0.0))
{
scale = 1.0;
}
return pk_pack_with_scale(data, bits, scale);
}
vector<double> pk_sort_abs64(const vector<double>& data)
{
vector<double> a = vector<double>{};
long long i = 0;
while ((i < ((long long)(data).size())))
{
double v = (data)[i];
if ((v < 0.0))
{
v = (0.0 - v);
}
(a).push_back(v);
i = (i + 1);
}
long long n = ((long long)(a).size());
vector<double> b = vector<double>{};
i = 0;
while ((i < n))
{
(b).push_back(0.0);
i = (i + 1);
}
long long width = 1;
while ((width < n))
{
long long lo = 0;
while ((lo < n))
{
long long mid = (lo + width);
if ((mid > n))
{
mid = n;
}
long long hi = (lo + (2 * width));
if ((hi > n))
{
hi = n;
}
long long x = lo;
long long y = mid;
long long z = lo;
while (((x < mid) && (y < hi)))
{
if (((a)[y] < (a)[x]))
{
(b)[z] = (a)[y];
y = (y + 1);
}
else
{
(b)[z] = (a)[x];
x = (x + 1);
}
z = (z + 1);
}
while ((x < mid))
{
(b)[z] = (a)[x];
x = (x + 1);
z = (z + 1);
}
while ((y < hi))
{
(b)[z] = (a)[y];
y = (y + 1);
z = (z + 1);
}
lo = (lo + (2 * width));
}
i = 0;
while ((i < n))
{
(a)[i] = (b)[i];
i = (i + 1);
}
width = (width * 2);
}
return a;
}
double pk_clip_scale(const vector<double>& data, long long bits)
{
long long n = ((long long)(data).size());
if ((n == 0))
{
return 1.0;
}
vector<double> sorted = pk_sort_abs64(data);
long long k = ((long long)((0.999 * ((n - 1) * 1.0))));
if ((k < 0))
{
k = 0;
}
if ((k > (n - 1)))
{
k = (n - 1);
}
double scale = ((sorted)[k] / 7.0);
if ((bits == 8))
{
scale = ((sorted)[k] / 127.0);
}
if ((scale == 0.0))
{
scale = 1.0;
}
return scale;
}
PTensor pk_quantise_mode(const vector<double>& data, long long bits, long long mode)
{
if ((mode == 0))
{
return pk_quantise(data, bits);
}
return pk_pack_with_scale(data, bits, pk_clip_scale(data, bits));
}
PTensor pk_pack_with_scale(const vector<double>& data, long long bits, double scale)
{
long long i = 0;
string payload = "";
if ((bits == 8))
{
i = 0;
while ((i < ((long long)(data).size())))
{
long long q = pk_round(((data)[i] / scale));
if ((q > 127))
{
q = 127;
}
if ((q < (-127)))
{
q = (-127);
}
payload = (payload + cordon_chr((q + 128)));
i = (i + 1);
}
}
else
{
if ((bits == 2))
{
i = 0;
while ((i < ((long long)(data).size())))
{
long long byte2 = 0;
long long k = 0;
while ((k < 4))
{
long long qk = 0;
if (((i + k) < ((long long)(data).size())))
{
qk = pk_round(((data)[(i + k)] / scale));
if ((qk > 1))
{
qk = 1;
}
if ((qk < (-2)))
{
qk = (-2);
}
}
long long place = 1;
long long e = 0;
while ((e < (3 - k)))
{
place = (place * 4);
e = (e + 1);
}
byte2 = (byte2 + ((qk + 2) * place));
k = (k + 1);
}
payload = (payload + cordon_chr(byte2));
i = (i + 4);
}
}
else
{
if ((bits == 1))
{
i = 0;
while ((i < ((long long)(data).size())))
{
long long byte1 = 0;
long long k2 = 0;
while ((k2 < 8))
{
long long bit = 0;
if (((i + k2) < ((long long)(data).size())))
{
if (((data)[(i + k2)] >= 0.0))
{
bit = 1;
}
}
long long place2 = 1;
long long e2 = 0;
while ((e2 < (7 - k2)))
{
place2 = (place2 * 2);
e2 = (e2 + 1);
}
byte1 = (byte1 + (bit * place2));
k2 = (k2 + 1);
}
payload = (payload + cordon_chr(byte1));
i = (i + 8);
}
}
else
{
i = 0;
while ((i < ((long long)(data).size())))
{
long long q1 = pk_round(((data)[i] / scale));
if ((q1 > 7))
{
q1 = 7;
}
if ((q1 < (-8)))
{
q1 = (-8);
}
long long q2 = 0;
if (((i + 1) < ((long long)(data).size())))
{
q2 = pk_round(((data)[(i + 1)] / scale));
if ((q2 > 7))
{
q2 = 7;
}
if ((q2 < (-8)))
{
q2 = (-8);
}
}
payload = (payload + cordon_chr((((q1 + 8) * 16) + (q2 + 8))));
i = (i + 2);
}
}
}
}
return PTensor{.name = "", .rows = 0, .cols = 0, .bits = bits, .scale = scale, .gsize = 0, .huff = 0, .vq = 0, .vqk = 0, .payload = payload, .resident = true};
}
PTensor pk_quantise_grp(const vector<double>& data, long long bits, long long gsize, double gclip, long long gmean)
{
long long n = ((long long)(data).size());
long long ngroups = 0;
if ((n > 0))
{
ngroups = (((n + gsize) - 1) / gsize);
}
vector<double> steps = vector<double>{};
double big = 0.0;
long long g = 0;
while ((g < ngroups))
{
long long s0 = (g * gsize);
long long e0 = (s0 + gsize);
if ((e0 > n))
{
e0 = n;
}
double gmax = 0.0;
double gsum = 0.0;
long long i = s0;
while ((i < e0))
{
double av = (data)[i];
if ((av < 0.0))
{
av = (0.0 - av);
}
gsum = (gsum + av);
if ((av > gmax))
{
gmax = av;
}
i = (i + 1);
}
double raw = gmax;
if (((gmean == 1) && (e0 > s0)))
{
raw = (gsum / ((e0 - s0) * 1.0));
}
if (((gclip > 0.0) && (e0 > s0)))
{
double cap = (gclip * (gsum / ((e0 - s0) * 1.0)));
if ((cap < raw))
{
raw = cap;
}
}
double step = raw;
if ((bits != 1))
{
step = (raw / (pk_max_level(bits) * 1.0));
}
(steps).push_back(step);
if ((step > big))
{
big = step;
}
g = (g + 1);
}
if ((big == 0.0))
{
big = 1.0;
}
string payload = "";
long long i2 = 0;
if ((bits == 8))
{
while ((i2 < n))
{
double st8 = (steps)[(i2 / gsize)];
if ((st8 == 0.0))
{
st8 = 1.0;
}
long long q8 = pk_round(((data)[i2] / st8));
if ((q8 > 127))
{
q8 = 127;
}
if ((q8 < (-127)))
{
q8 = (-127);
}
payload = (payload + cordon_chr((q8 + 128)));
i2 = (i2 + 1);
}
}
else
{
if ((bits == 2))
{
while ((i2 < n))
{
double st2 = (steps)[(i2 / gsize)];
if ((st2 == 0.0))
{
st2 = 1.0;
}
long long byte2 = 0;
long long k = 0;
while ((k < 4))
{
long long qk = 0;
if (((i2 + k) < n))
{
qk = pk_round(((data)[(i2 + k)] / st2));
if ((qk > 1))
{
qk = 1;
}
if ((qk < (-2)))
{
qk = (-2);
}
}
long long place = 1;
long long e = 0;
while ((e < (3 - k)))
{
place = (place * 4);
e = (e + 1);
}
byte2 = (byte2 + ((qk + 2) * place));
k = (k + 1);
}
payload = (payload + cordon_chr(byte2));
i2 = (i2 + 4);
}
}
else
{
if ((bits == 1))
{
while ((i2 < n))
{
long long byte1 = 0;
long long k2 = 0;
while ((k2 < 8))
{
long long bit = 0;
if (((i2 + k2) < n))
{
if (((data)[(i2 + k2)] >= 0.0))
{
bit = 1;
}
}
long long place2 = 1;
long long e2 = 0;
while ((e2 < (7 - k2)))
{
place2 = (place2 * 2);
e2 = (e2 + 1);
}
byte1 = (byte1 + (bit * place2));
k2 = (k2 + 1);
}
payload = (payload + cordon_chr(byte1));
i2 = (i2 + 8);
}
}
else
{
while ((i2 < n))
{
double st4 = (steps)[(i2 / gsize)];
if ((st4 == 0.0))
{
st4 = 1.0;
}
long long q1 = pk_round(((data)[i2] / st4));
if ((q1 > 7))
{
q1 = 7;
}
if ((q1 < (-8)))
{
q1 = (-8);
}
long long q2 = 0;
if (((i2 + 1) < n))
{
q2 = pk_round(((data)[(i2 + 1)] / st4));
if ((q2 > 7))
{
q2 = 7;
}
if ((q2 < (-8)))
{
q2 = (-8);
}
}
payload = (payload + cordon_chr((((q1 + 8) * 16) + (q2 + 8))));
i2 = (i2 + 2);
}
}
}
}
string blob = "";
g = 0;
while ((g < ngroups))
{
long long u = pk_round((((steps)[g] / big) * 2147483648.0));
if ((u > 2147483648))
{
u = 2147483648;
}
if ((u < 0))
{
u = 0;
}
blob = ((((blob + cordon_chr((u / 16777216))) + cordon_chr(((u / 65536) % 256))) + cordon_chr(((u / 256) % 256))) + cordon_chr((u % 256)));
g = (g + 1);
}
return PTensor{.name = "", .rows = 0, .cols = 0, .bits = bits, .scale = big, .gsize = gsize, .huff = 0, .vq = 0, .vqk = 0, .payload = (payload + blob), .resident = true};
}
long long pk_weights_bytes(const PTensor& pt)
{
return (((((pt).rows * (pt).cols) * (pt).bits) + 7) / 8);
}
double pk_elem_step(const PTensor& pt, long long idx)
{
if (((pt).gsize <= 0))
{
return (pt).scale;
}
long long grp = (idx / (pt).gsize);
long long off = (pk_weights_bytes(pt) + (grp * 4));
long long u = ((((((long long)(unsigned char)((pt).payload)[off]) * 16777216) + (((long long)(unsigned char)((pt).payload)[(off + 1)]) * 65536)) + (((long long)(unsigned char)((pt).payload)[(off + 2)]) * 256)) + ((long long)(unsigned char)((pt).payload)[(off + 3)]));
return (((u * 1.0) / 2147483648.0) * (pt).scale);
}
double pk_at(const PTensor& pt, long long idx)
{
if (((pt).vq > 0))
{
long long blk = (idx / (pt).vq);
long long pos = (idx % (pt).vq);
long long c = ((long long)(unsigned char)((pt).payload)[(((pt).vqk * (pt).vq) + blk)]);
return ((((long long)(unsigned char)((pt).payload)[((c * (pt).vq) + pos)]) - 128) * (pt).scale);
}
double sc = pk_elem_step(pt, idx);
if (((pt).bits == 8))
{
return ((((long long)(unsigned char)((pt).payload)[idx]) - 128) * sc);
}
if (((pt).bits == 2))
{
long long byte2 = ((long long)(unsigned char)((pt).payload)[(idx / 4)]);
long long pos2 = (idx % 4);
long long div2 = 1;
long long e = 0;
while ((e < (3 - pos2)))
{
div2 = (div2 * 4);
e = (e + 1);
}
long long v2 = ((byte2 / div2) % 4);
return ((v2 - 2) * sc);
}
if (((pt).bits == 1))
{
long long byte1 = ((long long)(unsigned char)((pt).payload)[(idx / 8)]);
long long pos1 = (idx % 8);
long long div1 = 1;
long long e1 = 0;
while ((e1 < (7 - pos1)))
{
div1 = (div1 * 2);
e1 = (e1 + 1);
}
long long b1 = ((byte1 / div1) % 2);
if ((b1 == 1))
{
return sc;
}
return (0.0 - sc);
}
if (((pt).bits == 2))
{
long long byte2 = ((long long)(unsigned char)((pt).payload)[(idx / 4)]);
long long pos2 = (idx % 4);
long long div2 = 1;
long long e = 0;
while ((e < (3 - pos2)))
{
div2 = (div2 * 4);
e = (e + 1);
}
long long v2 = ((byte2 / div2) % 4);
return ((v2 - 2) * (pt).scale);
}
if (((pt).bits == 1))
{
long long byte1 = ((long long)(unsigned char)((pt).payload)[(idx / 8)]);
long long pos1 = (idx % 8);
long long div1 = 1;
long long e1 = 0;
while ((e1 < (7 - pos1)))
{
div1 = (div1 * 2);
e1 = (e1 + 1);
}
long long b1 = ((byte1 / div1) % 2);
if ((b1 == 1))
{
return (pt).scale;
}
return (0.0 - (pt).scale);
}
long long byte = ((long long)(unsigned char)((pt).payload)[(idx / 2)]);
long long nib = (byte % 16);
if (((idx % 2) == 0))
{
nib = (byte / 16);
}
return ((nib - 8) * sc);
}
vector<double> pk_row(const PTensor& pt, long long r)
{
vector<double> out = vector<double>{};
long long j = 0;
while ((j < (pt).cols))
{
(out).push_back(pk_at(pt, ((r * (pt).cols) + j)));
j = (j + 1);
}
return out;
}
long long pk_find(const PModel& pm, string name)
{
long long i = 0;
while ((i < ((long long)((pm).tensors).size())))
{
if (((((pm).tensors)[i]).name == name))
{
return i;
}
i = (i + 1);
}
return (-1);
}
long long pk_payload_len(const PTensor& pt)
{
return ((long long)((pt).payload).size());
}
PTensor pk_read_chunk(string path, string want_digest)
{
PTensor bad = PTensor{.name = "", .rows = 0, .cols = 0, .bits = 0, .scale = 0.0, .gsize = 0, .huff = 0, .vq = 0, .vqk = 0, .payload = "", .resident = false};
if ((!cordon_file_exists(path)))
{
return bad;
}
string body = cordon_read_file(path);
long long hdr_end = (-1);
long long i = 0;
while (((i + 1) < ((long long)(body).size())))
{
if (((((long long)(unsigned char)(body)[i]) == 10) && (((long long)(unsigned char)(body)[(i + 1)]) == 10)))
{
hdr_end = i;
i = ((long long)(body).size());
}
i = (i + 1);
}
if ((hdr_end < 0))
{
return bad;
}
string header = cordon_substring(body, 0, hdr_end);
string payload = cordon_substring(body, (hdr_end + 2), ((((long long)(body).size()) - hdr_end) - 2));
vector<string> lines = str_split(header, 10);
string name = "";
long long rows = 0;
long long cols = 0;
long long bits = 0;
double scale = 0.0;
long long size = (-1);
string digest = "";
i = 0;
while ((i < ((long long)(lines).size())))
{
vector<string> ws = str_words((lines)[i]);
if (((((long long)(ws).size()) >= 2) && ((ws)[0] == "tensor")))
{
name = (ws)[1];
}
if (((((long long)(ws).size()) >= 3) && ((ws)[0] == "shape")))
{
rows = cordon_to_i64((ws)[1]);
cols = cordon_to_i64((ws)[2]);
}
if (((((long long)(ws).size()) >= 2) && ((ws)[0] == "encoding")))
{
if (((((long long)((ws)[1]).size()) <= 3) || (cordon_substring((ws)[1], 0, 3) != "int")))
{
return bad;
}
bits = cordon_to_i64(cordon_substring((ws)[1], 3, (((long long)((ws)[1]).size()) - 3)));
}
if (((((long long)(ws).size()) >= 2) && ((ws)[0] == "scale")))
{
scale = cordon_to_f64((ws)[1]);
}
if (((((long long)(ws).size()) >= 2) && ((ws)[0] == "size")))
{
size = cordon_to_i64((ws)[1]);
}
if (((((long long)(ws).size()) >= 2) && ((ws)[0] == "digest")))
{
digest = (ws)[1];
}
i = (i + 1);
}
if ((((name == "") || (rows <= 0)) || (cols <= 0)))
{
return bad;
}
if ((!pk_bits_ok(bits)))
{
return bad;
}
if (((size < 0) || (((long long)(payload).size()) != size)))
{
return bad;
}
if ((size != pk_expected_len((rows * cols), bits)))
{
return bad;
}
PTensor pt = PTensor{.name = name, .rows = rows, .cols = cols, .bits = bits, .scale = scale, .gsize = 0, .huff = 0, .vq = 0, .vqk = 0, .payload = payload, .resident = true};
if (((pk_chunk_digest(pt) != digest) || (digest != want_digest)))
{
return bad;
}
return pt;
}
bool pk_ensure(PModel& pm, long long idx)
{
if ((((pm).tensors)[idx]).resident)
{
(pm).hits = ((pm).hits + 1);
(pm).tick = ((pm).tick + 1);
((pm).last_used)[idx] = (pm).tick;
return true;
}
(pm).misses = ((pm).misses + 1);
PTensor pt = pk_read_chunk((((pm).chunkdir + "/") + ((pm).chunkfile)[idx]), ((pm).digest)[idx]);
if ((!(pt).resident))
{
(pm).rejected = ((pm).rejected + 1);
return false;
}
PTensor want = ((pm).tensors)[idx];
if (((((((pt).name != (want).name) || ((pt).rows != (want).rows)) || ((pt).cols != (want).cols)) || ((pt).bits != (want).bits)) || ((pt).scale != (want).scale)))
{
(pm).rejected = ((pm).rejected + 1);
return false;
}
long long need = ((long long)((pt).payload).size());
if ((need > (pm).capacity))
{
(pm).rejected = ((pm).rejected + 1);
return false;
}
while ((((pm).cache_used + need) > (pm).capacity))
{
long long victim = (-1);
long long vi = 0;
while ((vi < ((long long)((pm).tensors).size())))
{
if (((((pm).tensors)[vi]).resident && (!((pm).pinned)[vi])))
{
if (((victim < 0) || (((pm).last_used)[vi] < ((pm).last_used)[victim])))
{
victim = vi;
}
}
vi = (vi + 1);
}
if ((victim < 0))
{
(pm).rejected = ((pm).rejected + 1);
return false;
}
(pm).cache_used = ((pm).cache_used - ((long long)((((pm).tensors)[victim]).payload).size()));
PTensor gone = ((pm).tensors)[victim];
(gone).payload = "";
(gone).resident = false;
((pm).tensors)[victim] = gone;
(pm).evictions = ((pm).evictions + 1);
}
((pm).tensors)[idx] = pt;
(pm).cache_used = ((pm).cache_used + need);
if (((pm).cache_used > (pm).cache_high))
{
(pm).cache_high = (pm).cache_used;
}
(pm).loads = ((pm).loads + 1);
(pm).tick = ((pm).tick + 1);
((pm).last_used)[idx] = (pm).tick;
return true;
}
void pk_pin(PModel& pm, string name)
{
long long idx = pk_find(pm, name);
if ((idx >= 0))
{
((pm).pinned)[idx] = true;
}
}
vector<double> pk_matmul(PModel& pm, const vector<double>& a, long long n, string name)
{
long long idx = pk_find(pm, name);
if ((idx < 0))
{
cordon_eprint(("packed: missing tensor " + name));
exit((int)(1));
}
if ((!pk_ensure(pm, idx)))
{
cordon_eprint(("packed: tensor unavailable (chunk invalid or cache cannot admit): " + name));
exit((int)(1));
}
PTensor w = ((pm).tensors)[idx];
long long inn = (w).rows;
long long out = (w).cols;
vector<double> res = zeros_arr((n * out));
long long i = 0;
while ((i < inn))
{
vector<double> wrow = pk_row(w, i);
long long r = 0;
while ((r < n))
{
double av = (a)[((r * inn) + i)];
if ((av != 0.0))
{
long long j = 0;
while ((j < out))
{
(res)[((r * out) + j)] = ((res)[((r * out) + j)] + (av * (wrow)[j]));
j = (j + 1);
}
}
r = (r + 1);
}
i = (i + 1);
}
return res;
}
vector<double> pk_add_bias(PModel& pm, const vector<double>& a, long long n, long long d, string name)
{
long long idx = pk_find(pm, name);
if (((idx < 0) || (!pk_ensure(pm, idx))))
{
cordon_eprint(("packed: bias unavailable: " + name));
exit((int)(1));
}
vector<double> brow = pk_row(((pm).tensors)[idx], 0);
vector<double> out = vector<double>{};
long long i = 0;
while ((i < (n * d)))
{
(out).push_back(((a)[i] + (brow)[(i % d)]));
i = (i + 1);
}
return out;
}
vector<double> pk_add(const vector<double>& a, const vector<double>& b)
{
vector<double> out = vector<double>{};
long long i = 0;
while ((i < ((long long)(a).size())))
{
(out).push_back(((a)[i] + (b)[i]));
i = (i + 1);
}
return out;
}
vector<double> pk_ln(PModel& pm, const vector<double>& x, long long t, long long d, string gname, string bname)
{
long long gi = pk_find(pm, gname);
long long bi = pk_find(pm, bname);
if (((((gi < 0) || (bi < 0)) || (!pk_ensure(pm, gi))) || (!pk_ensure(pm, bi))))
{
cordon_eprint("packed: layernorm params unavailable");
exit((int)(1));
}
vector<double> g = pk_row(((pm).tensors)[gi], 0);
vector<double> b = pk_row(((pm).tensors)[bi], 0);
vector<double> out = zeros_arr((t * d));
long long r = 0;
while ((r < t))
{
double mean = 0.0;
long long j = 0;
while ((j < d))
{
mean = (mean + (x)[((r * d) + j)]);
j = (j + 1);
}
mean = (mean / (d * 1.0));
double varr = 0.0;
j = 0;
while ((j < d))
{
double xc = ((x)[((r * d) + j)] - mean);
varr = (varr + (xc * xc));
j = (j + 1);
}
varr = (varr / (d * 1.0));
double inv = std::pow((double)((varr + 0.00001)), (double)((0.0 - 0.5)));
j = 0;
while ((j < d))
{
(out)[((r * d) + j)] = (((((x)[((r * d) + j)] - mean) * inv) * (g)[j]) + (b)[j]);
j = (j + 1);
}
r = (r + 1);
}
return out;
}
vector<double> pk_softmax_row(const vector<double>& vals, long long start, long long n)
{
double mx = (vals)[start];
long long i = 1;
while ((i < n))
{
if (((vals)[(start + i)] > mx))
{
mx = (vals)[(start + i)];
}
i = (i + 1);
}
vector<double> out = vector<double>{};
double sum = 0.0;
i = 0;
while ((i < n))
{
double e = exp2(((vals)[(start + i)] - mx));
(out).push_back(e);
sum = (sum + e);
i = (i + 1);
}
i = 0;
while ((i < n))
{
(out)[i] = ((out)[i] / sum);
i = (i + 1);
}
return out;
}
vector<double> pk_forward(PModel& pm, const vector<long long>& ids)
{
long long t = ((long long)(ids).size());
long long d = (pm).width;
long long v = (pm).vocab;
long long ei = pk_find(pm, "emb");
if (((ei < 0) || (!pk_ensure(pm, ei))))
{
cordon_eprint("packed: embedding unavailable");
exit((int)(1));
}
vector<double> x = zeros_arr((t * d));
long long i = 0;
while ((i < t))
{
vector<double> row = pk_row(((pm).tensors)[ei], (ids)[i]);
long long j = 0;
while ((j < d))
{
(x)[((i * d) + j)] = (row)[j];
j = (j + 1);
}
i = (i + 1);
}
long long pi = pk_find(pm, "pos");
if ((pi >= 0))
{
if ((!pk_ensure(pm, pi)))
{
cordon_eprint("packed: positions unavailable");
exit((int)(1));
}
i = 0;
while ((i < t))
{
vector<double> prow = pk_row(((pm).tensors)[pi], i);
long long j2 = 0;
while ((j2 < d))
{
(x)[((i * d) + j2)] = ((x)[((i * d) + j2)] + (prow)[j2]);
j2 = (j2 + 1);
}
i = (i + 1);
}
}
long long hd = (d / (pm).heads);
double scale = (1.0 / std::sqrt((double)((hd * 1.0))));
long long li = 0;
while ((li < (pm).layers))
{
string p = (("l" + to_string(li)) + ".");
vector<double> h = pk_ln(pm, x, t, d, (p + "ln1g"), (p + "ln1b"));
vector<double> q = pk_matmul(pm, h, t, (p + "wq"));
vector<double> k = pk_matmul(pm, h, t, (p + "wk"));
vector<double> vv = pk_matmul(pm, h, t, (p + "wv"));
vector<double> attn = zeros_arr((t * d));
long long head = 0;
while ((head < (pm).heads))
{
long long off = (head * hd);
long long r = 0;
while ((r < t))
{
vector<double> scores = vector<double>{};
long long c = 0;
while ((c < t))
{
double s = 0.0;
long long e = 0;
while ((e < hd))
{
s = (s + ((q)[(((r * d) + off) + e)] * (k)[(((c * d) + off) + e)]));
e = (e + 1);
}
s = (s * scale);
if ((c > r))
{
s = (s - 1000000000.0);
}
(scores).push_back(s);
c = (c + 1);
}
vector<double> probs = pk_softmax_row(scores, 0, t);
long long e2 = 0;
while ((e2 < hd))
{
double acc = 0.0;
long long c2 = 0;
while ((c2 < t))
{
acc = (acc + ((probs)[c2] * (vv)[(((c2 * d) + off) + e2)]));
c2 = (c2 + 1);
}
(attn)[(((r * d) + off) + e2)] = acc;
e2 = (e2 + 1);
}
r = (r + 1);
}
head = (head + 1);
}
vector<double> attn_out = pk_matmul(pm, attn, t, (p + "wo"));
x = pk_add(x, attn_out);
vector<double> h2 = pk_ln(pm, x, t, d, (p + "ln2g"), (p + "ln2b"));
vector<double> y = pk_matmul(pm, h2, t, (p + "w1"));
y = pk_add_bias(pm, y, t, (4 * d), (p + "b1"));
i = 0;
while ((i < ((long long)(y).size())))
{
if (((y)[i] < 0.0))
{
(y)[i] = 0.0;
}
i = (i + 1);
}
y = pk_matmul(pm, y, t, (p + "w2"));
y = pk_add_bias(pm, y, t, d, (p + "b2"));
x = pk_add(x, y);
li = (li + 1);
}
vector<double> xf = pk_ln(pm, x, t, d, "lnfg", "lnfb");
if (((pm).tied == 1))
{
if ((!pk_ensure(pm, ei)))
{
cordon_eprint("packed: embedding unavailable for tied head");
exit((int)(1));
}
PTensor emb = ((pm).tensors)[ei];
vector<double> logits = zeros_arr((t * v));
long long r2 = 0;
while ((r2 < t))
{
long long tv = 0;
while ((tv < v))
{
vector<double> erow = pk_row(emb, tv);
double s2 = 0.0;
long long j3 = 0;
while ((j3 < d))
{
s2 = (s2 + ((xf)[((r2 * d) + j3)] * (erow)[j3]));
j3 = (j3 + 1);
}
(logits)[((r2 * v) + tv)] = s2;
tv = (tv + 1);
}
r2 = (r2 + 1);
}
return logits;
}
vector<double> logits2 = pk_matmul(pm, xf, t, "wout");
logits2 = pk_add_bias(pm, logits2, t, v, "bout");
return logits2;
}
double pk_window_loss(PModel& pm, const vector<long long>& window)
{
vector<long long> inputs = vector<long long>{};
long long i = 0;
while ((i < (pm).seq))
{
(inputs).push_back((window)[i]);
i = (i + 1);
}
vector<double> logits = pk_forward(pm, inputs);
double total = 0.0;
i = 0;
while ((i < (pm).seq))
{
vector<double> probs = pk_softmax_row(logits, (i * (pm).vocab), (pm).vocab);
total = (total - std::log((double)(((probs)[(window)[(i + 1)]] + 0.000000001))));
i = (i + 1);
}
return (total / ((pm).seq * 1.0));
}
double pk_eval_windows(PModel& pm, const vector<long long>& ids, long long windows)
{
double total = 0.0;
long long w = 0;
long long span = ((((long long)(ids).size()) - (pm).seq) - 1);
while ((w < windows))
{
long long start = 0;
if ((span > 0))
{
start = ((w * 113) % span);
start = (start - (start % 9));
}
vector<long long> window = vector<long long>{};
long long i = 0;
while ((i < ((pm).seq + 1)))
{
(window).push_back((ids)[(start + i)]);
i = (i + 1);
}
total = (total + pk_window_loss(pm, window));
w = (w + 1);
}
return (total / (windows * 1.0));
}
long long pk_argmax(const vector<double>& vals, long long start, long long n)
{
long long best = 0;
long long i = 1;
while ((i < n))
{
if (((vals)[(start + i)] > (vals)[(start + best)]))
{
best = i;
}
i = (i + 1);
}
return best;
}
vector<long long> pk_generate(PModel& pm, const vector<long long>& prompt, long long n, double temp)
{
vector<long long> window = vector<long long>{};
long long i = 0;
while ((i < (pm).seq))
{
(window).push_back(0);
i = (i + 1);
}
long long p = 0;
while ((p < ((long long)(prompt).size())))
{
long long w2 = 1;
while ((w2 < (pm).seq))
{
(window)[(w2 - 1)] = (window)[w2];
w2 = (w2 + 1);
}
(window)[((pm).seq - 1)] = (prompt)[p];
p = (p + 1);
}
vector<long long> out = vector<long long>{};
long long step = 0;
while ((step < n))
{
vector<double> logits = pk_forward(pm, window);
long long base = (((pm).seq - 1) * (pm).vocab);
long long next = 0;
if ((temp <= 0.05))
{
next = pk_argmax(logits, base, (pm).vocab);
}
else
{
vector<double> scaled = vector<double>{};
long long j = 0;
while ((j < (pm).vocab))
{
(scaled).push_back(((logits)[(base + j)] / temp));
j = (j + 1);
}
vector<double> probs = pk_softmax_row(scaled, 0, (pm).vocab);
double r = rand_uniform();
double acc = 0.0;
next = ((pm).vocab - 1);
j = 0;
while ((j < (pm).vocab))
{
acc = (acc + (probs)[j]);
if ((r < acc))
{
next = j;
j = (pm).vocab;
}
j = (j + 1);
}
}
(out).push_back(next);
long long w3 = 1;
while ((w3 < (pm).seq))
{
(window)[(w3 - 1)] = (window)[w3];
w3 = (w3 + 1);
}
(window)[((pm).seq - 1)] = next;
step = (step + 1);
}
return out;
}
long long pk_pow2(long long n)
{
long long v = 1;
long long i = 0;
while ((i < n))
{
v = (v * 2);
i = (i + 1);
}
return v;
}
void pk_msort(vector<long long>& s, vector<long long>& f, long long lo, long long hi)
{
if (((hi - lo) <= 1))
{
return;
}
long long mid = ((lo + hi) / 2);
pk_msort(s, f, lo, mid);
pk_msort(s, f, mid, hi);
vector<long long> ts = vector<long long>{};
vector<long long> tf = vector<long long>{};
long long i = lo;
long long j = mid;
while (((i < mid) && (j < hi)))
{
if (((f)[i] <= (f)[j]))
{
(ts).push_back((s)[i]);
(tf).push_back((f)[i]);
i = (i + 1);
}
else
{
(ts).push_back((s)[j]);
(tf).push_back((f)[j]);
j = (j + 1);
}
}
while ((i < mid))
{
(ts).push_back((s)[i]);
(tf).push_back((f)[i]);
i = (i + 1);
}
while ((j < hi))
{
(ts).push_back((s)[j]);
(tf).push_back((f)[j]);
j = (j + 1);
}
long long k = 0;
while ((k < ((long long)(ts).size())))
{
(s)[(lo + k)] = (ts)[k];
(f)[(lo + k)] = (tf)[k];
k = (k + 1);
}
}
vector<long long> pk_huff_lengths(const vector<long long>& freq, long long alpha)
{
vector<long long> lens = vector<long long>{};
long long i = 0;
while ((i < alpha))
{
(lens).push_back(0);
i = (i + 1);
}
vector<long long> ssym = vector<long long>{};
vector<long long> sfrq = vector<long long>{};
i = 0;
while ((i < alpha))
{
if (((freq)[i] > 0))
{
(ssym).push_back(i);
(sfrq).push_back((freq)[i]);
}
i = (i + 1);
}
long long n = ((long long)(ssym).size());
if ((n == 0))
{
return lens;
}
if ((n == 1))
{
(lens)[(ssym)[0]] = 1;
return lens;
}
pk_msort(ssym, sfrq, 0, n);
vector<long long> nf = vector<long long>{};
vector<long long> nl = vector<long long>{};
vector<long long> nr = vector<long long>{};
i = 0;
while ((i < n))
{
(nf).push_back((sfrq)[i]);
(nl).push_back((-1));
(nr).push_back((-1));
i = (i + 1);
}
long long li = 0;
long long ii = n;
long long created = n;
while ((created < ((2 * n) - 1)))
{
long long a = (-1);
long long b = (-1);
long long pick = 0;
while ((pick < 2))
{
long long take_leaf = 0;
if (((li < n) && (ii >= created)))
{
take_leaf = 1;
}
if ((((li < n) && (ii < created)) && ((nf)[li] <= (nf)[ii])))
{
take_leaf = 1;
}
if ((li >= n))
{
take_leaf = 0;
}
if ((take_leaf == 1))
{
if ((pick == 0))
{
a = li;
}
else
{
b = li;
}
li = (li + 1);
}
else
{
if ((pick == 0))
{
a = ii;
}
else
{
b = ii;
}
ii = (ii + 1);
}
pick = (pick + 1);
}
(nf).push_back(((nf)[a] + (nf)[b]));
(nl).push_back(a);
(nr).push_back(b);
created = (created + 1);
}
vector<long long> st_node = vector<long long>{};
vector<long long> st_dep = vector<long long>{};
(st_node).push_back(((2 * n) - 2));
(st_dep).push_back(0);
long long top = 1;
long long maxd = 0;
while ((top > 0))
{
top = (top - 1);
long long nd = (st_node)[top];
long long dp = (st_dep)[top];
if (((nl)[nd] < 0))
{
(lens)[(ssym)[nd]] = dp;
if ((dp > maxd))
{
maxd = dp;
}
}
else
{
if ((top == ((long long)(st_node).size())))
{
(st_node).push_back((nl)[nd]);
(st_dep).push_back((dp + 1));
}
else
{
(st_node)[top] = (nl)[nd];
(st_dep)[top] = (dp + 1);
}
top = (top + 1);
if ((top == ((long long)(st_node).size())))
{
(st_node).push_back((nr)[nd]);
(st_dep).push_back((dp + 1));
}
else
{
(st_node)[top] = (nr)[nd];
(st_dep)[top] = (dp + 1);
}
top = (top + 1);
}
}
if ((maxd > 24))
{
vector<long long> empty = vector<long long>{};
return empty;
}
return lens;
}
vector<long long> pk_huff_codes(const vector<long long>& lens, long long alpha)
{
vector<long long> codes = vector<long long>{};
long long i = 0;
while ((i < alpha))
{
(codes).push_back(0);
i = (i + 1);
}
vector<long long> order = vector<long long>{};
i = 0;
while ((i < alpha))
{
if (((lens)[i] > 0))
{
(order).push_back(i);
}
i = (i + 1);
}
long long a = 0;
while ((a < ((long long)(order).size())))
{
long long b = (a + 1);
while ((b < ((long long)(order).size())))
{
long long swap = 0;
if (((lens)[(order)[b]] < (lens)[(order)[a]]))
{
swap = 1;
}
if ((((lens)[(order)[b]] == (lens)[(order)[a]]) && ((order)[b] < (order)[a])))
{
swap = 1;
}
if ((swap == 1))
{
long long t = (order)[a];
(order)[a] = (order)[b];
(order)[b] = t;
}
b = (b + 1);
}
a = (a + 1);
}
long long code = 0;
long long prev_len = 0;
i = 0;
while ((i < ((long long)(order).size())))
{
long long s = (order)[i];
code = (code * pk_pow2(((lens)[s] - prev_len)));
(codes)[s] = code;
code = (code + 1);
prev_len = (lens)[s];
i = (i + 1);
}
return codes;
}
PkHuffTab pk_huff_tab(const vector<long long>& lens, long long alpha)
{
vector<long long> count = vector<long long>{};
long long i = 0;
while ((i < 25))
{
(count).push_back(0);
i = (i + 1);
}
i = 0;
while ((i < alpha))
{
if (((lens)[i] > 0))
{
(count)[(lens)[i]] = ((count)[(lens)[i]] + 1);
}
i = (i + 1);
}
vector<long long> first = vector<long long>{};
vector<long long> offset = vector<long long>{};
i = 0;
while ((i < 25))
{
(first).push_back(0);
(offset).push_back(0);
i = (i + 1);
}
long long code = 0;
long long off = 0;
long long ln = 1;
while ((ln < 25))
{
(first)[ln] = code;
(offset)[ln] = off;
off = (off + (count)[ln]);
code = ((code + (count)[ln]) * 2);
ln = (ln + 1);
}
vector<long long> sorted = vector<long long>{};
ln = 1;
while ((ln < 25))
{
i = 0;
while ((i < alpha))
{
if (((lens)[i] == ln))
{
(sorted).push_back(i);
}
i = (i + 1);
}
ln = (ln + 1);
}
return PkHuffTab{.count = count, .first = first, .offset = offset, .sorted = sorted};
}
void pk_bw_put(PkBitW& w, long long code, long long ln)
{
(w).acc = (((w).acc * pk_pow2(ln)) + code);
(w).nbits = ((w).nbits + ln);
while (((w).nbits >= 8))
{
long long sh = ((w).nbits - 8);
long long by = (((w).acc / pk_pow2(sh)) % 256);
(w).cur = ((w).cur + cordon_chr(by));
if ((((long long)((w).cur).size()) >= 8192))
{
((w).parts).push_back((w).cur);
(w).cur = "";
}
(w).acc = ((w).acc % pk_pow2(sh));
(w).nbits = sh;
}
}
string pk_bw_done(PkBitW& w)
{
if (((w).nbits > 0))
{
(w).cur = ((w).cur + cordon_chr(((w).acc * pk_pow2((8 - (w).nbits)))));
(w).acc = 0;
(w).nbits = 0;
}
if ((((long long)((w).cur).size()) > 0))
{
((w).parts).push_back((w).cur);
(w).cur = "";
}
return cordon_join((w).parts, "");
}
long long pk_br_bit(PkBitR& r)
{
if (((r).pos >= ((long long)((r).data).size())))
{
cordon_eprint("packed: Huffman bit stream overruns its tensor region");
exit((int)(1));
}
long long by = ((long long)(unsigned char)((r).data)[(r).pos]);
long long b = ((by / pk_pow2((7 - (r).bit))) % 2);
(r).bit = ((r).bit + 1);
if (((r).bit == 8))
{
(r).bit = 0;
(r).pos = ((r).pos + 1);
}
return b;
}
long long pk_tab_decode(PkBitR& r, const PkHuffTab& t)
{
long long code = 0;
long long ln = 1;
while ((ln < 25))
{
code = ((code * 2) + pk_br_bit(r));
long long idx = (code - ((t).first)[ln]);
if (((idx >= 0) && (idx < ((t).count)[ln])))
{
return ((t).sorted)[(((t).offset)[ln] + idx)];
}
ln = (ln + 1);
}
return (-1);
}
long long pk_rd_byte(PkRd& r)
{
if (((r).pos >= ((long long)((r).data).size())))
{
cordon_eprint("packed: Huffman code table overruns its tensor region");
exit((int)(1));
}
long long b = ((long long)(unsigned char)((r).data)[(r).pos]);
(r).pos = ((r).pos + 1);
return b;
}
long long pk_rd_varint(PkRd& r)
{
long long v = 0;
long long shift = 1;
long long done = 0;
while ((done == 0))
{
long long b = pk_rd_byte(r);
if ((b >= 128))
{
v = (v + ((b - 128) * shift));
shift = (shift * 128);
}
else
{
v = (v + (b * shift));
done = 1;
}
}
return v;
}
string pk_varint_str(long long v)
{
string out = "";
long long x = v;
long long done = 0;
while ((done == 0))
{
long long by = (x % 128);
x = (x / 128);
if ((x > 0))
{
out = (out + cordon_chr((by + 128)));
}
else
{
out = (out + cordon_chr(by));
done = 1;
}
}
return out;
}
long long pk_symbol(const PTensor& pt, long long j)
{
if (((pt).bits == 8))
{
return ((long long)(unsigned char)((pt).payload)[j]);
}
long long byte = ((long long)(unsigned char)((pt).payload)[(j / 2)]);
if (((j % 2) == 0))
{
return (byte / 16);
}
return (byte % 16);
}
PTensor pk_huff_encode(const PTensor& pt)
{
if ((((pt).gsize > 0) || ((pt).huff != 0)))
{
return pt;
}
if ((((pt).bits != 8) && ((pt).bits != 4)))
{
return pt;
}
long long n = ((pt).rows * (pt).cols);
if ((n <= 0))
{
return pt;
}
long long alpha = 256;
if (((pt).bits == 4))
{
alpha = 16;
}
vector<long long> freq = vector<long long>{};
long long i = 0;
while ((i < alpha))
{
(freq).push_back(0);
i = (i + 1);
}
long long j = 0;
while ((j < n))
{
long long s = pk_symbol(pt, j);
(freq)[s] = ((freq)[s] + 1);
j = (j + 1);
}
vector<long long> lens = pk_huff_lengths(freq, alpha);
if ((((long long)(lens).size()) != alpha))
{
return pt;
}
long long total_bits = 0;
i = 0;
while ((i < alpha))
{
total_bits = (total_bits + ((freq)[i] * (lens)[i]));
i = (i + 1);
}
string table = "";
long long nused = 0;
i = 0;
while ((i < alpha))
{
if (((freq)[i] > 0))
{
nused = (nused + 1);
}
i = (i + 1);
}
table = pk_varint_str(nused);
i = 0;
while ((i < alpha))
{
if (((freq)[i] > 0))
{
table = ((table + pk_varint_str(i)) + cordon_chr((lens)[i]));
}
i = (i + 1);
}
if (((((long long)(table).size()) + ((total_bits + 7) / 8)) >= ((long long)((pt).payload).size())))
{
return pt;
}
vector<long long> codes = pk_huff_codes(lens, alpha);
PkBitW w = PkBitW{.parts = vector<string>{}, .cur = "", .acc = 0, .nbits = 0};
j = 0;
while ((j < n))
{
long long s2 = pk_symbol(pt, j);
pk_bw_put(w, (codes)[s2], (lens)[s2]);
j = (j + 1);
}
string stream = pk_bw_done(w);
PTensor out = pt;
(out).payload = (table + stream);
(out).huff = 1;
return out;
}
string pk_huff_decode(string region, long long bits, long long n)
{
long long alpha = 256;
if ((bits == 4))
{
alpha = 16;
}
PkRd r = PkRd{.data = region, .pos = 0};
long long nused = pk_rd_varint(r);
vector<long long> lens = vector<long long>{};
long long i = 0;
while ((i < alpha))
{
(lens).push_back(0);
i = (i + 1);
}
i = 0;
while ((i < nused))
{
long long s = pk_rd_varint(r);
if (((s < 0) || (s >= alpha)))
{
cordon_eprint("packed: Huffman code table names a symbol outside the alphabet");
exit((int)(1));
}
(lens)[s] = pk_rd_byte(r);
i = (i + 1);
}
PkHuffTab tab = pk_huff_tab(lens, alpha);
PkBitR br = PkBitR{.data = region, .pos = (r).pos, .bit = 0};
vector<string> parts = vector<string>{};
string cur = "";
if ((bits == 8))
{
i = 0;
while ((i < n))
{
long long s = pk_tab_decode(br, tab);
if ((s < 0))
{
cordon_eprint("packed: Huffman stream does not decode");
exit((int)(1));
}
cur = (cur + cordon_chr(s));
if ((((long long)(cur).size()) >= 8192))
{
(parts).push_back(cur);
cur = "";
}
i = (i + 1);
}
}
else
{
i = 0;
while ((i < n))
{
long long s0 = pk_tab_decode(br, tab);
long long s1 = 8;
if (((i + 1) < n))
{
s1 = pk_tab_decode(br, tab);
}
if (((s0 < 0) || (s1 < 0)))
{
cordon_eprint("packed: Huffman stream does not decode");
exit((int)(1));
}
cur = (cur + cordon_chr(((s0 * 16) + s1)));
if ((((long long)(cur).size()) >= 8192))
{
(parts).push_back(cur);
cur = "";
}
i = (i + 2);
}
}
if ((((long long)(cur).size()) > 0))
{
(parts).push_back(cur);
}
return cordon_join(parts, "");
}
long long pk_huff_table_bytes(const PTensor& pt)
{
if (((pt).huff != 1))
{
return 0;
}
PkRd r = PkRd{.data = (pt).payload, .pos = 0};
long long nused = pk_rd_varint(r);
long long i = 0;
while ((i < nused))
{
long long s = pk_rd_varint(r);
long long l = pk_rd_byte(r);
i = (i + 1);
}
return (r).pos;
}
PModel pk_from_lm(const LM& lm, long long bits)
{
return pk_from_lm_sm(lm, bits, 0);
}
PModel pk_from_lm_grp(const LM& lm, long long bits, long long gsize, double gclip, long long gmean)
{
PModel pm = PModel{.vocab = (lm).vocab, .layers = (lm).layers, .width = (lm).width, .heads = (lm).heads, .seq = (lm).seq, .tied = (lm).tied, .bits = bits, .tok = (lm).tok, .tensors = vector<PTensor>{}, .chunkdir = "", .chunkfile = vector<string>{}, .digest = vector<string>{}, .capacity = 0, .cache_used = 0, .cache_high = 0, .tick = 0, .last_used = vector<long long>{}, .pinned = vector<bool>{}, .hits = 0, .misses = 0, .evictions = 0, .rejected = 0, .loads = 0};
long long i = 0;
while ((i < ((long long)((lm).params).size())))
{
TNode td = (TAPE)[((lm).params)[i]];
PTensor pt = pk_quantise_grp((td).data, bits, gsize, gclip, gmean);
(pt).name = ((lm).names)[i];
(pt).rows = ((td).shape)[0];
(pt).cols = 1;
if ((((long long)((td).shape).size()) > 1))
{
(pt).cols = ((td).shape)[1];
}
((pm).tensors).push_back(pt);
((pm).chunkfile).push_back("");
((pm).digest).push_back("");
((pm).last_used).push_back(0);
((pm).pinned).push_back(false);
i = (i + 1);
}
return pm;
}
PModel pk_from_lm_mode(const LM& lm, long long bits, long long mode)
{
PModel pm = PModel{.vocab = (lm).vocab, .layers = (lm).layers, .width = (lm).width, .heads = (lm).heads, .seq = (lm).seq, .tied = (lm).tied, .bits = bits, .tok = (lm).tok, .tensors = vector<PTensor>{}, .chunkdir = "", .chunkfile = vector<string>{}, .digest = vector<string>{}, .capacity = 0, .cache_used = 0, .cache_high = 0, .tick = 0, .last_used = vector<long long>{}, .pinned = vector<bool>{}, .hits = 0, .misses = 0, .evictions = 0, .rejected = 0, .loads = 0};
long long i = 0;
while ((i < ((long long)((lm).params).size())))
{
TNode td = (TAPE)[((lm).params)[i]];
PTensor pt = pk_quantise_mode((td).data, bits, mode);
(pt).name = ((lm).names)[i];
(pt).rows = ((td).shape)[0];
(pt).cols = 1;
if ((((long long)((td).shape).size()) > 1))
{
(pt).cols = ((td).shape)[1];
}
((pm).tensors).push_back(pt);
((pm).chunkfile).push_back("");
((pm).digest).push_back("");
((pm).last_used).push_back(0);
((pm).pinned).push_back(false);
i = (i + 1);
}
return pm;
}
PModel pk_from_lm_sm(const LM& lm, long long bits, long long smode)
{
PModel pm = PModel{.vocab = (lm).vocab, .layers = (lm).layers, .width = (lm).width, .heads = (lm).heads, .seq = (lm).seq, .tied = (lm).tied, .bits = bits, .tok = (lm).tok, .tensors = vector<PTensor>{}, .chunkdir = "", .chunkfile = vector<string>{}, .digest = vector<string>{}, .capacity = 0, .cache_used = 0, .cache_high = 0, .tick = 0, .last_used = vector<long long>{}, .pinned = vector<bool>{}, .hits = 0, .misses = 0, .evictions = 0, .rejected = 0, .loads = 0};
long long i = 0;
while ((i < ((long long)((lm).params).size())))
{
TNode td = (TAPE)[((lm).params)[i]];
PTensor pt = pk_quantise_sm((td).data, bits, smode);
(pt).name = ((lm).names)[i];
(pt).rows = ((td).shape)[0];
(pt).cols = 1;
if ((((long long)((td).shape).size()) > 1))
{
(pt).cols = ((td).shape)[1];
}
((pm).tensors).push_back(pt);
((pm).chunkfile).push_back("");
((pm).digest).push_back("");
((pm).last_used).push_back(0);
((pm).pinned).push_back(false);
i = (i + 1);
}
return pm;
}
bool pk_save(const PModel& pm, string path)
{
string hdr = "CPAK1\n";
hdr = (((((((((((((((hdr + "config vocab=") + to_string((pm).vocab)) + " layers=") + to_string((pm).layers)) + " width=") + to_string((pm).width)) + " heads=") + to_string((pm).heads)) + " seq=") + to_string((pm).seq)) + " tied=") + to_string((pm).tied)) + " bits=") + to_string((pm).bits)) + "\n");
long long m = 0;
while ((m < ((long long)(((pm).tok).ma).size())))
{
hdr = (((((hdr + "merge ") + to_string((((pm).tok).ma)[m])) + " ") + to_string((((pm).tok).mb)[m])) + "\n");
m = (m + 1);
}
string payloads = "";
long long i = 0;
while ((i < ((long long)((pm).tensors).size())))
{
PTensor pt = ((pm).tensors)[i];
string gpart = "";
if (((pt).gsize > 0))
{
gpart = (" g=" + to_string((pt).gsize));
}
string hpart = "";
if (((pt).huff == 1))
{
hpart = " h=1";
}
string vpart = "";
if (((pt).vq > 0))
{
vpart = (((" v=" + to_string((pt).vq)) + " k=") + to_string((pt).vqk));
}
hdr = ((((((((((((((((hdr + "tensor ") + (pt).name) + " ") + to_string((pt).rows)) + " ") + to_string((pt).cols)) + " ") + to_string((pt).bits)) + " ") + cordon_fmt((double)((pt).scale))) + " ") + to_string(((long long)((pt).payload).size()))) + gpart) + hpart) + vpart) + "\n");
payloads = (payloads + (pt).payload);
i = (i + 1);
}
hdr = (hdr + "ENDHDR\n");
return cordon_write_file(path, (hdr + payloads));
}
long long pk_find_marker(string body, string marker)
{
long long i = 0;
while (((i + ((long long)(marker).size())) <= ((long long)(body).size())))
{
if ((cordon_substring(body, i, ((long long)(marker).size())) == marker))
{
return i;
}
i = (i + 1);
}
return (-1);
}
PModel pk_parse_header(string hdr, string payload_region)
{
PModel pm = PModel{.vocab = 0, .layers = 0, .width = 0, .heads = 0, .seq = 0, .tied = 0, .bits = 8, .tok = Tok{.ma = vector<long long>{}, .mb = vector<long long>{}}, .tensors = vector<PTensor>{}, .chunkdir = "", .chunkfile = vector<string>{}, .digest = vector<string>{}, .capacity = 0, .cache_used = 0, .cache_high = 0, .tick = 0, .last_used = vector<long long>{}, .pinned = vector<bool>{}, .hits = 0, .misses = 0, .evictions = 0, .rejected = 0, .loads = 0};
vector<string> lines = str_split(hdr, 10);
if (((((long long)(lines).size()) == 0) || ((lines)[0] != "CPAK1")))
{
pk_die("missing CPAK1 magic line");
}
long long off = 0;
long long i = 0;
while ((i < ((long long)(lines).size())))
{
string line = (lines)[i];
if (((((long long)(line).size()) > 7) && (cordon_substring(line, 0, 7) == "config ")))
{
(pm).vocab = cfg_val(line, "vocab");
(pm).layers = cfg_val(line, "layers");
(pm).width = cfg_val(line, "width");
(pm).heads = cfg_val(line, "heads");
(pm).seq = cfg_val(line, "seq");
(pm).tied = cfg_val(line, "tied");
(pm).bits = cfg_val(line, "bits");
}
if (((((long long)(line).size()) > 6) && (cordon_substring(line, 0, 6) == "merge ")))
{
vector<string> ws = str_words(line);
if ((((long long)(ws).size()) < 3))
{
pk_die("truncated merge line in CPAK header");
}
long long ma = cordon_to_i64((ws)[1]);
long long mb = cordon_to_i64((ws)[2]);
if (((ma < 0) || (mb < 0)))
{
pk_die("negative merge id in CPAK header");
}
(((pm).tok).ma).push_back(ma);
(((pm).tok).mb).push_back(mb);
}
if (((((long long)(line).size()) > 7) && (cordon_substring(line, 0, 7) == "tensor ")))
{
vector<string> ws = str_words(line);
if ((((long long)(ws).size()) < 7))
{
pk_die("truncated tensor line in CPAK header");
}
long long trows = cordon_to_i64((ws)[2]);
long long tcols = cordon_to_i64((ws)[3]);
long long tbits = cordon_to_i64((ws)[4]);
long long plen = cordon_to_i64((ws)[6]);
if (((trows <= 0) || (tcols <= 0)))
{
pk_die((("tensor " + (ws)[1]) + " has a non-positive shape"));
}
if ((!pk_bits_ok(tbits)))
{
pk_die(((("tensor " + (ws)[1]) + " has unsupported bit width ") + to_string(tbits)));
}
if (((plen < 0) || ((off + plen) > ((long long)(payload_region).size()))))
{
pk_die((("tensor " + (ws)[1]) + " payload overruns the payload region (truncated file?)"));
}
PTensor pt = PTensor{.name = (ws)[1], .rows = trows, .cols = tcols, .bits = tbits, .scale = cordon_to_f64((ws)[5]), .gsize = 0, .huff = 0, .vq = 0, .vqk = 0, .payload = cordon_substring(payload_region, off, plen), .resident = true};
long long wi = 7;
while ((wi < ((long long)(ws).size())))
{
if (((((long long)((ws)[wi]).size()) > 2) && (cordon_substring((ws)[wi], 0, 2) == "g=")))
{
(pt).gsize = cordon_to_i64(cordon_substring((ws)[wi], 2, (((long long)((ws)[wi]).size()) - 2)));
}
if (((((long long)((ws)[wi]).size()) > 2) && (cordon_substring((ws)[wi], 0, 2) == "h=")))
{
(pt).huff = cordon_to_i64(cordon_substring((ws)[wi], 2, (((long long)((ws)[wi]).size()) - 2)));
}
if (((((long long)((ws)[wi]).size()) > 2) && (cordon_substring((ws)[wi], 0, 2) == "v=")))
{
(pt).vq = cordon_to_i64(cordon_substring((ws)[wi], 2, (((long long)((ws)[wi]).size()) - 2)));
}
if (((((long long)((ws)[wi]).size()) > 2) && (cordon_substring((ws)[wi], 0, 2) == "k=")))
{
(pt).vqk = cordon_to_i64(cordon_substring((ws)[wi], 2, (((long long)((ws)[wi]).size()) - 2)));
}
wi = (wi + 1);
}
if (((pt).huff == 1))
{
(pt).payload = pk_huff_decode((pt).payload, (pt).bits, ((pt).rows * (pt).cols));
(pt).huff = 0;
if (((((pt).bits == 8) || ((pt).bits == 4)) && (((long long)((pt).payload).size()) != pk_expected_len((trows * tcols), tbits))))
{
pk_die((("tensor " + (ws)[1]) + " decoded payload length does not match its shape and bit width"));
}
}
else
{
if (((pt).vq > 0))
{
if ((plen != (((pt).vqk * (pt).vq) + ((((trows * tcols) + (pt).vq) - 1) / (pt).vq))))
{
pk_die((("tensor " + (ws)[1]) + " payload length does not match its dictionary shape"));
}
}
else
{
if (((pt).gsize > 0))
{
long long ngroups = ((((trows * tcols) + (pt).gsize) - 1) / (pt).gsize);
if ((plen != (pk_expected_len((trows * tcols), tbits) + (4 * ngroups))))
{
pk_die((("tensor " + (ws)[1]) + " payload length does not match its shape, bit width and group count"));
}
}
else
{
if ((plen != pk_expected_len((trows * tcols), tbits)))
{
pk_die((("tensor " + (ws)[1]) + " payload length does not match its shape and bit width"));
}
}
}
}
off = (off + plen);
((pm).tensors).push_back(pt);
((pm).chunkfile).push_back("");
((pm).digest).push_back("");
((pm).last_used).push_back(0);
((pm).pinned).push_back(false);
}
i = (i + 1);
}
if ((off != ((long long)(payload_region).size())))
{
pk_die((((("payload accounting mismatch: tensor payloads total " + to_string(off)) + " bytes but the payload region is ") + to_string(((long long)(payload_region).size()))) + " bytes"));
}
if (((((((pm).vocab <= 0) || ((pm).width <= 0)) || ((pm).heads <= 0)) || ((pm).seq <= 0)) || ((pm).layers < 0)))
{
pk_die("CPAK config has non-positive vocab/width/heads/seq");
}
if ((((pm).width % (pm).heads) != 0))
{
pk_die("CPAK config width is not divisible by heads");
}
if ((!pk_bits_ok((pm).bits)))
{
pk_die(("CPAK config has unsupported bit width " + to_string((pm).bits)));
}
if ((((pm).tied != 0) && ((pm).tied != 1)))
{
pk_die("CPAK config tied flag is not 0 or 1");
}
long long mi = 0;
while ((mi < ((long long)(((pm).tok).ma).size())))
{
if ((((((pm).tok).ma)[mi] >= (pm).vocab) || ((((pm).tok).mb)[mi] >= (pm).vocab)))
{
pk_die("merge id out of range for the declared vocab");
}
mi = (mi + 1);
}
return pm;
}
PModel pk_load(string path)
{
string body = cordon_read_file(path);
if (((((long long)(body).size()) < 6) || (cordon_substring(body, 0, 6) != "CPAK1\n")))
{
cordon_eprint(("packed: not a CPAK1 file: " + path));
exit((int)(1));
}
long long pos = pk_find_marker(body, "ENDHDR\n");
if ((pos < 0))
{
cordon_eprint(("packed: not a CPAK1 file: " + path));
exit((int)(1));
}
string hdr = cordon_substring(body, 0, pos);
string payloads = cordon_substring(body, (pos + 7), ((((long long)(body).size()) - pos) - 7));
return pk_parse_header(hdr, payloads);
}
long long pk_total_params(const PModel& pm)
{
long long t = 0;
long long i = 0;
while ((i < ((long long)((pm).tensors).size())))
{
t = (t + ((((pm).tensors)[i]).rows * (((pm).tensors)[i]).cols));
i = (i + 1);
}
return t;
}
long long pk_total_payload(const PModel& pm)
{
long long t = 0;
long long i = 0;
while ((i < ((long long)((pm).tensors).size())))
{
t = (t + ((long long)((((pm).tensors)[i]).payload).size()));
i = (i + 1);
}
return t;
}
MemAcct mem_contract_1gb()
{
MemAcct m = MemAcct{.pool_names = vector<string>{}, .budgets = vector<long long>{}, .used = vector<long long>{}, .high = vector<long long>{}, .rejected = 0};
((m).pool_names).push_back("core");
((m).budgets).push_back(350000000);
((m).pool_names).push_back("chunks");
((m).budgets).push_back(250000000);
((m).pool_names).push_back("context");
((m).budgets).push_back(250000000);
((m).pool_names).push_back("runtime");
((m).budgets).push_back(100000000);
long long i = 0;
while ((i < 4))
{
((m).used).push_back(0);
((m).high).push_back(0);
i = (i + 1);
}
return m;
}
long long mem_pool(const MemAcct& m, string name)
{
long long i = 0;
while ((i < ((long long)((m).pool_names).size())))
{
if ((((m).pool_names)[i] == name))
{
return i;
}
i = (i + 1);
}
return (-1);
}
bool mem_charge(MemAcct& m, string name, long long bytes)
{
long long p = mem_pool(m, name);
if ((p < 0))
{
(m).rejected = ((m).rejected + 1);
return false;
}
if (((((m).used)[p] + bytes) > ((m).budgets)[p]))
{
(m).rejected = ((m).rejected + 1);
return false;
}
((m).used)[p] = (((m).used)[p] + bytes);
if ((((m).used)[p] > ((m).high)[p]))
{
((m).high)[p] = ((m).used)[p];
}
return true;
}
void mem_release(MemAcct& m, string name, long long bytes)
{
long long p = mem_pool(m, name);
if ((p >= 0))
{
((m).used)[p] = (((m).used)[p] - bytes);
if ((((m).used)[p] < 0))
{
((m).used)[p] = 0;
}
}
}
long long mem_total_used(const MemAcct& m)
{
long long t = 0;
long long i = 0;
while ((i < ((long long)((m).used).size())))
{
t = (t + ((m).used)[i]);
i = (i + 1);
}
return t;
}
string mem_report(const MemAcct& m)
{
string s = "memory accountant (budgets from the 1 GB contract):\n";
long long i = 0;
while ((i < ((long long)((m).pool_names).size())))
{
s = (((((((((s + "  pool ") + ((m).pool_names)[i]) + ": used ") + to_string(((m).used)[i])) + " / budget ") + to_string(((m).budgets)[i])) + " (high-water ") + to_string(((m).high)[i])) + ")\n");
i = (i + 1);
}
s = (((s + "  total charged ") + to_string(mem_total_used(m))) + " of 950000000 (plus 50000000 emergency headroom, never charged)\n");
s = ((s + "  refused charges: ") + to_string((m).rejected));
return s;
}
long long mem_peak_rss_kb()
{
if ((!cordon_file_exists("/proc/self/status")))
{
return (-1);
}
string body = cordon_read_file("/proc/self/status");
vector<string> lines = splitc(body, 10);
long long i = 0;
while ((i < ((long long)(lines).size())))
{
vector<string> ws = words_of((lines)[i]);
if (((((long long)(ws).size()) >= 2) && ((ws)[0] == "VmHWM:")))
{
return cordon_to_i64((ws)[1]);
}
i = (i + 1);
}
return (-1);
}
vector<string> splitc(string s, long long code)
{
vector<string> out = vector<string>{};
string cur = "";
long long i = 0;
while ((i < ((long long)(s).size())))
{
if ((((long long)(unsigned char)(s)[i]) == code))
{
(out).push_back(cur);
cur = "";
}
else
{
cur = (cur + cordon_chr(((long long)(unsigned char)(s)[i])));
}
i = (i + 1);
}
(out).push_back(cur);
return out;
}
vector<string> words_of(string s)
{
vector<string> out = vector<string>{};
string cur = "";
long long i = 0;
while ((i < ((long long)(s).size())))
{
long long ch = ((long long)(unsigned char)(s)[i]);
if (((ch == 32) || (ch == 9)))
{
if ((((long long)(cur).size()) > 0))
{
(out).push_back(cur);
cur = "";
}
}
else
{
cur = (cur + cordon_chr(ch));
}
i = (i + 1);
}
if ((((long long)(cur).size()) > 0))
{
(out).push_back(cur);
}
return out;
}
string field_of(string line, string key)
{
vector<string> ws = words_of(line);
string prefix = (key + "=");
long long i = 0;
while ((i < ((long long)(ws).size())))
{
if (((((long long)((ws)[i]).size()) > ((long long)(prefix).size())) && (cordon_substring((ws)[i], 0, ((long long)(prefix).size())) == prefix)))
{
return cordon_substring((ws)[i], ((long long)(prefix).size()), (((long long)((ws)[i]).size()) - ((long long)(prefix).size())));
}
i = (i + 1);
}
return "";
}
long long vd_round(double v)
{
if ((v >= 0.0))
{
return ((long long)((v + 0.5)));
}
return (0 - ((long long)(((0.0 - v) + 0.5))));
}
long long vd_bits_for(long long k)
{
long long b = 0;
long long p = 1;
while ((p < k))
{
p = (p * 2);
b = (b + 1);
}
return b;
}
long long vd_pow2(long long e)
{
long long r = 1;
long long i = 0;
while ((i < e))
{
r = (r * 2);
i = (i + 1);
}
return r;
}
void vd_msort(vector<long long>& s, vector<long long>& f, long long lo, long long hi)
{
if (((hi - lo) <= 1))
{
return;
}
long long mid = ((lo + hi) / 2);
vd_msort(s, f, lo, mid);
vd_msort(s, f, mid, hi);
vector<long long> ts = vector<long long>{};
vector<long long> tf = vector<long long>{};
long long i = lo;
long long j = mid;
while (((i < mid) && (j < hi)))
{
if (((f)[i] <= (f)[j]))
{
(ts).push_back((s)[i]);
(tf).push_back((f)[i]);
i = (i + 1);
}
else
{
(ts).push_back((s)[j]);
(tf).push_back((f)[j]);
j = (j + 1);
}
}
while ((i < mid))
{
(ts).push_back((s)[i]);
(tf).push_back((f)[i]);
i = (i + 1);
}
while ((j < hi))
{
(ts).push_back((s)[j]);
(tf).push_back((f)[j]);
j = (j + 1);
}
long long k = 0;
while ((k < ((long long)(ts).size())))
{
(s)[(lo + k)] = (ts)[k];
(f)[(lo + k)] = (tf)[k];
k = (k + 1);
}
}
vector<long long> vd_huff_lengths(const vector<long long>& freq, long long alpha)
{
vector<long long> lens = vector<long long>{};
long long i = 0;
while ((i < alpha))
{
(lens).push_back(0);
i = (i + 1);
}
vector<long long> ssym = vector<long long>{};
vector<long long> sfrq = vector<long long>{};
i = 0;
while ((i < alpha))
{
if (((freq)[i] > 0))
{
(ssym).push_back(i);
(sfrq).push_back((freq)[i]);
}
i = (i + 1);
}
long long n = ((long long)(ssym).size());
if ((n == 0))
{
return lens;
}
if ((n == 1))
{
(lens)[(ssym)[0]] = 1;
return lens;
}
vd_msort(ssym, sfrq, 0, n);
vector<long long> nf = vector<long long>{};
vector<long long> nl = vector<long long>{};
vector<long long> nr = vector<long long>{};
i = 0;
while ((i < n))
{
(nf).push_back((sfrq)[i]);
(nl).push_back((-1));
(nr).push_back((-1));
i = (i + 1);
}
long long li = 0;
long long ii = n;
long long created = n;
while ((created < ((2 * n) - 1)))
{
long long a = (-1);
long long b = (-1);
long long pick = 0;
while ((pick < 2))
{
long long take_leaf = 0;
if (((li < n) && (ii >= created)))
{
take_leaf = 1;
}
if ((((li < n) && (ii < created)) && ((nf)[li] <= (nf)[ii])))
{
take_leaf = 1;
}
if ((li >= n))
{
take_leaf = 0;
}
if ((take_leaf == 1))
{
if ((pick == 0))
{
a = li;
}
else
{
b = li;
}
li = (li + 1);
}
else
{
if ((pick == 0))
{
a = ii;
}
else
{
b = ii;
}
ii = (ii + 1);
}
pick = (pick + 1);
}
(nf).push_back(((nf)[a] + (nf)[b]));
(nl).push_back(a);
(nr).push_back(b);
created = (created + 1);
}
vector<long long> st_node = vector<long long>{};
vector<long long> st_dep = vector<long long>{};
(st_node).push_back(((2 * n) - 2));
(st_dep).push_back(0);
long long top = 1;
long long maxd = 0;
while ((top > 0))
{
top = (top - 1);
long long nd = (st_node)[top];
long long dp = (st_dep)[top];
if (((nl)[nd] < 0))
{
(lens)[(ssym)[nd]] = dp;
if ((dp > maxd))
{
maxd = dp;
}
}
else
{
if ((top == ((long long)(st_node).size())))
{
(st_node).push_back((nl)[nd]);
(st_dep).push_back((dp + 1));
}
else
{
(st_node)[top] = (nl)[nd];
(st_dep)[top] = (dp + 1);
}
top = (top + 1);
if ((top == ((long long)(st_node).size())))
{
(st_node).push_back((nr)[nd]);
(st_dep).push_back((dp + 1));
}
else
{
(st_node)[top] = (nr)[nd];
(st_dep)[top] = (dp + 1);
}
top = (top + 1);
}
}
if ((maxd > 24))
{
vector<long long> empty = vector<long long>{};
return empty;
}
return lens;
}
vector<long long> vd_huff_lengths_safe(const vector<long long>& freq, long long alpha)
{
vector<long long> lens = vd_huff_lengths(freq, alpha);
if ((((long long)(lens).size()) > 0))
{
return lens;
}
vector<long long> sm = vector<long long>{};
long long i = 0;
while ((i < alpha))
{
(sm).push_back(((freq)[i] + 1));
i = (i + 1);
}
lens = vd_huff_lengths(sm, alpha);
return lens;
}
double vd_entropy(const vector<long long>& freq, long long total)
{
double h = 0.0;
double ln2 = std::log((double)(2.0));
long long i = 0;
while ((i < ((long long)(freq).size())))
{
if (((freq)[i] > 0))
{
double p = (((freq)[i] * 1.0) / (total * 1.0));
h = (h - (p * (std::log((double)(p)) / ln2)));
}
i = (i + 1);
}
return h;
}
long long vd_huff_bits(const vector<long long>& freq, const vector<long long>& lens)
{
long long bits = 0;
long long i = 0;
while ((i < ((long long)(freq).size())))
{
bits = (bits + ((freq)[i] * (lens)[i]));
i = (i + 1);
}
return bits;
}
bool vd_kraft_ok(const vector<long long>& lens)
{
long long s = 0;
long long i = 0;
while ((i < ((long long)(lens).size())))
{
if (((lens)[i] > 0))
{
s = (s + vd_pow2((24 - (lens)[i])));
}
i = (i + 1);
}
return (s <= vd_pow2(24));
}
vector<double> ec_ratecost(const vector<long long>& counts, long long nblocks, long long nclust, double lambda)
{
vector<double> rc = vector<double>{};
double denom = ((nblocks * 1.0) + (0.5 * (nclust * 1.0)));
double ln2 = std::log((double)(2.0));
long long k = 0;
while ((k < nclust))
{
double p = ((((counts)[k] * 1.0) + 0.5) / denom);
(rc).push_back((lambda * (0.0 - (std::log((double)(p)) / ln2))));
k = (k + 1);
}
return rc;
}
ECCluster ec_cluster(const vector<double>& w, long long blksz, long long nclust, long long maxrounds, double lambda)
{
long long n = ((long long)(w).size());
long long nblocks = (n / blksz);
vector<double> cent = vector<double>{};
long long k = 0;
while ((k < nclust))
{
long long src = ((k * nblocks) / nclust);
long long j2 = 0;
while ((j2 < blksz))
{
(cent).push_back((w)[((src * blksz) + j2)]);
j2 = (j2 + 1);
}
k = (k + 1);
}
vector<long long> assign = vector<long long>{};
vector<double> errs = vector<double>{};
vector<long long> counts = vector<long long>{};
long long bi = 0;
while ((bi < nblocks))
{
(assign).push_back(0);
(errs).push_back(0.0);
bi = (bi + 1);
}
k = 0;
while ((k < nclust))
{
(counts).push_back(0);
k = (k + 1);
}
long long rounds = 0;
bool converged = false;
double inertia = 0.0;
long long changed = 0;
double movement = 0.0;
while (((rounds < maxrounds) && (!converged)))
{
vector<double> rc = ec_ratecost(counts, nblocks, nclust, lambda);
long long ch = 0;
inertia = 0.0;
bi = 0;
while ((bi < nblocks))
{
long long best = 0;
double bestc = (0.0 - 1.0);
double bestd = 0.0;
long long kk = 0;
long long boff = (bi * blksz);
while ((kk < nclust))
{
double rck = (rc)[kk];
if (((bestc < 0.0) || (rck < bestc)))
{
double d = 0.0;
long long j3 = 0;
bool dead = false;
long long coff = (kk * blksz);
while (((j3 < blksz) && (!dead)))
{
double diff = ((w)[(boff + j3)] - (cent)[(coff + j3)]);
d = (d + (diff * diff));
if (((bestc >= 0.0) && ((d + rck) >= bestc)))
{
dead = true;
}
j3 = (j3 + 1);
}
if ((!dead))
{
double cost = (d + rck);
if (((bestc < 0.0) || (cost < bestc)))
{
bestc = cost;
bestd = d;
best = kk;
}
}
}
kk = (kk + 1);
}
if (((assign)[bi] != best))
{
ch = (ch + 1);
(assign)[bi] = best;
}
(errs)[bi] = bestd;
inertia = (inertia + bestd);
bi = (bi + 1);
}
changed = ch;
k = 0;
while ((k < nclust))
{
(counts)[k] = 0;
k = (k + 1);
}
bi = 0;
while ((bi < nblocks))
{
(counts)[(assign)[bi]] = ((counts)[(assign)[bi]] + 1);
bi = (bi + 1);
}
vector<double> sums = vector<double>{};
k = 0;
while ((k < (nclust * blksz)))
{
(sums).push_back(0.0);
k = (k + 1);
}
bi = 0;
while ((bi < nblocks))
{
long long cc = (assign)[bi];
long long j4 = 0;
while ((j4 < blksz))
{
(sums)[((cc * blksz) + j4)] = ((sums)[((cc * blksz) + j4)] + (w)[((bi * blksz) + j4)]);
j4 = (j4 + 1);
}
bi = (bi + 1);
}
movement = 0.0;
k = 0;
while ((k < nclust))
{
if (((counts)[k] > 0))
{
long long j5 = 0;
while ((j5 < blksz))
{
double nv = ((sums)[((k * blksz) + j5)] / ((counts)[k] * 1.0));
double dv = (nv - (cent)[((k * blksz) + j5)]);
movement = (movement + (dv * dv));
(cent)[((k * blksz) + j5)] = nv;
j5 = (j5 + 1);
}
}
k = (k + 1);
}
k = 0;
while ((k < nclust))
{
if (((counts)[k] == 0))
{
long long worst = 0;
double we = (0.0 - 1.0);
long long b2 = 0;
while ((b2 < nblocks))
{
if (((errs)[b2] > we))
{
we = (errs)[b2];
worst = b2;
}
b2 = (b2 + 1);
}
long long j6 = 0;
while ((j6 < blksz))
{
(cent)[((k * blksz) + j6)] = (w)[((worst * blksz) + j6)];
j6 = (j6 + 1);
}
}
k = (k + 1);
}
rounds = (rounds + 1);
if ((((rounds % 10) == 0) || (rounds == 1)))
{
cordon_print(((((((((("  round " + to_string(rounds)) + " inertia ") + cordon_fmt((double)(inertia))) + " changed ") + to_string(changed)) + " movement ") + cordon_fmt((double)(movement))) + " idx_entropy ") + cordon_fmt((double)(vd_entropy(counts, nblocks)))));
}
if (((changed == 0) || (movement < 0.000000000001)))
{
converged = true;
}
}
vector<double> rcf = ec_ratecost(counts, nblocks, nclust, lambda);
inertia = 0.0;
bi = 0;
while ((bi < nblocks))
{
long long best = 0;
double bestc = (0.0 - 1.0);
double bestd = 0.0;
long long kk = 0;
long long boff = (bi * blksz);
while ((kk < nclust))
{
double rck = (rcf)[kk];
if (((bestc < 0.0) || (rck < bestc)))
{
double d = 0.0;
long long j3 = 0;
bool dead = false;
long long coff = (kk * blksz);
while (((j3 < blksz) && (!dead)))
{
double diff = ((w)[(boff + j3)] - (cent)[(coff + j3)]);
d = (d + (diff * diff));
if (((bestc >= 0.0) && ((d + rck) >= bestc)))
{
dead = true;
}
j3 = (j3 + 1);
}
if ((!dead))
{
double cost = (d + rck);
if (((bestc < 0.0) || (cost < bestc)))
{
bestc = cost;
bestd = d;
best = kk;
}
}
}
kk = (kk + 1);
}
(assign)[bi] = best;
inertia = (inertia + bestd);
bi = (bi + 1);
}
k = 0;
while ((k < nclust))
{
(counts)[k] = 0;
k = (k + 1);
}
bi = 0;
while ((bi < nblocks))
{
(counts)[(assign)[bi]] = ((counts)[(assign)[bi]] + 1);
bi = (bi + 1);
}
long long live = 0;
k = 0;
while ((k < nclust))
{
if (((counts)[k] > 0))
{
live = (live + 1);
}
k = (k + 1);
}
double ent = vd_entropy(counts, nblocks);
return ECCluster{.cent = cent, .assign = assign, .rounds = rounds, .changed_last = changed, .movement_last = movement, .inertia = inertia, .entropy_bits = ent, .live = live};
}
vector<double> vd_reconstruct(const vector<double>& cent, const vector<long long>& assign, long long blksz, long long nblocks)
{
vector<double> w2 = vector<double>{};
long long bi = 0;
while ((bi < nblocks))
{
long long cc = (assign)[bi];
long long j = 0;
while ((j < blksz))
{
(w2).push_back((cent)[((cc * blksz) + j)]);
j = (j + 1);
}
bi = (bi + 1);
}
return w2;
}
void vd_apply_flat(const LM& lm, const vector<vector<double>>& orig, const vector<double>& w2)
{
long long off = 0;
long long pi = 0;
while ((pi < ((long long)((lm).params).size())))
{
long long n = ((long long)((orig)[pi]).size());
vector<double> slice = vector<double>{};
long long j2 = 0;
while ((j2 < n))
{
(slice).push_back((w2)[(off + j2)]);
j2 = (j2 + 1);
}
tset_data(((lm).params)[pi], slice);
off = (off + n);
pi = (pi + 1);
}
}
void vd_restore(const LM& lm, const vector<vector<double>>& orig)
{
long long pi = 0;
while ((pi < ((long long)((lm).params).size())))
{
tset_data(((lm).params)[pi], (orig)[pi]);
pi = (pi + 1);
}
}
vector<double> vd_quant_i8(const vector<double>& cent, vector<long long>& qout)
{
double mx = 0.0;
long long ci = 0;
while ((ci < ((long long)(cent).size())))
{
double av = (cent)[ci];
if ((av < 0.0))
{
av = (0.0 - av);
}
if ((av > mx))
{
mx = av;
}
ci = (ci + 1);
}
double gs = (mx / 127.0);
if ((gs == 0.0))
{
gs = 1.0;
}
vector<double> centq = vector<double>{};
ci = 0;
while ((ci < ((long long)(cent).size())))
{
long long q = vd_round(((cent)[ci] / gs));
if ((q > 127))
{
q = 127;
}
if ((q < (-127)))
{
q = (-127);
}
(qout).push_back(q);
(centq).push_back(((q * 1.0) * gs));
ci = (ci + 1);
}
return centq;
}
vector<long long> vd_stage_bytes(const vector<long long>& assign, long long nclust, const vector<long long>& q, string tag)
{
long long nblocks = ((long long)(assign).size());
vector<long long> freq = vector<long long>{};
long long k = 0;
while ((k < nclust))
{
(freq).push_back(0);
k = (k + 1);
}
long long bi = 0;
while ((bi < nblocks))
{
(freq)[(assign)[bi]] = ((freq)[(assign)[bi]] + 1);
bi = (bi + 1);
}
long long idx_bits = vd_bits_for(nclust);
long long idx_raw = (((nblocks * idx_bits) + 7) / 8);
double ent = vd_entropy(freq, nblocks);
vector<long long> lens = vd_huff_lengths_safe(freq, nclust);
long long huff_ok = 1;
if (((((long long)(lens).size()) == 0) || (!vd_kraft_ok(lens))))
{
huff_ok = 0;
}
long long idx_huff = idx_raw;
if ((huff_ok == 1))
{
idx_huff = ((vd_huff_bits(freq, lens) + 7) / 8);
}
long long table_bytes = nclust;
long long cb_raw = (((long long)(q).size()) + 8);
vector<long long> qfreq = vector<long long>{};
k = 0;
while ((k < 256))
{
(qfreq).push_back(0);
k = (k + 1);
}
long long ci = 0;
while ((ci < ((long long)(q).size())))
{
(qfreq)[((q)[ci] + 128)] = ((qfreq)[((q)[ci] + 128)] + 1);
ci = (ci + 1);
}
double cb_ent = vd_entropy(qfreq, ((long long)(q).size()));
vector<long long> qlens = vd_huff_lengths_safe(qfreq, 256);
long long cb_huff = cb_raw;
if (((((long long)(qlens).size()) > 0) && vd_kraft_ok(qlens)))
{
cb_huff = ((vd_huff_bits(qfreq, qlens) + 7) / 8);
}
long long cb_table = 256;
long long total_raw = (idx_raw + cb_raw);
long long total_huffidx = ((idx_huff + table_bytes) + cb_raw);
long long total_full = (((idx_huff + table_bytes) + cb_huff) + cb_table);
cordon_print(((((((((((((((((((((((((("VDSTAGE " + tag) + " idx_entropy_bits ") + cordon_fmt((double)(ent))) + " idx_raw_bytes ") + to_string(idx_raw)) + " idx_huff_bytes ") + to_string(idx_huff)) + " idx_table_bytes ") + to_string(table_bytes)) + " huff_ok ") + to_string(huff_ok)) + " cb_entropy_bits ") + cordon_fmt((double)(cb_ent))) + " cb_raw_bytes ") + to_string(cb_raw)) + " cb_huff_bytes ") + to_string(cb_huff)) + " cb_table_bytes ") + to_string(cb_table)) + " stage_raw ") + to_string(total_raw)) + " stage_huffidx ") + to_string(total_huffidx)) + " stage_full ") + to_string(total_full)));
vector<long long> out = vector<long long>{};
(out).push_back(total_raw);
(out).push_back(total_huffidx);
(out).push_back(total_full);
return out;
}
long long ec_argmax(const vector<double>& vals, long long start, long long n)
{
long long best = 0;
double bv = (vals)[start];
long long i = 1;
while ((i < n))
{
if (((vals)[(start + i)] > bv))
{
bv = (vals)[(start + i)];
best = i;
}
i = (i + 1);
}
return best;
}
long long ec_tf_matches(const LM& lm, const vector<long long>& ids, const vector<long long>& ref_arg, long long nprefix, long long plen)
{
long long span = (((long long)(ids).size()) - plen);
long long m = 0;
long long k = 0;
while ((k < nprefix))
{
long long start = ((k * 104729) % span);
vector<long long> pfx = vector<long long>{};
long long i = 0;
while ((i < plen))
{
(pfx).push_back((ids)[(start + i)]);
i = (i + 1);
}
long long mark = tape_mark();
long long lh = lm_forward(lm, pfx);
vector<double> ldata = ((TAPE)[lh]).data;
i = 0;
while ((i < plen))
{
if ((ec_argmax(ldata, (i * (lm).vocab), (lm).vocab) == (ref_arg)[((k * plen) + i)]))
{
m = (m + 1);
}
i = (i + 1);
}
tape_rewind(mark);
k = (k + 1);
}
return m;
}
vector<long long> ec_tf_ref(const LM& lm, const vector<long long>& ids, long long nprefix, long long plen)
{
long long span = (((long long)(ids).size()) - plen);
vector<long long> ref = vector<long long>{};
long long k = 0;
while ((k < nprefix))
{
long long start = ((k * 104729) % span);
vector<long long> pfx = vector<long long>{};
long long i = 0;
while ((i < plen))
{
(pfx).push_back((ids)[(start + i)]);
i = (i + 1);
}
long long mark = tape_mark();
long long lh = lm_forward(lm, pfx);
vector<double> ldata = ((TAPE)[lh]).data;
i = 0;
while ((i < plen))
{
(ref).push_back(ec_argmax(ldata, (i * (lm).vocab), (lm).vocab));
i = (i + 1);
}
tape_rewind(mark);
k = (k + 1);
}
return ref;
}
void cordon_main()
{
vector<string> a = __cordon_args;
string ckpt = flag_val(a, "--ckpt");
string data_path = flag_val(a, "--data");
long long blksz = cordon_to_i64(flag_val(a, "--block"));
long long nclust = cordon_to_i64(flag_val(a, "--clusters"));
long long maxrounds = 60;
if ((flag_val(a, "--rounds") != ""))
{
maxrounds = cordon_to_i64(flag_val(a, "--rounds"));
}
double lambda = 0.0;
if ((flag_val(a, "--lambda") != ""))
{
lambda = cordon_to_f64(flag_val(a, "--lambda"));
}
long long do_tf = 1;
if ((flag_val(a, "--tforce") == "0"))
{
do_tf = 0;
}
if (((((ckpt == "") || (data_path == "")) || (blksz <= 0)) || (nclust <= 0)))
{
cordon_eprint("usage: vqec --ckpt <m.cmodel> --data <heldout.txt> --block <B> --clusters <K> [--rounds <R>] --lambda <L>");
exit((int)(2));
}
LMLoad loaded = lm_load_any(ckpt);
LM lm = (loaded).lm;
vector<vector<double>> orig = vector<vector<double>>{};
vector<double> w = vector<double>{};
long long pi = 0;
while ((pi < ((long long)((lm).params).size())))
{
vector<double> d = tdata_flat(((lm).params)[pi]);
(orig).push_back(d);
long long j = 0;
while ((j < ((long long)(d).size())))
{
(w).push_back((d)[j]);
j = (j + 1);
}
pi = (pi + 1);
}
long long n = ((long long)(w).size());
if (((n % blksz) != 0))
{
cordon_eprint(((("vqec: parameter count " + to_string(n)) + " not divisible by block size ") + to_string(blksz)));
exit((int)(1));
}
long long nblocks = (n / blksz);
vector<long long> ids = tok_encode((lm).tok, cordon_read_file(data_path));
double base = lm_eval_windows(lm, ids, 8);
cordon_print(((((("VQBASE heldout " + cordon_fmt((double)(base))) + " params ") + to_string(n)) + " tensors ") + to_string(((long long)((lm).params).size()))));
long long nprefix = 32;
long long plen = 64;
vector<long long> ref_arg = vector<long long>{};
if ((do_tf == 1))
{
ref_arg = ec_tf_ref(lm, ids, nprefix, plen);
}
cordon_print(((((((("ECVQ: B=" + to_string(blksz)) + " K=") + to_string(nclust)) + " lambda=") + cordon_fmt((double)(lambda))) + " rounds<=") + to_string(maxrounds)));
ECCluster c1 = ec_cluster(w, blksz, nclust, maxrounds, lambda);
double mse1 = ((c1).inertia / (n * 1.0));
vector<double> rec_f32 = vd_reconstruct((c1).cent, (c1).assign, blksz, nblocks);
vd_apply_flat(lm, orig, rec_f32);
double h_f32 = lm_eval_windows(lm, ids, 8);
vd_restore(lm, orig);
vector<long long> q1 = vector<long long>{};
vector<double> centq1 = vd_quant_i8((c1).cent, q1);
vector<double> rec_i8 = vd_reconstruct(centq1, (c1).assign, blksz, nblocks);
vd_apply_flat(lm, orig, rec_i8);
double h_i8 = lm_eval_windows(lm, ids, 8);
long long tf_m = (-1);
long long tf_n = 0;
if ((do_tf == 1))
{
tf_n = (nprefix * plen);
tf_m = ec_tf_matches(lm, ids, ref_arg, nprefix, plen);
}
vd_restore(lm, orig);
long long header = 1024;
vector<long long> s1 = vd_stage_bytes((c1).assign, nclust, q1, "s1");
long long t1_full = ((s1)[2] + header);
cordon_print(((((((((((((((((((((((((((((((((((((("VQEC block " + to_string(blksz)) + " clusters ") + to_string(nclust)) + " lambda ") + cordon_fmt((double)(lambda))) + " rounds ") + to_string((c1).rounds)) + " changed_last ") + to_string((c1).changed_last)) + " live ") + to_string((c1).live)) + " dead ") + to_string((nclust - (c1).live))) + " idx_entropy_bits ") + cordon_fmt((double)((c1).entropy_bits))) + " mse_per_weight ") + cordon_fmt((double)(mse1))) + " baseline ") + cordon_fmt((double)(base))) + " heldout_f32cb ") + cordon_fmt((double)(h_f32))) + " dev_f32cb ") + cordon_fmt((double)((h_f32 - base)))) + " heldout_i8cb ") + cordon_fmt((double)(h_i8))) + " dev_i8cb ") + cordon_fmt((double)((h_i8 - base)))) + " total_full ") + to_string(t1_full)) + " ppb_full ") + cordon_fmt((double)(((n * 1.0) / (t1_full * 1.0))))) + " tforce_m ") + to_string(tf_m)) + " tforce_n ") + to_string(tf_n)) + " vmhwm_kb ") + to_string(mem_peak_rss_kb())));
}
int main(int argc, char** argv) {
__cordon_args.assign(argv + 1, argv + argc);
cordon_main();
return 0;
}
