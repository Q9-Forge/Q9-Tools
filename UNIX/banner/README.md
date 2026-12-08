# Qbanner

German version: [README_de.md](README_de.md)

`Qbanner` is the UNIX `banner` for Q9, part of the group [UNIX](../README.md). The module is
named `banner`, the module file `Qbanner`.

Print each string in large letters.

## Usage

```
Usage:    banner [-c char] [-w width] string ...
Purpose:  print each string in large letters
     -c char    draw the letters with char (default #)
     -w width   output width in columns (default 80); longer strings wrap
```

## Notes

Each argument becomes a banner of its own. Without an argument banner exits with status 2.

## Build

Built with `qmake -P AQQ` from the Q9-Tools root or from this directory; the module
goes to `$(TARGET_OUTPUT_DIR)` of the profile (68k).
