# iso2kr

Convert ISO/ANSI C function definitions to traditional K&R syntax.

## Usage

```text
iso2kr [<opts>] <input.c> [<output.c>]
```

## Options

| Option | Description |
| --- | --- |
| `--varargs` | Accepted for backward compatibility (`...` is always converted to `va_alist` / `va_dcl`) |
| `-?`, `-h`, `--help` | Show usage summary |

## Description

`iso2kr` converts ISO/ANSI C function definitions into traditional K&R ("old-style") definitions for compilers that do not accept ANSI parameter lists. It is based on `ansi2knr`.

When `<output.c>` is given, the converted source is written to that file; `iso2kr` refuses to overwrite `<input.c>`. When `<output.c>` is omitted, the converted source is written to standard output.

This is a heuristic line-based converter:

- It recognizes common function definitions whose return type and name start at column 0, both when `{` appears on the same line and when `{` appears on the next line.
- It does not convert function prototypes in headers, `//` comments, or newer C99 language features.

## Examples

```text
iso2kr input.c output.c
iso2kr input.c
```
