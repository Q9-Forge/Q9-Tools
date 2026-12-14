# window

Inspect, select, arrange, and configure Q9 terminal and graphics windows.

## Usage

```text
window [/w1..24] [select|size|title <name>|mouse|text|g1|g2|cascade|mosaic|grid|horizontal|vertical|dev|128|80|40|<x> <y> <w> <h>]
```

## Options

| Option | Description |
|--------|-------------|
| `/w1..24` | Target window device (defaults to standard output, path `1`). |
| `select` | Select and activate the target window (default if no subcommand is given). |
| `size` | Print the current window size in columns and rows (`<cols> x <rows>`). |
| `title <name>` | Set the window title (up to 12 characters). |
| `mouse` | Query and print mouse coordinates, button state, wheel delta, and active window. |
| `text` / `g1` / `g2` | Switch the window display mode to text, 16-color `G1`, or 256-color `G2`. |
| `cascade` / `mosaic` / `grid` / `horizontal` / `vertical` / `dev` | Apply the corresponding multi-window layout preset. |
| `128` / `80` / `40` | Switch the text column width preset. |
| `<x> <y> <w> <h>` | Set window position and dimensions (`w >= 4`, `h >= 3`, `x + w <= 128`, `y + h <= 48`). |

## Description

`window` queries or controls a Q9 window path via device status calls and SCF escape sequences. If `/w1` through `/w24` is specified as the first argument, that window is opened and targeted; otherwise, the command operates on the current output path.

## Examples

```text
window /w2 select
window size
window /w1 title MainShell
window /w2 g1
window /w3 10 4 60 20
window cascade
```
