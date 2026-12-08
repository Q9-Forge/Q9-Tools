# Quptime

German version: [README_de.md](README_de.md)

`Quptime` is the UNIX `uptime` for Q9, part of the group [UNIX](../README.md). The module is
named `uptime`, the module file `Quptime`.

Tell how long the system has been running.

## Usage

```
Usage:    uptime [-ps]
Purpose:  tell how long the system has been running
     -p   show uptime in pretty format
     -s   system up since, in yyyy-mm-dd HH:MM:SS format
Q9 keeps no load average: the number of processes is shown instead.
```

## Notes

Q9 keeps no load average: the number of processes is shown instead. The system start is the
start of the oldest process.

## Build

Built with `qmake -P AQQ` from the Q9-Tools root or from this directory; the module
goes to `$(TARGET_OUTPUT_DIR)` of the profile (68k).
