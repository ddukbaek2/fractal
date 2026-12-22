#!/bin/sh
# builds bin/fractal. same on Windows (Git Bash), Mac and Linux. sh build.sh bin/next builds there instead
# needs clang 19 or newer with lld: the one in .toolchain/llvm, or else the one that is installed
cd "$(dirname "$0")" && out="${1:-bin}" && mkdir -p "$out" || exit 1
clang=.toolchain/llvm/bin/clang
[ -e "$clang" ] || [ -e "$clang.exe" ] || clang=clang
# the standard library goes into the program: \1 path, the text, for every file
(cd std && find . -name '*.fractal' | LC_ALL=C sort | while read -r f; do printf '\001%s\n' "${f#./}"; tr -d '\r' < "$f"; done) > "$out/library.txt"
case "$(uname -s)" in MINGW*|MSYS*) set -- -o "$out/fractal.exe" -fuse-ld=lld ;; *) set -- -o "$out/fractal" ;; esac
"$clang" -std=c23 -O2 -Wall --embed-dir="$out" compiler/fractal.c "$@" && rm "$out/library.txt"
