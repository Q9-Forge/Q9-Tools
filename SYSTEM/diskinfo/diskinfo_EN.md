# diskinfo

Reports raw disk geometry, MBR partition entries, and validated GPT partition extents.

## Usage

```text
diskinfo
```

## Options

| Option | Description |
| --- | --- |
| *(none)* | This command takes no options |

## Description

`diskinfo` probes raw block devices `/hd0` through `/hd5` without mounting any volumes. For each detected drive, it queries media parameters and prints the device model, total sector count, and sector size in bytes.

If sector 0 carries an MBR boot signature, `diskinfo` prints each non-empty MBR partition entry with its partition type, start LBA, and sector count. When a protective MBR (`0xEE`) is present, it validates both the primary and backup GPT headers and partition table CRC-32 checksums, outputs the usable LBA range, and lists every populated GPT partition with type, LBA range, name, size in MiB, and EFI or ext/ext4 filesystem details when recognized.

## Examples

```text
diskinfo
```
