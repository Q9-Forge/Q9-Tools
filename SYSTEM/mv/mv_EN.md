# mv

Move or rename files across directories or devices.

## Usage

```
mv [<opts>] <old> <new>
mv -z[=<path>] <target-dir>
```

## Options

| Option | Description |
| --- | --- |
| `-z` | Read source file paths from standard input, one per line, and move them into `<target-dir>`. |
| `-z=<path>` | Read source file paths from `<path>`, one per line, and move them into `<target-dir>`. |
| `-x` | Execution directory flag (accepted for compatibility; not implemented). |
| `-?` | Display the usage summary and exit. |

## Description

`mv` renames `<old>` to `<new>`, or moves a list of files into `<target-dir>` when `-z` is used. It attempts an atomic `rename()` first; if that fails (for instance across different devices), `mv` copies the file to the destination, compares the complete byte stream against the source, and removes the source only after verification succeeds.

## Examples

```
mv oldname.txt newname.txt
mv report.txt /dd/ARCHIVE/report.txt
mv -z=files.txt /dd/BACKUP
```
