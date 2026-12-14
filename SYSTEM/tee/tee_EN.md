# tee

Duplicate standard input to standard output and one or more files.

## Usage

```text
tee {<path>}
```

## Options

| Option | Description |
|--------|-------------|
| `-?` | Display the command syntax and options. |

## Description

`tee` reads from standard input until end-of-file and writes every byte both to standard output and to each specified `<path>` (up to 16 output files). At least one output file path must be provided.

## Examples

```text
dir | tee dirlist.txt
echo "log entry" | tee log1.txt log2.txt
```
