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
  c="${project}build/.test/$(basename "$project").c"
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
# the programs of the guide
dir=$(mktemp -d)
for part in 1 5; do
  mkdir "$dir/page$part"
  awk -v part=$part '/^```$/ { n++; next } n == part' spec/start.md > "$dir/page$part.txt"
  "$fractal" write "$dir/page$part" < "$dir/page$part.txt" > /dev/null 2>&1 || { bad=1; echo "FAILED guide: program $part"; "$fractal" write "$dir/page$part" < "$dir/page$part.txt"; }
done
# build/ has one program, the one of the tests stands apart
mkdir "$dir/one" && printf 'int one(){return 1;}\ntest one()==1;\nint main(){return 0;}\n' | "$fractal" write "$dir/one" --release > /dev/null 2>&1
set -- "$dir"/one/build/one*
[ -d "$dir/one/build/.test" ] || { bad=1; echo "FAILED the tests have no folder of their own"; }
for made in "$@"; do case "$made" in */one|*/one.exe|*/one.parts) ;; *) bad=1; echo "FAILED build/ has $made" ;; esac; done
out=$(printf '// a note\nint main(){\nreturn 0;\n}\n' | "$fractal" write "$dir/comment" 2>&1)
case $out in *"no comments in Fractal"*) ;; *) bad=1; echo "FAILED write takes a comment: $out" ;; esac
"$fractal" write "$dir/piece" > /dev/null 2>&1 <<'END'
int main(){n=3;for(i in 1..n+1){io.write($"{i}");}return 0;}
END
out=$(printf 'main{for(i in 1..n+1){}={for(i in 2..n+1){}\n' | "$fractal" write "$dir/piece" -- 2>&1)
case $out in *23) ;; *) bad=1; echo "FAILED a piece with an open brace: $out" ;; esac
"$fractal" write "$dir/cut" > /dev/null 2>&1 <<'END'
int main(){
for(i in 0..5){
if(i==1){
io.write("a");
}else if(i==2){
io.write("b");
}else{
io.write($"{i}");
}
}
return 0;
}
END
cat > "$dir/pieces.txt" <<'END' # not inside of $( ): the bash of a Mac counts the brackets in it
main{}else if(i==2){io.write("b");}}={}else if(i==2||i==4){
io.write("b");
}else if(i==3){
io.write("c");
}}
main{i==1){io.write("a");}={i==1){io.write("A");}
main{else{io}={else{io}
int more(){return 1;}
END
out=$("$fractal" write "$dir/cut" -- 2>&1 < "$dir/pieces.txt")
case $out in *0Abcb) ;; *) bad=1; echo "FAILED pieces from the middle of the code: $out" ;; esac
[ -f "$dir/cut/more.fractal" ] || { bad=1; echo "FAILED what stands behind a piece"; }
out=$(printf 'else if(i==9){io.write("z");}
' | "$fractal" write "$dir/cut" 2>&1)
case $out in *"not a definition"*) ;; *) bad=1; echo "FAILED else is no definition: $out" ;; esac
out=$(printf 'main{}else if(i==2||i==4){io.write("b");}}={}else if(i==2){io.write("b");}\nint most(){return 2;}\n' | "$fractal" write "$dir/cut" 2>&1)
case $out in *"a brace is missing"*"1 { and 2 } in the old words, 1 { and 1 } in the new"*) ;; *) bad=1; echo "FAILED a piece without its last brace: $out" ;; esac
[ -f "$dir/cut/most.fractal" ] || { bad=1; echo "FAILED what stands behind a piece without its last brace"; }
[ -f "$dir/cut/if.fractal" ] && { bad=1; echo "FAILED a function with the name if"; }
out=$(printf 'main{2..n+1}={1..n+1}\n' | "$fractal" write "$dir/piece" -- 2>&1)
case $out in *123) ;; *) bad=1; echo "FAILED a piece of a line: $out" ;; esac
echo "the guide is right"
# a word without a part of its own is answered with the lines that say it
"$fractal" language match bytes | grep -q "^S2 match" || { bad=1; echo "FAILED language match"; }
"$fractal" language nothing_like_it > /dev/null 2>&1 && { bad=1; echo "FAILED language nothing_like_it"; }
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
    out=$("$fractal" run "$dir/p" 2>&1 < /dev/null | tr -d '\r')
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
    "--- "*) file="$dir/p/${line#--- }" ;;
    *) printf '%s\n' "$line" >> "$file" ;;
  esac
done < tests/memory.txt
taken
unset FRACTAL_TAKEN
rm -rf "$dir"
echo "$count programs keep little"
exit $bad
