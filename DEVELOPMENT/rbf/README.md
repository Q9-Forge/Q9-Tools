# rbf

German version: [README_de.md](README_de.md)

Command-line tool for raw RBF file system images. Python 3 is required; no other packages are needed.

The examples run from `Q9-Tools/DEVELOPMENT/rbf`. `./rbf -?` gives an overview, `./rbf create -?` the options of one command.

```sh
# empty OS-9/68k image
./rbf create disk68.img --format os9-68k --size 10M --label DATA

# OS-9000/x86 image with the content of a directory
./rbf create diskx86.img --format os9000-x86 --size 10M --tree ./files

# a file at a fixed place (e.g. a boot file the loader reads in one piece)
./rbf create flash.img --format os9-68k --sector-size 512 --size 8064K --tree ./dd --place Q9Boot=128

./rbf list diskx86.img
./rbf extract diskx86.img ./output
./rbf check diskx86.img          # consistency; --fix frees lost blocks
python3 test_rbf.py
```

`--size` takes bytes or the binary suffixes `K`, `M`, `G`. The image must be new. `--sector-size` selects 256, 512, 1024, 2048 or 4096 bytes when creating; the default is 256 for OS-9/68k and 512 for OS-9000/x86. The block size must match the driver. When reading, it comes from the identification sector; old 68k images without it use 256. `--sector-size` overrides it when reading. `--offset` gives the start of the file system inside a container file in bytes.

The tool writes classic OS-9/68k RBF file systems and little-endian OS-9000/x86 RBF file systems. The OS-9000 layout follows the OS-9 Technical I/O Manual and the initialisation of the RAM disk driver. Boot sectors, partition tables and bootable systems are not written. Imported names must be ASCII and at most 28 (68k) or 43 (OS-9000) characters; symbolic links and special files are refused. Content is copied byte by byte; owner, permissions and time stamps are not transferred. Extraction creates a new destination directory. RBF hard links and directory cycles are refused when reading. OS-9000 symbolic links are written out as ordinary files with their stored content.

`--place PATH=LSN` (`os9-68k` only, may be repeated) stores the data of a file of `--tree` contiguously from the given LSN; the area is reserved before the rest of the content. The ESP32 port needs this: its loader reads `Q9Boot` from LSN 128 in one piece.

`--boot PATH` (`os9-68k` only) enters a file of `--tree` as the boot file in LSN 0, as `os9gen -e` does: `DD_BT` (offset `$15`, 3 bytes) is the LSN of its file descriptor and `DD_BSZ` (`$18`, 2 bytes) is 0. A loader reads the descriptor and follows its segment list, so the file may have any size and need not be contiguous. The CB030 boot ROM (Q9-Boot) loads its module chain this way.

`check` walks the directory tree and compares the blocks it uses (descriptors, OS-9000 continuation descriptors, segments, bitmap, identification block) with the allocation bitmap. It reports blocks used twice or outside the volume, used blocks that are free in the bitmap, descriptor parity and chain links, `.`/`..`, sizes beyond the allocated blocks and, for OS-9000, link counts (the root counts one link more than entries point to it, as in the RAM disk driver). Blocks marked in the bitmap that nothing uses are reported as lost; `--fix` frees them, but only when nothing else is wrong. Exit status 0 means consistent. Classic volumes are checked per cluster and without link counts.

`qmake -P ACA` (or `ACI`, `ICI`, `LGL`, `RGR`, `HGH`) installs `rbf` into `DEVTOOLS/<host>/BIN`; the image scripts of `Q9-OS/tools/image` find it there or through `Q9_RBF`.

The images were checked by round trips and independent readers. A mount and write test under real OS-9000 is still open. Test with the driver and hardware in question before productive use.
