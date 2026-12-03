# Q9-Tools SYSTEM – status

German version: [STATUS_de.md](STATUS_de.md)

Overview: [../STATUS.md](../STATUS.md)

As of 2026-12-03. 68k: built with profile `AQQ` against the C library of Q9-QCC `main` (fe519a0) with the fix of Q9-QCC PR #43, checked in the Q9-Flux emulator (68030).

## Legend

| Mark | Meaning |
|---|---|
| 🟢 | builds, starts, a typical call gives the expected result |
| 🟡 | builds and starts, but limited (function incomplete, output wrong, or only the start checked) |
| 🔴 | does not build, or the core function fails |
| ⚪ | no Q9 target (host-only tool) |
| ✗ | not available yet for this architecture |

No Q9/x86 tool is available yet: the SDK has no x86 headers and no x86 C library; so far only test builds of the objects exist (docs/X86_PORTING_STATUS.md).

ARM64 (🟡): built by the ARM64 build of Q9-OS with the small runtime of ports/arm64, not checked here.

The causes 1 to 6 named in the notes are explained in [../STATUS.md](../STATUS.md#common-causes).

## Tools

| Tool | 68k | x86 | ARM64 | Cause / note |
|---|:-:|:-:|:-:|---|
| attr | 🟢 | ✗ | ✗ |  |
| binex | 🟢 | ✗ | ✗ | S-records checked |
| break | 🟡 | ✗ | ✗ | only the start checked (calls the system debugger) |
| build | 🟡 | ✗ | ✗ | creates the file, but with LF instead of CR as line end (cause 5) |
| chown | 🟢 | ✗ | ✗ |  |
| cmp | 🟢 | ✗ | ✗ |  |
| copy | 🟢 | ✗ | ✗ |  |
| count | 🟢 | ✗ | ✗ |  |
| date | 🟢 | ✗ | 🟡 |  |
| dcheck | 🟡 | ✗ | ✗ | read-only, no repair; works with `/dd@`, error 214 with `/dd` |
| deiniz | 🟢 | ✗ | ✗ |  |
| del | 🟢 | ✗ | 🟡 | `-z` with names from standard input checked |
| deldir | 🔴 | ✗ | 🟡 | an empty directory just created: "unable to remove directory" – error 214 |
| devs | 🟡 | ✗ | ✗ | no driver or descriptor names (cause 4) |
| dir | 🟢 | ✗ | 🟡 | `dir`, `dir -e` |
| dump | 🟢 | ✗ | 🟡 |  |
| echo | 🟢 | ✗ | 🟡 | redirection and pipe checked (needs cause 1 fixed) |
| events | 🔴 | ✗ | ✗ | not implemented: "requires the Q9 event-table query service" |
| fixmod | 🟢 | ✗ | ✗ | `-u` checked |
| free | 🔴 | ✗ | ✗ | error 208: the file manager does not know status code $43 (free space) |
| grep | 🟢 | ✗ | ✗ | in a file the line end is LF instead of CR (cause 5) |
| help | 🟢 | ✗ | ✗ | prints a help file (needs cause 1 fixed) |
| hostname | 🔴 | ✗ | ✗ | does not build: `sethostname` missing (would write into the data module `inetdb`, or later to `/etc`) |
| ident | 🟢 | ✗ | 🟡 | its format text still prints a foreign system name (naming rule) |
| iniz | 🟢 | ✗ | ✗ |  |
| link | 🟢 | ✗ | 🟡 |  |
| list | 🟢 | ✗ | ✗ | also into a redirection (needs cause 1 fixed) |
| load | 🟢 | ✗ | 🟡 |  |
| makdir | 🟢 | ✗ | 🟡 |  |
| mbr | 🟡 | ✗ | ✗ | finds no format on `/dd@` although it is RBF; texts still in German |
| mdir | 🟡 | ✗ | 🟡 | no module names, wrong sizes (cause 4) |
| mfree | 🟢 | ✗ | 🟡 |  |
| mv | 🟢 | ✗ | ✗ |  |
| paths | 🟢 | ✗ | ✗ |  |
| pd | 🟢 | ✗ | ✗ |  |
| pr | 🟢 | ✗ | ✗ |  |
| printenv | 🟢 | ✗ | ✗ |  |
| procs | 🟡 | ✗ | 🟡 | columns shifted (priority/age), no module names (cause 4) |
| qid | 🟢 | ✗ | ✗ |  |
| qsort | 🟢 | ✗ | ✗ |  |
| rename | 🟢 | ✗ | ✗ |  |
| save | 🟢 | ✗ | ✗ | the saved module equals the file |
| setime | 🟢 | ✗ | ✗ |  |
| sleep | 🟢 | ✗ | 🟡 |  |
| tee | 🟢 | ✗ | ✗ | file and standard output checked (needs cause 1 fixed) |
| touch | 🟢 | ✗ | ✗ |  |
| tr | 🟢 | ✗ | ✗ |  |
| unlink | 🟢 | ✗ | 🟡 |  |
| what | 🟢 | ✗ | ✗ |  |

## Missing compared with the reference system

Commands of the reference system that Q9-Tools does not have yet (not available on any architecture).

| Tool | 68k | x86 | ARM64 | Purpose |
|---|:-:|:-:|:-:|---|
| backup | ✗ | ✗ | ✗ | disk backup |
| bfed | ✗ | ✗ | ✗ | – |
| bootgen | ✗ | ✗ | ✗ | write a boot file (reference name not used) |
| cfp | ✗ | ✗ | ✗ | command file processor |
| cio | ✗ | ✗ | ✗ | C I/O trap module (module, no command) |
| code | ✗ | ✗ | ✗ | show key codes |
| com | ✗ | ✗ | ✗ | – |
| compress | ✗ | ✗ | ✗ | compress text files |
| csl | ✗ | ✗ | ✗ | shared C library module (module, no command) |
| cudo | ✗ | ✗ | ✗ | – |
| diskcache | ✗ | ✗ | ✗ | disk cache control |
| dpsplit | ✗ | ✗ | ✗ | – |
| dsave | ✗ | ✗ | ✗ | procedure file that copies a directory tree |
| edt | ✗ | ✗ | ✗ | line editor |
| exbin | ✗ | ✗ | ✗ | S-records to binary |
| expand | ✗ | ✗ | ✗ | expand compressed text |
| format | ✗ | ✗ | ✗ | format a disk |
| frestore | ✗ | ✗ | ✗ | restore a file system backup |
| fsave | ✗ | ✗ | ✗ | file system backup |
| irqs | ✗ | ✗ | ✗ | show the interrupt polling table |
| kermit | ✗ | ✗ | ✗ | serial file transfer |
| lmm | ✗ | ✗ | ✗ | – |
| login | ✗ | ✗ | ✗ | user login |
| maps | ✗ | ✗ | ✗ | process memory maps |
| math | ✗ | ✗ | ✗ | math trap module (module, no command) |
| merge | ✗ | ✗ | ✗ | copy files one after the other to stdout |
| mount | ✗ | ✗ | ✗ | mount a file system |
| mshell | ✗ | ✗ | ✗ | – |
| on | ✗ | ✗ | ✗ | – |
| p2init | ✗ | ✗ | ✗ | initialise extension modules |
| partdgen | ✗ | ✗ | ✗ | partition descriptors |
| partition | ✗ | ✗ | ✗ | partition a disk |
| pcformat | ✗ | ✗ | ✗ | format a PC disk |
| pwrstat | ✗ | ✗ | ✗ | power status |
| rldd | ✗ | ✗ | ✗ | – |
| shell | ✗ | ✗ | ✗ | command shell |
| su | ✗ | ✗ | ✗ | switch user |
| tape | ✗ | ✗ | ✗ | tape control |
| tapegen | ✗ | ✗ | ✗ | write a boot tape |
| tapestart | ✗ | ✗ | ✗ | start from tape |
| tar | ✗ | ✗ | ✗ | tape archive |
| target | ✗ | ✗ | ✗ | – |
| tmode | ✗ | ✗ | ✗ | terminal path options (the ARM64 build of Q9-OS expects SYSTEM/tmode) |
| tsmon | ✗ | ✗ | ✗ | time-sharing monitor (login on terminals) |
| umacs | ✗ | ✗ | ✗ | screen editor |
| undel | ✗ | ✗ | ✗ | undelete files |
| unzip | ✗ | ✗ | ✗ | unpack ZIP archives |
| xmode | ✗ | ✗ | ✗ | device descriptor options |
