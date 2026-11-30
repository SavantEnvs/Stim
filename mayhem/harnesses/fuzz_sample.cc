// 'stim sample' / 'stim detect': TableauSimulator reference sample + FrameSimulator batch sampling.
// Input: byte0 = output format + mode, rest = circuit text.
#include "fuzz_common.h"
#include <sstream>
#include <random>
using namespace stim;

extern "C" int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size) {
    if (size < 1 || size > 8192) return -1;
    uint8_t f = data[0];
    Circuit c;
    try {
        c = Circuit(std::string_view((const char *)data + 1, size - 1));
    } catch (const std::exception &) {
        return 0;
    }
    if (!fuzz::circuit_small(c, 32, 2048)) return -1;
    std::mt19937_64 rng(0);  // fixed seed: each input's result depends only on the input
    try {
        if (f & 0x80) {
            sample_batch_detection_events_writing_results_to_disk<MAX_BITWORD_WIDTH>(
                c, 8, f & 0x40, f & 0x20, fuzz::devnull(), fuzz::fmt(f), rng, nullptr, SampleFormat::SAMPLE_FORMAT_01);
        } else {
            auto ref = TableauSimulator<MAX_BITWORD_WIDTH>::reference_sample_circuit(c);
            sample_batch_measurements_writing_results_to_disk<MAX_BITWORD_WIDTH>(c, ref, 8, fuzz::devnull(), fuzz::fmt(f), rng);
            auto res = TableauSimulator<MAX_BITWORD_WIDTH>::sample_circuit(c, rng);
            (void)res;
        }
    } catch (const std::exception &) {
    }
    return 0;
}
