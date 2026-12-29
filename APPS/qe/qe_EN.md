# qe

Full-screen text editor for the terminal.

## Usage

```text
qe file
```

## Options

None. Without a file name, or with more than one, `qe` prints its usage line.

## Description

`qe` edits a text file on the whole terminal. A missing file is created when it is saved. The top line shows the main commands, the bottom line the file name, modification state, line, column and `INS`/`OVR`.

The screen size comes from the window manager, otherwise from an ANSI query to the terminal, otherwise from `TERMROWS`/`TERMCOLS`, otherwise 80×24.

## Keys

| Key | Action |
|-----|--------|
| Cursor keys, Home, End | Move, start of line, end of line |
| PageUp/PageDown, `Ctrl-U`/`Ctrl-D` | Scroll by page |
| Insert, `Ctrl-O` | Toggle insert/overwrite |
| Backspace, Delete | Delete a character |
| Enter, Tab | Split the line, insert a tab |
| `Ctrl-L` | Line numbers on/off |
| `Ctrl-E` | Start, fix or clear a selection |
| `Ctrl-A` | Select all |
| `Ctrl-K` | Select a line or column block |
| `Ctrl-C`, `Ctrl-X`, `Ctrl-V` | Copy, cut, paste |
| `Ctrl-S` | Save |
| `Ctrl-Q` | Quit; press twice to discard changes |

A mouse with ANSI support sets the cursor, selects and scrolls.

## Notes

- Files are edited byte by byte; ASCII files are intended. Umlauts appear once console and font can show them.
- LF, CRLF and CR line ends are kept. NUL bytes are rejected.
- Saving writes directly into the target file. Keep a backup of important files.
- A single Escape waits for further input.

## Examples

```text
qe /dd/startup
qe hello.c
```
