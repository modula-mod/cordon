#include "c100_core.hpp"
using namespace c100;
int main(int argc, char** argv) {
    Model m;
    if (!m.load_cmodel(argv[1])) { std::cerr << "load fail\n"; return 1; }
    auto ids = m.tok.encode(read_file_str(argv[2]));
    std::cout << std::fixed << std::setprecision(15);
    std::cout << "EVAL8 " << eval_windows(m, ids, 8) << "\n";
    std::cout << "EVAL32 " << eval_windows(m, ids, 32) << "\n";
    return 0;
}
