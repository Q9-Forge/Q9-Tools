# qsort

Sort lines of text files or standard input in memory.

## Usage

```text
qsort [<opts>] {<file> [<opts>]}
```

## Options

| Option | Description |
|--------|-------------|
| `-f=<num>` | Sort on field `<num>` (1-based) instead of the whole line. |
| `-c=<char>` | Use `<char>` as the field separator character (default is space). |
| `-z` | Read input file names from standard input, one per line. |
| `-z=<path>` | Read input file names from `<path>`, one per line. |
| `-?` | Display the command syntax and options. |

## Description

`qsort` reads lines from the specified files (or from standard input if no files or `-z` list are given), sorts them in memory in ascending lexical order, and writes the sorted lines to standard output.

Up to 2048 lines can be sorted per invocation. When `-f=<num>` is specified, lines are compared by the selected field split on the `-c` separator character.

## Examples

```text
qsort names.txt
qsort -f=2 -c=: /dd/sys/passwd
qsort -z=filelist.txt
```
