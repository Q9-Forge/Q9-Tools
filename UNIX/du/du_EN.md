# du

Summarize disk space usage of files and directories.

## Usage

```
du [-abchks] [-d N] [file ...]
```

## Options

| Option | Description |
| --- | --- |
| `-a` | Print counts for individual files as well as directories |
| `-b` | Report apparent sizes in bytes instead of rounded sectors |
| `-c` | Print a grand total at the end |
| `-d N` | Print directories only up to `N` levels below the argument |
| `-h` | Print sizes in human-readable units (`1K`, `234M`, `2G`) |
| `-k` | Print sizes in KiB (default) |
| `-s` | Display only a total for each argument |
| `-?` | Display help and exit |

## Description

Recursively totals the space occupied by each argument (default: current
directory). Unless `-b` is given, disk usage is calculated by rounding each file
length up to 256-byte sectors.

## Examples

```
du -sh /dd/USR
du -ah -d 1 .
du -bc *.c
```
