# Qps

German version: [README_de.md](README_de.md)

`Qps` is the UNIX `ps` for Q9, part of the group [UNIX](../README.md). The module is
named `ps`, the module file `Qps`.

Report a snapshot of the current processes.

## Usage

```
Usage:    ps [-aAefl] [-p pid,...] [-t tty,...] [-u user,...] [--no-headers]
          ps [aux]
Purpose:  report a snapshot of the current processes
          default: processes of the caller on the same terminal
     -A, -e     select all processes
     -a         select all processes with a terminal
     -f         full format (UID PID PPID C STIME TTY TIME CMD)
     -l         long format (S UID PID PPID PRI SZ TTY TIME CMD)
     -p list    select by process ID
     -t list    select by terminal
     -u list    select by user name or group.user
     a          BSD: all processes with a terminal
     u          BSD: user oriented format
     x          BSD: also processes without a terminal
SZ and MEM are the memory of the process in KiB; C is always 0.
```

## Notes

Default: processes of the caller on the same terminal. SZ and MEM are the memory of the process
in KiB; C is always 0, CMD is the name of the primary module (Q9 keeps no arguments in the
process descriptor). `--no-headers` omits the header line.

## Build

Built with `qmake -P AQQ` from the Q9-Tools root or from this directory; the module
goes to `$(TARGET_OUTPUT_DIR)` of the profile (68k).
