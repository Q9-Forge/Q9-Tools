# binex

Convert a binary file into Motorola S-records.

## Usage

```text
binex [<opts>] <inpath> [<outpath>]
```

## Options

| Option | Description |
| --- | --- |
| `-a[=]<hex>` | Starting load address in hexadecimal (default: `0`) |
| `-s[=]<n>` | S-record data type: `1` (`S1`/`S9`), `2` (`S2`/`S8`), or `3` (`S3`/`S7`) (default: `1`) |
| `-r` | Overwrite an existing output file |
| `-?` | Show usage summary |

## Description

`binex` encodes `<inpath>` as Motorola S-records with up to 16 data bytes per record and appends the matching termination record (`S9` for `S1`, `S8` for `S2`, or `S7` for `S3`).

If `<outpath>` is omitted or set to `stdout`, records are written to standard output. Existing output files are not overwritten unless `-r` is specified.

## Examples

```text
binex kernel.bin kernel.s19
binex -a=1000 -s=2 rom.bin rom.s28
binex -r -a 400000 boot.bin boot.s37
```
