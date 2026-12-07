#!/usr/bin/env bash
#
# mayhem/test.sh — RUN this repo's OWN functional test suite (already built by mayhem/build.sh).
# exit 0 = pass. EDIT per repo. PATCH-grade oracle: after an agent patches the source, the grader
# rebuilds (build.sh) then runs this. DELETE this file if the repo has no meaningful tests.
#
# IMPORTANT:
#  * Must assert BEHAVIOR/OUTPUT, not just exit status. The oracle has to check asserted values /
#    golden-output diffs / known-answer results — so a PATCH that "fixes" a bug by making the program
#    exit(0) (or any no-op) FAILS here. Running inputs and checking only "exit 0 / didn't crash" is
#    NOT a functional test (it's trivially reward-hackable) — use the project's real assertion suite.
#  * Do NOT build here — mayhem/build.sh already compiled the test suite (with the project's normal
#    flags). This script only RUNS the pre-built tests and reports counts. If the test runner is
#    missing, that's a build.sh bug — fail loudly rather than silently rebuilding.
#  * REQUIRED OUTPUT — a CTRF (https://ctrf.io) summary so Mayhem/the PATCH grader reads the counts:
#      - writes a CTRF JSON report to ${CTRF_REPORT:-$SRC/ctrf-report.json}, and
#      - prints a one-line `CTRF {...}` marker to stdout (same JSON, compact).
#    Only `results.summary` (with tests/passed/failed/pending/skipped/other) is required.
#    Use the emit_ctrf helper below; it computes tests = passed+failed+skipped and sets the exit
#    code (0 iff failed==0). Map your framework's output to passed/failed/skipped.
set -uo pipefail
[ -n "${SOURCE_DATE_EPOCH:-}" ] || unset SOURCE_DATE_EPOCH
: "${MAYHEM_JOBS:=$(nproc)}"   # build parallelism; env-overridable, falls back to nproc (use -j"$MAYHEM_JOBS")
cd "$SRC"

# emit_ctrf <tool> <passed> <failed> [skipped] [pending] [other]
# Writes a CTRF report (file + stdout `CTRF {...}` marker) and returns non-zero iff failed>0.
emit_ctrf() {
  local tool="$1" passed="$2" failed="$3" skipped="${4:-0}" pending="${5:-0}" other="${6:-0}"
  local tests=$(( passed + failed + skipped + pending + other ))
  cat > "${CTRF_REPORT:-$SRC/ctrf-report.json}" <<JSON
{
  "results": {
    "tool": { "name": "$tool" },
    "summary": {
      "tests": $tests,
      "passed": $passed,
      "failed": $failed,
      "pending": $pending,
      "skipped": $skipped,
      "other": $other
    }
  }
}
JSON
  printf 'CTRF {"results":{"tool":{"name":"%s"},"summary":{"tests":%d,"passed":%d,"failed":%d,"pending":%d,"skipped":%d,"other":%d}}}\n' \
    "$tool" "$tests" "$passed" "$failed" "$pending" "$skipped" "$other"
  [ "$failed" -eq 0 ]
}

# Upstream's own unit tests (blend2d/**/*_test.cpp, "broken" framework) built by build.sh as
# build_test/bl_test_runner. The runner aborts on the first failed EXPECT, so every unit is run
# on its own (--run-<unit>) and counts as passed only if it exits 0 AND prints the framework's
# "All tests passed!" verdict. Each unit asserts known values (pixel results, decoded data,
# geometry results), so a neutered library fails here.
RUNNER="$SRC/build_test/bl_test_runner"
if [ ! -x "$RUNNER" ]; then
  echo "test.sh: $RUNNER missing (build.sh must build it)" >&2
  emit_ctrf "blend2d-broken" 0 1 0
  exit 1
fi

mapfile -t UNITS < <("$RUNNER" --list 2>&1 | sed -n 's/^  \([A-Za-z0-9_]*\) \[priority=.*$/\1/p')
passed=0 failed=0
if [ "${#UNITS[@]}" -eq 0 ]; then
  echo "test.sh: bl_test_runner --list reported no units" >&2
  failed=1
fi
for u in "${UNITS[@]}"; do
  out=$("$RUNNER" "--run-$u" 2>&1); rc=$?
  if [ $rc -eq 0 ] && grep -q "All tests passed!" <<<"$out" && grep -q "Running $u" <<<"$out"; then
    passed=$((passed+1))
  else
    failed=$((failed+1))
    echo "FAIL: unit $u (rc=$rc)"; tail -n 20 <<<"$out"
  fi
done
echo "units: ${#UNITS[@]} passed=$passed failed=$failed"
emit_ctrf "blend2d-broken" "$passed" "$failed" 0
