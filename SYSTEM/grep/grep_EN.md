# grep

Searches files or standard input for lines matching one or more patterns.

## Usage

```text
grep [<opts>] [<expression>] {[<path>] [<opts>]}
```

## Options

| Option | Description |
| --- | --- |
| `-c` | Print only the count of matching lines |
| `-i` | Ignore letter case during matching |
| `-l` | Print only the names of files containing matches |
| `-n` | Prefix output lines with their 1-based line number |
| `-v` | Invert match (select non-matching lines) |
| `-s` | Suppress all normal output |
| `-m=<num>` | Print `<num>` trailing context lines after each match |
| `-e=<expr>` | Add a literal search pattern (up to 64 patterns total) |
| `-f=<file>` | Read search patterns line by line from `<file>` |
| `-z` | Read input file paths from standard input |
| `-z=<file>` | Read input file paths from `<file>` |
| `-?` | Show usage help |

## Description

`grep` scans the specified files—or standard input if no file operands and no `-z` list are given—for lines containing at least one search string using literal substring matching.

If neither `-e=<expr>` nor `-f=<file>` is provided, the first non-option argument serves as the search expression. Multiple patterns can be combined by repeating `-e=<expr>` or loading them from a file with `-f=<file>`.

## Examples

```text
grep ERROR /dd/system.log
grep -in -m=2 timeout /dd/net.log
grep -e=open -e=close -l /dd/src/main.c /dd/src/io.c
grep -f=patterns.txt -z=files.lst
```
