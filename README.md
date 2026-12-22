# Fractal

**A native programming language written by AI, not by humans.**
사람이 아니라 AI가 코딩하는 네이티브 프로그래밍 언어 · 미래지향 언어

> **Status: in development.** The specification is at 0.0.22. The first compiler builds and runs part of the language on Windows: functions, structs and their copies, enums without data, lists, text and tests. There is no release yet.

Today's languages are made for people. Fractal gives up being written by hand and is designed for one thing: an AI should read and write it cheaply and never have to guess.

```
int main(){
name="Fractal";
io.print($"hello, {name}");
return 0;
}
```

This is the form an AI reads and writes: indentation and line ends mean nothing, so nothing is spent on them. For people, `fractal show` prints the same code like this:

```
int main() {
  name = "Fractal";
  io.print($"hello, {name}");
  return 0;
}
```

- **One way to do each thing.** Nothing to choose between, so small and cheap models can use it too.
- **The whole language is two tables**, about 3,000 tokens: [keywords](spec/keyword-table.md) and [std](spec/std.md).
- **High-level surface, low-level inside.** Memory layout, freeing and checks are the compiler's work and never appear in the code.
- **Template effect without templates.** Copy a struct, change a field, and the original's functions work on the copy: `struct SpecificCache from Cache{SpecificData data;}`.
- **No backward compatibility.** The tables describe the current version only.

Performance on a level with C++ is the design goal. Fractal compiles to C, and clang makes the program.

## Specification

- [spec/keyword-table.md](spec/keyword-table.md): the language
- [spec/std.md](spec/std.md): the standard library

[Homepage](https://publish.ddukbaek2.com/fractal/) · [MIT License](LICENSE)
