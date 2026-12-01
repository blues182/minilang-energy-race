# Verification evidence

The v1.0 candidate passed all 12 CTest programs on arm64 macOS 27.0.1 (build 26A434), Apple Clang 21.0.0, CMake 4.3.3 and system curses (SDK headers 6.0). Ten valid programs matched both their exact TAC fixtures and their expected standard output. The two negative programs matched their exact diagnostic, returned status 1 and left no TAC file.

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
| integration.energy_race | Prints 4, 1, false | Pass |
| integration.short_circuit | Prints false, true, true, true without dividing by zero | Pass |

## After v1.0

The suite on `main` adds seven `limits` cases, for 19 in total. Two valid programs sit exactly at the 256-level limits. Five programs exceed them through blocks, parentheses, prefix operators, a long operator chain and chains nested in parentheses. In v1.0, these five programs ended in a segmentation fault.

## Energy Race

Ending of the TAC for the baseline game:

```text
mov v8 false
>= t12 v5 5
mov v8 t12
print v5
print v4
print v8
```

Observed baseline output:

```text
4
1
false
```

Changing the second move from 1 to 2 changes the corresponding TAC instruction from `mov v2 1` to `mov v2 2`. The edited buffer produced:

```text
5
0
true
```

The invalid game produced no TAC and returned this diagnostic:

```text
semantic:6:9: cannot assign bool to int variable 'move2'
```

## Supplemental checks

A terminal session driven through a pseudo-terminal exercised normal and insert mode, an unsaved replay, the updated TAC view, saving and the diagnostic cursor jump to 6:9. During validation, long paths could hide the unsaved marker in the title bar. The editor now uses the file name in its header, and the terminal check confirmed the marker and the normal quit warning.

Nine additional command-line checks covered leading zeros, the minimum representable integer, arithmetic overflow, division by zero, duplicate declarations, a non-Boolean condition, an unclosed block comment, a missing semicolon and an invalid TAC jump target. They were run separately from the 12 CTest programs.

These cases support the behavior of the demonstrated subset. Coverage is case-based. The suite does not measure line coverage, test arbitrary nesting or exercise a platform beyond the verified macOS setup.

**ABET connection.** Comparing two artifacts per valid program helps distinguish translation defects from interpreter defects. The negative cases evaluate whether invalid inputs stop at the intended phase and produce usable feedback.
