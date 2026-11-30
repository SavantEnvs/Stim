// 'stim analyze_errors': circuit -> detector error model (ErrorAnalyzer).
// Input: byte0 = option bits, rest = circuit text.
#include "fuzz_common.h"
#include <sstream>
#include <random>
using namespace stim;

extern "C" int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size) {
    if (size < 1 || size > 16384) return -1;
    uint8_t f = data[0];
    Circuit c;
    try {
        c = Circuit(std::string_view((const char *)data + 1, size - 1));
    } catch (const std::exception &) {
        return 0;
    }
    // fold_loops handles huge REPEAT counts itself; without it the loop is unrolled.
    bool fold = f & 2;
    if (c.count_qubits() > 64 || (!fold && fuzz::flat_cost(c) > 8192)) return -1;
    try {
        auto dem = ErrorAnalyzer::circuit_to_detector_error_model(
            c, f & 1, fold, f & 4, (f & 8) ? 1.0 : 0.0, f & 16, f & 32);
        (void)dem.str();
    } catch (const std::exception &) {
    }
    return 0;
}
