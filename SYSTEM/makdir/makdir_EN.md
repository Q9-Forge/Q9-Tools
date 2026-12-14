# makdir

Create one or more directories.

## Usage

```
makdir [<opts>] {<dir> [<opts>]}
```

## Options

| Option | Description |
| --- | --- |
| `-p` | Create any missing parent directories along the path. |
| `-q` | Suppress error messages. |
| `-x` | Create relative paths in the execution directory. |
| `-z` | Read directory names from standard input, one per line. |
| `-z=<file>` | Read directory names from `<file>`, one per line. |
| `-?` | Display the usage summary and exit. |

## Description

`makdir` creates the specified directories. If a target directory already exists, it is treated as success; if an existing non-directory file has the same path, an error is reported unless `-q` is set. Use `-p` to create intermediate parent directories automatically, and `-x` to resolve relative paths in the current execution directory.

## Examples

```
makdir logs
makdir -p work/2026/output
makdir -q -z=dirs.txt
```
