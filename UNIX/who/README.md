# Qwho

German version: [README_de.md](README_de.md)

`Qwho` is the UNIX `who` for Q9, part of the group [UNIX](../README.md). The module is
named `who`, the module file `Qwho`.

Print information about users who are currently logged in.

## Usage

```
Usage:    who [-bHmqsu] [am i]
Purpose:  print information about users who are currently logged in
     -b     time of last system boot
     -H     print a line of column headings
     -m     only the terminal of the caller (same as 'am i')
     -q     all login names and number of users logged on
     -s     print only name, line and time (default)
     -u     add the process ID of the login shell
```

## Notes

Q9 keeps no login records: a session is a shell on a terminal whose parent is not a shell on
the same terminal; its start time is the login time.

## Build

Built with `qmake -P AQQ` from the Q9-Tools root or from this directory; the module
goes to `$(TARGET_OUTPUT_DIR)` of the profile (68k).
