# Qdf

German version: [README_de.md](README_de.md)

`Qdf` is the UNIX `df` for Q9, part of the group [UNIX](../README.md). The module is
named `df`, the module file `Qdf`.

Report file system disk space usage (default: all attached RBF devices).

## Usage

```
Usage:    df [-hkPT] [file ...]
Purpose:  report file system disk space usage (default: all attached RBF devices)
     -h   print sizes in human readable format (e.g., 1K 234M 2G)
     -k   sizes in 1K blocks (default)
     -P   use the POSIX output format
     -T   print the file system type
```

## Notes

Without an argument all attached RBF devices are shown; with a file, the device it is on. Sizes
come from sector 0 and the allocation map of the raw device (as `free` reads them). Device
names for the same medium (e.g. `/dd` and `/c0`) are listed separately.

## Build

Built with `qmake -P AQQ` from the Q9-Tools root or from this directory; the module
goes to `$(TARGET_OUTPUT_DIR)` of the profile (68k).
