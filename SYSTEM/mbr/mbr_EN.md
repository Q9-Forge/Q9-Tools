# mbr

Inspect disk or image layouts and create matching device descriptors.

## Usage

```
mbr <device-or-image> [<pcf-templ>] [<rbf-templ>]
mbr -?
```

## Options

| Option | Description |
| --- | --- |
| `<device-or-image>` | Disk device or raw image file to examine. |
| `<pcf-templ>` | PCF device descriptor template used for FAT partitions found. |
| `<rbf-templ>` | RBF device descriptor template used for RBF partitions found (defaults to `<pcf-templ>` if omitted). |
| `-?` | Display the usage summary and exit. |

## Description

`mbr` reads logical sector 0 (LSN 0) of a disk or image file and detects an MBR partition table (with each partition's FAT BPB or RBF boot sector), a standalone FAT file system at LSN 0, or a standalone RBF file system at LSN 0 (such as `/dd@`, reporting sectors, allocation map, root directory, sector size where `0` means 256 bytes, and volume name). GPT disks are reported as unsupported. When descriptor templates are provided, `mbr` writes PCF descriptors for FAT partitions and RBF descriptors for RBF partitions (`d0`..`d3`). Exit status: `0` layout shown, `1` read error, `2` wrong arguments, `3` unknown layout, `4` GPT detected.

## Examples

```
mbr /dd@
mbr disk.img pcf_tmpl rbf_tmpl
```
