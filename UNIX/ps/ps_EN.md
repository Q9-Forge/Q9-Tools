# ps

Report a snapshot of current processes.

## Usage

```
ps [-aAefl] [-p pid,...] [-t tty,...] [-u user,...] [--no-headers]
ps [aux]
```

## Options

| Option | Description |
| --- | --- |
| `-A`, `-e` | Select all processes |
| `-a` | Select all processes associated with a terminal |
| `-f` | Full format (`UID PID PPID C STIME TTY TIME CMD`) |
| `-l` | Long format (`S UID PID PPID PRI SZ TTY TIME CMD`) |
| `-p list` | Select processes by process ID |
| `-t list` | Select processes by terminal |
| `-u list` | Select processes by user name or `group.user` |
| `--no-headers` | Omit the header line |
| `a` | BSD style: all processes with a terminal |
| `u` | BSD style: user-oriented output format |
| `x` | BSD style: include processes without a terminal |
| `-?` | Display help and exit |

## Description

Displays active Q9 processes. By default only processes owned by the caller on
the same terminal are shown. `SZ` and `MEM` report process memory in KiB, `C` is
always `0`, and `CMD` shows the primary module name (Q9 does not keep command
arguments in the process descriptor).

## Examples

```
ps
ps -ef
ps aux
```
