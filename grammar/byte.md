# Byte operation reference

`Byte` is the parser's intermediate representation, produced from tokens and consumed by the tackifier. A byte is a record, not a machine byte: it carries an `OpCode`, a string `value`, an error `reason`, and source position fields. Operator operands are represented by the surrounding byte sequence rather than fields on the operator itself.

The parser emits expressions in postfix order: operands precede their operator. Binary operators use the earlier operand as the left side and the later one as the right side. Assignment operators have the lowest precedence and associate right-to-left, so `a = b = 5` is represented as `IDENTIFIER a`, `IDENTIFIER b`, `CONSTANT 5`, `ASSIGN`, `ASSIGN`. Postfix increment and decrement bind more tightly than prefix operators. Logical operators also have a begin marker between their left and right operands so the tackifier can generate short-circuit control flow. A dash below means that the parser does not supply a meaningful `value` for the operation.

## Operations

Names omit the `OP_` prefix from `OpCode`.

| Operations                                                                                        | `value`                        | Meaning                                                                                                                                                                                                                  |
|:--------------------------------------------------------------------------------------------------|:-------------------------------|:-------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------|
| `CONSTANT`                                                                                        | decimal integer string         | Supply an integer operand. The parser converts supported decimal, octal and hexadecimal literals to decimal; a preceding minus is folded into the value unless the literal is followed by postfix `++` or `--`.          |
| `IDENTIFIER`                                                                                      | identifier name                | Represent an identifier used as an expression operand or as the left side of an assignment.                                                                                                                              |
| `COMPLEMENT`, `NEGATE`, `NOT`                                                                     | —                              | Apply bitwise complement, arithmetic negation or logical negation to the preceding operand.                                                                                                                              |
| `PREFIX_INCREMENT`, `PREFIX_DECREMENT`                                                            | —                              | Increment or decrement the preceding operand; the expression result is the updated value.                                                                                                                                |
| `POSTFIX_INCREMENT`, `POSTFIX_DECREMENT`                                                          | —                              | Increment or decrement the preceding operand; the expression result is its value before the update.                                                                                                                      |
| `ADD`, `SUBTRACT`, `MULTIPLY`, `DIVIDE`, `MODULO`                                                 | —                              | Apply the arithmetic operation to the preceding left and right operands.                                                                                                                                                 |
| `BW_AND`, `BW_OR`, `BW_XOR`, `BW_LEFT_SHIFT`, `BW_RIGHT_SHIFT`                                    | —                              | Apply the bitwise operation or shift to the preceding operands.                                                                                                                                                          |
| `EQUAL`, `NOT_EQUAL`, `LESS_THAN`, `GREATER_THAN`, `LESS_THAN_EQUAL`, `GREATER_THAN_EQUAL`        | —                              | Compare the preceding operands, producing `0` or `1`.                                                                                                                                                                    |
| `AND_BEGIN`, `OR_BEGIN`                                                                           | —                              | Mark the boundary after the left operand and before the right operand of `&&` or `\|`, respectively.                                                                                                                     |
| `LOGIC_AND`, `LOGIC_OR`                                                                           | —                              | Finish the matching logical expression after its right operand; the result is `0` or `1`.                                                                                                                                |
| `DECLARE`                                                                                         | identifier name                | Declare a variable. An uninitialized declaration emits only this operation; an initialized declaration is followed by its assignment sequence.                                                                           |
| `ASSIGN`                                                                                          | —                              | Assign the right-hand expression to the preceding left-hand expression, intended to identify the target variable. The assignment expression's value is the assigned value; chained assignments associate right-to-left.  |
| `ADD_ASSIGN`, `SUBTRACT_ASSIGN`, `MULTIPLY_ASSIGN`, `DIVIDE_ASSIGN`, `MODULO_ASSIGN`              | —                              | Implement `+=`, `-=`, `*=`, `/=`, `%=`: apply the named arithmetic operation to the preceding target and right-hand operand, then assign the result to the target; the expression result is the assigned value.          |
| `BW_AND_ASSIGN`, `BW_OR_ASSIGN`, `BW_XOR_ASSIGN`, `BW_LEFT_SHIFT_ASSIGN`, `BW_RIGHT_SHIFT_ASSIGN` | —                              | Implement `&=`, `\|=`, `^=`, `<<=`, `>>=`: apply the named bitwise operation or shift to the preceding target and right-hand operand, then assign the result to the target; the expression result is the assigned value. |
| `DISCARD`                                                                                         | —                              | Discard the preceding expression's result while retaining its side effects; emitted for expression statements and initialized declarations.                                                                              |
| `RETURN`                                                                                          | —                              | Return the expression result.                                                                                                                                                                                            |
| `FUNCTION`                                                                                        | function name                  | Begin the function; currently the parser emits one function per program.                                                                                                                                                 |
| `ERROR`                                                                                           | error message, sometimes empty | Record a parser error, not an executable operation. Error details may also be recorded separately.                                                                                                                       |

The tackifier prefixes constant values with `$` when turning them into immediate operands; the byte value itself has no `$` prefix. The tackifier does not yet handle variable-related operations (`DECLARE`, `IDENTIFIER`, assignment operators, increment/decrement operators or `DISCARD`), so these parser-emitted Bytes are not yet lowerable to Tacky.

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

The parser currently does not perform name resolution or validate that an assignment target is a variable. Compound assignments and increment/decrement require modifiable targets; that semantic validation and all corresponding Tacky lowering remain to be implemented.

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

The corresponding decrement forms use `PREFIX_DECREMENT` and `POSTFIX_DECREMENT`. Prefix operators yield the updated value; postfix operators yield the previous value. These operations are emitted by the parser, but are not yet lowered by the tackifier. The parser does not yet reject invalid operands such as `5++` or `a++++`; semantic validation must ensure the operand is a modifiable lvalue.

## Other fields

`reason` defaults to `ET_NONE`; parser error bytes may carry a specific `ErrorType`. The line and position fields default to zero and can be set separately. When copied from tokens, lines are one-based and positions are zero-based source-byte offsets within the line, not tab-expanded display columns. The parser does not set positions on every byte. `Byte::to_string` prints values as `Value` for `IDENTIFIER` and `CONSTANT`, as `Identifier` for `DECLARE` and `FUNCTION`, and as `Error` for `ERROR`; it does not print the reason or position. Other operations, including `ASSIGN` and `DISCARD`, have no printed value.