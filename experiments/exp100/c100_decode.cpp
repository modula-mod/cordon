#include "c100_codec.hpp"

using namespace c100;

int main(int argc, char** argv) {
    if (argc < 3) {
        std::cerr << "usage: c100_decode <in.c100> <out.cmodel>\n";
        return 1;
    }
    Model m;
    DecodeStats st;
    if (!decode_c100(argv[1], m, st)) {
        std::cerr << "Failed to decode " << argv[1] << "\n";
        return 1;
    }
    // Use step=1 to avoid Cordon's known step-0 loader hang bug
    if (!m.save_cmodel_bin(argv[2], 1)) {
        std::cerr << "Failed to save " << argv[2] << "\n";
        return 1;
    }
    std::cout << std::fixed << std::setprecision(2);
    std::cout << "DECODED mode=" << st.mode
              << " total_bytes=" << st.total_bytes
              << " tok_bytes=" << st.tok_bytes
              << " model_bytes=" << st.model_bytes
              << " ppb_total=" << ((double)N_PARAMS / (double)st.total_bytes)
              << " ppb_model=" << ((double)N_PARAMS / (double)st.model_bytes)
              << " stored_params=" << st.stored_params << "\n";
    return 0;
}
