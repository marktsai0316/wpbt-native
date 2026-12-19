#!/usr/bin/env bash
# 每次設定都傳入相同的編譯器，避免預設值覆蓋自訂路徑。
set -euo pipefail
cd "$(dirname "$0")/.."
pe="${1:?請指定 x64 Console PE 路徑（相對專案根目錄或絕對路徑）}"
test -f "$pe"
mkdir -p build/reports
for compiler in gcc clang; do
  cc="${GCC_BIN:-gcc}"
  if [[ "$compiler" == clang ]]; then cc="${CLANG_BIN:-clang}"; fi
  for mode in debug release; do
    preset="host-$compiler-$mode"
    cmake --preset "$preset" -DCMAKE_C_COMPILER="$(command -v "$cc")" -DPE_TEST_FILE="$(realpath "$pe")"
    cmake --build --preset "$preset"
    ctest --preset "$preset" --no-tests=error | tee "build/reports/$preset.log"
  done
done
