# events

Displays the system event table or deletes a named event.

## Usage

```text
events [<opts>]
```

## Options

| Option | Description |
| --- | --- |
| `-h` | Display event values in hexadecimal |
| `-k[=]<name>` | Delete the named event |
| `-?` | Show usage help |

## Description

Without `-k`, `events` scans the Q9 system event table entry by entry via `_os9_ev_info` and prints a table containing `event ID` (event number in the upper 16 bits and table index in the lower 16 bits, in hexadecimal), `name`, `value`, `W-inc` (signed wait increment), `S-inc` (signed signal increment), and `links` (use count).

Passing `-h` formats the `value` column in hexadecimal instead of decimal. Passing `-k <name>` or `-k=<name>` removes the named event using `_os_ev_delete`.

## Examples

```text
events
events -h
events -k=my_event
events -k my_event
```
