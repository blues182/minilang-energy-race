# MiniLang and Drone Harvest

MiniLang compiles a small, statically typed imperative language to readable three-address code (TAC). A C++17 interpreter runs the emitted file. Drone Harvest is the demonstration: a MiniLang program prints orders, and a drone follows them to plant and harvest a field. Change one number and the drone goes from losing to winning.

## Build and run

Requirements are a C++17 compiler and CMake 3.20 or newer. The modal editor also needs a POSIX terminal and curses development headers and libraries. The core builds with the standard C++ library. To disable the editor explicitly, add `-DMINILANG_EDITOR=OFF` when configuring. The commands below use a single-configuration CMake generator.

```sh
cmake -S . -B build
cmake --build build
./build/minilang compile examples/drone_harvest.src -o build/drone.tac
./build/minilang run build/drone.tac
./build/minilang_drone examples/drone_harvest.src
ctest --test-dir build --output-on-failure
```

Use `scripts/compile.sh INPUT.src -o OUTPUT.tac` and `scripts/run.sh INPUT.tac` as CLI shortcuts. Set `MINILANG_BIN` to point the scripts at another build. The build was verified on arm64 macOS with Apple Clang 21.0.0, CMake 4.3.3 and the system curses library.

## Worked examples

**1. Arithmetic and precedence.** Given `print(2 + 3 * 4);`, the compiler puts the multiplication first. The interpreter prints `14`.

```text
* t2 3 4
+ t1 2 t2
print t1
```

**2. Assignment.** With `int a; int x;` declared in that order and `a = 4;`, the statement `x = a + 3;` becomes the two instructions below. Variables live in numbered slots, here `v1` for `a` and `v2` for `x`. `print(x);` then prints `7`.

```text
+ t1 v1 3
mov v2 t1
```

In the handout's notation, this is `t1 := a + 3` followed by `x := t1`.

**3. Conditional.** With `int x; int y; int z;` declared in that order, `if (x < y) { z = 1; } else { z = 0; }` becomes:

```text
< t1 v1 v2
jz t1 L1
mov v3 1
jmp L2
label L1
mov v3 0
label L2
```

The handout jumps to the true branch. MiniLang jumps to the false branch with `jz` and falls through to the true one. The result is the same.

**4. Drone Harvest.** The program plants and harvests `rows` rows of a field with 5 columns and 3 rows. Its printed integers are drone orders.

| Order | Action |
| --- | --- |
| `1`, `2`, `3`, `4` | Move right, left, up or down |
| `5`, `6` | Plant or harvest the current square |
| `7` | Wait |

Every order uses one of 60 battery units. A crop is ripe three orders after planting, and the goal is 15 harvested crops. As shipped, `rows = 1;` gives 20 orders, harvests 5 crops and loses. Change it to `rows = 3;` and the 60 orders harvest all 15 with no battery left. Only one TAC instruction changes, from `mov v1 1` to `mov v1 3`. The program cannot sense the field, because MiniLang has no input, so it plans the whole route.

`minilang_drone PROGRAM.src` compiles and runs the program and animates the result. Add `--final` to print only the last state. In the editor, `:drone` shows the same game to the right of the source and needs a terminal of at least 80 columns.

**5. A semantic error.** Compile the invalid program and confirm the compiler returns status 1 before creating the output file.

```sh
./build/minilang compile examples/drone_harvest_error.src -o build/invalid.tac
```

```text
semantic:3:8: cannot assign bool to int variable 'rows'
```

`examples/energy_race.src` is a second, smaller game kept as an integration test.

## Modal editor

```sh
./build/minilang edit examples/drone_harvest.src
```

| Control | Action |
| --- | --- |
| `h/j/k/l` or arrow keys | Move in normal mode |
| `i` and `Esc` | Enter insert mode and return to normal mode |
| Enter, Backspace and arrow keys in insert mode | Edit and navigate source |
| `:w` | Save the buffer |
| `:run` | Compile and run the current buffer, including unsaved edits |
| `:tac` | Inspect TAC from the current buffer's last successful compile |
| `:drone` | Run the current buffer and watch the drone beside the source. Any key stops it |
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
| `src/drone.hpp`, `src/drone.cpp` | Drone Harvest rules, and the standalone game on POSIX systems |
| `examples/`, `tests/`, `scripts/` | Demo inputs, fixtures and command wrappers |

The TAC instruction set has `mov`, `print`, unary `neg` and `not`, arithmetic `+ - * /`, comparisons `< <= > >= == !=`, and control flow `label`, `jmp`, `jz` and `jnz`. Slot names start with `v`, temporaries with `t` and labels with `L`. The [instruction contract](language-spec.md#4-tac-contract) describes operand order and the branch semantics.

The compiler reports the first lexical, syntax or semantic error with a one-based line and column. Nesting and expressions are limited to 256 levels. It opens the destination only after successful compilation. The runner checks TAC format and label references, reports division by zero and checked integer overflow, and stops at one million instructions. The project scope excludes functions, arrays, input statements and optimization.

The scanner, parser and semantic checker were implemented for this repository using the course handout as the project contract. The partial-exam implementation was unavailable in the project materials.

## ABET Student Outcome 1

Each deliverable supports the criteria used in the rubric: identify, formulate, evaluate solutions and apply resources.

**Source code.** Separate scanner, parser, checker, generator and runner stages formulate the solution. `compile()` and `run()` exchange only TAC text, so each side can be evaluated alone.

**README.** The worked examples connect source, TAC and output. The stated limitations identify the constraints of the solution, and the build commands apply CMake and CTest.

**Language specification.** The grammar, type rules and limits identify the boundaries of the problem. The [TAC contract](language-spec.md#4-tac-contract) formulates the translation target.

**Test suite.** Exact TAC and output fixtures, together with negative cases, evaluate the result. The [verification record](docs/verification.md) interprets it and states what it does not cover.

**Compiler flow diagram.** The [diagram](docs/pipeline.svg) formulates the pipeline as stages with a concrete artifact between them, and shows where an error stops it.

**Presentation.** The [live demo](docs/demo.md) evaluates the whole pipeline with a losing program, its winning edit and a semantic error. It applies the tagged [v1.2 release](https://github.com/blues182/minilang-energy-race/releases/tag/v1.2), CTest and the terminal editor.
