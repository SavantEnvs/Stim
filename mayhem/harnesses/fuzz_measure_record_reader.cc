// Shot-data readers for all six formats (01, b8, ptb64, hits, r8, dets), dense and sparse, and the
// matching writers (the 'stim convert' pipeline).
// Input: byte0 = in-format, byte1 = out-format, byte2..4 = num_measurements/detectors/observables; rest = data.
#include "fuzz_common.h"
#include <sstream>
#include <random>
using namespace stim;

extern "C" int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size) {
    if (size < 5 || size > 65536) return -1;
    SampleFormat in_fmt = fuzz::fmt(data[0]);
    SampleFormat out_fmt = fuzz::fmt(data[1]);
    size_t nm = data[2] % 200, nd = 0, no = 0;
    if (in_fmt == SampleFormat::SAMPLE_FORMAT_DETS) {
        nd = data[3] % 200;
        no = data[4] % 64;
    }
    for (int sparse = 0; sparse < 2; sparse++) {
        FILE *in = fuzz::mem_file(data + 5, size - 5);
        if (!in) return 0;
        try {
            auto reader = MeasureRecordReader<MAX_BITWORD_WIDTH>::make(in, in_fmt, nm, nd, no);
            auto writer = MeasureRecordWriter::make(fuzz::devnull(), out_fmt);
            size_t total = nm + nd + no;
            simd_bits<MAX_BITWORD_WIDTH> buf(total);
            SparseShot shot;
            for (int k = 0; k < 4096; k++) {
                if (sparse) {
                    shot.clear();
                    if (!reader->start_and_read_entire_record(shot)) break;
                } else {
                    if (!reader->start_and_read_entire_record(buf)) break;
                    writer->write_bits(buf.u8, total);
                    writer->write_end();
                }
                if (reader->expects_empty_serialized_data_for_each_shot()) break;
            }
        } catch (const std::exception &) {
        }
        fclose(in);
    }
    if (in_fmt != SampleFormat::SAMPLE_FORMAT_DETS) {
        FILE *in = fuzz::mem_file(data + 5, size - 5);
        if (!in) return 0;
        try {
            auto reader = MeasureRecordReader<MAX_BITWORD_WIDTH>::make(in, in_fmt, nm, 0, 0);
            simd_bit_table<MAX_BITWORD_WIDTH> table(nm, 256);
            (void)reader->read_into_table_with_minor_shot_index(table, 256);
        } catch (const std::exception &) {
        }
        fclose(in);
    }
    return 0;
}
