# Qcat

German version: [README_de.md](README_de.md)

`Qcat` is the UNIX `cat` for Q9, part of the group [UNIX](../README.md). The module is
named `cat`, the module file `Qcat`.

Concatenate files to standard output ('-' or no file: standard input).

## Usage

```
Usage:    cat [-AbeEnstTuv] [file ...]
Purpose:  concatenate files to standard output ('-' or no file: standard input)
     -A   same as -vET
     -b   number non-empty output lines
     -e   same as -vE
     -E   display $ at the end of each line
     -n   number all output lines
     -s   squeeze repeated empty lines
     -t   same as -vT
     -T   display tab characters as ^I
     -u   ignored (output is unbuffered enough)
     -v   display control characters with ^ and M- notation
```

## Notes

Both CR (Q9) and LF line ends are recognized and written unchanged.

## Build

Built with `qmake -P AQQ` from the Q9-Tools root or from this directory; the module
goes to `$(TARGET_OUTPUT_DIR)` of the profile (68k).
