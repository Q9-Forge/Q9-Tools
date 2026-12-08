# Qman

German version: [README_de.md](README_de.md)

`Qman` is the UNIX `man` for Q9, part of the group [UNIX](../README.md). The module is
named `man`, the module file `Qman`.

Display manual pages.

## Usage

```
Usage:    man [-M path] [-w] [section] name ...
          man -k keyword ...    (apropos)
          man -f name ...       (whatis)
Purpose:  display manual pages
     -f       show the one-line description of each name
     -k       search the one-line descriptions for the keywords
     -M path  manual directories, separated by ':' (default: MANPATH
              or /dd/SYS/MAN)
     -w       print the location of the page instead of displaying it
A page is a text file name.section, name or name.txt. Without a page the
usage text of the command (name -?) is shown.
```

## Notes

A page is a text file `name.section`, `name` or `name.txt`. The pages of the UNIX tools are in
`UNIX/manpages/` and belong in `/dd/SYS/MAN`.

## Build

Built with `qmake -P AQQ` from the Q9-Tools root or from this directory; the module
goes to `$(TARGET_OUTPUT_DIR)` of the profile (68k).
