# Qtree

German version: [README_de.md](README_de.md)

`Qtree` is the UNIX `tree` for Q9, part of the group [UNIX](../README.md). The module is
named `tree`, the module file `Qtree`.

List directory contents as a tree (default: current directory).

## Usage

```
Usage:    tree [-adfhirst] [-L level] [--noreport] [directory ...]
Purpose:  list directory contents as a tree (default: current directory)
     -a          all files are listed (also names starting with .)
     -d          list directories only
     -f          print the full path prefix for each file
     -h          print the size in a more human readable way (implies -s)
     -i          do not print indentation lines
     -L level    descend only level directories deep
     -r          sort in reverse alphabetic order
     -s          print the size in bytes of each file
     -t          sort files by last modification time
     --noreport  omit the file and directory report at the end
```

## Notes

The listing ends with the number of directories and files.

## Build

Built with `qmake -P AQQ` from the Q9-Tools root or from this directory; the module
goes to `$(TARGET_OUTPUT_DIR)` of the profile (68k).
