# Qprocs

Q9 `procs` command for displaying the active process table.
The generated output file is `Qprocs`; the module header name is `procs`.

The implementation uses `F$GPrDBT` and `F$GPrDsc` to copy process descriptors
into the user address space. Kernel pointers in a copied descriptor are
displayed as addresses without direct user-space dereferencing.

## ARM64 OS-9 display

The ARM64 adapter follows Microware's [Utilities Reference, procs,
pp. 273–277](https://manualzz.com/doc/o/1f59qh/microware-utilities-reference-manual-chapter-1--utilities).

- `procs`: Id, PId, Grp.Usr, Prior, MemSiz, Sig, S, CPU Time, Age, Module & I/O.
- `procs -a`: Id, PId, Aging, F$calls, I$calls, Last, Read, Written, Module & I/O.
- `procs -b`: both tables, using the same copied descriptors.
- `procs -e`: all processes (the current system exposes a single process set).
- `procs -x`: Q9's extended user/system tick and preemption counters.
- PID arguments filter every selected table; options can be combined.

Status characters are `*` running, `a` ready, `w` waiting (including console
input), `s` sleeping and `z` exited/uncollected. Sig is zero for a live
process and its exit status for an uncollected process. CPU time comes from
actual user and system accounting; age uses the physical counter elapsed
since process creation. Memory is the complete private allocation, shown in
KiB with a `k` suffix. F$calls excludes I/O calls; byte counts include only
successful transfers. Last displays the service corresponding to the most
recent SVC, or `-` before any service.

Ownership, priority and aging are displayed as `-` because Q9 currently has
no user-identity or priority scheduler interface. I/O pathlists are omitted:
console services still bypass IOMan/path descriptors. No values or paths are
invented to fill these columns. `-x` is Q9 accounting output, not a claim to
implement Microware's full extended descriptor. Other targets retain their
existing displays.
