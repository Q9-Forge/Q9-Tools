# fat

German version: [README_de.md](README_de.md)

Command-line tool for FAT32 SD card images: an MBR with one FAT32 partition, as the Raspberry Pi firmware and the Q9 SD boot (Pi 400) read it. Python 3 is required; no other packages are needed. It replaces `mformat`/`mcopy` for building the Pi 400 SD card, so no Homebrew package is needed.

The examples run from `Q9-Tools/DEVELOPMENT/fat`. `./fat -?` gives an overview, `./fat create -?` the options of one command.

```sh
# SD card for the Pi 400 emulator with the content of a directory
./fat create sd.img --size 4G --label Q9PI400 --tree ./sd

./fat list sd.img
./fat extract sd.img ./output
python3 test_fat.py
```

`--size` takes bytes or the binary suffixes `K`, `M`, `G`. The image must be new and is written sparse. Partition 1 starts at sector 2048 (1 MiB) and fills the image; the cluster size follows the Microsoft FAT32 table, and at least 65525 clusters (about 33 MiB) are needed.

Q9 accepts only SDHC/SDXC cards. QEMU reports a card of 2 GiB or less as SDSC and needs a power-of-two size, so the Pi 400 emulator needs for example `4G`; `create` notes other sizes.

Names that are valid 8.3 names in one case per part become short names (lower case through the NT case flags), all others long names with a `NAME~N` alias. Files and directories are stored contiguously. Symbolic links, special files and names that differ only in case are refused. `test_fat.py` checks a round trip through `create`/`extract`, the on-disk layout and, if installed, the result with mtools.

`qmake` in this directory installs `fat` into `DEVTOOLS/<host>/BIN` of the SDK, like `rbf`.
