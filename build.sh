#!/bin/sh
# builds bin/fractal with the pinned clang. same on Windows (Git Bash), Mac and Linux
cd "$(dirname "$0")" && mkdir -p bin
case "$(uname -s)" in MINGW*|MSYS*) set -- -o bin/fractal.exe -fuse-ld=lld ;; *) set -- -o bin/fractal ;; esac
exec .toolchain/llvm/bin/clang -std=c23 -O2 -Wall compiler/fractal.c "$@"
