# df

Report file system disk space usage.

## Usage

```
df [-hkPT] [file ...]
```

## Options

| Option | Description |
| --- | --- |
| `-h` | Print sizes in human-readable units (`1K`, `234M`, `2G`) |
| `-k` | Print sizes in 1K blocks (default) |
| `-P` | Use POSIX output format |
| `-T` | Print the file system type |
| `-?` | Display help and exit |

## Description

Without arguments, `df` lists all attached RBF devices. When one or more files
are specified, it reports space for the device holding each file. Sizes are read
from sector 0 and the raw device allocation map. Different device names pointing
to the same medium (such as `/dd` and `/c0`) are listed separately.

## Examples

```
df
df -hT
df -P /dd/SYS
```
