# MiniLang language specification

## 1. Source and tokens

A program is a text file with the `.src` extension. Keywords and identifiers are case-sensitive. Spaces, tabs, carriage returns and line feeds separate tokens. A `//` comment ends at the next line feed or at end of file. A non-nesting `/* ... */` comment must close. Line and column start at 1. The scanner counts bytes and resets the column on each line feed.

| Class | Tokens |
| --- | --- |
| Keywords | `int bool true false if else while print` |
| Identifier | `[A-Za-z_][A-Za-z_0-9]*` |
| Decimal numeral | `[0-9]+` |
| Operators | `+ - * / < <= > >= == != = && || !` |
| Delimiters | `( ) { } ; ,` |

The scanner consumes both characters of a recognized two-character operator. It emits a comma token, which the grammar currently does not use. A numeral has no sign token of its own. Unary minus supplies the sign.

## 2. Grammar and precedence

Brackets indicate an optional group and braces repeat the enclosed production. Quoted punctuation denotes literal tokens.

```ebnf
program      = { statement } , EOF ;
block        = "{" , { statement } , "}" ;
statement    = ( "int" | "bool" ) , identifier , ";"
             | identifier , "=" , expression , ";"
             | "print" , "(" , expression , ")" , ";"
             | "if" , "(" , expression , ")" , block , [ "else" , block ]
             | "while" , "(" , expression , ")" , block
             | block ;
expression   = logicalOr ;
logicalOr    = logicalAnd , { "||" , logicalAnd } ;
logicalAnd   = equality , { "&&" , equality } ;
equality     = relation , { ( "==" | "!=" ) , relation } ;
relation     = additive , { ( "<" | "<=" | ">" | ">=" ) , additive } ;
additive     = product , { ( "+" | "-" ) , product } ;
product      = unary , { ( "*" | "/" ) , unary } ;
unary        = ( "!" | "-" ) , unary | primary ;
primary      = numeral | identifier | "true" | "false"
             | "(" , expression , ")" ;
```

Binary operators associate left at their own precedence level. Unary operators bind tighter than binary operators and nest right. Parentheses can override precedence. Chained comparisons follow the same parsing rule and then undergo normal type checking. For example, `1 < 2 < 3` fails because the outer comparison receives a Boolean left operand.

## 3. Types, binding and execution

MiniLang has `int` (signed 32-bit values) and `bool` (true or false). Nonnegative decimal literals range from 0 to 2,147,483,647. Write the most negative integer using an expression such as `-2147483647 - 1`. Arithmetic checks for signed overflow. Division truncates toward zero and division by zero is a runtime error.

| Operation | Required types | Result |
| --- | --- | --- |
| `+ - * /`, unary `-` | Integer operands | `int` |
| `< <= > >=` | Two integers | `bool` |
| `== !=` | Two integers or two Booleans | `bool` |
| `! && \|\|` | Boolean operands | `bool` |
| Assignment | Right operand matches the declared type | Statement |
| `if`, `while` | Boolean condition | Statement |
| `print` | One integer or Boolean | Statement |

Declarations take effect at their statement in the enclosing block. Each declaration initializes its variable to 0 or false at runtime, including repeated executions of a declaration inside a loop. Inner blocks can shadow earlier outer bindings. A duplicate declaration in one scope or a use with no visible declaration causes a semantic error. An assignment resolves the nearest visible binding. The checker validates both branches, even if a constant makes one unreachable.

The interpreter evaluates ordinary operands left to right. For `a && b`, a false `a` skips `b`. For `a || b`, a true `a` skips `b`. An `if` chooses at most one block. A `while` tests its condition before each iteration. `print` appends an integer or lowercase Boolean and a newline to the run result.

## 4. TAC contract

TAC serializes one instruction per line. Whitespace separates fields. Blank lines are allowed. An operand is a Boolean literal, signed decimal integer, variable slot (`v` followed by digits) or temporary (`t` followed by digits). A destination must be a slot or temporary. Labels use `L` followed by digits, are unique, and must be declared for every jump target.

| Instruction | Effect |
| --- | --- |
| `mov dst x` | Copy a value |
| `neg dst x`, `not dst x` | Apply unary arithmetic or logical negation |
| `op dst a b` | Apply one of `+ - * / < <= > >= == !=` |
| `label L1` | Define a jump destination |
| `jmp L1` | Jump unconditionally |
| `jz x L1`, `jnz x L1` | Jump on false or true respectively. The operand must be Boolean |
| `print x` | Append to standard output upon successful completion |

TAC generation gives each declaration its own slot. A scope exit requires no runtime operation because the generator emits only references allowed by semantic analysis. A conditional branch writes a short-circuit result on every reachable path. The runner builds a label index before execution and detects reads of unwritten slots when executing. Values retain their integer or Boolean kind.

```text
# Source: print(false && 1 / 0 > 0);
mov t1 false
jz false L1
/ t2 1 0
> t3 t2 0
mov t1 t3
label L1
print t1
```

The first line above describes the source and is omitted from the executable TAC. The branch skips the division and prints `false`.

## 5. Diagnostics and limits

Source diagnostics use `phase:line:column: message` and stop at the first error. The generator runs only after semantic analysis succeeds. Runtime diagnostics use a TAC line and column 1. Blocks, parenthesized operands and prefix operators may nest at most 256 levels in total, and an expression may have at most 256 operators on any path from its root to a leaf. A chain such as `1 + 1 + 1` adds one level per operator. Exceeding either limit is a syntax error. The interpreter checks the instruction form and jumps before execution and caps a run at one million interpreted instructions. Programs have one source file. The language omits functions, arrays, floats, user input and optimizer passes. The modal editor treats ASCII source columns as screen columns and keeps one file in a session.

**ABET connection.** The grammar and type rules identify the boundaries of the problem. The slot and jump conventions formulate the translation target. The short-circuit example gives a concrete behavior that the integration tests can evaluate.
