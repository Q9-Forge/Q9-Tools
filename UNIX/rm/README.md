# Qrm

German version: [README_de.md](README_de.md)

`Qrm` is the UNIX `rm` for Q9, part of the group [UNIX](../README.md). The module is
named `rm`, the module file `Qrm`.

Remove files or directories.

## Usage

```
Usage:    rm [-dfiRrv] file ...
Purpose:  remove files or directories
     -d   remove empty directories
     -f   ignore nonexistent files, never prompt
     -i   prompt before every removal
     -r   remove directories and their contents recursively (also -R)
     -v   explain what is being done
```

## Notes

`.` and `..` are never removed. A directory is removed as `deldir` does it (clear the directory
attribute, then delete).

## Build

Built with `qmake -P AQQ` from the Q9-Tools root or from this directory; the module
goes to `$(TARGET_OUTPUT_DIR)` of the profile (68k).
