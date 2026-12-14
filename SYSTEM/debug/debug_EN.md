# debug

Interactive ARM64 user-process debugger.

## Usage

```text
debug <program> [<arguments>...]
debug -?
```

## Options

| Option | Description |
| --- | --- |
| `-?` | Show usage and command summary |

## Description

`debug` launches `<program>` as a child process stopped before its first instruction and provides an interactive `debug>` prompt.

Interactive commands:

- `r [x0..x30|sp|pc [value]]` — display all registers, inspect one register, or modify a register
- `d [address [bytes]]` — dump readable target memory (default: `pc`, 64 bytes; max 256)
- `e address byte [...]` — edit private target memory (data, stack, or allocated blocks)
- `l [address [count]]` — list instruction words and decode common ARM64 instructions (default: `pc`, 8 instructions)
- `b [address]` — list or set hardware instruction breakpoints (up to 4, subject to CPU support)
- `c [address]` — clear one or all hardware breakpoints
- `t [count]` — single-step (default: 1, max 1000)
- `g [address]` — continue execution, optionally setting `pc` first (waits up to ~1 second)
- `p` — pause a running or waiting target
- `w` — wait up to ~1 second for a breakpoint, step, fault, or exit
- `q` — terminate target process and quit
- `?` — show interactive command help

Numbers are hexadecimal with optional `$` or `0x` prefix. Addresses may use `pc`, `sp`, `entry`, `code`, `data`, `.`, or `xN`, with `+`/`-` offsets. Shared module text cannot be modified, and kernel debugging, symbols, watchpoints, and attach-to-PID are not supported.

## Examples

```text
debug version
debug> r
debug> l
debug> t
debug> g
debug> q
```
