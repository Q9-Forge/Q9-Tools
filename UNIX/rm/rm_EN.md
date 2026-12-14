# rm

Remove files or directories.

## Usage

```
rm [-dfiRrv] file ...
```

## Options

| Option | Description |
| --- | --- |
| `-d` | Remove empty directories |
| `-f` | Ignore nonexistent files and never prompt |
| `-i` | Prompt for confirmation before every removal |
| `-r`, `-R` | Remove directories and their contents recursively |
| `-v` | Explain each action as files are removed |
| `-?` | Display help and exit |

## Description

Deletes each specified file. `.` and `..` are never removed. Directories are
removed the same way `deldir` does, by clearing the directory attribute and then
deleting the entry. `--` marks the end of options.

## Examples

```
rm old.txt
rm -i *.bak
rm -rf build_tmp
```
