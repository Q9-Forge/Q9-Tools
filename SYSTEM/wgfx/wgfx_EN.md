# wgfx

Display a mixed text and graphics demonstration across windows `/w1` through `/w4`.

## Usage

```text
wgfx
```

## Options

| Option | Description |
|--------|-------------|
| `(none)` | This command takes no options or arguments. |

## Description

`wgfx` opens `/w1`, `/w2`, `/w3`, and `/w4` and sends raw SCF display and graphics escape sequences to demonstrate mixed window modes:

- `/w1`: Text overview of the graphics windows.
- `/w2`: 16-color `G1` mode (320 × 200) showing a sunset coast scene with a lighthouse.
- `/w3`: 256-color `G2` mode (320 × 200) showing a Mandelbrot fractal.
- `/w4`: Text summary of window navigation shortcuts (and `wreset` in `/w1` to clear all four windows).

## Examples

```text
wgfx
```
