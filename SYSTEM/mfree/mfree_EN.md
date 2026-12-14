# mfree

Display free system RAM and the map of free memory segments.

## Usage

```
mfree [<opt>]
```

## Options

| Option | Description |
| --- | --- |
| `-s` | Show the memory totals summary (minimum allocation size, segment count, startup RAM, and free RAM). |
| `-e` | Show the summary and a detailed table of free memory segments (up to 128 fragments). |
| `-?` | Display the usage summary and exit. |

## Description

`mfree` queries the kernel memory block map (`F$GBlkMp`) and reports free system memory in the kernel arena. Without options, it prints the current free RAM (and total/minimum block sizes on 68k). With `-s`, it adds the minimum allocation size, free segment count, and startup RAM; with `-e`, it also prints each free segment's start address and size. Binary units use 1024-byte multiples rounded to two decimal places on native targets.

## Examples

```
mfree
mfree -s
mfree -e
```
