#!/bin/sh
# builds bin/fractal with the pinned clang. same on Windows (Git Bash), Mac and Linux. sh build.sh bin/next builds there instead
cd "$(dirname "$0")" && out="${1:-bin}" && mkdir -p "$out"
case "$(uname -s)" in MINGW*|MSYS*) set -- -o "$out/fractal.exe" -fuse-ld=lld ;; *) set -- -o "$out/fractal" ;; esac
exec .toolchain/llvm/bin/clang -std=c23 -O2 -Wall compiler/fractal.c "$@"
