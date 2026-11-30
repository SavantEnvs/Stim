// 'stim explain_errors': ErrorMatcher over a circuit, optionally filtered by a DEM.
// Input: byte0 = flags, then "<circuit text>[\n#####\n<DEM filter text>]".
#include "fuzz_common.h"
#include <sstream>
#include <random>
using namespace stim;

extern "C" int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size) {
    if (size < 1 || size > 8192) return -1;
    uint8_t f = data[0];
    std::string_view ctext, dtext;
    bool have_filter = fuzz::split(std::string_view((const char *)data + 1, size - 1), "\n#####\n", &ctext, &dtext);
    Circuit c;
    DetectorErrorModel d;
    try {
        c = Circuit(ctext);
        if (have_filter) d = DetectorErrorModel(dtext);
    } catch (const std::exception &) {
        return 0;
    }
    if (!fuzz::circuit_small(c, 32, 2048) || (have_filter && !fuzz::dem_small(d, 1024, 2048))) return -1;
    std::ostringstream out;
    try {
        auto errs = ErrorMatcher::explain_errors_from_circuit(c, have_filter ? &d : nullptr, f & 1);
        for (const auto &e : errs) out << e << "\n";
    } catch (const std::exception &) {
    }
    return 0;
}
