# rbf

Create, list, extract, and check raw RBF file system images.

## Usage

```text
rbf create <image> --size <n> --format <fmt> [--sector-size <bytes>] [--label <name>] [--tree <dir>] [--place <path=lsn>]...
rbf list <image> [--sector-size <bytes>] [--offset <bytes>]
rbf extract <image> <destination> [--sector-size <bytes>] [--offset <bytes>]
rbf check <image> [--fix] [--sector-size <bytes>] [--offset <bytes>]
rbf -?
```

## Options

| Option | Description |
| --- | --- |
| `--size <n>` | Image size in bytes or with binary suffix `K`, `M`, or `G` (`create`, required) |
| `--format <fmt>` | File system format: `os9-68k` or `os9000-x86` (`create`, required) |
| `--sector-size <bytes>` | Sector size: `256`, `512`, `1024`, `2048`, or `4096` (default: `256` for `os9-68k`, `512` for `os9000-x86`) |
| `--label <name>` | Volume label (`create`, default: `RBF`) |
| `--tree <dir>` | Populate the image with files and directories from `<dir>` (`create`) |
| `--place <path=lsn>` | Store `<path>` from `--tree` contiguously starting at `<lsn>` (`create`, `os9-68k` only, repeatable) |
| `--offset <bytes>` | Byte offset of the file system inside a container file (`list`, `extract`, `check`, default: `0`) |
| `--fix` | Free lost bitmap blocks when no other consistency errors exist (`check`) |
| `-?`, `-h`, `--help` | Show usage summary |

## Description

`rbf` works with raw OS-9/68k and little-endian OS-9000/x86 RBF file system images. It requires Python 3 and does not write boot sectors or partition tables.

During `create`, `<image>` must not already exist. Imported names must be ASCII and at most 28 characters (`os9-68k`) or 43 characters (`os9000-x86`); symbolic links and special files are rejected, and file contents are copied byte for byte without host ownership, permissions, or timestamps. `--place` reserves contiguous sectors for a file before placing the rest of the tree.

When reading, `--sector-size` overrides the size stored in the identification sector (older 68k images without it default to 256 bytes). `extract` creates a new `<destination>` directory; RBF hard links and directory cycles are rejected. `check` verifies descriptors, segments, bitmap consistency, `.`/`..` entries, file sizes, and OS-9000 link counts, returning exit status `0` when consistent.

## Examples

```text
rbf create disk68.img --format os9-68k --size 10M --label DATA
rbf create diskx86.img --format os9000-x86 --size 10M --tree ./files
rbf create flash.img --format os9-68k --sector-size 512 --size 8064K --tree ./dd --place Q9Boot=128
rbf list diskx86.img
rbf extract diskx86.img ./output
rbf check diskx86.img --fix
```
