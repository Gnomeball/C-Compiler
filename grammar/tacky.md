# Tacky operand reference

Tacky is the intermediate representation produced by the tackifier and consumed by the compiler. Each record has an operation and up to three value fields: `src_a`, `src_b`, and `dest`. Each field has a corresponding `VariableType`. The field names describe storage, not necessarily the role of the value: an unconditional jump's target, for example, is stored in `src_a`.

The tackifier uses `IMM` for numeric immediate values such as `1`, `TMP` for generated temporaries such as `tmp.0` and resolved local variables such as `var.a.0`, and `LABEL` for jump targets and labels. Numeric immediates are signed decimal strings without an assembly-specific prefix. The x86 backend adds the AT&T `$` prefix when it lowers an immediate into assembly; that prefix is not part of Tacky. Function names are also stored in `src_a` with type `IMM`, but are names rather than numeric immediates. A dash below means the field is unused by that operation; the corresponding type field may be uninitialised.

Standalone Tacky CSV files begin with the version row `TACKY,1`, followed by the column header `operation,src_a_role,src_a,src_b_role,src_b,dest_role,dest` and then one row per operation. The version identifies the CSV contract, independently of the compiler version.

## Operations

Names in this table omit the `TACKY_` prefix from `TackyOp`.

| Operations                                                                                 | `src_a`       | `src_b`       | `dest`           | Meaning                                                                                               |
|:-------------------------------------------------------------------------------------------|:--------------|:--------------|:-----------------|:------------------------------------------------------------------------------------------------------|
| `COMPLEMENT`, `NEGATE`, `NOT`                                                              | operand       | —             | result temporary | Bitwise complement, arithmetic negation, or logical negation respectively; `NOT` produces `0` or `1`. |
| `ADD`, `SUBTRACT`, `MULTIPLY`, `DIVIDE`, `MODULO`                                          | left operand  | right operand | result temporary | Apply the arithmetic operation.                                                                       |
| `BW_AND`, `BW_OR`, `BW_XOR`, `BW_LEFT_SHIFT`, `BW_RIGHT_SHIFT`                             | left operand  | right operand | result temporary | Apply the bitwise operation or shift.                                                                 |
| `EQUAL`, `NOT_EQUAL`, `LESS_THAN`, `GREATER_THAN`, `LESS_THAN_EQUAL`, `GREATER_THAN_EQUAL` | left operand  | right operand | result temporary | Compare operands, producing `0` or `1`.                                                               |
| `COPY`                                                                                     | value         | —             | destination      | Copy the value to a local variable or temporary.                                                      |
| `JUMP_IF_ZERO`, `JUMP_IF_NOT_ZERO`                                                         | tested value  | —             | target label     | Jump when the value is zero or nonzero, respectively.                                                 |
| `JUMP`                                                                                     | target label  | —             | —                | Jump unconditionally.                                                                                 |
| `LABEL`                                                                                    | label name    | —             | —                | Define a label.                                                                                       |
| `RETURN`                                                                                   | return value  | —             | unused           | Return the value; the compiler uses `src_a` and ignores the other fields.                             |
| `FUNCTION`                                                                                 | function name | —             | —                | Start a function.                                                                                     |
| `ERROR`                                                                                    | placeholder   | —             | error message    | Record a tackifier error, rather than an executable operation.                                        |

Constants are placed on the tackifier's operand stack as immediate values; they do not produce separate Tacky instructions. The stack is an implementation detail used while lowering postfix Byte operations, not a runtime stack.

## Short-circuit example

For `0 && 1`, the tackifier emits a sequence equivalent to the following. The first jump skips evaluation of the right-hand expression when the left side is zero; the result is normalized to `0` or `1`. The final `0` return is appended by the tackifier as the implicit fall-through return.

```text
FUNCTION      src_a=main
JUMP_IF_ZERO  src_a=0       dest=false.0
JUMP_IF_ZERO  src_a=1       dest=false.0
COPY          src_a=1       dest=tmp.0
JUMP          src_a=end.0
LABEL         src_a=false.0
COPY          src_a=0       dest=tmp.0
LABEL         src_a=end.0
RETURN        src_a=tmp.0
RETURN        src_a=0       // implicit fall-through return
```

Both conditional jumps use `dest` for their target, while the unconditional jump and label definitions use `src_a`. This is the Tacky convention; the later `Assembly` representation uses different fields. Generated names are illustrative; their numbering depends on other labels and temporaries in the function.

## Variables and assignments

Declarations and scope markers do not produce Tacky operations. Semantic analysis has already resolved each variable use to a unique name. For `int a = 5; return a;`, a representative Tacky sequence is:

```text
FUNCTION  src_a=main
COPY      src_a=5        dest=var.a.0
COPY      src_a=var.a.0  dest=tmp.0
RETURN    src_a=var.a.0
RETURN    src_a=0        // implicit fall-through return
```

The first copy stores the initialiser. The second preserves the value of the assignment expression; `DISCARD` removes that expression result from the tackifier's operand stack but emits no Tacky operation. Compound assignment computes into a temporary and copies the result back to the variable. Prefix updates return the new value; postfix updates first save and return the old value while storing the incremented or decremented value back to the variable. The backend treats both named locals and generated temporaries as `TMP` operands and allocates stack slots for them when required.

## Conditional control flow and labels

Assuming `flag` is a declared local, `return flag ? 5 : 3;` jumps to the false branch when appropriate, while both branches write their value to one shared temporary:

```text
JUMP_IF_ZERO  src_a=var.flag.0  dest=cond.false.0
COPY          src_a=5           dest=tmp.0
JUMP          src_a=cond.end.0
LABEL         src_a=cond.false.0
COPY          src_a=3           dest=tmp.0
LABEL         src_a=cond.end.0
RETURN        src_a=tmp.0
RETURN        src_a=0           // implicit fall-through return
```

`if` statements use the same jump and label operations. For example, `if (1) return 1; else return 2;` lowers to:

```text
JUMP_IF_ZERO  src_a=1  dest=if.end.0
RETURN        src_a=1
JUMP          src_a=if.end.1
LABEL         src_a=if.end.0
RETURN        src_a=2
LABEL         src_a=if.end.1
RETURN        src_a=0  // implicit fall-through return
```

`goto` becomes an unconditional `JUMP`, and a source label becomes `LABEL`; semantic analysis resolves their names before tackification and permits forward references. Generated control-flow labels are distinct from resolved source labels. The tackifier processes the full Byte stream, so operations after an explicit return are emitted too, though they are unreachable at runtime when the earlier return executes.
