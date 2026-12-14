# mkdatmod

Package a file into a Q9 data module or unpack a data module back to raw data.

## Usage

```
mkdatmod [<opts>] <in-file> <out-file>
```

## Options

| Option | Description |
| --- | --- |
| `-n[=]<name>` | Set the module name stored in the header (default: base name of `<in-file>`). |
| `-r` | Unpack mode: strip the data module header, padding, and CRC to restore the original payload. |
| `-b[=]<size>[k\|K]` | Copy buffer size (accepted for compatibility and ignored). |
| `-to[=]<name>` | Target operating system: `osk`, `OSK`, or `os9`. |
| `-tp[=]<name>` | Target processor: 68k family only (e.g., `68k`, `68000`, `020`, `030`, `040`, `060`, `070`, `cpu32`). |
| `-?` | Display the usage summary and exit. |

## Description

`mkdatmod` wraps `<in-file>` in a Q9/68k data module written to `<out-file>`, computing the module header parity, 16-byte aligned module name, data size and signature prefix, 16-byte alignment padding, and trailing 24-bit module CRC. With `-r`, it validates the data module header and extracts the original payload bytes back into `<out-file>`.

## Examples

```
mkdatmod config.bin config.mod
mkdatmod -n=fontdata -to=osk -tp=68k font.raw font.mod
mkdatmod -r config.mod config.bin
```
