#!/bin/sh
# puts what fractal needs of the official LLVM into .toolchain/llvm: sh tools/llvm.sh linux-x64|linux-arm64|windows-x64|windows-arm64
# a Mac uses the clang of Xcode
version=23.1.7
case "$1" in
  linux-x64) name=LLVM-$version-Linux-X64 sum=bfee2ae6c504a25959214f4af7bfaa7e29b4aaef54f98f59daa3385449c5baf0 ;;
  linux-arm64) name=LLVM-$version-Linux-ARM64 sum=c857d14fc85529a275f37299592886b6e15054200c33694527a07f34fc216260 ;;
  windows-x64) name=clang+llvm-$version-x86_64-pc-windows-msvc sum=525654af41500b4ead89a02f1657d23fc1351ffb3950a936155fd19bf77c5322 ;;
  windows-arm64) name=clang+llvm-$version-aarch64-pc-windows-msvc sum=2e4f02678e1c895e9fcc86b2da544fb35b3622d8b2dc46a591b54980ed462d7b ;;
  *) echo "usage: sh tools/llvm.sh linux-x64|linux-arm64|windows-x64|windows-arm64" >&2; exit 2 ;;
esac
cd "$(dirname "$0")/.." || exit 1
[ -e .toolchain/llvm ] && { echo ".toolchain/llvm is there already"; exit 0; }
work=$(mktemp -d) || exit 1
curl -fsSL --retry 3 -o "$work/llvm.tar.zst" "https://github.com/llvm/llvm-project/releases/download/llvmorg-$version/$(echo "$name" | sed 's/+/%2B/').tar.zst" || exit 1
echo "$sum *$work/llvm.tar.zst" | sha256sum -c - || exit 1
mkdir "$work/all" && zstd -q -d -c --long=31 "$work/llvm.tar.zst" | tar -xf - -C "$work/all" || exit 1
rm "$work/llvm.tar.zst"
from="$work/all/$name" to="$work/llvm" exe=
case "$1" in windows-*) exe=.exe ;; esac
mkdir -p "$to/bin" "$to/lib/clang/23/lib" || exit 1
# one program under several names. a copy of each name would be large, so Linux gets links, Windows only the names that are used
cp -L "$from/bin/clang$exe" "$from/bin/lld$exe" "$from/bin/llvm-ar$exe" "$to/bin/" || exit 1
if [ -z "$exe" ]; then
  for n in ld.lld lld-link; do ln -s lld "$to/bin/$n"; done
  ln -s llvm-ar "$to/bin/llvm-dlltool"
  strip "$to/bin/clang" "$to/bin/lld" "$to/bin/llvm-ar"
else
  mv "$to/bin/lld.exe" "$to/bin/lld-link.exe" && cp "$to/bin/lld-link.exe" "$to/bin/ld.lld.exe" && mv "$to/bin/llvm-ar.exe" "$to/bin/llvm-dlltool.exe"
fi
cp -R "$from/lib/clang/23/include" "$to/lib/clang/23/" || exit 1
for l in $(cd "$from/lib/clang/23/lib" && find . -name '*builtins*'); do mkdir -p "$to/lib/clang/23/lib/$(dirname "$l")"; cp "$from/lib/clang/23/lib/$l" "$to/lib/clang/23/lib/$l"; done
curl -fsSL --retry 3 -o "$to/LICENSE.TXT" "https://raw.githubusercontent.com/llvm/llvm-project/llvmorg-$version/llvm/LICENSE.TXT" || exit 1
mkdir -p .toolchain && mv "$to" .toolchain/llvm && rm -rf "$work"
du -sh .toolchain/llvm
