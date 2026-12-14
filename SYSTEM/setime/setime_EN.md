# setime

Display or set the system date and time.

## Usage

```text
setime [<opt>] [yy mm dd hh mm ss]
```

## Options

| Option | Description |
|--------|-------------|
| `-d` | Suppress printing the time after setting it. |
| `-s` | Accepted for compatibility (battery-backed RTC update flag; no effect). |
| `-?` | Display the command syntax and options. |

## Description

When invoked without time arguments, `setime` prints the current system date and time in `yy/mm/dd hh:mm:ss` format.

When six numeric fields (`yy mm dd hh mm ss`) are supplied, `setime` updates the system clock via `_os_setime()` (two-digit years below `70` are interpreted as `20yy`) and prints the new time unless `-d` is given.

## Examples

```text
setime
setime 26 12 14 10 30 00
setime -d 26 12 14 10 30 00
```
