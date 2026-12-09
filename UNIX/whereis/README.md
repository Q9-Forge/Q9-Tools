# Qwhereis

German version: [README_de.md](README_de.md)

`Qwhereis` is the UNIX `whereis` for Q9, part of the group [UNIX](../README.md). The module is
named `whereis`, the module file `Qwhereis`.

Locate the binary, source and manual page files of commands.

## Usage

```
Usage:    whereis [-bms] [-B dir... -f] [-M dir... -f] [-S dir... -f] name ...
Purpose:  locate the binary, source and manual page files of commands
     -b        search only for binaries
     -m        search only for manual pages
     -s        search only for sources
     -B dir... binary directories (instead of PATH, /dd/CMDS), end with -f
     -M dir... manual page directories (instead of MANPATH, /dd/SYS/MAN)
     -S dir... source directories (instead of /dd/SRC)
     -f        end of a directory list, the names follow
A module in memory is reported as <name> (module).
```

## Notes

A module in memory is shown as `name (module)`.

## Build

Built with `qmake -P AQQ` from the Q9-Tools root or from this directory; the module
goes to `$(TARGET_OUTPUT_DIR)` of the profile (68k).
