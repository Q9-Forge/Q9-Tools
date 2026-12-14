# display

Writes raw bytes specified as hexadecimal values to standard output.

## Usage

```text
display <hex> [<hex> ...]
```

## Options

| Option | Description |
| --- | --- |
| *(none)* | This command takes no options |

## Description

`display` parses one or more whitespace-separated hexadecimal byte tokens (1 or 2 hex digits each, with an optional leading `$` prefix, up to 256 bytes total) and writes the resulting raw bytes to standard output via `I$Write`.

Unlike `echo`, `display` preserves all binary byte values—including `NUL` (`00`) and carriage return (`0D`)—and adds no trailing line ending, making it suitable for sending terminal control or escape sequences.

## Examples

```text
display 1b 5b 32 4a
display $0d $0a
display 48 65 6c 6c 6f 0d
```
