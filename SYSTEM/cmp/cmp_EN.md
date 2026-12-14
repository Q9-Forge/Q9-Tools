# cmp

Compare two files byte by byte.

## Usage

```text
cmp [<opts>] <path1> <path2> [<opts>]
```

## Options

| Option | Description |
| --- | --- |
| `-t` | Print only compared and differing byte counts (in hexadecimal) |
| `-s` | Quiet mode; stop at the first difference and report via exit status only |
| `-b[=]<size>` | I/O buffer size in KB (`1`–`64`, default: `4`) |
| `-?` | Show usage summary |

## Description

`cmp` compares `<path1>` and `<path2>` byte by byte. If the files differ in content or length, it reports `files differ` along with the hexadecimal counts of differing and compared bytes, unless suppressed by `-t` or `-s`.

Exit status is `0` when the files match and `1` when they differ or an error occurs.

## Examples

```text
cmp kernel.old kernel.new
cmp -t image1.bin image2.bin
cmp -s -b=16 copy.bin orig.bin
```
