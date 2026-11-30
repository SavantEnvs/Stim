// DEM match-graph diagrams and logical-error searches (graphlike, hypergraph, SAT/WCNF export).
// Input: byte0 = mode, rest = DEM text.
#include "fuzz_common.h"
#include <sstream>
#include <random>
using namespace stim;
using namespace stim_draw_internal;

extern "C" int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size) {
    if (size < 1 || size > 8192) return -1;
    uint8_t m = data[0];
    DetectorErrorModel d;
    try {
        d = DetectorErrorModel(std::string_view((const char *)data + 1, size - 1));
    } catch (const std::exception &) {
        return 0;
    }
    if (!fuzz::dem_small(d, 64, 512)) return -1;
    std::ostringstream out;
    try {
        switch (m % 6) {
            case 0: dem_match_graph_to_svg_diagram_write_to(d, out); break;
            case 1: dem_match_graph_to_basic_3d_diagram(d).to_gltf_scene().to_json().write(out); break;
            case 2: out << shortest_graphlike_undetectable_logical_error(d, m & 8); break;
            case 3: out << find_undetectable_logical_error(d, 3, 3, m & 8); break;
            case 4: out << shortest_error_sat_problem(d); break;
            case 5: out << likeliest_error_sat_problem(d, 4); break;
        }
    } catch (const std::exception &) {
    }
    return 0;
}
