# Byte operation reference

`Byte` is the parser's intermediate representation, produced from tokens and consumed by semantic analysis and the tackifier. A byte is a record, not a machine byte: it carries an `OpCode`, a string `value`, an error `reason`, and source-position fields. Operator operands are represented by the surrounding byte sequence rather than fields on the operator itself.

The parser emits expressions in postfix order: operands precede their operator. Binary operators use the earlier operand as the left side and the later one as the right side. Assignment operators have the lowest precedence and associate right-to-left, so `a = b = 5` is represented as `IDENTIFIER a`, `IDENTIFIER b`, `CONSTANT 5`, `ASSIGN`, `ASSIGN`. Prefix and postfix increment/decrement use distinct operations because their expression results differ. Logical, conditional-expression and `if` markers delimit control flow in the otherwise linear stream. A dash below means that the parser does not supply a meaningful `value` for the operation.

## Operations

Names omit the `OP_` prefix from `OpCode`.

| Operations                                                                                        | `value`                        | Meaning                                                                                                                                                                                                                  |
|:--------------------------------------------------------------------------------------------------|:-------------------------------|:-------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------|
| `CONSTANT`                                                                                        | decimal integer string         | Supply an integer operand. The parser converts supported decimal, octal and hexadecimal literals to decimal; a preceding minus is folded into the value unless the literal is followed by postfix `++` or `--`.          |
| `IDENTIFIER`                                                                                      | identifier name                | Represent an identifier used as an expression operand or assignment target; semantic analysis replaces resolved source names with unique variable names.                                                                 |
| `COMPLEMENT`, `NEGATE`, `NOT`                                                                     | —                              | Apply bitwise complement, arithmetic negation or logical negation to the preceding operand.                                                                                                                              |
| `PREFIX_INCREMENT`, `PREFIX_DECREMENT`                                                            | —                              | Increment or decrement the preceding operand; the expression result is the updated value.                                                                                                                                |
| `POSTFIX_INCREMENT`, `POSTFIX_DECREMENT`                                                          | —                              | Increment or decrement the preceding operand; the expression result is its value before the update.                                                                                                                      |
| `ADD`, `SUBTRACT`, `MULTIPLY`, `DIVIDE`, `MODULO`                                                 | —                              | Apply the arithmetic operation to the preceding left and right operands.                                                                                                                                                 |
| `BW_AND`, `BW_OR`, `BW_XOR`, `BW_LEFT_SHIFT`, `BW_RIGHT_SHIFT`                                    | —                              | Apply the bitwise operation or shift to the preceding operands.                                                                                                                                                          |
| `EQUAL`, `NOT_EQUAL`, `LESS_THAN`, `GREATER_THAN`, `LESS_THAN_EQUAL`, `GREATER_THAN_EQUAL`        | —                              | Compare the preceding operands, producing `0` or `1`.                                                                                                                                                                    |
| `AND_BEGIN`, `OR_BEGIN`                                                                           | —                              | Mark the boundary after the left operand and before the right operand of `&&` or `\|`, respectively.                                                                                                                     |
| `LOGIC_AND`, `LOGIC_OR`                                                                           | —                              | Finish the matching logical expression after its right operand; the result is `0` or `1`.                                                                                                                                |
| `DECLARE`                                                                                         | identifier name                | Declare a variable. An uninitialized declaration emits only this operation; an initialized declaration is followed by its assignment sequence.                                                                           |
| `ASSIGN`                                                                                          | —                              | Assign the right-hand expression to the preceding target; semantic analysis requires a modifiable lvalue. The assignment expression's value is the assigned value; chains associate right-to-left.                       |
| `ADD_ASSIGN`, `SUBTRACT_ASSIGN`, `MULTIPLY_ASSIGN`, `DIVIDE_ASSIGN`, `MODULO_ASSIGN`              | —                              | Implement `+=`, `-=`, `*=`, `/=`, `%=`: apply the named arithmetic operation to the preceding target and right-hand operand, then assign the result to the target; the expression result is the assigned value.          |
| `BW_AND_ASSIGN`, `BW_OR_ASSIGN`, `BW_XOR_ASSIGN`, `BW_LEFT_SHIFT_ASSIGN`, `BW_RIGHT_SHIFT_ASSIGN` | —                              | Implement `&=`, `\|=`, `^=`, `<<=`, `>>=`: apply the named bitwise operation or shift to the preceding target and right-hand operand, then assign the result to the target; the expression result is the assigned value. |
| `DISCARD`                                                                                         | —                              | Discard the preceding expression's result while retaining its side effects; emitted for expression statements and initialized declarations.                                                                              |
| `RETURN`                                                                                          | —                              | Return the expression result.                                                                                                                                                                                            |
| `FUNCTION`                                                                                        | function name                  | Begin the function; currently the parser emits one function per program.                                                                                                                                                 |
| `ERROR`                                                                                           | error message, sometimes empty | Record a parser error, not an executable operation. Error details may also be recorded separately.                                                                                                                       |
| `CONDITIONAL_BEGIN`, `CONDITIONAL_ELSE`, `CONDITIONAL_END`                                        | —                              | Delimit the condition, true branch, and false branch of `?:`; the markers follow the condition, separate the branches, and close the expression.                                                                         |
| `IF`, `IF_ELSE`, `IF_END`                                                                         | —                              | Delimit an `if` statement: `IF` follows its condition, `IF_ELSE` separates branches when present, and `IF_END` closes the statement.                                                                                     |
| `GOTO`                                                                                            | label name                     | Jump to the named label; semantic analysis resolves forward references.                                                                                                                                                  |
| `LABEL`                                                                                           | label name                     | Define a function-wide label that can also be reached by ordinary fall-through.                                                                                                                                          |
| `SCOPE_BEGIN`, `SCOPE_END`                                                                        | —                              | Mark compound-statement scope boundaries for variable resolution; these markers do not become Tacky instructions.                                                                                                        |

