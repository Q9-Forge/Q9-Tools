# kr2iso

Convert K&R C function definitions to ISO/ANSI C syntax.

## Usage

```text
kr2iso [<opts>] <input.c> [<output.c>]
kr2iso <input.c> -o <output.c>
```

## Options

| Option | Description |
| --- | --- |
| `-o <output.c>` | Write converted output to `<output.c>` instead of standard output |
| `-?`, `-h`, `--help` | Show usage summary |

## Description

`kr2iso` converts Kernighan & Ritchie (K&R) function definitions into modern ISO/ANSI C function headers by moving parameter declarations into the parenthesized parameter list.

When `<output.c>` is omitted, the converted source is written to standard output. When an output file is specified (either positionally or with `-o`), `kr2iso` writes the result there and refuses to overwrite `<input.c>`. Existing function bodies and comments are preserved.

## Examples

```text
kr2iso legacy.c modern.c
kr2iso legacy.c -o modern.c
kr2iso legacy.c
```
