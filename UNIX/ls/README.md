# Qls

German version: [README_de.md](README_de.md)

`Qls` is the UNIX `ls` for Q9, part of the group [UNIX](../README.md). The module is
named `ls`, the module file `Qls`.

List directory contents (default: current directory).

## Usage

```
Usage:    ls [-1aACdfFhilnpRrsSt] [file ...]
Purpose:  list directory contents (default: current directory)
     -1   list one file per line
     -a   do not ignore entries starting with .
     -A   like -a, but without . and ..
     -C   list entries in columns (default)
     -d   list directories themselves, not their contents
     -f   do not sort, list in directory order (implies -a)
     -F   append indicator (/ directory, * executable)
     -h   with -l and -s, print sizes like 1K 234M 2G
     -i   print the file descriptor sector (inode) of each file
     -l   use a long listing format
     -n   like -l, but list the owner as group.user
     -p   append / to directories
     -r   reverse order while sorting
     -R   list subdirectories recursively
     -s   print the allocated size of each file, in KiB
     -S   sort by file size, largest first
     -t   sort by modification time, newest first
```

## Notes

In the long format the permissions read `rwxrwxrwx`: user = owner permissions, other = public
permissions; on 68k the group shows the owner permissions (they apply to the whole group
there). The owner name comes from `/dd/SYS/password`, the group is shown as a number.

## Build

Built with `qmake -P AQQ` from the Q9-Tools root or from this directory; the module
goes to `$(TARGET_OUTPUT_DIR)` of the profile (68k).
