# help

Prints one or more help files to standard output.

## Usage

```text
help {<file>}
```

## Options

| Option | Description |
| --- | --- |
| `-?` | Show usage help |
| `-h` | Show usage help |

## Description

`help` opens each specified help file in order and copies its contents to standard output. If any file cannot be opened, an error message is written to standard error and a non-zero exit status is returned.

## Examples

```text
help /dd/SYS/HELP/dir.hlp
help /dd/help1.txt /dd/help2.txt
```
