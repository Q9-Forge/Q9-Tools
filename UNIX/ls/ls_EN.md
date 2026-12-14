# ls

List directory contents.

## Usage

```
ls [-1aACdfFhilnpRrsSt] [file ...]
```

## Options

| Option | Description |
| --- | --- |
| `-1` | List one entry per line |
| `-a` | Include entries whose names begin with `.` |
| `-A` | Like `-a`, but omit `.` and `..` |
| `-C` | List entries in columns (default) |
| `-d` | List directories themselves rather than their contents |
| `-f` | Do not sort; list in directory order (implies `-a`) |
| `-F` | Append indicator (`/` for directory, `*` for executable) |
| `-h` | With `-l` or `-s`, print sizes like `1K`, `234M`, `2G` |
| `-i` | Print the file descriptor sector (inode) of each file |
| `-l` | Use long listing format |
| `-n` | Like `-l`, but show owner as `group.user` |
| `-p` | Append `/` to directory names |
| `-r` | Reverse sort order |
| `-R` | List subdirectories recursively |
| `-s` | Print allocated size of each file in KiB |
| `-S` | Sort by file size, largest first |
| `-t` | Sort by modification time, newest first |
| `-?` | Display help and exit |

## Description

Lists information about files and directories (default: current directory). In
long format (`-l`), permissions read `rwxrwxrwx`, where user shows owner
permissions and other shows public permissions; on 68k, group mirrors owner
permissions. Owner names are looked up in `/dd/SYS/password` and groups are
displayed numerically.

## Examples

```
ls -la
ls -lhS /dd/CMDS
ls -R /dd/SRC
```
