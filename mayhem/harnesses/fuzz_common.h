// Shared helpers for the Stim fuzz harnesses (mayhem/harnesses/*.cc).
//
// Resource bounds: Stim's own contract is that work scales with the circuit's qubit count,
// measurement/detector count and the *flattened* size of REPEAT blocks (a 10-byte
// `REPEAT 1000000000000 { ... }` is valid input that simulators/diagrams execute in full). The
// harnesses reject (-1) inputs whose counts exceed small bounds BEFORE handing them to a simulator,
// so a single input can't legitimately run for hours. Parsing itself is linear and is never capped
// beyond the raw input size.
#pragma once
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <string>
#include <string_view>

#include "stim.h"

namespace fuzz {

constexpr uint64_t kSat = UINT64_MAX / 4;

inline uint64_t sat_add(uint64_t a, uint64_t b) { return (a + b > kSat || a + b < a) ? kSat : a + b; }
inline uint64_t sat_mul(uint64_t a, uint64_t b) {
    if (a == 0 || b == 0) return 0;
    if (a > kSat / b) return kSat;
    return a * b;
}

// Number of targets+instructions the circuit has once every REPEAT block is unrolled.
inline uint64_t flat_cost(const stim::Circuit &c) {
    uint64_t total = 0;
    for (const auto &op : c.operations) {
        if (op.gate_type == stim::GateType::REPEAT) {
            total = sat_add(total, sat_mul(op.repeat_block_rep_count(), flat_cost(op.repeat_block_body(c))));
        } else {
            total = sat_add(total, 1 + op.targets.size());
        }
    }
    return total;
}

inline uint64_t flat_cost(const stim::DetectorErrorModel &d) {
    uint64_t total = 0;
    for (const auto &op : d.instructions) {
        if (op.type == stim::DemInstructionType::DEM_REPEAT_BLOCK) {
            total = sat_add(total, sat_mul(op.repeat_block_rep_count(), flat_cost(op.repeat_block_body(d))));
        } else {
            total = sat_add(total, 1 + op.target_data.size());
        }
    }
    return total;
}

// True when the circuit is small enough to simulate/analyze/draw in bounded time.
inline bool circuit_small(const stim::Circuit &c, size_t max_qubits = 64, uint64_t max_flat = 4096) {
    return c.count_qubits() <= max_qubits && flat_cost(c) <= max_flat && c.count_measurements() <= 4096 &&
           c.count_detectors() <= 1024 && c.count_observables() <= 64 && c.count_ticks() <= 512;
}

inline bool dem_small(const stim::DetectorErrorModel &d, uint64_t max_det = 128, uint64_t max_flat = 2048) {
    return d.count_detectors() <= max_det && d.count_observables() <= 64 && flat_cost(d) <= max_flat;
}

// Pauli-string text (dense or sparse `X5*Z99`) and flow text produce a Pauli string as wide as the
// largest qubit index written in it (stim::FlexPauliString / PauliString::from_str allocate
// `index + 1` qubits), so 12 bytes like `X99999999999` legitimately ask for a ~100-gigabit string.
// Same contract as circuit_small: work scales with qubit count. True when every decimal number in the
// text is <= max_index, checked BEFORE parsing.
inline bool indices_small(std::string_view text, uint64_t max_index = 4096) {
    uint64_t v = 0;
    bool in_num = false;
    for (char ch : text) {
        if (ch >= '0' && ch <= '9') {
            v = in_num ? v * 10 + (uint64_t)(ch - '0') : (uint64_t)(ch - '0');
            in_num = true;
            if (v > max_index) return false;
        } else {
            in_num = false;
        }
    }
    return true;
}

// A /dev/null FILE for sinks, opened once (writes are discarded, so nothing carries across inputs).
inline FILE *devnull() {
    static FILE *f = fopen("/dev/null", "wb");
    return f;
}

// fmemopen over a byte range; empty ranges get a valid (empty) stream.
inline FILE *mem_file(const uint8_t *data, size_t size) {
    if (size == 0) return fopen("/dev/null", "rb");
    return fmemopen((void *)data, size, "rb");
}

constexpr stim::SampleFormat kFormats[] = {
    stim::SampleFormat::SAMPLE_FORMAT_01,   stim::SampleFormat::SAMPLE_FORMAT_B8,
    stim::SampleFormat::SAMPLE_FORMAT_PTB64, stim::SampleFormat::SAMPLE_FORMAT_HITS,
    stim::SampleFormat::SAMPLE_FORMAT_R8,   stim::SampleFormat::SAMPLE_FORMAT_DETS,
};
inline stim::SampleFormat fmt(uint8_t b) { return kFormats[b % 6]; }

// Splits "<a>\n%%%%\n<b>" style input at the first occurrence of `sep`.
inline bool split(std::string_view in, std::string_view sep, std::string_view *a, std::string_view *b) {
    size_t p = in.find(sep);
    if (p == std::string_view::npos) {
        *a = in;
        *b = std::string_view();
        return false;
    }
    *a = in.substr(0, p);
    *b = in.substr(p + sep.size());
    return true;
}

}  // namespace fuzz
