# del

Removes one or more files from the Q9 system.

## Usage

```text
del [<opts>] {<file> [<opts>]}
```

## Options

| Option | Description |
| --- | --- |
| `-z` | Read file names from standard input |
| `-z=<path>` | Read file names from `<path>` |
| `-x` | Resolve relative paths in the execution directory |
| `-f` | Force removal even without write access (accepted, not yet evaluated) |
| `-p` | Prompt for confirmation (`[y/n]`) before removing each file |
| `-e` | Overwrite allocated disk sectors (accepted, not yet evaluated) |
| `-q` | Suppress error messages for missing or undeletable files |
| `-?` | Show usage help |

## Description

`del` removes files given on the command line or read line by line from a list via `-z` or `-z=<path>` using `unlinkx()`. With `-p`, each file requires `y` or `Y` on standard input before deletion; any other input skips the file.

`-x` resolves relative paths against the execution directory instead of the current data directory. Options `-f` and `-e` are accepted for compatibility, though they are not evaluated yet.

## Examples

```text
del temp.txt
del -p old1.log old2.log
del -x mytool
del -z=files.lst
```
