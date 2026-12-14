# xiz

List, test, and unpack help picture archives (`.xiz`).

## Usage

```text
xiz [<opts>] <archive.xiz>...
```

## Options

| Option | Description |
| --- | --- |
| `-l` | List archive entries (default) |
| `-t` | Test archive: unpack every file in memory and verify size and checksum |
| `-x` | Extract all files, creating a subdirectory for each archive folder |
| `-d=<dir>` | Extract beneath `<dir>` instead of the current directory |
| `-o` | Overwrite existing files when extracting |
| `-?` | Show usage summary |

## Description

`xiz` inspects, verifies, and extracts `.xiz` help picture archives containing images referenced by `.hlp` files (typically organized by language folders such as `DE/` and `EN/`). It supports `lzw` (Unix `compress` format), `deflate` (`gzip` format with CRC-32), and uncompressed `stored` entries.

During extraction, existing files are preserved unless `-o` is specified. Unsafe member names containing path separators, `.`, or `..` are skipped. Files with checksum mismatches are still extracted and reported.

Exit status is `0` if all files succeeded, `1` if any file failed to read, unpack, verify, or write, and `2` on invalid command-line usage.

## Examples

```text
xiz -l editor.xiz
xiz -t editor.xiz
xiz -x -d=pictures editor.xiz
```
