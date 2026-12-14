# whereis

Locate binary, manual page, and source files for commands.

## Usage

```
whereis [-bms] [-B dir... -f] [-M dir... -f] [-S dir... -f] name ...
```

## Options

| Option | Description |
| --- | --- |
| `-b` | Search only for binaries |
| `-m` | Search only for manual pages |
| `-s` | Search only for sources |
| `-B dir...` | Custom binary directories (instead of `PATH`, `/dd/CMDS`) |
| `-M dir...` | Custom manual directories (instead of `MANPATH`, `/dd/SYS/MAN`) |
| `-S dir...` | Custom source directories (instead of `/dd/SRC`) |
| `-f` | Terminate a custom directory list before command names |
| `-?` | Display help and exit |

## Description

Searches standard or custom directories for executable modules, manual pages,
and source files matching each `name`. A module currently loaded in memory is
reported as `<name> (module)`. When `-B`, `-M`, or `-S` is used, `-f` marks the
end of the directory list before the command names follow.

## Examples

```
whereis ls
whereis -bm cat more
whereis -B /dd/CMDS /dd/USR/CMDS -f tree
```
