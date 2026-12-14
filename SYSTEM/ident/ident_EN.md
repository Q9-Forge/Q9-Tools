# ident

Displays Q9 module header information and identifies object and archive formats.

## Usage

```text
ident [<opts>] {<file|module> [<opts>]}
```

## Options

| Option | Description |
| --- | --- |
| `-m` | Inspect resident modules loaded in memory by name (native runtime ports) |
| `-h` | Print numeric fields in hexadecimal only (native runtime ports) |
| `-s` | Print concise output only for modules with bad CRCs (native runtime ports) |
| `-q` | Print single-line summary output per module or file |
| `-z` | Read module file paths from standard input (file-only ports) |
| `-z=<file>` | Read module file paths from `<file>` (file-only ports) |
| `-?` | Show usage help |

## Description

`ident` reads Q9 module headers from files—or from resident memory when `-m` is given—and reports module format, name, size, owner, CRC-24 verification, header parity verification, edition, type/language, attributes/revision, permissions, and execution, data, and stack offsets. Inspection is strictly read-only and never loads or executes code. A failed CRC or header parity check yields a non-zero exit status.

In addition to Q9 modules (compact 8-bit `$87CD`, 68k `$4AFC`, x86, ARM, RISC-V 64, Xtensa, and PowerPC headers), `ident` recognizes ELF32/ELF64 headers, Q9 ROF relocatable objects and concatenated ROF libraries, and LIB-GEN library archives (`2D00D5BC`). Relative file names resolve against the current data directory.

## Examples

```text
ident /dd/module
ident -q /dd/CMDS/dir
ident -m init
ident -mq init kernel
ident -mh q9sh
```
