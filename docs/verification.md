# Verification evidence

The v1.2 candidate passed all 26 CTest cases on arm64 macOS 27.0.1 (build 26A434), Apple Clang 21.0.0, CMake 4.3.3 and system curses (SDK headers 6.0). Fourteen valid programs matched both their exact TAC fixtures and their expected standard output. Eight negative programs matched their exact diagnostic, returned status 1 and left no TAC file. Four cases check the result of the drone simulator.

| CTest case | Expected behavior | Observed |
| --- | --- | --- |
| basic.declarations | 0 and false defaults | Pass |
| basic.assignment | Inner slot prints 2 and outer slot retains 9 | Pass |
| basic.precedence | 14, 20, true | Pass |
| basic.associativity | 11, 4, -3 | Pass |
| control.if_true | Prints 1 | Pass |
| control.if_false | Prints 0 | Pass |
| control.while_zero | Prints 0 | Pass |
| control.while_count | Prints 1, 1, 1, 3 | Pass |
| semantic.undeclared | Rejects score at 1:7 | Pass |
| semantic.wrong_move_type | Rejects bool assignment at 6:9 | Pass |
| semantic.wrong_rows_type | Rejects bool assignment at 3:8 | Pass |
| integration.energy_race | Prints 4, 1, false | Pass |
| integration.short_circuit | Prints false, true, true, true without dividing by zero | Pass |
| integration.drone_harvest | Prints the 20 orders for one row | Pass |
| integration.drone_harvest_win | Prints the 60 orders for three rows | Pass |
| limits (7 cases) | Two accepted at the limits, five rejected beyond them | Pass |
| drone.one_row | 5/15 harvested, battery 40/60, lose | Pass |
| drone.three_rows | 15/15 harvested, battery 0/60, win | Pass |
| drone.unknown_order | Reports order 9 | Pass |
| drone.empty_battery | Stops at battery 0/60, lose | Pass |

## After v1.0

Version 1.0 had 12 of these cases. Version 1.1 adds seven `limits` cases and seven for the drone. Two valid programs sit exactly at the 256-level limits. Five programs exceed them through blocks, parentheses, prefix operators, a long operator chain and chains nested in parentheses. In v1.0, these five programs ended in a segmentation fault.

## Drone Harvest

The baseline program printed these 20 orders:

```text
5 1 5 1 5 1 5 1 5 7 7 6 2 6 2 6 2 6 2 6
```

They harvested 5 of 15 crops and left 40 of 60 battery units. Changing `rows` from 1 to 3 changed one TAC instruction, from `mov v1 1` to `mov v1 3`. The new program printed 60 orders, harvested 15 of 15 crops and left no battery. A separate script that builds the two routes without MiniLang produced the same orders.

The invalid program produced no TAC and returned this diagnostic:

```text
semantic:3:8: cannot assign bool to int variable 'rows'
```

A pseudo-terminal session repeated the v1.1 demonstration in the editor: run, edit, run the unsaved buffer, inspect `mov v1 3`, save, and run the invalid program.

Version 1.2 adds `:drone`, which plays the buffer beside the source. Pseudo-terminal sessions checked a loss, a win from an unsaved edit, stopping with a key, a type error, an unknown order, a Boolean order, an empty program, an empty battery, an endless loop and a terminal below 80 columns. A separate session resized the terminal during a run, in a build with AddressSanitizer and UBSan, and reported no errors. These sessions are not part of CTest.

## Supplemental checks

For v1.0, a terminal session driven through a pseudo-terminal exercised normal and insert mode, an unsaved replay, the updated TAC view, saving and the diagnostic cursor jump to 6:9. During validation, long paths could hide the unsaved marker in the title bar. The editor now uses the file name in its header, and the terminal check confirmed the marker and the normal quit warning.

Nine additional command-line checks covered leading zeros, the minimum representable integer, arithmetic overflow, division by zero, duplicate declarations, a non-Boolean condition, an unclosed block comment, a missing semicolon and an invalid TAC jump target. They were run separately from the CTest cases.

These cases support the behavior of the demonstrated subset. Coverage is case-based. The suite does not measure line coverage, test arbitrary nesting or exercise a platform beyond the verified macOS setup.

**ABET connection.** Comparing two artifacts per valid program helps distinguish translation defects from interpreter defects. The negative cases evaluate whether invalid inputs stop at the intended phase and produce usable feedback.
