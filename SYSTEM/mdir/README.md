# Qmdir

German version: [README_de.md](README_de.md)

Q9 `mdir` command for displaying the resident module directory.
The generated output file is `Qmdir`; the module header name is `mdir`.

## Options

- `mdir`: module names in columns, with the time in the title.
- `mdir -e`: Addr, Size, Owner, Perm, Type, Revs, Ed #, Lnk, Module name.
- `mdir -ea`: language in place of type.
- `mdir -u`: one name per line without a title.
- `mdir -t=<type>` or module names: filter the listing (`-t=Driv`, `mdir kernel init`).
- `mdir -?`: usage text.

Options may be combined (`-ea`) and stand before or after the module names;
type and module names are compared without regard to case.

## Q9/68k

The directory is copied with `Q$GModDr`. Header fields (size, owner,
permissions, type, language, attributes and revision, edition) and the module
name are copied from system memory with `Q$CpyMem` (`mdir_cpymem.a`, the same
wrapper as in `qid`); the link count comes from the directory entry. The
output matches the reference system column for column.

Build: `qmake -P AQQ all` in this directory (`mdir.c` is compiled with `-c`,
`mdir_cpymem.a` is assembled with `qr68k`, both are linked with `ql68k`).

## ARM64

The ARM64 build reads the kernel module snapshot (`q9_module_entry`) and shows
the same columns; addresses use 16 hexadecimal digits. Header metadata and
link counts come from the snapshot. The title omits the time until a
wall-clock service is available.
