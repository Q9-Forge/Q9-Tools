# Qcalendar

German version: [README_de.md](README_de.md)

`Qcalendar` is the UNIX `calendar` for Q9, part of the group [UNIX](../README.md). The module is
named `calendar`, the module file `Qcalendar`.

Print the lines of the calendar file for today and tomorrow.

## Usage

```
Usage:    calendar [-A num] [-B num] [-f file] [-t [[[cc]yy]mm]dd]
Purpose:  print the lines of the calendar file for today and tomorrow
     -A num   print lines from today and the next num days (default 1,
              on Friday 3)
     -B num   print lines from the previous num days as well
     -f file  calendar file (default: ./calendar, then $HOME/calendar)
     -t date  act as if today were date ([[[cc]yy]mm]dd)
Dates at the start of a line: Dec 8, December 8, 8 Dec, 12/8, * 8
```

## Notes

Dates recognized at the start of a line: `Dec 8`, `December 8`, `8 Dec`, `12/8`, `* 8` (every
month).

## Build

Built with `qmake -P AQQ` from the Q9-Tools root or from this directory; the module
goes to `$(TARGET_OUTPUT_DIR)` of the profile (68k).
