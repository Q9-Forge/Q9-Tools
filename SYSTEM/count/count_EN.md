# count

Count lines, words, and characters in files or standard input.

## Usage

```text
count [<opts>] {<path> [<opts>]}
```

## Options

| Option | Description |
| --- | --- |
| `-l` | Report line count (default) |
| `-w` | Report word count |
| `-c` | Report character (byte) count |
| `-b` | Report lines, words, and characters together |
| `-d[=]<n>` | Divide line count into blocks of `<n>` lines (rounded up, `<n> >= 1`) |
| `-z=<path>` | Read file paths from `<path>` (one per line) |
| `-z` | Read file paths from standard input (one per line) |
| `-?` | Show usage summary |

## Description

`count` reads each specified file and prints its line, word, or character count according to the active options. Both CR and LF line endings are recognized.

When no file operands and no `-z` list are provided, `count` reads from standard input, allowing use in pipelines. When `-z` is given, standard input is interpreted as a list of file names instead.

## Examples

```text
count notes.txt
count -b main.c util.c
count -l -d=60 report.txt
echo hello ! count -l
```
