# Qmd

`md` renders Markdown files (or standard input) for the terminal using standard
16-color ANSI SGR sequences (headings, **bold**, *italic*, `code`, lists, quotes,
and fenced code blocks).

## Usage

```
md [-r] [file ...]
```

- `-r`: plain output without ANSI escape sequences
- `-?`: display help

## Examples

```
md /dd/SYS/MAN/dir
md /dd/SYS/MAN/dir | more
```
