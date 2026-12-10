#!/usr/bin/env bash
# mayhem/test.sh — runs the gtest suites mayhem/build.sh built (normal flags): upstream's
# hardware_interface/test/test_lexical_casts.cpp, transmission_interface/test/*_transmission_test.cpp +
# utils_test.cpp, and the parser known-answer tests in
# mayhem/oracle/. Counts come from gtest's own summary lines, so a binary that exits 0 without
# running its tests counts as failed.
set -uo pipefail
[ -n "${SOURCE_DATE_EPOCH:-}" ] || unset SOURCE_DATE_EPOCH
SRC="${SRC:-/mayhem}"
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

passed=0; failed=0
for t in test_lexical_casts test_parser_oracle simple_transmission_test differential_transmission_test \
         four_bar_linkage_transmission_test utils_test; do
  bin="$SRC/mayhem/build/test/$t"
  if [ ! -x "$bin" ]; then echo "missing $bin (run mayhem/build.sh)" >&2; failed=$((failed+1)); continue; fi
  expected=$("$bin" --gtest_list_tests 2>/dev/null | grep -c '^  ')
  out=$("$bin" 2>&1); rc=$?
  echo "$out"
  p=$(printf '%s\n' "$out" | sed -n 's/^\[  PASSED  \] \([0-9]*\) test.*/\1/p' | tail -1)
  p=${p:-0}
  f=0
  # every listed test must be reported passed; no list, no summary or a non-zero exit = failure
  if [ "$expected" -eq 0 ] || [ "$rc" -ne 0 ] || [ "$p" -ne "$expected" ]; then
    f=$(( expected > p ? expected - p : 1 ))
  fi
  passed=$((passed+p)); failed=$((failed+f))
done
emit_ctrf gtest "$passed" "$failed" 0
