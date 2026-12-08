# Qdu

German version: [README_de.md](README_de.md)

`Qdu` is the UNIX `du` for Q9, part of the group [UNIX](../README.md). The module is
named `du`, the module file `Qdu`.

Summarize disk usage of each file, recursively for directories.

## Usage

```
Usage:    du [-abchks] [-d N] [file ...]
Purpose:  summarize disk usage of each file, recursively for directories
     -a     write counts for all files, not just directories
     -b     apparent size in bytes (file lengths, not sectors)
     -c     produce a grand total
     -d N   print the total for a directory only if it is N or fewer levels
            below the command line argument
     -h     print sizes in human readable format (e.g., 1K 234M 2G)
     -k     sizes in KiB (default)
     -s     display only a total for each argument
Sizes count file lengths rounded up to 256-byte sectors.
```

## Notes

Usage is the file length rounded up to 256-byte sectors.

## Build

Built with `qmake -P AQQ` from the Q9-Tools root or from this directory; the module
goes to `$(TARGET_OUTPUT_DIR)` of the profile (68k).
