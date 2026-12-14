# uniq

Filter adjacent matching lines.

## Usage

```
uniq [-c|-d|-u] [-i] [-f N] [-s N] [-w N] [input [output]]
```

## Options

| Option | Description |
| --- | --- |
| `-c` | Prefix each output line with its occurrence count |
| `-d` | Print only duplicate lines, once per group |
| `-u` | Print only unique lines that occur once |
| `-i` | Ignore letter case when comparing lines |
| `-f N` | Skip the first `N` whitespace-delimited fields |
| `-s N` | Skip the first `N` characters |
| `-w N` | Compare no more than `N` characters per line |
| `-?` | Display help and exit |

## Description

Reads `input` (or standard input when `-` or no input file is given), collapses
adjacent identical lines into a single line, and writes the result to `output`
(or standard output).

## Examples

```
uniq names.txt
uniq -c sorted.log
uniq -i -d input.txt output.txt
```
