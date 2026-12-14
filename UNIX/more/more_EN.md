# more

Display files or piped input one screen at a time.

## Usage

```
more [-n lines] [file ...]
```

## Options

| Option | Description |
| --- | --- |
| `-n N` | Set screen height to `N` lines (also `-N`; default `23` or `$LINES - 1`) |
| `-?` | Display help and exit |

## Description

Interactive terminal pager that displays files or standard input one screen at
a time with cursor-key scrolling. Keys are read directly from `/term` so
pipelines work cleanly. Navigation keys: `Down`/`Enter`/`j` (line down),
`Up`/`k` (line up), `Space`/`f`/`PgDn` (page down), `b`/`PgUp` (page up),
`d`/`u` (half page down/up), `g`/`G` (top/bottom), and `q` (quit).

## Examples

```
more /dd/SYS/MAN/EN/ls.1
man ls | more
md /dd/SYS/MAN/EN/dir.1 | more
```
