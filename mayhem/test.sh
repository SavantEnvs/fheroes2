#!/usr/bin/env bash
#
# mayhem/test.sh — functional oracle for fheroes2, run on upstream's own tools that mayhem/build.sh built
# with normal release flags (build/tests). Upstream ships no unit-test suite, so these are known-answer
# tests over the same engine code the fuzzers reach (H2D reader/writer, zlib wrappers, image decoding,
# BMP writing, TIL decoding):
#   1. h2dmgr extract of the shipped files/data/resurrection.h2d yields exactly 71 items;
#   2. the extracted items hash to a known digest;
#   3. h2dmgr combine of those items into a new archive, extracted again, hashes to a known digest;
#   4. til2img on a fixed 2-tile 4x4 TIL writes two BMPs with known hashes.
# Emits a CTRF report; exits non-zero iff a test failed.
set -uo pipefail
[ -n "${SOURCE_DATE_EPOCH:-}" ] || unset SOURCE_DATE_EPOCH
: "${SRC:=/mayhem}"
cd "$SRC"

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

TOOLS_DIR="$SRC/build/tests"
for t in h2dmgr til2img; do
  if [ ! -x "$TOOLS_DIR/$t" ]; then
    echo "test.sh: $TOOLS_DIR/$t missing — mayhem/build.sh must build it" >&2
    emit_ctrf "fheroes2-tools" 0 4
    exit 1
  fi
done

WORK="$(mktemp -d "${TMPDIR:-/tmp}/fheroes2-test.XXXXXX")"
trap 'rm -rf "$WORK"' EXIT

passed=0 failed=0
check() { # check <name> <expected> <actual>
  if [ "$2" = "$3" ]; then
    echo "PASS: $1"; passed=$((passed + 1))
  else
    echo "FAIL: $1 (expected '$2', got '$3')"; failed=$((failed + 1))
  fi
}

# A fixed, non-trivial 256-colour palette (6-bit VGA components, as in the game's palettes).
for i in $(seq 0 255); do
  printf "\\$(printf %03o $((i % 64)))\\$(printf %03o $(((i * 3) % 64)))\\$(printf %03o $(((i * 7) % 64)))"
done > "$WORK/g.pal"

dir_digest() { # sha256 over the per-file sha256 list of a directory, in sorted name order
  if [ -d "$1" ] && [ -n "$(ls -A "$1")" ]; then
    (cd "$1" && sha256sum $(ls | LC_ALL=C sort)) | sha256sum | cut -d' ' -f1
  else
    echo "no-output"
  fi
}

# 1 + 2: extract the shipped H2D archive.
mkdir -p "$WORK/x1"
out1="$("$TOOLS_DIR/h2dmgr" extract "$WORK/x1" "$WORK/g.pal" "$SRC/files/data/resurrection.h2d" 2>&1)"
check "h2d-extract-count" "Total extracted items: 71" "$(printf '%s\n' "$out1" | grep 'Total extracted items' | tail -1)"
check "h2d-extract-digest" "85dee1830414f19a7d4eae2d7e1a690af69d305d37417aae373ea54dd4bed77f" "$(dir_digest "$WORK/x1/resurrection")"

# 3: combine the extracted items into a new archive and extract it again.
mkdir -p "$WORK/x2"
if [ -d "$WORK/x1/resurrection" ]; then
  "$TOOLS_DIR/h2dmgr" combine "$WORK/new.h2d" "$WORK/g.pal" "$WORK"/x1/resurrection/* > /dev/null 2>&1
  "$TOOLS_DIR/h2dmgr" extract "$WORK/x2" "$WORK/g.pal" "$WORK/new.h2d" > /dev/null 2>&1
fi
check "h2d-roundtrip-digest" "a61e3a109615e90b1d7524e9c06d2032e39351db4e932d59cf9e626bc3b2b91d" "$(dir_digest "$WORK/x2/new")"

# 4: decode a fixed TIL (2 tiles, 4x4) to BMP.
{
  printf '\002\000\004\000\004\000'
  for i in $(seq 0 31); do printf "\\$(printf %03o $((i * 5)))"; done
} > "$WORK/t.til"
mkdir -p "$WORK/ot"
"$TOOLS_DIR/til2img" "$WORK/ot" "$WORK/g.pal" "$WORK/t.til" > /dev/null 2>&1
til_actual="$( (cd "$WORK/ot/t" 2>/dev/null && sha256sum 000.bmp 001.bmp 2>/dev/null) | cut -d' ' -f1 | tr '\n' ' ')"
check "til-decode" "0f83101f08198cc49df1c0782b9a39bf4e130cf56a782998002772f0e22ce435 25562e6f8ef5126a10e6b35499f6f9af6b40980c0774ffd2f74582987d5133c3 " "$til_actual"

emit_ctrf "fheroes2-tools" "$passed" "$failed"
