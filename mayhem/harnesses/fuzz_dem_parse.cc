// .dem detector-error-model text parser + printer round trip + flatten/round.
#include "fuzz_common.h"
#include <sstream>
#include <random>
using namespace stim;

extern "C" int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size) {
    if (size > 16384) return -1;
    std::string_view text((const char *)data, size);
    DetectorErrorModel d;
    try {
        d = DetectorErrorModel(text);
    } catch (const std::exception &) {
        return 0;
    }
    std::string s = d.str();
    try {
        DetectorErrorModel d2(s);
        (void)d2.str();
    } catch (const std::exception &) {
    }
    try { (void)d.count_detectors(); (void)d.count_observables(); (void)d.count_errors(); } catch (const std::exception &) {}
    if (fuzz::flat_cost(d) <= 65536) {
        try { (void)d.flattened().str(); } catch (const std::exception &) {}
        try { (void)d.rounded(3).str(); } catch (const std::exception &) {}
        try { (void)d.final_detector_and_coord_shift(); } catch (const std::exception &) {}
    }
    return 0;
}
