# Qprocs

German version: [README_de.md](README_de.md)

Q9 `procs` command for displaying the active process table.
The generated output file is `Qprocs`; the module header name is `procs`.

```
procs [<opts>] [<pids>]
  -a    alternate table
  -b    regular and alternate columns (two lines per process on Q9/68k)
  -e    processes of all owners (Q9/68k); all processes (ARM64)
  -x    extended tick and preemption counters (ARM64 only)
  -?    usage text
```

Process IDs on the command line select the processes shown; options can be combined.

## Q9/68k

The process list comes from the process descriptor block table (`Q$GPrDBT`),
every descriptor is copied with `Q$GPrDsc`. The wrappers in `procs_cpymem.a`
add the services the C library has no binding for: `Q$CpyMem` (module name,
memory block list), `IQ$SGetSt` with `QSS_DevNam` (device name of a system
path) and `Q$ID` (owner of the caller). Tick rate, today's day number and the
second of the day come from the system globals.

- `procs`: Id, PId, Grp.Usr, Prior, MemSiz, Sig, S, CPU Time, Age, Module & I/O.
- `procs -a`: Id, PId, Aging, `F$calls`, `I$calls`, Last, Read, Written, Module & I/O.
- `procs -b`: the regular line, then the alternate columns on an indented
  second line.

Output and messages are the same as those of the reference system:

- The listing starts at process 2; the system process (1) is shown only when
  its ID is given. Without `-e` only processes of the caller's group and user
  are shown, also when IDs are given; IDs are shown in ascending order.
- MemSiz is the sum of the memory block list of the process (or, without a
  list, of the block size table in the descriptor).
- Module & I/O: the module name, then the standard paths. Paths that share one
  system path are combined: `<>>>term` (input, output and error output on one
  path), `<dd >>>term`, `<>>term >dd` (output redirected to a file).
- Last is the name of the last system call (`???` for a code without a name,
  `<none>` while the process has made no call).
- CPU Time switches to `m:ss.hh` and `h:mm:ss.hh` from one minute and one
  hour on; Age (hours:minutes) is rounded to the minute, `???` for an unset
  start day.
- Unknown options and arguments print the usage text and an error message
  (exit status 1); an ID without a process prints only the header.

The usage text (`-?`) follows the style of the Q9 tools.

Build: `qmake -P AQQ all` in this directory.

## Shared Runtime

ARM64, Xtensa and x86 use the same process snapshot implementation. Kernels
reporting fewer fields show those values as unavailable:

- `procs`: Id, PId, Grp.Usr, Prior, MemSiz, Sig, S, CPU Time, Age, Module & I/O.
- `procs -a`: Id, PId, Aging, `F$calls`, `I$calls`, Last, Read, Written, Module & I/O.
- `procs -b`: both tables, using the same copied descriptors.
- `procs -e`: all processes (the current system exposes a single process set).
- `procs -x`: Q9's extended user/system tick and preemption counters.

Status characters are `*` running, `a` ready, `w` waiting (including console
input), `s` sleeping and `z` exited/uncollected. Sig is zero for a live
process and its exit status for an uncollected process. CPU time comes from
actual user and system accounting; age uses the physical counter elapsed
since process creation. Memory is the complete private allocation, shown in
KiB with a `k` suffix. `F$calls` excludes I/O calls; byte counts include only
successful transfers. Last displays the service corresponding to the most
recent SVC, or `-` before any service.

Ownership, priority and aging are displayed as `-` because Q9 currently has
no user-identity or priority scheduler interface. I/O pathlists are omitted:
console services still bypass IOMan/path descriptors. No values or paths are
invented to fill these columns. `-x` is Q9 accounting output, not a full
extended descriptor of the reference system.
