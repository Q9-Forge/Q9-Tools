# wc

Print line, word, and byte counts.

## Usage

```
wc [-clmwL] [file ...]
```

## Options

| Option | Description |
| --- | --- |
| `-c` | Print byte counts |
| `-l` | Print line counts |
| `-m` | Print character counts |
| `-w` | Print word counts |
| `-L` | Print the length of the longest line |
| `-?` | Display help and exit |

## Description

Counts lines, words, and bytes for each specified file, or for standard input
when `-` or no file is given. Without options, lines, words, and bytes are
printed. When multiple files are passed, a total line follows. `CR`, `LF`, and
`CR LF` each count as a single line ending.

## Examples

```
wc notes.txt
wc -l *.c
cat log.txt | wc -w
```
