# MiniLang and Energy Race

MiniLang compiles a small, statically typed imperative language to readable three-address code (TAC). A C++17 interpreter runs the emitted file. Energy Race is a three-turn game written in MiniLang. Change a move in the terminal editor and run the updated buffer to see whether you win.

## Build and run

Requirements are a C++17 compiler and CMake 3.20 or newer. The modal editor also needs a POSIX terminal and curses development headers and libraries. The core builds with the standard C++ library. To disable the editor explicitly, add `-DMINILANG_EDITOR=OFF` when configuring. The commands below use a single-configuration CMake generator.

```sh
cmake -S . -B build
cmake --build build
./build/minilang compile examples/energy_race.src -o build/energy_race.tac
./build/minilang run build/energy_race.tac
ctest --test-dir build --output-on-failure
```

Use `scripts/compile.sh INPUT.src -o OUTPUT.tac` and `scripts/run.sh INPUT.tac` as CLI shortcuts. Set `MINILANG_BIN` to point the scripts at another build. The build was verified on arm64 macOS with Apple Clang 21.0.0, CMake 4.3.3 and the system curses library.

## Three worked examples

**1. Arithmetic and precedence.** Given `print(2 + 3 * 4);`, the compiler puts the multiplication first. The interpreter prints `14`.

```text
* t2 3 4
+ t1 2 t2
print t1
```

**2. Energy Race.** The game starts with five energy units. Each valid move of 1 or 2 advances that many squares and spends the same amount of energy. Invalid or unaffordable moves consume the turn. The goal is five squares after three turns. The shipped moves `2, 1, 1` print `4`, `1`, `false` on separate lines (distance, energy, win flag). Change `move2 = 1;` to `move2 = 2;` to get `5`, `0`, `true`.

**3. A semantic error.** Compile the invalid game and confirm the compiler returns status 1 before creating the output file.

```sh
./build/minilang compile examples/energy_race_error.src -o build/invalid.tac
```

```text
semantic:6:9: cannot assign bool to int variable 'move2'
```

## Modal editor

```sh
./build/minilang edit examples/energy_race.src
```

| Control | Action |
| --- | --- |
| `h/j/k/l` or arrow keys | Move in normal mode |
| `i` and `Esc` | Enter insert mode and return to normal mode |
| Enter, Backspace and arrow keys in insert mode | Edit and navigate source |
| `:w` | Save the buffer |
| `:run` | Compile and run the current buffer, including unsaved edits |
| `:tac` | Inspect TAC from the current buffer's last successful compile |
| Page Up and Page Down | Scroll the result panel |
| `:q`, `:q!` | Quit, or discard edits and quit |

Press Enter to submit a command. The editor displays source diagnostics and moves the cursor to their location. Any edit invalidates the displayed TAC until the next successful compile. The editor handles one file and ASCII keystrokes. Runtime errors refer to TAC lines.

## Pipeline and files

[Compiler flow diagram](docs/pipeline.svg) · [Language and TAC specification](language-spec.md) · [Class demo](docs/demo.md) · [Verification evidence](docs/verification.md)

| Path | Responsibility |
| --- | --- |
| `src/frontend.cpp` | Scanner, parser and scoped semantic analysis |
| `src/frontend.hpp` | Token, typed AST and front-end contracts |
| `src/compiler.cpp` | TAC generation and shared file I/O |
| `src/runtime.cpp` | TAC validation and interpretation |
| `src/main.cpp`, `src/editor.cpp` | CLI and optional modal editor |
| `examples/`, `tests/`, `scripts/` | Demo inputs, fixtures and command wrappers |

The TAC instruction set has `mov`, `print`, unary `neg` and `not`, arithmetic `+ - * /`, comparisons `< <= > >= == !=`, and control flow `label`, `jmp`, `jz` and `jnz`. Slot names start with `v`, temporaries with `t` and labels with `L`. The [instruction contract](language-spec.md#tac-contract) describes operand order and the branch semantics.

The compiler reports the first lexical, syntax or semantic error with a one-based line and column. It opens the destination only after successful compilation. The runner checks TAC format and label references, reports division by zero and checked integer overflow, and stops at one million instructions. The project scope excludes functions, arrays, input statements and optimization.

The scanner, parser and semantic checker were implemented for this repository using the course handout as the project contract. The partial-exam implementation was unavailable in the project materials.

## ABET Student Outcome 1

The specification identifies language and platform constraints. The pipeline diagram and instruction contract explain the design choices. The fixtures and recorded transcripts support evaluation of the result. CMake, CTest, versioned fixtures and the [v1.0 release](https://github.com/blues182/minilang-energy-race/releases/tag/v1.0) make the evaluation reproducible.