The tackifier prefixes constant values with `$` when turning them into immediate operands; the byte value itself has no `$` prefix. Before tackification, semantic analysis checks declaration order and scope visibility, renames variables and labels, rejects duplicate or unresolved names, and checks assignment/update targets. It does not check whether a declared variable has been initialized.

## Example of Short-Circuiting

For `int main(void) { return 0 && 1; }`, the relevant byte sequence is:

```text
FUNCTION    value=main
CONSTANT    value=0
AND_BEGIN
CONSTANT    value=1
LOGIC_AND
RETURN
```

The begin marker lets the tackifier emit a conditional jump before the right operand's code. Nested expressions can contain nested begin markers, each matched with its corresponding logical operation.

## Variables and Assignment

For `int a;`, the parser emits:

```text
DECLARE     value=a
```

For `int a = 5;`, it emits the declaration, then the target identifier, initialiser expression, assignment, and discard:

```text
DECLARE     value=a
IDENTIFIER  value=a
CONSTANT    value=5
ASSIGN
DISCARD
```

An assignment expression such as `a = b = 5` leaves each assignment result available to the enclosing expression. Its right-associative postfix sequence is:

```text
IDENTIFIER  value=a
IDENTIFIER  value=b
CONSTANT    value=5
ASSIGN
ASSIGN
```

An expression statement such as `a = 5;` appends `DISCARD` after the assignment so its result is unused but the store still occurs. Compound assignments have the same low precedence and right-to-left associativity as `=`. For example, `a += b *= 2` is represented as:

```text
IDENTIFIER       value=a
IDENTIFIER       value=b
CONSTANT         value=2
MULTIPLY_ASSIGN
ADD_ASSIGN
```

The semantic pass resolves names in nested block scopes and verifies that assignment, compound-assignment, and increment/decrement operands are modifiable lvalues. It reports invalid targets at the operator location. For a valid declaration, it rewrites both `DECLARE` and its uses to the same unique name, such as `var.a.0`; labels are separately resolved to function-wide names such as `lbl.done.1`.

## Increment and Decrement

Prefix and postfix forms have distinct opcodes because their expression results differ. For `++a`, the parser emits:

```text
IDENTIFIER          value=a
PREFIX_INCREMENT
```

For `a++`, it emits:

```text
IDENTIFIER          value=a
POSTFIX_INCREMENT
```

The corresponding decrement forms use `PREFIX_DECREMENT` and `POSTFIX_DECREMENT`. Prefix operators yield the updated value; postfix operators yield the previous value. The tackifier lowers all four operations; semantic validation rejects invalid operands such as `5++` or `a++++` because they are not modifiable lvalues.

## Conditionals, scopes and labels

For `return flag ? 5 : 3;`, the conditional markers surround the two branch expressions:

```text
IDENTIFIER          value=flag
CONDITIONAL_BEGIN
CONSTANT            value=5
CONDITIONAL_ELSE
CONSTANT            value=3
CONDITIONAL_END
RETURN
```

The tackifier uses these boundaries to evaluate only the selected branch and produce one expression result. An `if` statement uses `IF` after its condition, optional `IF_ELSE` between its statements, and `IF_END` after the statement. Both branches are parsed recursively, so the markers also nest. For `goto done; done: ;`, the relevant bytes are `GOTO value=done` and `LABEL value=done`; validation resolves both names, including forward gotos.

Each compound statement, including the function body, is bracketed by `SCOPE_BEGIN` and `SCOPE_END`. Semantic analysis uses these boundaries to support shadowing and to make declarations unavailable after their block ends. The tackifier consumes scope markers without emitting Tacky operations because variable names have already been resolved.

## Other fields

`reason` defaults to `ET_NONE`; error bytes may carry a specific `ErrorType`. The line and position fields default to zero and can be set separately. When copied from tokens, lines are one-based and positions are zero-based source-byte offsets within the line, not tab-expanded display columns. The parser does not set positions on every byte. `Byte::to_string` prints `Value` for `IDENTIFIER`, `CONSTANT`, `GOTO` and `LABEL`; `Identifier` for `DECLARE` and `FUNCTION`; and `Error` for `ERROR`. It omits the reason and position. Other operations, including `ASSIGN` and `DISCARD`, have no printed value.
