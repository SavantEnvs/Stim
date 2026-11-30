// Circuit exports/transforms: OpenQASM 2/3, Quirk/Crumble URLs, simplify, inline feedback,
// missing detectors, inverse QEC, flow generators, detecting regions.
// Input: byte0 = mode, rest = circuit text.
#include "fuzz_common.h"
#include <sstream>
#include <random>
using namespace stim;

extern "C" int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size) {
    if (size < 1 || size > 8192) return -1;
    uint8_t m = data[0];
    Circuit c;
    try {
        c = Circuit(std::string_view((const char *)data + 1, size - 1));
    } catch (const std::exception &) {
        return 0;
    }
    if (!fuzz::circuit_small(c, 24, 2048)) return -1;
    std::ostringstream out;
    try {
        switch (m % 10) {
            case 0: export_open_qasm(c, out, 2, m & 0x10); break;
            case 1: export_open_qasm(c, out, 3, m & 0x10); break;
            case 2: out << export_quirk_url(c); break;
            case 3: out << export_crumble_url(c, m & 0x10); break;
            case 4: out << simplified_circuit(c); break;
            case 5: out << circuit_with_inlined_feedback(c); break;
            case 6: out << missing_detectors(c, m & 0x10); break;
            case 7: {
                auto flows = circuit_flow_generators<MAX_BITWORD_WIDTH>(c);
                for (const auto &fl : flows) out << fl << "\n";
                break;
            }
            case 8: {
                std::vector<Flow<MAX_BITWORD_WIDTH>> flows;
                out << circuit_inverse_qec<MAX_BITWORD_WIDTH>(c, flows, m & 0x10).first;
                break;
            }
            case 9: {
                auto regions = circuit_to_detecting_regions(c, {}, {}, m & 0x10);
                out << regions.size();
                break;
            }
        }
    } catch (const std::exception &) {
    }
    return 0;
}
