# procs

Display the table of active processes and their state.

## Usage

```
procs [<opts>] [<pids>]
```

## Options

| Option | Description |
| --- | --- |
| `-a` | Show the alternate table (`Aging`, `F$calls`, `I$calls`, `Last`, `Read`, `Written`, `Module & I/O`). |
| `-b` | Show both regular and alternate tables (two lines per process on 68k). |
| `-e` | Include processes of all owners (on 68k; all processes on native targets). |
| `-x` | Show extended user/system tick and preemption counters (native runtime only). |
| `-?` | Display the usage summary and exit. |

## Description

`procs` lists active processes with `Id`, `PId`, `Grp.Usr`, `Prior`, `MemSiz`, `Sig`, `S` (state: `*` running, `a` ready, `w` waiting, `s` sleeping, `z` exited/uncollected), `CPU Time`, `Age`, and `Module & I/O`. Options may be combined (such as `-ae`) and optional numeric `<pids>` filter the output to specific processes. On 68k, listings start at process 2 unless process 1 is explicitly requested, and `-e` is required to include other owners' processes; on shared native runtimes (ARM64, Xtensa, x86), unavailable scheduler fields appear as `-`.

## Examples

```
procs
procs -ae
procs -b 2 5
procs -x
```
