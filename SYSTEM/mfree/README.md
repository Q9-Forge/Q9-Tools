# Qmfree

Q9 `mfree` command for displaying system memory allocation and free blocks.
The generated output file is `Qmfree`; the module header name is `mfree`.

The summary and extended map use the local `q9_gblkmp.a` wrapper around
`F$GBlkMp`. The wrapper copies fragment address/size pairs and returns the
minimum allocation size, fragment count, total RAM, and total free RAM.

## ARM64 OS-9 display

Following Microware's [Utilities Reference, mfree,
pp. 221–222](https://manualzz.com/doc/o/1f59qh/microware-utilities-reference-manual-chapter-1--utilities):

- `mfree` prints the current free RAM in K-bytes.
- `mfree -s` adds minimum allocation size, segment count and startup RAM.
- `mfree -e` shows that summary and the free memory map, with segment
  addresses, exact hexadecimal byte sizes and K-byte sizes.

K-bytes means 1024 bytes and values are rounded to two decimal places.
Addresses are padded to 16 hexadecimal digits on ARM64. Counts and sizes
come from the kernel arena, currently 1 MiB; they do not describe all of
QEMU's RAM. The segment count is the number of current free fragments.
There are no fabricated color or priority columns. Other target profiles
keep their existing displays.
