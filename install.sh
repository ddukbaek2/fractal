#!/bin/sh
# installs fractal on a Mac or on Linux: curl -fsSL https://raw.githubusercontent.com/ddukbaek2/fractal/dev/install.sh | sh
# into ~/.fractal, or $FRACTAL_HOME. FRACTAL_VERSION=0.0.44 takes that version instead of the newest. to remove it, delete the folder
main() {
  set -e
  home="${FRACTAL_HOME:-$HOME/.fractal}"
  case "$(uname -s)" in
    Darwin) os=mac; [ "$(sysctl -n hw.optional.arm64 2>/dev/null)" = 1 ] && cpu=arm64 || cpu=x64 ;;
    Linux) os=linux; case "$(uname -m)" in x86_64) cpu=x64 ;; aarch64|arm64) cpu=arm64 ;; *) echo "fractal: no download for $(uname -m)" >&2; exit 1 ;; esac ;;
    *) echo "fractal: on Windows use install.ps1, see the README" >&2; exit 1 ;;
  esac
  file="fractal-$os-$cpu.tar.gz"
  from="${FRACTAL_FROM:-https://github.com/ddukbaek2/fractal/releases/${FRACTAL_VERSION:+download/$FRACTAL_VERSION}}"
  [ -n "$FRACTAL_FROM" ] || [ -n "$FRACTAL_VERSION" ] || from="${from}latest/download"
  work=$(mktemp -d)
  trap 'rm -rf "$work"' EXIT
  echo "downloading $file"
  curl -fsSL --retry 3 -o "$work/$file" "$from/$file"
  curl -fsSL --retry 3 -o "$work/$file.sha256" "$from/$file.sha256"
  (cd "$work" && if command -v sha256sum > /dev/null; then sha256sum -c "$file.sha256"; else shasum -a 256 -c "$file.sha256"; fi) > /dev/null || { echo "fractal: the download is damaged, nothing was changed" >&2; exit 1; }
  tar -xzf "$work/$file" -C "$work"
  # the old one goes only when the new one is complete, and only if it is one
  if [ -e "$home" ]; then
    [ -e "$home/bin/fractal" ] || { echo "fractal: $home is there and is not fractal. nothing was changed" >&2; exit 1; }
    mkdir -p "$home/.toolchain"
    rm -rf "$home/.toolchain/llvm"
  fi
  mkdir -p "$home"
  cp -R "$work/fractal/." "$home/"
  echo "installed $home/bin/fractal"
  if [ "$os" = mac ] && ! clang --version > /dev/null 2>&1; then echo "fractal needs clang on a Mac: xcode-select --install"; fi
  case ":$PATH:" in *":$home/bin:"*) return ;; esac
  case "${SHELL##*/}" in zsh) profile="$HOME/.zshrc" ;; bash) [ "$os" = mac ] && profile="$HOME/.bash_profile" || profile="$HOME/.bashrc" ;; *) profile="$HOME/.profile" ;; esac
  line="export PATH=\"$home/bin:\$PATH\""
  grep -qsF "$line" "$profile" || printf '%s\n' "$line" >> "$profile"
  echo "added to PATH in $profile: open a new terminal, or run: $line"
}
main
