# Quniq

German version: [README_de.md](README_de.md)

`Quniq` is the UNIX `uniq` for Q9, part of the group [UNIX](../README.md). The module is
named `uniq`, the module file `Quniq`.

Filter adjacent matching lines ('-' or no input: standard input).

## Usage

```
Usage:    uniq [-c|-d|-u] [-i] [-f N] [-s N] [-w N] [input [output]]
Purpose:  filter adjacent matching lines ('-' or no input: standard input)
     -c     prefix lines by the number of occurrences
     -d     only print duplicate lines, one for each group
     -u     only print unique lines
     -i     ignore differences in case when comparing
     -f N   avoid comparing the first N fields
     -s N   avoid comparing the first N characters
     -w N   compare no more than N characters in lines
```

## Notes

Call `uniq [options] [input [output]]`; `-` or no input is standard input.

## Build

Built with `qmake -P AQQ` from the Q9-Tools root or from this directory; the module
goes to `$(TARGET_OUTPUT_DIR)` of the profile (68k).
