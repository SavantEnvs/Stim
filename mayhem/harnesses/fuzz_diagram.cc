// 'stim diagram': circuit -> timeline text/svg/3d gltf, time slices, detector slices, crumble html.
// Input: byte0 = diagram type, rest = circuit text.
#include "fuzz_common.h"
#include <sstream>
#include <random>
using namespace stim;
using namespace stim_draw_internal;

extern "C" int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size) {
    if (size < 1 || size > 8192) return -1;
    uint8_t t = data[0];
    Circuit c;
    try {
        c = Circuit(std::string_view((const char *)data + 1, size - 1));
    } catch (const std::exception &) {
        return 0;
    }
    if (!fuzz::circuit_small(c, 32, 2048)) return -1;
    std::ostringstream out;
    std::vector<CoordFilter> filter;
    try {
        switch (t % 8) {
            case 0: out << DiagramTimelineAsciiDrawer::make_diagram(c); break;
            case 1: DiagramTimelineSvgDrawer::make_diagram_write_to(c, out, 0, UINT64_MAX, DiagramTimelineSvgDrawerMode::SVG_MODE_TIMELINE, filter); break;
            case 2: DiagramTimelineSvgDrawer::make_diagram_write_to(c, out, 0, UINT64_MAX, DiagramTimelineSvgDrawerMode::SVG_MODE_TIME_SLICE, filter); break;
            case 3: DiagramTimelineSvgDrawer::make_diagram_write_to(c, out, 0, UINT64_MAX, DiagramTimelineSvgDrawerMode::SVG_MODE_TIME_DETECTOR_SLICE, filter); break;
            case 4: DiagramTimeline3DDrawer::circuit_to_basic_3d_diagram(c).to_gltf_scene().to_json().write(out); break;
            case 5: out << DetectorSliceSet::from_circuit_ticks(c, (t >> 3) % 8, 1, filter); break;
            case 6: DetectorSliceSet::from_circuit_ticks(c, 0, UINT64_MAX, filter).write_svg_diagram_to(out); break;
            case 7: write_crumble_html_with_preloaded_circuit(c, out); break;
        }
    } catch (const std::exception &) {
    }
    return 0;
}
