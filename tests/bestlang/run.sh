#!/bin/bash
# the stream pick's audio language: tests/bestlang/run.sh
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/../.." && pwd)"; mkdir -p "$ROOT/build"
cc -std=c11 -D_GNU_SOURCE -DSB_BEST_PURE -Wall -Wextra -Wno-unused-parameter -O1 -g ${SB_ASAN:+-fsanitize=address,undefined} -I"$ROOT/src" -I"$ROOT/third_party/cjson" \
  "$ROOT/tests/bestlang/test_bestlang.c" "$ROOT/src/core/best.c" -lm -o "$ROOT/build/bestlang_test"
"$ROOT/build/bestlang_test"
