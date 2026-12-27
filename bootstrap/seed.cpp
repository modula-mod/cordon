// Cordon bootstrap seed — a minimal transpiler from Cordon-S (the
// documented bootstrap subset, docs/BOOTSTRAP.md) to C++20, in a single
// dependency-free file. This is NOT the Cordon compiler (ADR-003): it has
// no checker and no AI-declaration support. Its only job is to compile
// compiler/cordon.cor — the real compiler, written in Cordon — the first
// time. After that, Cordon compiles itself (fixpoint proof in
// docs/BOOTSTRAP.md).
//
// Usage: seed <input.cor> <output.cpp>
#include <cctype>
#include <charconv>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <iostream>
#include <map>
#include <set>
#include <sstream>
#include <string>
#include <vector>
using namespace std;

[[noreturn]] void fail(const string& msg, int line, int col) {
    fprintf(stderr, "seed: %d:%d: error: %s\n", line, col, msg.c_str());
    exit(1);
}

// ---------------- Lexer ----------------
struct Token {
    string kind; // IDENT INT FLOAT STRING KW SYM EOF
    string value;
    int line, col;
};

static const set<string> KEYWORDS = {
    "fn","let","var","return","if","else","while","for","in","true","false",
    "struct","enum","trait","model","train","evaluate","improve","deploy",
    "import","from","as","break","continue","global"};

vector<Token> tokenize(const string& src) {
    vector<Token> out;
    size_t i = 0; int line = 1, col = 1;
    auto adv = [&](size_t n) {
        for (size_t k = 0; k < n; k++) {
            if (i < src.size() && src[i] == '\n') { line++; col = 1; } else col++;
            i++;
        }
    };
    while (i < src.size()) {
        char ch = src[i];
        if (ch==' '||ch=='\t'||ch=='\r'||ch=='\n') { adv(1); continue; }
        if (src.compare(i, 2, "//") == 0) { while (i < src.size() && src[i] != '\n') adv(1); continue; }
        int sl = line, sc = col;
        if (isalpha((unsigned char)ch) || ch == '_') {
            size_t j = i;
            while (j < src.size() && (isalnum((unsigned char)src[j]) || src[j] == '_')) j++;
            string w = src.substr(i, j - i);
            adv(j - i);
            out.push_back({KEYWORDS.count(w) ? "KW" : "IDENT", w, sl, sc});
            continue;
        }
        if (isdigit((unsigned char)ch)) {
            size_t j = i; bool dot = false;
            while (j < src.size() && (isdigit((unsigned char)src[j]) || (src[j] == '.' && !dot))) {
                if (src[j] == '.') {
                    if (j + 1 < src.size() && src[j + 1] == '.') break;
                    dot = true;
                }
                j++;
            }
            if (j < src.size() && (src[j] == 'e' || src[j] == 'E')) {
                size_t k = j + 1;
                if (k < src.size() && (src[k] == '+' || src[k] == '-')) k++;
                if (k < src.size() && isdigit((unsigned char)src[k])) {
                    while (k < src.size() && isdigit((unsigned char)src[k])) k++;
                    j = k;
                }
            }
            string t = src.substr(i, j - i);
            adv(j - i);
            bool isfloat = dot || t.find('e') != string::npos || t.find('E') != string::npos;
            out.push_back({isfloat ? "FLOAT" : "INT", t, sl, sc});
            continue;
        }
        if (ch == '"') {
            size_t j = i + 1; string buf;
            while (j < src.size() && src[j] != '"') {
                if (src[j] == '\\' && j + 1 < src.size()) {
                    char e = src[j + 1];
                    buf += (e == 'n') ? '\n' : (e == 't') ? '\t' : e;
                    j += 2;
                } else { buf += src[j]; j++; }
            }
            if (j >= src.size()) fail("unterminated string literal", sl, sc);
            adv(j - i + 1);
            out.push_back({"STRING", buf, sl, sc});
            continue;
        }
        string two = src.substr(i, 2);
        static const set<string> TWO = {"==","!=","<=",">=","&&","||","->",".."};
        if (TWO.count(two)) { adv(2); out.push_back({"SYM", two, sl, sc}); continue; }
        static const string ONE = "(){}[]<>:;,.=+-*/%!@";
        if (ONE.find(ch) != string::npos) { adv(1); out.push_back({"SYM", string(1, ch), sl, sc}); continue; }
        fail(string("unexpected character '") + ch + "'", sl, sc);
    }
    out.push_back({"EOF", "", line, col});
    return out;
}

// ---------------- AST ----------------
// kinds: Program Fn Struct AIDecl Prop Let Assign Return If While Break
// Continue ExprStmt IntLit FloatLit StrLit BoolLit Ident Binary Unary Call
// Index Member ArrayLit StructLit Type
struct Node {
    string kind;
    string text;          // name / operator / literal text / type name
    vector<Node> children;
    vector<pair<string, Node>> fields; // struct-literal fields / call kwargs / fn params use children+text
    int line = 0, col = 0;
};
using N = Node;

static N mk(const string& kind, const Token& t) { N n; n.kind = kind; n.line = t.line; n.col = t.col; return n; }

