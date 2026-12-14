# man

Display manual pages.

## Usage

```
man [-p] [-r] [-L lang] [-M path] [-w] [section] name ...
man -k keyword ...
man -f name ...
```

## Options

| Option | Description |
| --- | --- |
| `-f` | Show the one-line summary for each `name` (`whatis`) |
| `-k` | Search one-line summaries for `keyword` (`apropos`) |
| `-L lang` | Override language directory (e.g. `DE`, `EN`) |
| `-M path` | Colon-separated manual directories (default: `MANPATH` or `/dd/SYS/MAN`) |
| `-p` | Disable built-in pager (print directly without pausing) |
| `-r` | Print raw text without ANSI Markdown rendering |
| `-w` | Print the path of the manual page instead of displaying it |
| `-?` | Display help and exit |

## Description

Searches each manual directory in `<dir>/<LANGUAGE>/`, then
`<dir>/<LANGDEFAULT>/` (default `EN`), and finally `<dir>/` for `name.section`
(`.1`–`.9`), `name`, or `name.txt`. Pages are rendered with ANSI Markdown
formatting and automatically paged interactively on a terminal (like `more`;
disable with `-p`, `PAGER=cat`, or `-r`) unless output is piped. If no manual page is
found, `man` falls back to running `<name> -?`.

## Examples

```
man ls
man -L DE cat
man -k directory
man dir | more
```
