# md

Render Markdown files for the terminal.

## Usage

```
md [-r] [file ...]
```

## Options

| Option | Description |
| --- | --- |
| `-r` | Output plain text without ANSI escape sequences |
| `-?` | Display help and exit |

## Description

Reads Markdown from the specified files (or standard input when no file or `-`
is given) and formats headings, bold, italic, inline code, links, lists, rules,
blockquotes, fenced code blocks, and tables using 16-color ANSI SGR sequences.
Pipe into `more` to scroll through longer pages.

## Examples

```
md /dd/SYS/MAN/EN/ls.1
md -r notes.md
md /dd/SYS/MAN/EN/dir.1 | more
```