// ---------------- Parser ----------------
struct Parser {
    vector<Token> toks;
    size_t pos = 0;
    bool noStructLit = false; // inside if/while conditions, '{' opens a block (Rust's rule)
    const Token& peek(int ahead = 0) const {
        size_t idx = pos + (size_t)ahead;
        if (idx >= toks.size()) idx = toks.size() - 1;
        return toks[idx];
    }
    Token next() { Token t = toks[pos]; if (pos < toks.size() - 1) pos++; return t; }
    bool atSym(const string& s) const { return peek().kind == "SYM" && peek().value == s; }
    bool atKw(const string& s) const { return peek().kind == "KW" && peek().value == s; }
    Token expectSym(const string& s) {
        if (!atSym(s)) fail("expected '" + s + "', found '" + peek().value + "'", peek().line, peek().col);
        return next();
    }
    Token expectIdent(const string& what) {
        if (peek().kind != "IDENT") fail("expected " + what + ", found '" + peek().value + "'", peek().line, peek().col);
        return next();
    }

    N parseProgram() {
        N prog; prog.kind = "Program"; prog.line = 1; prog.col = 1;
        while (peek().kind != "EOF") prog.children.push_back(parseDecl());
        return prog;
    }
    N parseDecl() {
        Token t = peek();
        if (t.kind == "KW" && t.value == "fn") return parseFn();
        if (t.kind == "KW" && t.value == "struct") return parseStruct();
        if (t.kind == "KW" && t.value == "global") {
            next();
            N g = mk("Global", t);
            g.text = expectIdent("global name").value;
            expectSym(":");
            g.children.push_back(parseType());
            expectSym("=");
            g.children.push_back(parseExpr());
            expectSym(";");
            return g;
        }
        static const set<string> AI = {"model","train","evaluate","improve","deploy"};
        if (t.kind == "KW" && AI.count(t.value)) return parseAIDecl();
        fail("expected a declaration, found '" + t.value + "'", t.line, t.col);
    }
    N parseFn() {
        Token kw = next();
        N fn = mk("Fn", kw);
        fn.text = expectIdent("function name").value;
        expectSym("(");
        if (!atSym(")")) {
            while (true) {
                bool mut = false;
                if (atKw("var")) { next(); mut = true; }
                Token pname = expectIdent("parameter name");
                expectSym(":");
                N param = mk("Param", pname); param.text = pname.value;
                N flag; flag.kind = "Flag"; flag.text = mut ? "1" : "0";
                param.fields.push_back({"mutable", flag});
                param.children.push_back(parseType());
                fn.children.push_back(param);
                if (atSym(",")) { next(); continue; }
                break;
            }
        }
        expectSym(")");
        N body;
        if (atSym("->")) {
            next();
            N ret = mk("ReturnType", kw); ret.children.push_back(parseType());
            fn.children.push_back(ret);
        }
        body = parseBlock();
        fn.children.push_back(body);
        return fn;
    }
    N parseStruct() {
        Token kw = next();
        N st = mk("Struct", kw);
        st.text = expectIdent("struct name").value;
        expectSym("{");
        while (!atSym("}")) {
            Token fname = expectIdent("field name");
            expectSym(":");
            N f = mk("Field", fname); f.text = fname.value;
            f.children.push_back(parseType());
            st.children.push_back(f);
            if (atSym(";") || atSym(",")) next();
        }
        expectSym("}");
        return st;
    }
    N parseAIDecl() {
        Token kw = next();
        N d = mk("AIDecl", kw); d.text = kw.value; // kind in text, target in fields[0]
        Token target = expectIdent("target name");
        d.fields.push_back({"__target", [&]{ N n = mk("Ident", target); n.text = target.value; return n; }()});
        expectSym("{");
        while (!atSym("}")) {
            Token pname = expectIdent("property name");
            expectSym(":");
            N prop = mk("Prop", pname); prop.text = pname.value;
            prop.children.push_back(parseExpr());
            expectSym(";");
            d.children.push_back(prop);
        }
        expectSym("}");
        return d;
    }
    N parseType() {
        Token t = peek();
        if (t.kind != "IDENT") fail("expected a type, found '" + t.value + "'", t.line, t.col);
        next();
        N ty = mk("Type", t); ty.text = t.value;
        if (atSym("<")) {
            next();
            while (true) {
                ty.children.push_back(parseTypeArg());
                if (atSym(",")) { next(); continue; }
                break;
            }
            expectSym(">");
        }
        return ty;
    }
    N parseTypeArg() {
        Token t = peek();
        if (atSym("[")) {
            next();
            N list = mk("DimList", t);
            while (true) {
                list.children.push_back(parseTypeArg());
                if (atSym(",")) { next(); continue; }
                break;
            }
            expectSym("]");
            return list;
        }
        if (t.kind == "INT") { next(); N n = mk("IntLit", t); n.text = t.value; return n; }
        if (t.kind == "IDENT") return parseType();
        fail("unexpected token in type arguments: '" + t.value + "'", t.line, t.col);
    }
    N parseBlock() {
        Token open = expectSym("{");
        N block = mk("Block", open);
        while (!atSym("}")) {
            if (peek().kind == "EOF") fail("unterminated block", peek().line, peek().col);
            block.children.push_back(parseStmt());
        }
        expectSym("}");
        return block;
    }
    bool looksLikeAssign() {
        // IDENT ( '[' ... ']' | '.' IDENT )* '='  (but not '==')
        if (peek().kind != "IDENT") return false;
        size_t save = pos;
        pos++;
        while (true) {
            if (atSym("[")) {
                int depth = 0;
                do {
                    if (atSym("[")) depth++;
                    else if (atSym("]")) depth--;
                    pos++;
                } while (depth > 0 && peek().kind != "EOF");
                continue;
            }
            if (atSym(".")) { pos++; if (peek().kind == "IDENT") pos++; continue; }
            break;
        }
        bool result = atSym("=");
        pos = save;
        return result;
    }
    N parseStmt() {
        Token t = peek();
        if (t.kind == "KW" && (t.value == "let" || t.value == "var")) {
            next();
            Token name = expectIdent("variable name");
            N s = mk("Let", t); s.text = name.value;
            s.fields.push_back({"mutable", [&]{ N n; n.kind = "Flag"; n.text = (t.value == "var") ? "1" : "0"; return n; }()});
            if (atSym(":")) { next(); s.children.push_back(parseType()); }
            expectSym("=");
            s.children.push_back(parseExpr());
            expectSym(";");
            return s;
        }
        if (t.kind == "KW" && t.value == "return") {
            next();
            N s = mk("Return", t);
            if (!atSym(";")) s.children.push_back(parseExpr());
            expectSym(";");
            return s;
        }
        if (t.kind == "KW" && t.value == "if") {
            next();
            N s = mk("If", t);
            bool save = noStructLit; noStructLit = true;
            s.children.push_back(parseExpr());
            noStructLit = save;
            s.children.push_back(parseBlock());
            if (atKw("else")) { next(); s.children.push_back(parseBlock()); }
            return s;
        }
        if (t.kind == "KW" && t.value == "while") {
            next();
            N s = mk("While", t);
            bool save = noStructLit; noStructLit = true;
            s.children.push_back(parseExpr());
            noStructLit = save;
            s.children.push_back(parseBlock());
            return s;
        }
        if (t.kind == "KW" && t.value == "break") { next(); expectSym(";"); return mk("Break", t); }
        if (t.kind == "KW" && t.value == "continue") { next(); expectSym(";"); return mk("Continue", t); }
        if (looksLikeAssign()) {
            N target = parseLValue();
            expectSym("=");
            N s = mk("Assign", t);
            s.children.push_back(target);
            s.children.push_back(parseExpr());
            expectSym(";");
            return s;
        }
        N s = mk("ExprStmt", t);
        s.children.push_back(parseExpr());
        expectSym(";");
        return s;
    }
    N parseLValue() {
        Token id = expectIdent("assignment target");
        N expr = mk("Ident", id); expr.text = id.value;
        while (true) {
            if (atSym("[")) {
                Token open = next();
                N ix = mk("Index", open);
                ix.children.push_back(expr);
                ix.children.push_back(parseExpr());
                expectSym("]");
                expr = ix; continue;
            }
            if (atSym(".")) {
                next();
                Token f = expectIdent("field name");
                N m = mk("Member", f); m.text = f.value;
                m.children.push_back(expr);
                expr = m; continue;
            }
            break;
        }
        return expr;
    }
    N parseExpr() { return parseBinary(0); }
    static const vector<set<string>>& levels() {
        static const vector<set<string>> L = {{"||"},{"&&"},{"==","!="},{"<","<=",">",">="},{"+","-"},{"*","/","%"}};
        return L;
    }
    N parseBinary(int level) {
        if (level >= (int)levels().size()) return parseUnary();
        N left = parseBinary(level + 1);
        while (peek().kind == "SYM" && levels()[level].count(peek().value)) {
            Token op = next();
            N b = mk("Binary", op); b.text = op.value;
            b.children.push_back(left);
            b.children.push_back(parseBinary(level + 1));
            left = b;
        }
        return left;
    }
    N parseUnary() {
        Token t = peek();
        if (t.kind == "SYM" && (t.value == "-" || t.value == "!")) {
            next();
            N u = mk("Unary", t); u.text = t.value;
            u.children.push_back(parseUnary());
            return u;
        }
        return parsePostfix();
    }
    N parsePostfix() {
        N expr = parsePrimary();
        while (true) {
            if (atSym("(")) {
                Token open = next();
                N call = mk("Call", open);
                call.children.push_back(expr);
                if (!atSym(")")) {
                    while (true) {
                        if (peek().kind == "IDENT" && peek(1).kind == "SYM" && peek(1).value == ":") {
                            Token kname = next(); next();
                            N kw = mk("KwArg", kname); kw.text = kname.value;
                            kw.children.push_back(parseExpr());
                            call.children.push_back(kw);
                        } else {
                            call.children.push_back(parseExpr());
                        }
                        if (atSym(",")) { next(); continue; }
                        break;
                    }
                }
                expectSym(")");
                expr = call; continue;
            }
            if (atSym("[")) {
                Token open = next();
                N ix = mk("Index", open);
                ix.children.push_back(expr);
                ix.children.push_back(parseExpr());
                expectSym("]");
                expr = ix; continue;
            }
            if (atSym(".")) {
                next();
                Token f = expectIdent("field name");
                N m = mk("Member", f); m.text = f.value;
                m.children.push_back(expr);
                expr = m; continue;
            }
            break;
        }
        return expr;
    }
    N parsePrimary() {
        Token t = peek();
        if (t.kind == "INT") { next(); N n = mk("IntLit", t); n.text = t.value; return n; }
        if (t.kind == "FLOAT") { next(); N n = mk("FloatLit", t); n.text = t.value; return n; }
        if (t.kind == "STRING") { next(); N n = mk("StrLit", t); n.text = t.value; return n; }
        if (t.kind == "KW" && (t.value == "true" || t.value == "false")) {
            next(); N n = mk("BoolLit", t); n.text = t.value; return n;
        }
        if (t.kind == "IDENT") {
            next();
            if (atSym("{") && !noStructLit) { // struct literal
                N lit = mk("StructLit", t); lit.text = t.value;
                next();
                while (!atSym("}")) {
                    Token fname = expectIdent("field name");
                    expectSym(":");
                    N f = mk("Field", fname); f.text = fname.value;
                    f.children.push_back(parseExpr());
                    lit.children.push_back(f);
                    if (atSym(",") || atSym(";")) { next(); continue; }
                    break;
                }
                expectSym("}");
                return lit;
            }
            N n = mk("Ident", t); n.text = t.value; return n;
        }
        if (atSym("[")) {
            Token open = next();
            N arr = mk("ArrayLit", open);
            if (!atSym("]")) {
                while (true) {
                    arr.children.push_back(parseExpr());
                    if (atSym(",")) { next(); continue; }
                    break;
                }
            }
            expectSym("]");
            return arr;
        }
        if (atSym("(")) { next(); N e = parseExpr(); expectSym(")"); return e; }
        fail("expected an expression, found '" + t.value + "'", t.line, t.col);
    }
};

