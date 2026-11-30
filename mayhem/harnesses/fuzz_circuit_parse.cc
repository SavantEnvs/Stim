// .stim circuit text parser + printer round trip + cheap whole-circuit queries.
#include "fuzz_common.h"
#include <sstream>
#include <random>
using namespace stim;

extern "C" int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size) {
    if (size > 16384) return -1;
    std::string_view text((const char *)data, size);
    Circuit c;
    try {
        c = Circuit(text);
    } catch (const std::exception &) {
        return 0;
    }
    std::string s = c.str();
    try { Circuit c2(s); (void)(c == c2); } catch (const std::exception &) {}
    (void)c.count_qubits();
    (void)c.count_measurements();
    (void)c.count_detectors();
    (void)c.count_observables();
    (void)c.count_ticks();
    (void)c.count_sweep_bits();
    if (fuzz::flat_cost(c) <= 65536) {
        try { (void)c.flattened().str(); } catch (const std::exception &) {}
        try { (void)c.aliased_noiseless_circuit().str(); } catch (const std::exception &) {}
        try { (void)c.without_noise().str(); } catch (const std::exception &) {}
        try { (void)c.inverse(true).str(); } catch (const std::exception &) {}
        try { (void)c.max_lookback(); } catch (const std::exception &) {}
    }
    return 0;
}
