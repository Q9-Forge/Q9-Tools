# Qmbr

German version: [README_de.md](README_de.md)

Shows the layout of a disk or image and creates matching device descriptors.
The delivered file is `Qmbr`; the module header is `mbr`.

```
mbr <device-or-image> [<pcf-templ>] [<rbf-templ>]
mbr -?
```

`mbr` reads LSN 0 and recognizes:

- an MBR partition table: every partition with its boot sector (FAT BPB);
- a FAT file system at LSN 0 (no MBR);
- an RBF file system at LSN 0 (no MBR), for example the raw system disk
  `/dd@`: sectors, allocation map, root directory, sector size, volume name.
  Hard disks have large values for the sectors per track; a sector size of 0
  in LSN 0 means 256 bytes.

GPT disks are reported but not supported. With a descriptor template, `mbr`
writes a PCF descriptor for every FAT partition and an RBF descriptor for
every RBF partition (`d0`..`d3`; without `<rbf-templ>` the PCF template is used
for both). Exit status: 0 layout shown, 1 device not readable, 2 wrong command
line, 3 no known layout, 4 GPT.

Build: `qmake -P AQQ all` in this directory.
