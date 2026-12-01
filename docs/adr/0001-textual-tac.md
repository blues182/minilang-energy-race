# ADR-0001: Textual TAC as the contract between compiler and runner

**Status:** Accepted. Implemented in v1.0 and recorded afterwards.
**Date:** 2026-11-30
**Decider:** Alejandro Luis Cisneros Bernal

## Context

MiniLang must take a program from source text to observable output. The course handout specifies three-address code (TAC) as a target. The compiler and the runner therefore need an agreed form for the translated program.

Constraints:

- One author and a fixed presentation date, December 2, 2026.
- C++17 and CMake only for the core. The editor may add curses.
- Programs are small: one source file, two types, and a cap of one million executed instructions.
- The result must be inspectable. A reviewer should be able to read the translation and compare it with a fixture.
- Two clients, the CLI and the editor, must execute programs the same way.

## Decision

`compile()` returns TAC as text and `run()` accepts TAC as text. Text is the only interface between them. The two functions share no intermediate data structure, so the runner parses and validates every program it receives.

```text
main.cpp   --+                +--> compile(source) -> TAC text   frontend.cpp, compiler.cpp
             +-- minilang.hpp-+
editor.cpp --+                +--> run(TAC text) -> output       runtime.cpp
```

## Options considered

| Dimension | A. Textual TAC (chosen) | B. In-memory TAC plus a printer | C. Bytecode and a VM | D. Interpret the AST |
| --- | --- | --- | --- | --- |
| Complexity | Low | Medium | High | Lowest |
| Cost | Parse the text on every run | Keep the printer and structures in step | Encoding and a disassembler | Remove code generation |
| Speed | Lowest: string operands and opcodes | Better: resolved operands | Best | Not measured |
| Inspectable by a reviewer | Yes, directly | Yes, through the printer | Only through a disassembler | No translation to inspect |
| Runner testable alone | Yes, with a handwritten `.tac` | Needs a builder or a parser | Needs an assembler | No, it needs the front end |
| Meets the TAC target | Yes | Yes | Partly | No |

**A. Textual TAC.** Each run starts from an artifact that can be saved, read and compared. The runner does not need to trust the compiler: it checks operand shape, duplicate labels and unknown labels before executing. It also checks value types and unwritten slots while executing. The cost is repeated parsing, and operands that stay strings during execution.

**B. In-memory TAC plus a printer.** The editor would avoid serializing and reparsing. The `.tac` file would still need a parser so that `minilang run` works, so this adds a representation without removing one.

**C. Bytecode.** It suits long-running programs. Here the instruction cap bounds the benefit, and inspection would need a second tool.

**D. AST interpretation.** It is the shortest route to output, but it skips code generation, which is the subject of the project.

## Trade-off analysis

The main trade is execution speed for inspectability and an independent boundary. At this scale the speed cost is small: a loop of 100,000 iterations finished in about 0.3 s wall time on the development machine (one run, unoptimized default CMake build).

B is the closest alternative. It becomes the better choice if an optimizer is added, because optimization passes need structured instructions. Until then, A has less code and one contract to document.

## Consequences

**Easier**

- Each valid test compares both TAC and output, which separates translation defects from execution defects.
- The runner depends on neither tokens nor AST types. It includes only `minilang.hpp`.
- The CLI and editor call the same two functions, so unsaved buffers follow the same path as files.

**Harder**

- Exact TAC fixtures are sensitive to numbering. Any change to temporary or label allocation requires updating them, even if behavior is unchanged.
- Runtime faults name a TAC line. Without a source map, they cannot name a source line.
- Operator spelling appears in the scanner, the parser's precedence table, the checker and the runner's format and dispatch tables. Adding an operator touches all of them.

## Known limits found in this review

1. **Deep nesting crashes the process (fixed after v1.0).** In v1.0, recursion over the parser and AST has no depth limit. On the development machine, the compiler ended with a segmentation fault instead of a diagnostic at roughly 7,000 nested blocks, 11,400 nested parentheses, or a chain of 13,400 unary or `+` operators. In the editor this would lose unsaved changes. Limits vary with platform and build settings.
2. **A runtime fault discards earlier output.** `run()` returns its buffer only on success, so `print(1);` followed by a division by zero prints only the diagnostic. The language specification states this behavior, but no CTest case covers it.
3. **Shared services live in `compiler.cpp`.** The `Diagnostic` constructor and file I/O are defined there, so `runtime.cpp` links against the compiler's translation unit even though it does not use the compiler.
4. **Runtime diagnostics have no automated tests.** The two negative CTest cases in v1.0 are semantic. Overflow, division by zero, the instruction cap, invalid TAC, and lexical and syntax errors were checked by hand. The depth limits added later have CTest cases; the rest remains open.

## Revisit when

- An optimizer, functions or a source map enters scope. Reconsider option B first.
- The instruction cap is raised enough for interpretation time to be noticeable.

## Action items

None is needed for the v1.0 demonstration. Leave the tag unchanged and make these changes on `main`.

1. [x] Enforce a nesting and operator-chain limit in the parser and report a syntax diagnostic. Guarding recursive calls alone is insufficient: a left-associative chain is built by a loop and still produces a deep tree.
2. [ ] Add CTest cases for runtime, lexical and syntax diagnostics, including output loss on a fault.
3. [ ] Move `Diagnostic` and file I/O into their own source file.
4. [x] Fix the README link `language-spec.md#tac-contract`. The heading is `4. TAC contract`, so the anchor is `#4-tac-contract`.

## Verification

Checked against a clean build of the `v1.0` tag cloned from the delivered bundle: 12 of 12 CTest cases passed. The editor was driven through a pseudo-terminal with the keystrokes in [demo.md](../demo.md). It showed 4, 1, false, then 5, 0, true, then `mov v2 2`, and placed the cursor at 6:9 for the invalid program.
