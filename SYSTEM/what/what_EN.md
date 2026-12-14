# what

Extract embedded `@(#)` identification strings from files.

## Usage

```text
what [<opts>] <file> {[<file>] [<opts>]}
```

## Options

| Option | Description |
|--------|-------------|
| `-s` | Stop after the first match in each file. |
| `-?` | Display the command syntax and options. |

## Description

`what` scans each specified file for `@(#)` identification markers and prints the text following each marker up to `"`, `>`, a NUL byte, or 255 characters.

## Examples

```text
what myprog
what -s /dd/cmds/shell /dd/cmds/dir
```
