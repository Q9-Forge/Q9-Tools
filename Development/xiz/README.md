# xiz

Lists, tests and unpacks help picture archives (`.xiz`). Such an archive sits
next to the help texts (`.hlp`) of a program and holds the pictures they refer
to (`|BITMAP:name.bmp|`), usually one folder per language (`DE/`, `EN/`).
xiz runs on the cross-build hosts (macOS, Linux, Windows) and on the Q9-System
(68k); it is written in C11 without external libraries.

German version: [README_de.md](README_de.md)

## Usage

```
xiz [<opts>] <archive.xiz>...
     -l        list the entries (default)
     -t        test: unpack every file in memory, check size and checksum
     -x        unpack all files, one subdirectory per archive folder
     -d=<dir>  unpack below <dir> instead of the current directory
     -o        replace existing files when unpacking
     -?        show the usage text
```

Example:

```
$ xiz -l editor.xiz
editor.xiz: version 1, 6 entries, 2001/12/04 21:29, "..."
    Size   Packed  Method   Date        Time   Attr      Name
       -        -  folder   -           -      00040000  DE/
   86710     5905  lzw      1998-10-14  17:47  00000606  DE/editor.bmp
...
$ xiz -x -d=pictures editor.xiz
```

Exit status: 0 all files fine, 1 a file could not be read, unpacked or written
or has a wrong checksum, 2 wrong call. Files with a wrong checksum are still
unpacked and reported. Names with path separators, `.` or `..` are not
unpacked.

## Archive format

All numbers are 32 bit little endian.

| Part      | Content |
|-----------|---------|
| header    | 64 bytes: version (1), number of entries, header size (64), directory size, 32 bytes creator text, 16 bytes date text `YYYY/MM/DD hh:mm` |
| directory | per entry: name ending in 0, then unpacked size, attributes, date (`year << 16 \| month << 8 \| day`), time (`hour << 8 \| minute`), kind (1 folder, 0 file), packed size |
| data      | the packed files one after the other, in directory order |

A folder record (attribute bit `0x40000`) has no data; the files after it
belong to that folder until the next folder record, files before the first
folder record to the root. Packing methods, recognised by the first bytes:

- **lzw** – format of the Unix tool `compress` (`1F 9D`). Older archives write
  0 into the flag byte; such data uses block mode, and xiz finds the largest
  code width by unpacking until the size matches the directory.
- **deflate** – gzip format (`1F 8B`) with CRC-32 and size at the end.
- **stored** – neither, packed size equal to unpacked size.

## Building

| Profile | Platform | Result |
|---------|----------|--------|
| ACA, ACI | macOS arm64, x86_64 | `$(HOST_OUTPUT_DIR)/xiz` |
| LGL | Linux | `$(HOST_OUTPUT_DIR)/xiz` |
| WCW | Windows | `$(HOST_OUTPUT_DIR)/xiz.exe` |
| AQQ, LQQ, WQQ | Q9/68k, built on macOS, Linux, Windows | module `$(TARGET_OUTPUT_DIR)/xiz` |
| QQQ | Q9/68k, built on the Q9 | module `$(TARGET_OUTPUT_DIR)/xiz` |

```sh
cd Development/xiz
qmake -P ACA all      # macOS
qmake -P ACA test     # tests/run_tests.sh with the built xiz
qmake -P AQQ all      # Q9/68k module
```

For Q9/68k, qcc takes one C file, so the build compiles `xiz.c` with `-c`,
assembles `xiz_q9.a` (binding for `Q$MakDir`, which the Q9 C library does not
offer) with `qr68k` and links both with `q9_start.r` and `qclib.l` (stack
32 KB). It needs a qcc that accepts `-I` (current Q9-QCC).

On the Q9-System the C library has no `errno`, so error messages there say
"file system error" instead of the exact reason; unpacked files may be read
and written by their owner.

## Tests

`tests/run_tests.sh [<xiz>]` builds archives from generated data (LZW with 16
bits and table clears, LZW with flag byte 0 and 13 bits, deflate with fixed,
dynamic and stored blocks, unpacked entries, folders) and checks listing,
testing, unpacking, overwrite protection, a wrong checksum, an unsafe name, a
cut archive and a wrong call. It needs `cc`, `python3` and `compress`.

Checked so far: ACA (all tests) and the AQQ module on the Q9 emulator (list,
test and unpack of LZW and deflate archives, folders created with `Q$MakDir`,
overwrite protection; the unpacked files are identical to those from the
host). ACI, LGL, WCW, LQQ, WQQ and QQQ are not tested yet.
