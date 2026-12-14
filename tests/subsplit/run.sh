#!/bin/bash
# breaks in a subtitle's timing: tests/subsplit/run.sh
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/../.." && pwd)"; mkdir -p "$ROOT/build"
cc -std=c11 -Wall -Wextra -Werror -O1 -g ${SB_ASAN:+-fsanitize=address,undefined} -I"$ROOT/src" \
  "$ROOT/tests/subsplit/test_subsplit.c" "$ROOT/src/core/subsplit.c" -lm -o "$ROOT/build/subsplit_test"
"$ROOT/build/subsplit_test"
