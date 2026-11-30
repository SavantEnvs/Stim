#!/usr/bin/env bash
# mayhem/build.sh — builds libstim (sanitized + SanCov) and the libFuzzer harnesses in
# mayhem/harnesses/, their -standalone reproducers, and upstream's gtest suite (stim_test_o3, the
# project's normal -O3 flags) for mayhem/test.sh. Idempotent and offline (deps: apt libgtest-dev).
set -euo pipefail
[ -n "${SOURCE_DATE_EPOCH:-}" ] || unset SOURCE_DATE_EPOCH
: "${SANITIZER_FLAGS=-fsanitize=address,undefined -fno-sanitize-recover=all -fno-omit-frame-pointer}"
: "${DEBUG_FLAGS:=-g -gdwarf-3}"
: "${CC:=clang}" ; : "${CXX:=clang++}" ; : "${LIB_FUZZING_ENGINE:=-fsanitize=fuzzer}"
: "${MAYHEM_JOBS:=$(nproc)}"
: "${COVERAGE_FLAGS=}"
: "${STANDALONE_FUZZ_MAIN:=/opt/mayhem/StandaloneFuzzTargetMain.c}"
export SANITIZER_FLAGS DEBUG_FLAGS CC CXX LIB_FUZZING_ENGINE MAYHEM_JOBS COVERAGE_FLAGS

cd "$SRC"
OUT="$SRC/mayhem/out"
mkdir -p "$OUT"

# SIMD_WIDTH=128 → -msse2 instead of upstream's default -march=native, so binaries run on any x86-64.
# 1) libstim, instrumented (sanitizers + coverage for libFuzzer), DWARF 3.
cmake -S . -B mayhem/build-fuzz -DSIMD_WIDTH=128 -DCMAKE_BUILD_TYPE= \
    -DCMAKE_CXX_FLAGS="$SANITIZER_FLAGS -fsanitize=fuzzer-no-link $DEBUG_FLAGS"
cmake --build mayhem/build-fuzz -j"$MAYHEM_JOBS" --target libstim
LIB="$SRC/mayhem/build-fuzz/out/libstim.a"

# 2) harnesses: fuzzer + standalone reproducer each.
HFLAGS="-std=c++20 -msse2 -O1 $SANITIZER_FLAGS $DEBUG_FLAGS -I$SRC/src -I$SRC/mayhem/harnesses"
$CXX $SANITIZER_FLAGS $DEBUG_FLAGS -c "$SRC/mayhem/lsan_off.cc" -o "$OUT/lsan_off.o"
$CC $SANITIZER_FLAGS $DEBUG_FLAGS -c "$STANDALONE_FUZZ_MAIN" -o "$OUT/standalone_main.o"
build_one() {
    local src="$1" name
    name="$(basename "$src" .cc)"
    $CXX $HFLAGS -fsanitize=fuzzer-no-link -c "$src" -o "$OUT/$name.o"
    $CXX $HFLAGS $LIB_FUZZING_ENGINE "$OUT/$name.o" "$OUT/lsan_off.o" "$LIB" -o "$OUT/$name"
    $CXX $HFLAGS "$OUT/$name.o" "$OUT/standalone_main.o" "$OUT/lsan_off.o" "$LIB" -o "$OUT/$name-standalone"
}
export -f build_one; export HFLAGS OUT LIB
ls "$SRC"/mayhem/harnesses/fuzz_*.cc | xargs -P"$MAYHEM_JOBS" -I{} bash -c 'build_one "$@"' _ {}

# 3) upstream's own gtest suite, project's normal flags (no sanitizers).
cmake -S . -B mayhem/build-test -DSIMD_WIDTH=128 -DCMAKE_CXX_FLAGS="$COVERAGE_FLAGS"
cmake --build mayhem/build-test -j"$MAYHEM_JOBS" --target stim_test_o3
ls -l "$OUT"/fuzz_* mayhem/build-test/out/stim_test_o3
