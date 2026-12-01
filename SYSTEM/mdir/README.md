# Qmdir

Q9 `mdir` command for displaying the resident module directory.
The generated output file is `Qmdir`; the module header name is `mdir`.

The directory copy is obtained with `F$GModDr`. The listing and extended
pointer metadata are functional. Header names and type/name filtering use
the Q9 kernel `F$CpyMem` service when available.

On ARM64, the display follows the [OS-9 Utilities Reference](https://manualzz.com/doc/o/1f59qh/microware-utilities-reference-manual-chapter-1--utilities):

- `mdir`: module names in columns.
- `mdir -e`: Addr, Size, Owner, Perm, Type, Revs, Ed #, Lnk, Module name.
- `mdir -ea`: language in place of type.
- `mdir -u`: one name per line without a banner.
- `mdir -t=Sys` or module names: filter the listing.

Addresses use 16 hexadecimal digits for ARM64. Header metadata and link
counts come from the kernel module snapshot. The banner omits the time
until a wall-clock service is available.
