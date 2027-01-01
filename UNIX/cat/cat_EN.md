# cat

Concatenate files and print them to standard output.

## Usage

```
cat [-AbeEnstTuv] [file ...]
```

## Options

| Option | Description |
| --- | --- |
| `-A` | Equivalent to `-vET` |
| `-b` | Number non-empty output lines |
| `-e` | Equivalent to `-vE` |
| `-E` | Display `$` at the end of each line |
| `-n` | Number all output lines |
| `-s` | Squeeze consecutive empty lines into one |
| `-t` | Equivalent to `-vT` |
| `-T` | Display tab characters as `^I` |
| `-u` | Ignored (for POSIX compatibility) |
| `-v` | Show control characters using `^` and `M-` notation |
| `-?` | Display help and exit |

## Description

Reads each file in sequence and writes it to standard output. With no file
arguments, or when a file is `-`, `cat` reads from standard input. Both CR (Q9)
and LF line endings are recognized. Files and pipes get them unchanged; on a
terminal both start a new line. `--` marks the end
of options.

## Examples

```
cat notes.txt
cat -n part1.txt part2.txt
cat -A config
```
