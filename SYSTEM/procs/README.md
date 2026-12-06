# Qprocs

German version: [README_de.md](README_de.md)

Q9 `procs` command for displaying the active process table.
The generated output file is `Qprocs`; the module header name is `procs`.

```
procs [<opts>] [<pids>]
  -a    alternate table
  -b    regular and alternate table
  -e    include the system process (Q9/68k); all processes (ARM64)
  -x    extended tick and preemption counters (ARM64 only)
  -?    usage text
```

Process IDs on the command line filter every table; options can be combined.

## Q9/68k

Every process descriptor is copied with `Q$GPrDsc`; the name of the primary
module is copied from system memory with `Q$CpyMem` (`procs_cpymem.a`, the
same wrapper as in `qid`). Tick rate, today's day number and the second of
the day come from the system globals.

- `procs`: Id, PId, Grp.Usr, Prior, DatSiz, Sig, S, CPU Time, Age, Module.
- `procs -a`: Id, PId, Aging, `F$calls`, `I$calls`, Read, Written, Module.

The columns match the reference system with these differences:

- `DatSiz` is the size of the data area of the process. The reference column
  MemSiz also counts further memory of the process, which the descriptor does
  not hold in one place; no value is invented for it.
- The I/O paths behind the module name and the column Last (`-a`, name of the
  last system call) are not shown yet.

Build: `qmake -P AQQ all` in this directory.

## ARM64

The ARM64 adapter (`procs_arm64.h`) shows the same tables as far as the ARM64
kernel provides the data:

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
