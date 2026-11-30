// 'stim sample_dem': DemSampler, including replaying a recorded error stream.
// Input: byte0 = formats, then "<DEM text>\n#####\n<error-record data>".
#include "fuzz_common.h"
#include <sstream>
#include <random>
using namespace stim;

extern "C" int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size) {
    if (size < 2 || size > 16384) return -1;
    uint8_t f = data[0];
    std::string_view dem_text, errs;
    bool have_replay = fuzz::split(std::string_view((const char *)data + 1, size - 1), "\n#####\n", &dem_text, &errs);
    DetectorErrorModel d;
    try {
        d = DetectorErrorModel(dem_text);
    } catch (const std::exception &) {
        return 0;
    }
    if (!fuzz::dem_small(d, 256, 2048)) return -1;
    FILE *replay = have_replay ? fuzz::mem_file((const uint8_t *)errs.data(), errs.size()) : nullptr;
    try {
        DemSampler<MAX_BITWORD_WIDTH> s(d, std::mt19937_64(0), 64);
        s.sample_write(16, fuzz::devnull(), fuzz::fmt(f), fuzz::devnull(), fuzz::fmt(f >> 3),
                       fuzz::devnull(), fuzz::fmt(f >> 6), replay, fuzz::fmt(f >> 2));
    } catch (const std::exception &) {
    }
    if (replay) fclose(replay);
    return 0;
}
