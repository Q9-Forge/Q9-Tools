# date

Display the current system date and time.

## Usage

```text
date [<opts>]
```

## Options

| Option | Description |
| --- | --- |
| `-m` | Display 24-hour time only (`HH:MM:SS`) |
| `-j` | Display Julian day number and seconds since midnight |
| `-?` | Show usage summary |

## Description

`date` queries the Q9 system clock and prints the current local date and time in human-readable form. With `-m`, only the 24-hour clock (`HH:MM:SS`) is shown. With `-j`, the Gregorian Julian day number and elapsed seconds since midnight are printed. `-m` and `-j` cannot be combined.

## Examples

```text
date
date -m
date -j
```
