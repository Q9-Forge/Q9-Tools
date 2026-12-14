# mdir

List entries of the resident module directory.

## Usage

```
mdir [<opts>] [<modname>...] [<opts>]
```

## Options

| Option | Description |
| --- | --- |
| `-e` | Extended listing showing address, size, owner, permissions, type, revisions, edition, link count, and module name. |
| `-a` | Show module language instead of module type in an extended listing. |
| `-u` | Unformatted output: one module name per line without a header. |
| `-t=<type>` | Filter entries by module type (`Prog`, `Subr`, `Data`, `Trap`, `Sys`, `Fman`, `Driv`, `Desc`). |
| `-?` | Display the usage summary and exit. |

## Description

`mdir` displays the modules currently resident in system memory. Without options, module names are printed in columns under a title line. Options may be combined (such as `-ea`) and placed before or after module name arguments. Type filters and module name arguments are compared case-insensitively.

## Examples

```
mdir
mdir -e
mdir -ea -t=Driv
mdir -u kernel init
```
