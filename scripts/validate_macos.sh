#!/usr/bin/env bash
set -euo pipefail

if [[ $# -ne 3 ]]; then
  echo "Usage: $0 NUMALG_SOURCE NUMALG_PREFIX EVIDENCE_DIR" >&2
  exit 2
fi
NUMALG_SOURCE="$1"
NUMALG_PREFIX="$2"
EVIDENCE="$3"
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
EXPECTED_NUMALG="3f358526315363b17569ae3a00ba37a810f92695"

[[ -f "$ROOT/CMakeLists.txt" ]] || { echo "EstObs source not found: $ROOT" >&2; exit 2; }
[[ -d "$NUMALG_SOURCE/.git" ]] || { echo "NumAlg Git checkout not found: $NUMALG_SOURCE" >&2; exit 2; }
[[ -f "$NUMALG_PREFIX/include/vmar_numalg/dynamics.h" ]] || { echo "NumAlg installed headers not found: $NUMALG_PREFIX" >&2; exit 2; }
[[ -f "$NUMALG_PREFIX/lib/libvmar_numalg.dylib" ]] || { echo "NumAlg dylib not found in prefix: $NUMALG_PREFIX/lib" >&2; exit 2; }
[[ ! -e "$EVIDENCE" ]] || { echo "Evidence directory already exists; no files changed: $EVIDENCE" >&2; exit 2; }

ACTUAL_NUMALG="$(git -C "$NUMALG_SOURCE" rev-parse HEAD)"
[[ "$ACTUAL_NUMALG" == "$EXPECTED_NUMALG" ]] || {
  echo "NumAlg pin mismatch: expected $EXPECTED_NUMALG, found $ACTUAL_NUMALG" >&2
  exit 2
}
[[ -z "$(git -C "$NUMALG_SOURCE" status --porcelain)" ]] || {
  echo "NumAlg checkout is not clean; no dependency was changed." >&2
  git -C "$NUMALG_SOURCE" status --short --branch >&2
  exit 2
}

mkdir -p "$EVIDENCE"
printf 'EstObs source: %s\nNumAlg source: %s\nNumAlg commit: %s\nNumAlg prefix: %s\nEvidence: %s\n' \
  "$ROOT" "$NUMALG_SOURCE" "$ACTUAL_NUMALG" "$NUMALG_PREFIX" "$EVIDENCE" | tee "$EVIDENCE/environment.log"
sw_vers -productVersion 2>&1 | tee -a "$EVIDENCE/environment.log"
clang --version 2>&1 | head -n 1 | tee -a "$EVIDENCE/environment.log"
cmake --version 2>&1 | head -n 1 | tee -a "$EVIDENCE/environment.log"

set -o pipefail
cmake -S "$ROOT" -B "$EVIDENCE/estobs-build-release" \
  -DCMAKE_PREFIX_PATH="$NUMALG_PREFIX" -DCMAKE_BUILD_TYPE=Release \
  -DESTOBS_BUILD_TESTS=ON 2>&1 | tee "$EVIDENCE/estobs-configure-release.log"
cmake --build "$EVIDENCE/estobs-build-release" --parallel 4 \
  2>&1 | tee "$EVIDENCE/estobs-build-release.log"
ctest --test-dir "$EVIDENCE/estobs-build-release" --output-on-failure \
  2>&1 | tee "$EVIDENCE/estobs-ctest-release.log"

cmake -S "$ROOT" -B "$EVIDENCE/estobs-build-sanitize" \
  -DCMAKE_PREFIX_PATH="$NUMALG_PREFIX" -DCMAKE_BUILD_TYPE=Debug \
  -DESTOBS_ENABLE_SANITIZERS=ON -DESTOBS_BUILD_TESTS=ON \
  2>&1 | tee "$EVIDENCE/estobs-configure-sanitize.log"
cmake --build "$EVIDENCE/estobs-build-sanitize" --parallel 4 \
  2>&1 | tee "$EVIDENCE/estobs-build-sanitize.log"
ctest --test-dir "$EVIDENCE/estobs-build-sanitize" --output-on-failure \
  2>&1 | tee "$EVIDENCE/estobs-ctest-sanitize.log"

ESTOBS_PREFIX="$EVIDENCE/estobs-install"
cmake --install "$EVIDENCE/estobs-build-release" --prefix "$ESTOBS_PREFIX" \
  2>&1 | tee "$EVIDENCE/estobs-install.log"
CONSUMER_BUILD="$EVIDENCE/consumer-build"
cmake -S "$ROOT/examples/installed_consumer" -B "$CONSUMER_BUILD" \
  -DCMAKE_PREFIX_PATH="$ESTOBS_PREFIX;$NUMALG_PREFIX" -DCMAKE_BUILD_TYPE=Release \
  2>&1 | tee "$EVIDENCE/consumer-configure.log"
cmake --build "$CONSUMER_BUILD" --parallel 4 \
  2>&1 | tee "$EVIDENCE/consumer-build.log"
DYLD_LIBRARY_PATH="$ESTOBS_PREFIX/lib:$NUMALG_PREFIX/lib${DYLD_LIBRARY_PATH:+:$DYLD_LIBRARY_PATH}" \
  "$CONSUMER_BUILD/estobs_external_consumer" 2>&1 | tee "$EVIDENCE/consumer-run.log"

nm -gU "$ESTOBS_PREFIX/lib/libvmar_estobs.dylib" \
  2>&1 | grep '_vmar_estobs_' | tee "$EVIDENCE/public-symbols.txt"
otool -L "$ESTOBS_PREFIX/lib/libvmar_estobs.dylib" \
  2>&1 | tee "$EVIDENCE/estobs-otool.txt"
grep -q 'libvmar_numalg.dylib' "$EVIDENCE/estobs-otool.txt"
printf 'ESTOBS-H01 native macOS gates PASS\n' | tee "$EVIDENCE/native-gates-result.txt"
