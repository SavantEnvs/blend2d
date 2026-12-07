#!/usr/bin/env bash
#
# mayhem/build.sh — build blend2d's fuzz harnesses (+ standalone reproducers) and its unit-test
# runner. Runs in the commit image as `mayhem` in /mayhem; re-runnable and offline.
#
# blend2d is built with BLEND2D_NO_JIT=ON: the JIT backend needs asmjit (not bundled) and emits
# machine code that sanitizers/coverage can't see; with NO_JIT every pipeline runs through the
# portable C++ reference pipeline, which is instrumented like the rest of the library.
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

COMMON_CMAKE=(-G Ninja -DCMAKE_BUILD_TYPE=Release -DBLEND2D_STATIC=ON -DBLEND2D_NO_JIT=ON
              -DBLEND2D_NO_INSTALL=ON -DBLEND2D_NO_NATVIS=ON)

# UBSan's `function` check is relaxed (ASan and the rest of UBSan stay on and halting): blend2d
# stores per-ISA functions taking `const BLMatrix2D*` in tables typed `const void* ctx`
# (BLMapPointDArrayFunc in core/matrix_p.h, called from core/path.cpp), a deliberate pattern that
# trips -fsanitize=function on every path transform.
case "$SANITIZER_FLAGS" in *undefined*|*function*) SANITIZER_FLAGS="$SANITIZER_FLAGS -fno-sanitize=function" ;; esac

# 1) The library, sanitized + coverage-instrumented (build_* is gitignored upstream).
# Asserts stay ON in everything that is fuzzed: CMake's Release flags (`-O3 -DNDEBUG`) are replaced
# by plain `-O2` (upstream adds its own -O2 for release configs anyway), and BL_BUILD_DEBUG is set
# explicitly, so blend2d/core/api.h keeps every BL_ASSERT live (a failed one calls
# bl_runtime_assertion_failure -> abort()). The harness objects get the same define, so inline header
# code matches the library.
ASSERT_FLAGS="-DBL_BUILD_DEBUG"
FUZZ_CFLAGS="$SANITIZER_FLAGS -fsanitize=fuzzer-no-link $DEBUG_FLAGS $ASSERT_FLAGS"
cmake -S . -B build_fuzz "${COMMON_CMAKE[@]}" \
  -DCMAKE_C_FLAGS_RELEASE=-O2 -DCMAKE_CXX_FLAGS_RELEASE=-O2 \
  -DCMAKE_C_FLAGS="$FUZZ_CFLAGS" -DCMAKE_CXX_FLAGS="$FUZZ_CFLAGS"
cmake --build build_fuzz -j"$MAYHEM_JOBS" --target blend2d

# 2) Harnesses: libFuzzer binary + standalone reproducer each.
HCXX=(-std=c++17 -DBL_STATIC $ASSERT_FLAGS -I"$SRC" -I"$SRC/mayhem/harnesses")
LIBS=("$SRC/build_fuzz/libblend2d.a" -lpthread -lrt -lm)
$CXX $SANITIZER_FLAGS $DEBUG_FLAGS -c mayhem/lsan_off.cc -o build_fuzz/lsan_off.o
$CC $SANITIZER_FLAGS $DEBUG_FLAGS -c "$STANDALONE_FUZZ_MAIN" -o build_fuzz/standalone_main.o
for h in fuzz_font_shape fuzz_png fuzz_jpeg fuzz_font_outlines fuzz_bmp fuzz_qoi \
         fuzz_path_stroke fuzz_render fuzz_bitset; do
  $CXX $SANITIZER_FLAGS $DEBUG_FLAGS "${HCXX[@]}" -c "mayhem/harnesses/$h.cpp" -o "build_fuzz/$h.o"
  $CXX $SANITIZER_FLAGS $DEBUG_FLAGS $LIB_FUZZING_ENGINE "build_fuzz/$h.o" build_fuzz/lsan_off.o \
    "${LIBS[@]}" -o "/mayhem/$h"
  $CXX $SANITIZER_FLAGS $DEBUG_FLAGS "build_fuzz/$h.o" build_fuzz/standalone_main.o build_fuzz/lsan_off.o \
    "${LIBS[@]}" -o "/mayhem/$h-standalone"
done

# 3) Upstream unit-test runner (bl_test_runner), NORMAL flags, separate tree.
env -u CFLAGS -u CXXFLAGS -u LDFLAGS cmake -S . -B build_test "${COMMON_CMAKE[@]}" -DBLEND2D_TEST=ON \
  -DCMAKE_C_FLAGS="$COVERAGE_FLAGS" -DCMAKE_CXX_FLAGS="$COVERAGE_FLAGS"
cmake --build build_test -j"$MAYHEM_JOBS" --target bl_test_runner
