# Qman

German version: [README_de.md](README_de.md)

`Qman` is the UNIX `man` for Q9, part of the group [UNIX](../README.md). The module is
named `man`, the module file `Qman`.

Display manual pages.

## Usage

```
man [-r] [-L lang] [-M path] [-w] [section] name ...
man -k keyword ...    (apropos)
man -f name ...       (whatis)
```

| Option | Meaning |
|---|---|
| `-f` | show the one-line description of each name (whatis) |
| `-k` | search the one-line descriptions for keywords (apropos) |
| `-L lang` | override language directory (e.g. `DE`, `EN`) |
| `-M path` | manual directories, separated by `:` (default: `MANPATH` or `/dd/SYS/MAN`) |
| `-r` | raw text without ANSI Markdown rendering |
| `-w` | print the location of the page instead of displaying it |
| `-?` | display usage and options |

## Language and Sections

Pages are searched per directory in `<dir>/<LANGUAGE>/`, then `<dir>/<LANGDEFAULT>/`
(default `EN`), and finally `<dir>/`. Each page is named `name.section` (`.1`–`.9`),
`name`, or `name.txt`. Combine with `more` to page: `man dir ! more`.

## Build

Built with `qmake -P AQQ` from the Q9-Tools root or from this directory; the module
goes to `$(TARGET_OUTPUT_DIR)` of the profile (68k).
