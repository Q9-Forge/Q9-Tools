# tree

List directory contents as a tree.

## Usage

```
tree [-adfhirst] [-L level] [--noreport] [directory ...]
```

## Options

| Option | Description |
| --- | --- |
| `-a` | List all files, including names starting with `.` |
| `-d` | List directories only |
| `-f` | Print the full path prefix for each entry |
| `-h` | Print human-readable file sizes (implies `-s`) |
| `-i` | Omit indentation lines |
| `-L level` | Descend at most `level` directories deep |
| `-r` | Sort entries in reverse alphabetical order |
| `-s` | Print the size of each file in bytes |
| `-t` | Sort entries by last modification time |
| `--noreport` | Omit the directory and file count summary at the end |
| `-?` | Display help and exit |

## Description

Recursively displays directory hierarchies using ASCII tree lines (default:
current directory). By default, a summary line showing the total number of
directories and files is printed at the end.

## Examples

```
tree
tree -L 2 -d /dd
tree -ah --noreport /dd/SRC
```
