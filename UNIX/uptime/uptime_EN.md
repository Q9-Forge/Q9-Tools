# uptime

Tell how long the system has been running.

## Usage

```
uptime [-ps]
```

## Options

| Option | Description |
| --- | --- |
| `-p` | Show uptime in a human-readable pretty format |
| `-s` | Print system boot timestamp as `yyyy-mm-dd HH:MM:SS` |
| `-?` | Display help and exit |

## Description

Prints the current time, elapsed uptime, active user count, and running process
count. Because Q9 keeps no load average, the number of processes is shown
instead. System boot time is taken from the start time of the oldest process.

## Examples

```
uptime
uptime -p
uptime -s
```
