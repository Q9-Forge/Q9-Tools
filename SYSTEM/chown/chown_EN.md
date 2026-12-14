# chown

Change the owner (`group.user`) of files.

## Usage

```text
chown [<opts>] <grp>.<usr> {<path>}
```

## Options

| Option | Description |
| --- | --- |
| `-s` | Quiet mode; suppress file names and error messages |
| `-z=<file>` | Read file paths from `<file>` (one per line) |
| `-z` | Read file paths from standard input (one per line) |
| `-?` | Show usage summary |

## Description

`chown` sets the owner of one or more files using `chown()`. The first non-option argument specifies the new owner in decimal `<grp>.<usr>` format (0–255 per field on 68k, 0–65535 per field on x86).

File paths can be given on the command line, read from `<file>` with `-z=<file>`, or read from standard input with `-z`. Unless `-s` is given, each updated path is printed to standard output.

## Examples

```text
chown 0.10 notes.txt
chown -s 1.2 file1 file2
chown 0.0 -z=files.lst
```
