# Qwc

German version: [README_de.md](README_de.md)

`Qwc` is the UNIX `wc` for Q9, part of the group [UNIX](../README.md). The module is
named `wc`, the module file `Qwc`.

Print line, word and byte counts ('-' or no file: standard input).

## Usage

```
Usage:    wc [-clmwL] [file ...]
Purpose:  print line, word and byte counts ('-' or no file: standard input)
     -c   print the byte counts
     -l   print the line counts
     -m   print the character counts
     -w   print the word counts
     -L   print the length of the longest line
Without options: lines, words and bytes.
```

## Notes

Without options: lines, words and bytes; several files are followed by a total line. CR, LF and
CR LF each count as one line end.

## Build

Built with `qmake -P AQQ` from the Q9-Tools root or from this directory; the module
goes to `$(TARGET_OUTPUT_DIR)` of the profile (68k).
