// Small text parsers: Pauli strings (+ stabilizers_to_tableau), flows, gate targets, DEM targets.
// Input: byte0 = parser, rest = text.
#include "fuzz_common.h"
#include <sstream>
#include <random>
using namespace stim;

extern "C" int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size) {
    if (size < 1 || size > 4096) return -1;
    uint8_t m = data[0];
    std::string_view text((const char *)data + 1, size - 1);
    // Pauli/flow parsers (modes 0, 1, 2, 5) allocate as many qubits as the largest index: bound it
    // before parsing (fuzz::indices_small, the qubit-count contract in fuzz_common.h).
    if (m % 6 != 3 && m % 6 != 4 && !fuzz::indices_small(text)) return -1;
    std::ostringstream out;
    try {
        switch (m % 6) {
            case 0: {
                auto p = FlexPauliString::from_text(text);
                out << p;
                out << (p * p);
                break;
            }
            case 1: out << PauliString<MAX_BITWORD_WIDTH>::from_str(text); break;
            case 2: out << Flow<MAX_BITWORD_WIDTH>::from_str(text); break;
            case 3: out << GateTarget::from_target_str(text); break;
            case 4: out << DemTarget::from_text(text); break;
            case 5: {
                std::vector<PauliString<MAX_BITWORD_WIDTH>> stabs;
                size_t start = 0;
                while (start <= text.size() && stabs.size() < 64) {
                    size_t nl = text.find('\n', start);
                    if (nl == std::string_view::npos) nl = text.size();
                    std::string_view line = text.substr(start, nl - start);
                    if (!line.empty()) {
                        stabs.push_back(PauliString<MAX_BITWORD_WIDTH>::from_str(line));
                        if (stabs.back().num_qubits > 64) return -1;
                    }
                    start = nl + 1;
                }
                out << stabilizers_to_tableau<MAX_BITWORD_WIDTH>(stabs, m & 8, m & 16, m & 32);
                break;
            }
        }
    } catch (const std::exception &) {
    }
    return 0;
}
