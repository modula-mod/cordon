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
void cordon_main()
{
vector<string> a = __cordon_args;
if ((((long long)(a).size()) < 2))
{
cordon_eprint("usage: eval_tool <ckpt.cmodel> <heldout.txt> [prompt]");
exit((int)(1));
}
string ckpt = (a)[0];
string data = (a)[1];
string prompt = "The ";
if ((((long long)(a).size()) >= 3))
{
prompt = (a)[2];
}
LMLoad loaded = lm_load_any(ckpt);
long long total_params = 0;
long long i = 0;
while ((i < ((long long)(((loaded).lm).params).size())))
{
total_params = (total_params + ((long long)(((TAPE)[(((loaded).lm).params)[i]]).data).size()));
i = (i + 1);
}
string corpus = cordon_read_file(data);
vector<long long> ids = tok_encode_fast(((loaded).lm).tok, corpus);
double loss8 = lm_eval_windows((loaded).lm, ids, 8);
double loss32 = lm_eval_windows((loaded).lm, ids, 32);
cordon_print(("PARAMS " + to_string(total_params)));
cordon_print(("TENSORS " + to_string(((long long)(((loaded).lm).params).size()))));
cordon_print(("MERGES " + to_string(((long long)((((loaded).lm).tok).ma).size()))));
cordon_print(("EVAL8 " + cordon_fmt((double)(loss8))));
cordon_print(("EVAL32 " + cordon_fmt((double)(loss32))));
vector<long long> pids = tok_encode_fast(((loaded).lm).tok, prompt);
vector<long long> out_g = lm_generate((loaded).lm, pids, 48, 0.0);
cordon_print((("SAMPLE_GREEDY: " + prompt) + tok_decode(((loaded).lm).tok, out_g)));
vector<long long> out_s = lm_generate((loaded).lm, pids, 48, 0.7);
cordon_print((("SAMPLE_T07: " + prompt) + tok_decode(((loaded).lm).tok, out_s)));
}
int main(int argc, char** argv) {
__cordon_args.assign(argv + 1, argv + argc);
cordon_main();
return 0;
}
