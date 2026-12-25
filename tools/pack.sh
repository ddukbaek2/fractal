#!/bin/sh
# makes the file that people download: sh tools/pack.sh SYSTEM, after sh build.sh. it is written to build/pack
system=$1
cd "$(dirname "$0")/.." || exit 1
exe=; case "$system" in windows-*) exe=.exe ;; linux-*|mac-*) ;; *) echo "usage: sh tools/pack.sh SYSTEM" >&2; exit 2 ;; esac
out=build/pack && mkdir -p "$out" && work=$(mktemp -d) && to="$work/fractal" && mkdir -p "$to/bin" || exit 1
cp "bin/fractal$exe" "$to/bin/" && cp LICENSE README.md "$to/" || exit 1
case "$system" in mac-*) ;; *) mkdir "$to/.toolchain" && cp -R .toolchain/llvm "$to/.toolchain/llvm" || exit 1 ;; esac
if [ -n "$exe" ]; then
  name=fractal-$system.zip; (cd "$work" && 7z a -tzip -mx=9 "$name" fractal > /dev/null) || exit 1
else
  name=fractal-$system.tar.gz; (cd "$work" && tar -cf - fractal | gzip -9 > "$name") || exit 1
fi
mv "$work/$name" "$out/$name" && rm -rf "$work"
(cd "$out" && if command -v sha256sum > /dev/null; then sha256sum "$name"; else shasum -a 256 "$name"; fi | sed 's/ \*/  /' > "$name.sha256")
ls -l "$out"
