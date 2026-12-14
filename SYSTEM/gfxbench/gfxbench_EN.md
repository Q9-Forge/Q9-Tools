# gfxbench

Benchmarks Q9 window text, graphics, and focus-switching throughput.

## Usage

```text
gfxbench [stack]
```

## Options

| Option | Description |
| --- | --- |
| `stack` | Benchmark window focus switching across `/w1` through `/w4` |
| *(none)* | Run the `/w1` text and graphics throughput benchmarks |

## Description

`gfxbench` measures completed synchronous `I$Write` operations against the window subsystem using the kernel tick counter (100 ticks/s).

Without arguments, it requires `/w1` to be selected at 80x24 (`w80`) and times six workloads in sequence: text character drawing, line scrolling, 128x64 rectangle fills in G2 320x200 mode, full-frame 320x200 strip transfers, 128x64 screen-to-screen copies, and 32x32 sprite drawing, restoring text mode afterward. With `stack`, it verifies the `wstack` layout on `/w1`–`/w4` and benchmarks window focus switching rates.

## Examples

```text
gfxbench
gfxbench stack
```