// ---------------- Code generation (Cordon-S -> C++20) ----------------
static const char* PRELUDE = R"CPP(#include <bits/stdc++.h>
#include <thread>
using namespace std;
static vector<string> __cordon_args;
static string __cordon_exe;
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
    out << content;
    out.flush();
    return out.good() && !out.fail();
}
// to_i64 / to_f64 return 0 on parse error: existing callers rely on that.
static long long cordon_to_i64(const string& s) { try { return stoll(s); } catch (...) { return 0; } }
static double cordon_to_f64(const string& s) { try { return stod(s); } catch (...) { return 0.0; } }
static string cordon_getenv(const string& name) { const char* v = std::getenv(name.c_str()); return v ? string(v) : string(); }
static string cordon_exe_path() { return __cordon_exe; }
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
static vector<float> cordon_par_matmul_f32(const vector<float>& A, const vector<long long>& ash, const vector<float>& B, const vector<long long>& bsh) {
    long long m = ash[0], kk = ash[1], n = bsh[1];
    vector<float> C((size_t)(m * n), 0.0f);
    unsigned hw = thread::hardware_concurrency();
    long long threads = hw == 0 ? 1 : (long long)hw;
    if (threads > m) threads = m;
    if (threads < 1) threads = 1;
    vector<thread> pool;
    for (long long t = 0; t < threads; t++) {
        long long r0 = m * t / threads, r1 = m * (t + 1) / threads;
        pool.emplace_back([&, r0, r1]() {
            for (long long i = r0; i < r1; i++) for (long long k = 0; k < kk; k++) { float aik = A[(size_t)(i * kk + k)]; for (long long j = 0; j < n; j++) C[(size_t)(i * n + j)] += aik * B[(size_t)(k * n + j)]; }
        });
    }
    for (auto& th : pool) th.join();
    return C;
}
// Parallel elementwise kernels (bit-identical: elementwise ops have no
// accumulation order). op codes match tensor.cor binop/unop.
static vector<double> cordon_par_elem2(const vector<double>& A, const vector<double>& B, long long op) {
    size_t n = A.size();
    vector<double> C(n);
    unsigned hw = thread::hardware_concurrency();
    long long threads = hw == 0 ? 1 : (long long)hw;
    if (threads > 16) threads = 16;
    vector<thread> pool;
    for (long long t = 0; t < threads; t++) {
        size_t r0 = n * (size_t)t / (size_t)threads, r1 = n * (size_t)(t + 1) / (size_t)threads;
        pool.emplace_back([&, r0, r1]() {
            for (size_t i = r0; i < r1; i++) {
                if (op == 1) C[i] = A[i] + B[i];
                else if (op == 2) C[i] = A[i] - B[i];
                else if (op == 3) C[i] = A[i] * B[i];
                else C[i] = A[i] / B[i];
            }
        });
    }
    for (auto& th : pool) th.join();
    return C;
}
static vector<double> cordon_par_elem1(const vector<double>& A, long long op, double aux) {
    size_t n = A.size();
    vector<double> C(n);
    unsigned hw = thread::hardware_concurrency();
    long long threads = hw == 0 ? 1 : (long long)hw;
    if (threads > 16) threads = 16;
    vector<thread> pool;
    for (long long t = 0; t < threads; t++) {
        size_t r0 = n * (size_t)t / (size_t)threads, r1 = n * (size_t)(t + 1) / (size_t)threads;
        pool.emplace_back([&, r0, r1]() {
            for (size_t i = r0; i < r1; i++) {
                double d = A[i];
                if (op == 16) C[i] = 0.0 - d;
                else if (op == 6) C[i] = d > 0.0 ? d : 0.0;
                else if (op == 7) { double e2 = pow(2.718281828459045, d * 2.0); C[i] = (e2 - 1.0) / (e2 + 1.0); }
                else if (op == 8) C[i] = 1.0 / (1.0 + pow(2.718281828459045, 0.0 - d));
                else if (op == 9) C[i] = pow(2.718281828459045, d);
                else if (op == 10) C[i] = log(d);
                else C[i] = pow(d, aux);
            }
        });
    }
    for (auto& th : pool) th.join();
    return C;
}
// Parallel CPU backend: row-partitioned matmul across hardware threads.
// Per-element accumulation order (k ascending) matches the scalar path
// exactly, so results are bit-identical — only faster.
static vector<double> cordon_par_matmul(const vector<double>& A, const vector<long long>& ash, const vector<double>& B, const vector<long long>& bsh) {
    long long m = ash[0], kk = ash[1], n = bsh[1];
    vector<double> C((size_t)(m * n), 0.0);
    unsigned hw = thread::hardware_concurrency();
    long long threads = hw == 0 ? 1 : (long long)hw;
    if (threads > m) threads = m;
    if (threads < 1) threads = 1;
    vector<thread> pool;
    for (long long t = 0; t < threads; t++) {
        long long r0 = m * t / threads, r1 = m * (t + 1) / threads;
        pool.emplace_back([&, r0, r1]() {
            for (long long i = r0; i < r1; i++)
                for (long long k = 0; k < kk; k++) {
                    double aik = A[(size_t)(i * kk + k)];
                    for (long long j = 0; j < n; j++) C[(size_t)(i * n + j)] += aik * B[(size_t)(k * n + j)];
                }
        });
    }
    for (auto& th : pool) th.join();
    return C;
}
)CPP";

