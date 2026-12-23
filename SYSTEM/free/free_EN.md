# free

Displays free space and capacity. On Q9, run `free` for /dd or
`free /dd` to name the volume explicitly. When the file manager needs
to scan the allocation table, a notice goes to standard error before
the scan starts. Cached results print immediately without the notice.

## Usage

```text
free [<opts>] {<device>}
```

## Options

| Option | Description |
| --- | --- |
| `-b[=]<size>` | Read buffer size in KiB for scanning the allocation map (default `4`) |
| `-s` | Accepted for compatibility (no effect) |
| `-?` | Show usage help |

## Description

`free` inspects one or more RBF devices. When the raw device (`<device>@`) can be opened, it reads sector 0 and scans the allocation bitmap to report the volume name, creation date, total capacity (in sectors, sector size, and cluster size), free sectors, largest contiguous free block, and percentage of free space.

If the raw device cannot be opened, `free` falls back to querying the file manager free-space status (`_os9_gs_free`) and prints the number of free sectors.

## Examples

```text
free /h0
free -b=16 /dd /h0
```
