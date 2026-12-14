# qid

Identify and inspect Q9 modules, relocatable object files (ROF), and ELF binaries.

## Usage

```text
qid [<opts>] {<pattern> [<opts>]}
```

## Options

| Option | Description |
|--------|-------------|
| `-x` | Search the execution directory instead of the current data directory. |
| `-m` | Search modules currently resident in memory (module directory). |
| `-a` | Search the data directory, execution directory, and memory together. |
| `-q` | Print concise one-line output per match. |
| `-t` | Print tabular output with one row per match. |
| `-?` | Display the command syntax and options. |

## Description

`qid` inspects files and resident modules matching `<pattern>` (which supports `*` and `?` wildcards and defaults to `*`). It recognizes all Q9 module types along with their type-specific header extensions (Exec, Drvr, Desc, Systm, and FMan), ROF object files (`$DEADFACE`), and 32/64-bit little- or big-endian ELF files including section and program header tables.

By default, `qid` searches the current data directory and prints a detailed block for each match. Use `-x`, `-m`, or `-a` to select other search locations, and `-q` or `-t` for compact output.

## Examples

```text
qid
qid -x shell
qid -m -t
qid -a -q "*.mod"
```
