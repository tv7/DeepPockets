#!/bin/sh
# Builds DeepPockets.asi and runs the tests (Git Bash, Visual Studio 2022).
set -e
cd "$(dirname "$0")"
CM=$(command -v cmake || echo "/c/Program Files/Microsoft Visual Studio/2022/Community/Common7/IDE/CommonExtensions/Microsoft/CMake/CMake/bin/cmake.exe")
[ -f build/CMakeCache.txt ] || "$CM" -S . -B build -A x64 > /dev/null
"$CM" --build build --config Release > build/log.txt 2>&1 || { grep -E "error" build/log.txt | sort -u | head -40; exit 1; }
grep -E "warning" build/log.txt | sort -u | head -20 || true
build/Release/deeppockets_tests.exe
