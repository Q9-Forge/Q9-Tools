# attr

Display or change file and directory permission flags.

## Usage

```text
attr [<opts>] {<path> [<opts>] <permissions>}
```

## Options

| Option | Description |
| --- | --- |
| `-z=<path>` | Read path names from `<path>` (one per line) |
| `-z` | Read path names from standard input (one per line) |
| `-x` | Resolve path in the execution directory |
| `-q` | Quiet mode; suppress file open errors |
| `-a` | Suppress attribute output after modification |
| `-n` | Clear the following permission flags |
| `-` | Set the following permission flags |
| `-?` | Show usage summary |

## Description

`attr` displays or modifies Q9 file attributes in the order `d s pe pw pr e w r` (directory, shared, public execute/write/read, owner execute/write/read).

When no `<permissions>` specification is given, `attr` prints the current flags for `<path>` or for every path in a `-z` list. When `<permissions>` is supplied, `-` enables the flags that follow and `n` disables them (for example `-rwe` or `-npwpr`). Updated attributes are displayed unless `-a` is specified.

A FAT card only stores whether a file is read-only. That is the case once nobody may write (`-nwnpw`). The command displays what the volume really stored.

## Examples

```text
attr readme.txt
attr myprog -rew
attr mydata -npwpr -a
attr -z=files.lst
```
