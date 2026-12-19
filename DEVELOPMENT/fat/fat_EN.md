# fat

Create, list, and extract FAT32 SD card images.

## Usage

```text
fat create <image> --size <n> [--label <name>] [--tree <dir>]
fat list <image>
fat extract <image> <destination>
fat -?
```

## Options

| Option | Description |
| --- | --- |
| `--size <n>` | Image size in bytes or with binary suffix `K`, `M`, or `G` (`create`, required) |
| `--label <name>` | Volume label, at most 11 characters (`create`, default: `Q9`) |
| `--tree <dir>` | Populate the image with files and directories from `<dir>` (`create`) |
| `-?`, `-h`, `--help` | Show usage summary |

## Description

`fat` writes an SD card image as the Raspberry Pi firmware and the Q9 SD boot read it: an MBR with one FAT32 partition (type `0x0C`) from sector 2048 to the end of the image, two FATs, FSInfo and a backup boot sector. The cluster size follows the Microsoft FAT32 table; the volume needs at least 65525 clusters (about 33 MiB). It requires Python 3 and no other packages.

During `create`, `<image>` must not already exist; it is written sparse. Names that are valid 8.3 names in one case per part are stored as short names (lower case through the NT case flags); all others get long name entries and a `NAME~N` alias. Files and directories are stored contiguously; symbolic links, special files and names that differ only in case are rejected. Time stamps come from the host files.

Q9 accepts only SDHC/SDXC cards, and QEMU reports a card of 2 GiB or less as SDSC; QEMU also needs a power-of-two size. For the Pi 400 emulator use a size such as `4G`; `create` notes other sizes.

`list` and `extract` read partition 1 of an image; `extract` creates a new `<destination>` directory.

## Examples

```text
fat create sd.img --size 4G --label Q9PI400 --tree ./sd
fat list sd.img
fat extract sd.img ./output
```