struct Codegen {
    map<string, vector<pair<string, string>>> structs; // name -> [(field, canonType)]
    map<string, string> globals; // name -> canonType
    struct FnSig { vector<pair<string, string>> params; vector<bool> pmuts; string ret; };
    map<string, FnSig> funcs;
    vector<map<string, string>> scopes;
    string out;

    static string canon(const N& ty) {
        if (ty.kind == "DimList") {
            string s = "[";
            for (size_t i = 0; i < ty.children.size(); i++) { if (i) s += ", "; s += canon(ty.children[i]); }
            return s + "]";
        }
        string s = ty.text;
        if (!ty.children.empty()) {
            s += "<";
            for (size_t i = 0; i < ty.children.size(); i++) { if (i) s += ", "; s += canon(ty.children[i]); }
            s += ">";
        }
        return s;
    }
    static string cppType(const string& c, const N& at) {
        if (c == "i64" || c == "i32") return "long long";
        if (c == "f64") return "double";
        if (c == "f32") return "float";
        if (c == "bool") return "bool";
        if (c == "string") return "string";
        if (c == "void") return "void";
        if (c.rfind("Array<", 0) == 0 && c.back() == '>') {
            return "vector<" + cppType(c.substr(6, c.size() - 7), at) + ">";
        }
        if (c.find('<') == string::npos && c.find('[') == string::npos) return c; // struct name
        fail("type '" + c + "' is not in the Cordon-S bootstrap subset", at.line, at.col);
    }
    // Cordon-S parameter semantics: scalars/strings by value; aggregates
    // (Array<...>, structs) by const reference; a parameter declared with
    // `var` is a mutable reference (explicit mutation, e.g. parser state).
    // Documented in docs/BOOTSTRAP.md.
    string paramType(const string& canon, bool mut, const N& at) {
        string base = cppType(canon, at);
        bool agg = canon.rfind("Array<", 0) == 0 || structs.count(canon);
        if (mut) return base + "&";
        if (agg) return "const " + base + "&";
        return base;
    }
    void pushScope() { scopes.push_back({}); }
    void popScope() { scopes.pop_back(); }
    void declare(const string& name, const string& ty) { scopes.back()[name] = ty; }
    string lookup(const string& name, const N& at) {
        for (auto it = scopes.rbegin(); it != scopes.rend(); ++it) {
            auto f = it->find(name);
            if (f != it->end()) return f->second;
        }
        fail("seed: unknown variable '" + name + "' (Cordon-S needs declared types)", at.line, at.col);
    }
    string typeOf(const N& e) {
        switch (e.kind[0]) {
            case 'I': if (e.kind == "IntLit") return "i64"; break;
            case 'F': if (e.kind == "FloatLit") return "f64"; break;
            case 'S': if (e.kind == "StrLit") return "string"; break;
            case 'B': if (e.kind == "BoolLit") return "bool"; break;
        }
        if (e.kind == "Ident") {
            auto f = funcs.find(e.text);
            (void)f;
            return lookup(e.text, e);
        }
        if (e.kind == "Binary") {
            if (e.text == "==" || e.text == "!=" || e.text == "<" || e.text == "<=" ||
                e.text == ">" || e.text == ">=" || e.text == "&&" || e.text == "||") return "bool";
            string lt = typeOf(e.children[0]);
            if (lt == "string") return "string";
            string rt = typeOf(e.children[1]);
            if (lt == "f64" || rt == "f64") return "f64";
            return lt;
        }
        if (e.kind == "Unary") return e.text == "!" ? string("bool") : typeOf(e.children[0]);
        if (e.kind == "Index") {
            string tt = typeOf(e.children[0]);
            if (tt == "string") return "i64";
            if (tt.rfind("Array<", 0) == 0) return tt.substr(6, tt.size() - 7);
            fail("seed: cannot index type " + tt, e.line, e.col);
        }
        if (e.kind == "Member") {
            string tt = typeOf(e.children[0]);
            auto sf = structs.find(tt);
            if (sf == structs.end()) fail("seed: member access on non-struct type " + tt, e.line, e.col);
            for (auto& fld : sf->second) if (fld.first == e.text) return fld.second;
            fail("seed: struct " + tt + " has no field " + e.text, e.line, e.col);
        }
        if (e.kind == "StructLit") return e.text;
        if (e.kind == "ArrayLit") {
            if (e.children.empty()) return "Array<i64>";
            return "Array<" + typeOf(e.children[0]) + ">";
        }
        if (e.kind == "Call") {
            const N& callee = e.children[0];
            if (callee.kind == "Ident") {
                const string& n = callee.text;
                if (n == "len") return "i64";
                if (n == "tensor" || n == "matmul" || n == "relu") fail("seed: tensor builtins are not in Cordon-S", e.line, e.col);
                if (n == "read_file" || n == "substring" || n == "chr" || n == "join" || n == "str_i64" || n == "str_f64") return "string";
                if (n == "args") return "Array<string>";
                if (n == "to_i64" || n == "ord_at" || n == "system" || n == "now_ms" || n == "ftrunc" || n == "f64_bits" || n == "f64_byte") return "i64";
                if (n == "bits_f64" || n == "bytes_f64") return "f64";
                if (n == "par_matmul") return "Array<f64>";
                if (n == "par_elem2" || n == "par_elem1") return "Array<f64>";
                if (n == "par_matmul_f32") return "Array<f32>";
                if (n == "to_f64" || n == "sqrt" || n == "pow" || n == "cos" || n == "sin" || n == "ln" || n == "tmean" || n == "tsum") return "f64";
                if (n == "abs") return typeOf(e.children[1]);
                if (n == "write_file") return "bool";
                if (n == "file_exists") return "bool";
                if (n == "sha256") return "string";
                auto f = funcs.find(n);
                if (f != funcs.end()) return f->second.ret;
            }
            return "i64";
        }
        return "i64";
    }
    static string escapeStr(const string& s) {
        string out;
        for (char ch : s) {
            if (ch == '"') out += "\\\"";
            else if (ch == '\\') out += "\\\\";
            else if (ch == '\n') out += "\\n";
            else if (ch == '\t') out += "\\t";
            else out += ch;
        }
        return out;
    }
    string genExpr(const N& e, const string& expected = "") {
        if (e.kind == "IntLit") return e.text;
        if (e.kind == "FloatLit") {
            string t = e.text;
            if (t.find('.') == string::npos && t.find('e') == string::npos && t.find('E') == string::npos) t += ".0";
            return t;
        }
        if (e.kind == "StrLit") return "\"" + escapeStr(e.text) + "\"";
        if (e.kind == "BoolLit") return e.text;
        if (e.kind == "Ident") return e.text == "main" ? "cordon_main" : e.text;
        if (e.kind == "Binary") {
            return "(" + genExpr(e.children[0]) + " " + e.text + " " + genExpr(e.children[1]) + ")";
        }
        if (e.kind == "Unary") return "(" + e.text + genExpr(e.children[0]) + ")";
        if (e.kind == "Index") {
            string tt = typeOf(e.children[0]);
            string target = genExpr(e.children[0]);
            string idx = genExpr(e.children[1]);
            if (tt == "string") return "((long long)(unsigned char)(" + target + ")[" + idx + "])";
            return "(" + target + ")[" + idx + "]";
        }
        if (e.kind == "Member") return "(" + genExpr(e.children[0]) + ")." + e.text;
        if (e.kind == "ArrayLit") {
            string elem;
            if (expected.rfind("Array<", 0) == 0) elem = expected.substr(6, expected.size() - 7);
            else if (!e.children.empty()) elem = typeOf(e.children[0]);
            else fail("seed: cannot infer empty array literal type; annotate it", e.line, e.col);
            string s = "vector<" + cppType(elem, e) + ">{";
            for (size_t i = 0; i < e.children.size(); i++) {
                if (i) s += ", ";
                s += genExpr(e.children[i], elem);
            }
            return s + "}";
        }
        if (e.kind == "StructLit") {
            auto sf = structs.find(e.text);
            if (sf == structs.end()) fail("seed: unknown struct " + e.text, e.line, e.col);
            map<string, const N*> byField;
            map<string, string> fieldType;
            for (auto& f : sf->second) fieldType[f.first] = f.second;
            for (auto& ch : e.children) byField[ch.text] = &ch.children[0];
            string s = e.text + "{";
            bool first = true;
            for (auto& f : sf->second) {
                auto it = byField.find(f.first);
                if (it == byField.end()) continue;
                if (!first) s += ", ";
                first = false;
                s += "." + f.first + " = " + genExpr(*it->second, f.second);
            }
            return s + "}";
        }
        if (e.kind == "Call") return genCall(e);
        fail("seed: unsupported expression kind " + e.kind, e.line, e.col);
    }
    string genCall(const N& e) {
        const N& callee = e.children[0];
        if (callee.kind != "Ident") fail("seed: only direct calls are in Cordon-S", e.line, e.col);
        const string& n = callee.text;
        vector<const N*> args;
        for (size_t i = 1; i < e.children.size(); i++) args.push_back(&e.children[i]);
        auto arg = [&](size_t i) { return genExpr(*args[i]); };
        if (n == "print") {
            string s = "cordon_print(";
            for (size_t i = 0; i < args.size(); i++) { if (i) s += ", "; s += arg(i); }
            return s + ")";
        }
        if (n == "eprint") {
            string s = "cordon_eprint(";
            for (size_t i = 0; i < args.size(); i++) { if (i) s += ", "; s += arg(i); }
            return s + ")";
        }
        if (n == "truncate") return "(" + arg(0) + ").resize((size_t)(" + arg(1) + "))";
        if (n == "len") return "((long long)(" + arg(0) + ").size())";
        if (n == "push") return "(" + arg(0) + ").push_back(" + arg(1) + ")";
        if (n == "read_file") return "cordon_read_file(" + arg(0) + ")";
        if (n == "write_file") return "cordon_write_file(" + arg(0) + ", " + arg(1) + ")";
        if (n == "file_exists") return "cordon_file_exists(" + arg(0) + ")";
        if (n == "sha256") return "cordon_sha256(" + arg(0) + ")";
        if (n == "getenv") return "cordon_getenv(" + arg(0) + ")";
        if (n == "exe_path") return "cordon_exe_path()";
        if (n == "args") return "__cordon_args";
        if (n == "exit") return "exit((int)(" + arg(0) + "))";
        if (n == "system") return "((long long)std::system(string(" + arg(0) + ").c_str()))";
        if (n == "ord_at") return "((long long)(unsigned char)(" + arg(0) + ")[" + arg(1) + "])";
        if (n == "chr") return "cordon_chr(" + arg(0) + ")";
        if (n == "substring") return "cordon_substring(" + arg(0) + ", " + arg(1) + ", " + arg(2) + ")";
        if (n == "join") return "cordon_join(" + arg(0) + ", " + arg(1) + ")";
        if (n == "str_i64") return "to_string(" + arg(0) + ")";
        if (n == "str_f64") return "cordon_fmt((double)(" + arg(0) + "))";
        if (n == "to_i64") return "cordon_to_i64(" + arg(0) + ")";
        if (n == "to_f64") return "cordon_to_f64(" + arg(0) + ")";
        if (n == "sqrt") return "std::sqrt((double)(" + arg(0) + "))";
        if (n == "pow") return "std::pow((double)(" + arg(0) + "), (double)(" + arg(1) + "))";
        if (n == "now_ms") return "cordon_now_ms()";
        if (n == "ftrunc") return "((long long)(" + arg(0) + "))";
        if (n == "f64_bits") return "cordon_f64_bits(" + arg(0) + ")";
        if (n == "bits_f64") return "cordon_bits_f64(" + arg(0) + ")";
        if (n == "f64_byte") return "cordon_f64_byte(" + arg(0) + ", " + arg(1) + ")";
        if (n == "bytes_f64") return "cordon_bytes_f64(" + arg(0) + ", " + arg(1) + ", " + arg(2) + ", " + arg(3) + ", " + arg(4) + ", " + arg(5) + ", " + arg(6) + ", " + arg(7) + ")";
        if (n == "par_matmul") return "cordon_par_matmul(" + arg(0) + ", " + arg(1) + ", " + arg(2) + ", " + arg(3) + ")";
        if (n == "par_matmul_f32") return "cordon_par_matmul_f32(" + arg(0) + ", " + arg(1) + ", " + arg(2) + ", " + arg(3) + ")";
        if (n == "par_elem2") return "cordon_par_elem2(" + arg(0) + ", " + arg(1) + ", " + arg(2) + ")";
        if (n == "par_elem1") return "cordon_par_elem1(" + arg(0) + ", " + arg(1) + ", " + arg(2) + ")";
        if (n == "ln") return "std::log((double)(" + arg(0) + "))";
        if (n == "cos") return "std::cos((double)(" + arg(0) + "))";
        if (n == "sin") return "std::sin((double)(" + arg(0) + "))";
        if (n == "abs") return "cordon_abs(" + arg(0) + ")";
        if (!funcs.count(n) && (n == "tensor" || n == "matmul" || n == "relu" || n == "tsum" || n == "tmean" || n == "shape" || n == "tdata"))
            fail("seed: tensor builtins are not in the Cordon-S bootstrap subset (no user definition in this program)", e.line, e.col);
        // user function: apply declared parameter types as expected types
        string fname = (n == "main") ? "cordon_main" : n;
        string s = fname + "(";
        auto fit = funcs.find(n);
        for (size_t i = 0; i < args.size(); i++) {
            if (i) s += ", ";
            string expected;
            if (fit != funcs.end() && i < fit->second.params.size()) expected = fit->second.params[i].second;
            s += genExpr(*args[i], expected);
        }
        return s + ")";
    }
    void genBlock(const N& block) {
        out += "{\n";
        pushScope();
        for (auto& st : block.children) genStmt(st);
        popScope();
        out += "}\n";
    }
    void genStmt(const N& s) {
        if (s.kind == "Let") {
            // children: [Type?, value]
            const N* tyNode = nullptr;
            const N* value = nullptr;
            if (s.children.size() == 2) { tyNode = &s.children[0]; value = &s.children[1]; }
            else value = &s.children[0];
            string cty = tyNode ? canon(*tyNode) : typeOf(*value);
            declare(s.text, cty);
            out += cppType(cty, s) + " " + s.text + " = " + genExpr(*value, cty) + ";\n";
            return;
        }
        if (s.kind == "Assign") {
            out += genExpr(s.children[0]) + " = " + genExpr(s.children[1], typeOf(s.children[0])) + ";\n";
            return;
        }
        if (s.kind == "Return") {
            out += "return";
            if (!s.children.empty()) out += " " + genExpr(s.children[0]);
            out += ";\n";
            return;
        }
        if (s.kind == "ExprStmt") { out += genExpr(s.children[0]) + ";\n"; return; }
        if (s.kind == "Break") { out += "break;\n"; return; }
        if (s.kind == "Continue") { out += "continue;\n"; return; }
        if (s.kind == "If") {
            out += "if (" + genExpr(s.children[0]) + ") ";
            genBlock(s.children[1]);
            if (s.children.size() > 2) { out += "else "; genBlock(s.children[2]); }
            return;
        }
        if (s.kind == "While") {
            out += "while (" + genExpr(s.children[0]) + ") ";
            genBlock(s.children[1]);
            return;
        }
        fail("seed: unsupported statement kind " + s.kind, s.line, s.col);
    }
    string generate(const N& prog) {
        // registries first
        for (auto& d : prog.children) {
            if (d.kind == "Struct") {
                vector<pair<string, string>> fields;
                for (auto& f : d.children) fields.push_back({f.text, canon(f.children[0])});
                structs[d.text] = fields;
            } else if (d.kind == "Fn") {
                FnSig sig; sig.ret = "void";
                for (auto& ch : d.children) {
                    if (ch.kind == "Param") {
                        sig.params.push_back({ch.text, canon(ch.children[0])});
                        bool mut = false;
                        for (auto& f : ch.fields) if (f.first == "mutable" && f.second.text == "1") mut = true;
                        sig.pmuts.push_back(mut);
                    }
                    else if (ch.kind == "ReturnType") sig.ret = canon(ch.children[0]);
                }
                funcs[d.text] = sig;
            } else if (d.kind == "Global") {
                globals[d.text] = canon(d.children[0]);
            } else if (d.kind == "AIDecl") {
                fail("seed does not compile AI declarations ('" + d.text + "'); the Cordon compiler checks them", d.line, d.col);
            }
        }
        out = PRELUDE;
        // struct forward declarations (allows mutually recursive structs:
        // Node holds vector<NField>, NField holds a Node)
        for (auto& d : prog.children) {
            if (d.kind != "Struct") continue;
            out += "struct " + d.text + ";\n";
        }
        // struct definitions
        for (auto& d : prog.children) {
            if (d.kind != "Struct") continue;
            out += "struct " + d.text + " {\n";
            for (auto& f : structs[d.text]) out += cppType(f.second, d) + " " + f.first + ";\n";
            out += "};\n";
        }
        // globals (static, initialised at program start; literal initialisers)
        for (auto& d : prog.children) {
            if (d.kind != "Global") continue;
            out += "static " + cppType(globals[d.text], d) + " " + d.text + " = " + genExpr(d.children[1], globals[d.text]) + ";\n";
        }
        // globals form the outermost scope for every function body
        scopes.push_back({});
        for (auto& g : globals) declare(g.first, g.second);
        // forward declarations
        for (auto& d : prog.children) {
            if (d.kind != "Fn") continue;
            auto& sig = funcs[d.text];
            string fname = d.text == "main" ? "cordon_main" : d.text;
            out += cppType(sig.ret, d) + " " + fname + "(";
            for (size_t i = 0; i < sig.params.size(); i++) {
                if (i) out += ", ";
                out += paramType(sig.params[i].second, sig.pmuts[i], d) + " " + sig.params[i].first;
            }
            out += ");\n";
        }
        // definitions
        for (auto& d : prog.children) {
            if (d.kind != "Fn") continue;
            auto& sig = funcs[d.text];
            string fname = d.text == "main" ? "cordon_main" : d.text;
            out += cppType(sig.ret, d) + " " + fname + "(";
            for (size_t i = 0; i < sig.params.size(); i++) {
                if (i) out += ", ";
                out += paramType(sig.params[i].second, sig.pmuts[i], d) + " " + sig.params[i].first;
            }
            out += ") ";
            pushScope();
            for (auto& p : sig.params) declare(p.first, p.second);
            genBlock(d.children.back());
            popScope();
        }
        if (funcs.count("main")) {
            out += "int main(int argc, char** argv) {\nif (argc > 0) __cordon_exe = argv[0];\n__cordon_args.assign(argv + 1, argv + argc);\n";
            if (funcs["main"].ret == "void") out += "cordon_main();\nreturn 0;\n}\n";
            else out += "return (int)cordon_main();\n}\n";
        }
        return out;
    }
};

int main(int argc, char** argv) {
    if (argc != 3) {
        fprintf(stderr, "usage: seed <input.cor> <output.cpp>\n");
        return 2;
    }
    ifstream in(argv[1], ios::binary);
    if (!in) { fprintf(stderr, "seed: cannot read %s\n", argv[1]); return 1; }
    stringstream ss; ss << in.rdbuf();
    Parser parser;
    parser.toks = tokenize(ss.str());
    N prog = parser.parseProgram();
    Codegen cg;
    string cpp = cg.generate(prog);
    ofstream out(argv[2], ios::binary);
    if (!out) { fprintf(stderr, "seed: cannot write %s\n", argv[2]); return 1; }
    out << cpp;
    return 0;
}
