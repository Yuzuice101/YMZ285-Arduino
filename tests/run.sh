#!/bin/sh
set -eu
cd "$(dirname "$0")/.."
build="$(mktemp -d)"
trap 'rm -rf "$build"' EXIT HUP INT TERM
cxx="${CXX:-g++}"
"$cxx" -std=c++11 -Wall -Wextra -Werror -Itests -Isrc src/YMZ285.cpp tests/test.cpp -o "$build/test"
"$build/test"
for f in examples/*/*.ino; do
  "$cxx" -std=c++11 -Wall -Wextra -Werror -Itests -Isrc -x c++ -c "$f" -o "$build/$(basename "$f").o"
done
echo "All example translation units compiled (mock Arduino API)."
