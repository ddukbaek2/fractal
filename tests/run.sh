#!/bin/sh
# runs every test: sh tests/run.sh [folder with fractal]. projects in tests/ and examples/, then the mistakes in tests/wrong.txt
cd "$(dirname "$0")/.." || exit 1
fractal="${1:-bin}/fractal"
bad=0
export FRACTAL_PARTS=1 # a debug build is made of parts. when that does not work it would silently be made in one piece
same=$(git ls-files std examples tests | sort -f | uniq -di) # one file on Windows and Mac
[ -z "$same" ] || { bad=1; echo "FAILED: only capital letters differ: $same"; }
for mode in "" --release --dirty; do
  unset FRACTAL_DIRTY
  [ "$mode" = --dirty ] && export FRACTAL_DIRTY=1 # what has ended is overwritten, so that nobody can use it unnoticed
  for project in tests/*/; do
    unset FRACTAL_LIBRARY
    [ "$project" = tests/inside/ ] && export FRACTAL_LIBRARY=1 # what the library keeps for itself
    case "$project $(uname -s)" in tests/windows/*MINGW*|tests/windows/*MSYS*) ;; tests/windows/*) continue ;; esac
    out=$("$fractal" test "$project" ${mode#--dirty} 2>&1) || { bad=1; echo "FAILED $project $mode"; }
    echo "$project $mode: $out"
  done
done
unset FRACTAL_DIRTY
# the C of the tests must be right for every system, also for those that are not here
clang=.toolchain/llvm/bin/clang
"$clang" --version > /dev/null 2>&1 || clang=clang
for project in tests/*/; do
  unset FRACTAL_LIBRARY
  [ "$project" = tests/inside/ ] && export FRACTAL_LIBRARY=1
  "$fractal" test "$project" --keep-c > /dev/null 2>&1 || continue
  c="${project}build/$(basename "$project")-test.c"
  for system in x86_64-pc-windows-msvc aarch64-pc-windows-msvc x86_64-linux-gnu aarch64-linux-gnu "x86_64-linux-gnu -DFOREIGN" x86_64-apple-macos13 arm64-apple-macos13; do
    case "$project $system" in tests/windows/*windows*) ;; tests/windows/*) continue ;; esac
    "$clang" -std=gnu11 -w -ffreestanding -fsyntax-only --target=$system "$c" || { bad=1; echo "FAILED $project for $system"; }
  done
  rm -f "$c"
done
# and the parts of a debug build must fit together there
for target in windows-arm64 linux-x64 linux-arm64; do
  "$fractal" test tests/tasks/ --target=$target > /dev/null || { bad=1; echo "FAILED parts for $target"; }
done
echo "all systems checked"
unset FRACTAL_LIBRARY
# what an AI asks (tests/serve.txt), and what it has to hear
dir=$(mktemp -d)
"$fractal" serve "$dir" < tests/serve.txt | sed 's/"version":"[^"]*"//; s/\r//' | LC_ALL=C sort > "$dir/served"
diff tests/served.txt "$dir/served" && echo "the server answers" || { bad=1; echo "FAILED the server"; }
rm -rf "$dir"
# the programs of the page to begin with
dir=$(mktemp -d)
for part in 1 3; do
  mkdir "$dir/page$part"
  awk -v part=$part '/^```$/ { n++; next } n == part' spec/start.md > "$dir/page$part/main.fractal"
  "$fractal" test "$dir/page$part" > /dev/null 2>&1 || { bad=1; echo "FAILED page: program $part"; "$fractal" test "$dir/page$part"; }
done
echo "the first page is right"
# a word without a part of its own is answered with the lines that say it
"$fractal" language match bytes | grep -q "^S2 match" || { bad=1; echo "FAILED language match"; }
"$fractal" language nothing_like_it > /dev/null 2>&1 && { bad=1; echo "FAILED language nothing_like_it"; }
rm -rf "$dir"
# what people write in other languages is put into the one form, and every definition into its own file
dir=$(mktemp -d)
mkdir "$dir/habits"
cp tests/habits.txt "$dir/habits/main.fractal"
for round in 1 2; do
  out=$("$fractal" run "$dir/habits" 2> /dev/null | tr -d '\r')
  [ "$out" = '3 0.5 1 true [1,6,4] 2 <axx>!<bx>! ["axx","bx"] ["x"] {"a":[1]} 4 7 true 9 6 10' ] || { bad=1; echo "FAILED habits: $out"; }
done
[ "$(cd "$dir/habits" && ls *.fractal | LC_ALL=C sort | xargs echo)" = "LIMIT.fractal Point.fractal main.fractal thrice.fractal twice.fractal" ] && grep -q '^names=\[\];$' "$dir/habits/main.fractal" && echo "habits are put right" || { bad=1; echo "FAILED habits: the files"; }
rm -rf "$dir"
# what is refused stays as it was written, and a mistake is told at its place there. what is taken gets the one form, every definition in its own file
dir=$(mktemp -d)
mkdir "$dir/kept" "$dir/came"
printf 'int old(int x){return x;}\n' > "$dir/came/old.fractal"
printf 'struct Bag{\n    int size;\n    List<int> held;\n}\n\nint old(int a, int b) {\n    a += 1;   // one more\n    return a + b;\n}\n\nint main() {\n    var bag = new Bag { size = 1, held = new List<int>() };\n    bag.held.Add(old(1, 2));\n    Console.WriteLine("got " + bag.held.Count + missing);\n    return 0;\n}\n' > "$dir/came/main.fractal"
cp "$dir/came/"* "$dir/kept"
out=$("$fractal" run "$dir/kept" 2>&1 | tr -d '\r')
[ "$out" = 'main.fractal:14:49: error: missing has no value yet' ] && diff -r "$dir/came" "$dir/kept" || { bad=1; echo "FAILED kept: refused: $out"; }
sed 's/ + missing//' "$dir/came/main.fractal" > "$dir/kept/main.fractal"
out=$("$fractal" run "$dir/kept" 2> /dev/null | tr -d '\r')
[ "$out" = 'got 1' ] && grep -q '^return a+b;$' "$dir/kept/old.fractal" && [ "$(ls "$dir/kept" | grep -c fractal)" = 3 ] && echo "what is refused stays as it was written" || { bad=1; echo "FAILED kept: taken: $out"; }
rm -rf "$dir"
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
echo "$count mistakes checked"
# tests/runs.txt: small programs, "=== name", with what they print in "--- ../expected"
count=0 name=
compare() {
  [ -n "$name" ] || return
  count=$((count + 1))
  for FRACTAL_DIRTY in "" 1; do
    if [ -n "$FRACTAL_DIRTY" ]; then export FRACTAL_DIRTY; else unset FRACTAL_DIRTY; fi
    out=$("$fractal" run "$dir/p" 2>&1 < /dev/null | tr -d '\r' | grep -v ': one file holds one definition\| would be one file on Windows and Mac\|: a file is named like its definition\|: a field has no value in its struct\|: a function stands inside of its struct')
    [ "$out" = "$(cat "$dir/expected")" ] || { bad=1; printf 'FAILED %s\nEXPECTED %s\nFOUND    %s\n' "$name" "$(cat "$dir/expected")" "$out"; }
  done
  unset FRACTAL_DIRTY
}
while IFS= read -r line || [ -n "$line" ]; do
  case "$line" in
    "=== "*) compare; name=${line#=== }; rm -rf "$dir/p" "$dir/expected"; mkdir "$dir/p" ;;
    "--- "*) file="$dir/p/${line#--- }"; mkdir -p "$(dirname "$file")" ;;
    *) printf '%s\n' "$line" >> "$file" ;;
  esac
done < tests/runs.txt
compare
rm -rf "$dir"
echo "$count programs compared"
# tests/memory.txt: what loops make and do not need any more has to go. each makes half a million objects or more
dir=$(mktemp -d) && count=0 name=
export FRACTAL_TAKEN=1
taken() {
  [ -n "$name" ] || return
  count=$((count + 1))
  out=$("$fractal" run "$dir/p" --release 2>&1 < /dev/null | sed -n 's/^taken: 0*\([0-9][0-9]*\) MB.*/\1/p')
  [ "${out:-999}" -le 16 ] || { bad=1; echo "FAILED $name: it took ${out:-?} MB"; }
}
while IFS= read -r line || [ -n "$line" ]; do
  case "$line" in
    "=== "*) taken; name=${line#=== }; mkdir -p "$dir/p"; rm -f "$dir/p"/*.fractal ;;
    *) printf '%s\n' "$line" >> "$dir/p/main.fractal" ;;
  esac
done < tests/memory.txt
taken
unset FRACTAL_TAKEN
rm -rf "$dir"
echo "$count programs keep little"
exit $bad
