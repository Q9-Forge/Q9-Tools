# unlink

Decrement link counts and release resident modules from memory.

## Usage

```text
unlink [<opts>] {<modnames> [<opts>]}
```

## Options

| Option | Description |
|--------|-------------|
| `-f` | Force module removal (not supported on ARM64). |
| `-z` | Read module names from standard input, one per line. |
| `-z=<path>` | Read module names from `<path>`, one per line. |
| `-?` | Display the command syntax and options. |

## Description

`unlink` releases a retained reference for each named module in memory. On Q9-OS targets, it links the module and calls `_os_unlink()`. On ARM64, it invokes the native name-based unload adapter to release one retained reference per name without adding a temporary link, and `-f` is rejected. Running processes retain their own module links.

## Examples

```text
unlink mymod
unlink mod1 mod2
unlink -z=modules.txt
```
