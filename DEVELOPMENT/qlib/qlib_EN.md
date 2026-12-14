# qlib

Manage libraries consisting of consecutive ROF object members.

## Usage

```text
qlib list <library>
qlib create <output> <input>...
qlib add <library> <input> <output>
qlib extract <library> <member> <output>
qlib remove <library> <member> <output>
qlib replace <library> <member> <input> <output>
qlib -?
```

## Options

| Option | Description |
| --- | --- |
| `list <library>` | List member names, series, and byte sizes |
| `create <output> <input>...` | Create a new library from one or more ROF input files |
| `add <library> <input> <output>` | Append `<input>` to `<library>` and write `<output>` |
| `extract <library> <member> <output>` | Extract `<member>` from `<library>` into `<output>` |
| `remove <library> <member> <output>` | Write `<output>` from `<library>` without `<member>` |
| `replace <library> <member> <input> <output>` | Replace `<member>` at its position with `<input>` |
| `-?` | Show usage summary |

## Description

`qlib` inspects and builds relocatable object format (ROF) libraries made of consecutive ROF members. All input objects and libraries are validated before copying each member.

`<output>` must be a new file path; existing files are never overwritten. If a write error occurs, incomplete output is removed when possible. `extract`, `remove`, and `replace` require exactly one member matching the specified PSECT name `<member>`. Member order is preserved, as required by the 68k linker. Indexed LIB-GEN archives are not supported.

## Examples

```text
qlib list clib.l
qlib create mylib.l init.r io.r util.r
qlib add mylib.l math.r mylib2.l
qlib extract mylib2.l util util.r
qlib replace mylib2.l util util_new.r mylib3.l
```
