# format

Create an empty RBF file system on a disk volume.

## Usage

```text
format <device> [<opts>]
```

## Options

| Option | Description |
|--------|-------------|
| `-l=<name>` | Volume name (default `Q9`), printable ASCII, at most 32 (OS-9000: 31) characters. |
| `-t=classic` | Classic OS-9 RBF with 512-byte sectors (default). |
| `-t=os9000` | OS-9000 RBF (little-endian, 512-byte blocks). |
| `-c=<n>` | Sectors per cluster (classic only). The default is the smallest size whose bitmap fits. |
| `-r` | Ready: format without asking. |
| `-?` | Display the command syntax and options. |

## Description

`format` writes the identification sector, the allocation bitmap and an empty root directory through the raw path `<device>@` of the volume. **All data on the device is lost.** Without `-r` it shows the size and asks for confirmation.

Classic volumes address at most 16,777,215 sectors (8 GiB); a larger partition is formatted up to that limit. OS-9000 volumes use the whole partition.

On the Pi 400, `/r0` is partition 2 of the SD card. A release image built with `--rbf-size` contains this partition unformatted. Writes to a FAT partition are refused.

## Examples

```text
format /r0
format /r0 -l=DATA -r
format /r0 -t=os9000 -r
dir /r0
```

## See also

`dir`, `makdir`, `copy`, `mbr`
