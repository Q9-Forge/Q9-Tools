# dump

Prints a hexadecimal and ASCII dump of a file, device, or resident module.

## Usage

```text
dump [<opts>] <path> [<starting offset>]
```

## Options

| Option | Description |
| --- | --- |
| `-c` | Print all lines without collapsing repeated identical rows |
| `-s` | Interpret `<starting offset>` as a 256-byte sector number |
| `-m` | Dump a module loaded in memory |
| `-x` | Open `<path>` in the execution directory |
| `-a` | Accepted in usage; currently not implemented |
| `-k` | Accepted in usage; currently not implemented |
| `-?` | Show usage help |

## Description

`dump` reads a file, device, or resident module (`-m`) and outputs 16 bytes per line with an 8-digit hexadecimal offset, hex byte values, and printable ASCII characters (non-printable bytes appear as `.`). Consecutive identical 16-byte lines are collapsed to a single `*` line unless `-c` is given.

An optional `<starting offset>` may be given in decimal, hexadecimal (`0x`), or octal (`0`) notation; with `-s`, it specifies a 256-byte sector index instead of a byte offset. With `-x`, relative paths are opened in the execution directory.

## Examples

```text
dump /dd/file
dump /dd/file 0x58
dump -c -s /dd/image 2
dump -m init
dump -m init 0x58
```
