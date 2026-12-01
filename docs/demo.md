# Nine-minute class demonstration

**December 2, 2026 · NE-111 · Class block 14:00–15:59**

Prepare the build and copy the sample source so the default example stays available.

```sh
cmake -S . -B build
cmake --build build
cp examples/energy_race.src build/energy_race_live.src
./build/minilang edit build/energy_race_live.src
```

| Time | What to show |
| --- | --- |
| 0:00–1:00 | Give the language overview, then explain Energy Race. Five squares, five energy units, three moves. Introduce output order. |
| 1:00–3:00 | Trace the source through scanner, parser, semantic checks, TAC and runner. Point out the loop condition and its conditional jump. |
| 3:00–6:00 | Type `:run` and Enter. The opening moves print 4, 1 and false. In normal mode, use `jjjjjllllllllli` from the initial cursor, Backspace, type `2`, then press Esc. Run again and show 5, 0 and true. Type `:tac` to show the new `mov v2 2`. Finish with `:q!` or save the disposable copy with `:w`. |
| 6:00–7:00 | Open the invalid example below. Run it and point out the cursor on the `true` value and the message explaining why it cannot be assigned to an integer move. |
| 7:00–9:00 | Show the 12-case matrix. Explain how the negative tests check exact diagnostics and how the short-circuit test guards against an accidental division. Describe the bugs fixed. Allow time for a closing question. |

```sh
./build/minilang edit examples/energy_race_error.src
```

If the demo terminal lacks curses, show the same cases through the CLI.

```sh
./build/minilang compile examples/energy_race.src -o build/energy_race.tac
./build/minilang run build/energy_race.tac
sed 's/^move2 = 1;/move2 = 2;/' examples/energy_race.src > build/energy_race_win.src
./build/minilang compile build/energy_race_win.src -o build/energy_race_win.tac
./build/minilang run build/energy_race_win.tac
./build/minilang compile examples/energy_race_error.src -o build/invalid.tac
```

**ABET connection.** The successful replay evaluates the whole pipeline. The invalid program demonstrates the boundary between semantic analysis and execution, including how a terminal user reaches the offending input.
