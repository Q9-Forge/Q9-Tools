# calendar

Print lines from a calendar file for today and tomorrow.

## Usage

```
calendar [-A num] [-B num] [-f file] [-t [[[cc]yy]mm]dd]
```

## Options

| Option | Description |
| --- | --- |
| `-A num` | Show today and the next `num` days (default `1`, on Friday `3`) |
| `-B num` | Also show the previous `num` days |
| `-f file` | Calendar file (default: `./calendar`, then `$HOME/calendar`) |
| `-t date` | Act as if today were `date` (`[[[cc]yy]mm]dd`) |
| `-?` | Display help and exit |

## Description

Reads a reminder file and prints every line whose leading date falls within the
selected window. By default it covers today and tomorrow, or today through Monday
when run on a Friday. Recognized date formats at the start of a line are
`Dec 8`, `December 8`, `8 Dec`, `12/8`, and `* 8` (every month).

## Examples

```
calendar
calendar -A 7 -f /dd/USR/notes/calendar
calendar -t 20261224
```
