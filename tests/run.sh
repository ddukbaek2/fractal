#!/bin/sh
# runs every test: sh tests/run.sh [folder with fractal]. projects in tests/ and examples/, then the mistakes in tests/wrong.txt
cd "$(dirname "$0")/.." || exit 1
fractal="${1:-bin}/fractal"
bad=0
for mode in "" --release; do
  for project in tests/*/; do
    case "$project $(uname -s)" in tests/windows/*MINGW*|tests/windows/*MSYS*) ;; tests/windows/*) continue ;; esac
    out=$("$fractal" test "$project" $mode 2>&1) || { bad=1; echo "FAILED $project $mode"; }
    echo "$project $mode: $out"
  done
done
# tests/wrong.txt: "=== what is expected in the output" ("==? " when its tests are run), then the files of a small project, each after "--- name"
dir=$(mktemp -d) && count=0
check() {
  [ -n "$want" ] || return
  count=$((count + 1))
  out=$("$fractal" $how "$dir/p" 2>&1 < /dev/null)
  case "$out" in *"$want"*) ;; *) bad=1; printf 'EXPECTED %s\nFOUND    %s\n' "$want" "$out" ;; esac
}
want= file=
while IFS= read -r line || [ -n "$line" ]; do
  case "$line" in
    "=== "*|"==? "*)
      check
      case "$line" in "=== "*) how=run ;; *) how=test ;; esac
      want=${line#==[=?] }; rm -rf "$dir/p"; mkdir "$dir/p"; file="$dir/p/main.fractal" ;;
    "--- "*) file="$dir/p/${line#--- }"; mkdir -p "$(dirname "$file")" ;;
    *) printf '%s\n' "$line" >> "$file" ;;
  esac
done < tests/wrong.txt
check
rm -rf "$dir"
echo "$count mistakes checked"
exit $bad
