// 'stim m2d': measurement data -> detection events, driven by a circuit.
// Input: byte0 = flags/formats, then "<circuit text>\n#####\n<measurement data>".
#include "fuzz_common.h"
#include <sstream>
#include <random>
using namespace stim;

extern "C" int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size) {
    if (size < 2 || size > 32768) return -1;
    uint8_t flags = data[0];
    std::string_view circ_text, shots;
    fuzz::split(std::string_view((const char *)data + 1, size - 1), "\n#####\n", &circ_text, &shots);
    Circuit c;
    try {
        c = Circuit(circ_text);
    } catch (const std::exception &) {
        return 0;
    }
    if (!fuzz::circuit_small(c)) return -1;
    FILE *in = fuzz::mem_file((const uint8_t *)shots.data(), shots.size());
    if (!in) return 0;
    try {
        stream_measurements_to_detection_events<MAX_BITWORD_WIDTH>(
            in, fuzz::fmt(flags), nullptr, SampleFormat::SAMPLE_FORMAT_B8, fuzz::devnull(),
            fuzz::fmt(flags >> 3), c, (flags >> 6) & 1, (flags >> 7) & 1, nullptr, SampleFormat::SAMPLE_FORMAT_01);
    } catch (const std::exception &) {
    }
    fclose(in);
    return 0;
}
