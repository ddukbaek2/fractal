# Fractal

**A native programming language written by AI, not by humans.**
사람이 아니라 AI가 코딩하는 네이티브 프로그래밍 언어 · 미래지향 언어

> **Status: in development.** The specification is at 0.0.44. The compiler builds and runs a large part of the language on Windows, Mac and Linux: structs with their functions and copies, enums, Result, lists, Map, Set, text, regular expressions, files, other programs, HTTP and TCP, time, dates, random numbers, JSON and tests, with the standard library for them, tasks and Channels between them, windows with drawing, input and sound, WebSocket, and C functions, pointers and callbacks. All tests pass on Windows, Mac and Linux, each on x64 and on arm64, [after every change](https://github.com/ddukbaek2/fractal/actions).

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
- **One page to begin with**, about 2,800 tokens: [what is different from C#](spec/start.md), printed by `fractal language`. The rest is looked up when it is needed: the whole language is two tables, about 11,000 tokens: [keywords](spec/keyword-table.md) and [std](spec/std.md).
- **Habits are put right.** What can only mean one thing is not refused but put into the one form, in the file itself: `int x=5;`, `new Item(...)`, `foreach`, `switch`, `a?b:c`, `"a"+b`, `m["k"]=1`, `items.Where(x=>x.price>5)`, `Console.WriteLine(x)`, several definitions in one file. What would mean something else is said, never changed silently.
- **High-level surface, low-level inside.** Memory layout and checks are the compiler's work and never appear in the code. Nobody writes how long an object lives: the compiler reads the whole program and puts the code that ends each object into it. No garbage collector, no reference counting, no owners, no moving.
- **Template effect without templates.** Copy a struct, change a field, and the original's functions work on the copy: `struct SpecificCache from Cache{SpecificData data;}`.
- **Nothing hidden.** No decorators, no attributes, no operator tricks. What a line does can be read in that line.
- **No backward compatibility.** The tables describe the current version only.

Performance on a level with C++ is the design goal. Fractal compiles to C, and clang makes the program.

## Install

Mac and Linux:

```
curl -fsSL https://raw.githubusercontent.com/ddukbaek2/fractal/dev/install.sh | sh
```

Windows, in PowerShell:

```
irm https://raw.githubusercontent.com/ddukbaek2/fractal/dev/install.ps1 | iex
```

On Windows and Linux the clang and the linker that Fractal needs come with it (100 to 165 MB). A Mac needs those of Xcode 26 or its command line tools: `xcode-select --install`.

## Build

You need [LLVM](https://github.com/llvm/llvm-project/releases) with clang and lld, version 19 or newer (tested with 23.1.7): installed, or put into `.toolchain/llvm` in this folder. On a Mac the clang of Xcode 26 is enough: lld is only needed to build for Windows and Linux.

```
git clone https://github.com/ddukbaek2/fractal
cd fractal
sh build.sh
bin/fractal run examples/hello
sh tests/run.sh
```

On Windows run the `sh` lines in Git Bash.

## For AI tools

Put the page to begin with into the instructions of a project, and no AI has to ask for it:

```
fractal language >> CLAUDE.md
```

(or `AGENTS.md`, or whatever your tool reads first.) `fractal write` then does the rest in one step: it takes definitions, checks and tests them, builds the program and runs it.

`fractal serve folder` is an MCP server on its input and output, with three tools: `language` gives the first page and more about one thing when asked, `read` gives definitions by name, `write` changes them, checks everything, runs the tests and the program, and answers with what is wrong or what came out. In Claude Code:

```
claude mcp add fractal -- /path/to/fractal serve .
```

## Specification

- [spec/start.md](spec/start.md): the page to begin with
- [spec/keyword-table.md](spec/keyword-table.md): the language
- [spec/std.md](spec/std.md): the standard library

[Homepage](https://publish.ddukbaek2.com/fractal/) · [MIT License](LICENSE)
