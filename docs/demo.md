# Nine-minute class demonstration

**December 2, 2026 · NE-111 · Class block 14:00–15:59**

Prepare the build and copy the sample source so the default example stays available. Use a terminal of at least 100 columns and 30 rows.

```sh
cmake -S . -B build
cmake --build build
cp examples/drone_harvest.src build/drone_live.src
```

| Time | What to show |
| --- | --- |
| 0:00–1:30 | Give the language overview, then explain Drone Harvest. 15 crops, 60 battery units, printed integers as orders. |
| 1:30–3:00 | Trace the source through scanner, parser, semantic checks, TAC and runner. Point out the loop condition and its conditional jump. |
| 3:00–6:00 | Open the editor. Type `:drone`. The drone plants and harvests beside the source and loses with 5 of 15. In normal mode, use `jjllllllll` from the initial cursor, then `i`, Backspace, `3` and Esc. Type `:drone` again. The unsaved program wins with 15 of 15. Type `:tac` to show the new `mov v1 3`. Leave with `:q!`. |
| 6:00–7:00 | Open the invalid example. Run it and point out the cursor on the `true` value and the message explaining why it cannot be assigned to an integer. |
| 7:00–9:00 | Show the test matrix. Explain how the negative tests check exact diagnostics and how the short-circuit test guards against an accidental division. Describe the bugs fixed. Allow time for a closing question. |

The commands, in order:

```sh
./build/minilang edit build/drone_live.src
./build/minilang edit examples/drone_harvest_error.src
```

The split view needs at least 80 columns, and any key stops the drone. The winning run takes about 18 seconds. If the demo terminal lacks curses, show the same cases through the CLI.

```sh
./build/minilang_drone examples/drone_harvest.src
sed 's/^rows = 1;/rows = 3;/' examples/drone_harvest.src > build/drone_win.src
./build/minilang compile build/drone_win.src -o build/drone_win.tac
./build/minilang_drone build/drone_win.src
./build/minilang compile examples/drone_harvest_error.src -o build/invalid.tac
```

**ABET connection.** The winning edit evaluates the whole pipeline. The invalid program demonstrates the boundary between semantic analysis and execution, including how a terminal user reaches the offending input.
