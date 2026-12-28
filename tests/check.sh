#!/bin/sh
# Run the deterministic laptop tests. No Arduino install or hardware needed.
set -eu
CDPATH='' cd "$(dirname "$0")/.."
build=$(mktemp -d "${TMPDIR:-/tmp}/xmas-2026.XXXXXX")
trap 'rm -rf "$build"' EXIT
for name in game box internet; do
    "${CXX:-c++}" -std=c++17 -Wall -Wextra -Werror "tests/$name.cpp" -o "$build/$name"
    "$build/$name"
done
node tests/panel.cjs
node tests/simulator.cjs
node tests/stickers.cjs
node tests/duel.cjs
python3 tests/fold.py
echo 'Laptop checks passed. Run tests/compile-qtpy.sh separately for the board build.'
