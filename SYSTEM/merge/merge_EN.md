# merge

Concatenate binary files directly to standard output.

## Usage

```
merge <file> [<file>...]
```

## Options

| Option | Description |
| --- | --- |
| *(none)* | This command takes no options; all arguments are treated as input file paths. |

## Description

`merge` opens each specified file in order and writes its raw bytes directly to standard output without line editing or terminator translation. At least one input file must be given; if any file cannot be opened or read, `merge` stops and returns a non-zero error code.

## Examples

```
merge part1.bin part2.bin >combined.bin
merge header.dat payload.dat footer.dat >image.bin
```
