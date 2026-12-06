# Q9-Tools SYSTEM – status

German version: [STATUS_de.md](STATUS_de.md)

Overview: [../STATUS.md](../STATUS.md)

As of 2026-12-03. 68k: built with profile `AQQ` against the C library of Q9-QCC `main` (a682602) with the fix of Q9-QCC PR #43, checked in the Q9-Flux emulator (68030).

Updated 2026-12-06 for devs, events, ident, mbr, mdir and procs and for the four MEDIA tools: built against Q9-QCC `main` (a66bb22) and, as a check of KNOWN_BUGS 15, against Q9-QCC PR #67 (6faadfd); checked in the Q9-Flux emulator (68030) against the commands of the reference system on the same boot.

## Legend

| Mark | Meaning |
|---|---|
| 🟢 | builds, starts, a typical call gives the expected result |
| 🟡 | builds and starts, but limited (function incomplete, output wrong, or only the start checked) |
| 🔴 | does not build, or the core function fails |
| ⚪ | no Q9 target (host-only tool) |
| ✗ | not available yet for this architecture (planned) |
| — | not possible on this architecture for system reasons |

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
| deldir | 🟢 | ✗ | 🟡 | removes an empty directory, refuses one that is not empty (fixed 2026-12-03: delete as a plain file after clearing the directory attribute) |
| devs | 🟢 | ✗ | ✗ | device, driver and file manager names, static storage and use count as the reference (Q$CpyMem) |
| dir | 🟢 | ✗ | 🟡 | `dir`, `dir -e`; the last line end on a terminal needs Q9-QCC PR #45 (putchar) |
| dump | 🟢 | ✗ | 🟡 |  |
| echo | 🟢 | ✗ | 🟡 | redirection and pipe checked (needs cause 1 fixed) |
| events | 🟢 | ✗ | ✗ | lists the event table like the reference (needs Q9-QCC PR #47, _os9_ev_info); W-/S-inc sign-extended by the tool, correct with and without the fix of KNOWN_BUGS 15 (Q9-QCC PR #67) |
| fixmod | 🟢 | ✗ | ✗ | `-u` checked |
| free | 🟢 | ✗ | ✗ | reads sector 0 and the allocation map of the raw device; output identical to the reference |
| grep | 🟢 | ✗ | ✗ | in a file the line end is LF instead of CR (cause 5) |
| help | 🟢 | ✗ | ✗ | prints a help file (needs cause 1 fixed) |
| hostname | 🔴 | ✗ | ✗ | does not build: `sethostname` missing (would write into the data module `inetdb`, or later to `/etc`) |
| ident | 🟢 | ✗ | 🟡 | format texts without foreign names; did not build against the current qclib after edition 0.13 (no `UINT32_C`, `uint64_t`, `UINT32_MAX` in its stdint.h), fixed in ident.c |
| iniz | 🟢 | ✗ | ✗ |  |
| link | 🟢 | ✗ | 🟡 |  |
| list | 🟢 | ✗ | ✗ | also into a redirection (needs cause 1 fixed) |
| load | 🟢 | ✗ | 🟡 |  |
| makdir | 🟢 | ✗ | 🟡 |  |
| mbr | 🟢 | ✗ | ✗ | finds RBF on `/dd@` (the limit of 1024 sectors per track excluded hard disks); messages in English |
| mdir | 🟢 | ✗ | 🟡 | `mdir`, `-e`, `-ea`, `-u`, `-t=`, names: output as the reference (header and name with Q$CpyMem) |
| mfree | 🟢 | ✗ | 🟡 |  |
| mv | 🟢 | ✗ | ✗ |  |
| paths | 🟢 | ✗ | ✗ |  |
| pd | 🟢 | ✗ | ✗ |  |
| pr | 🟢 | ✗ | ✗ |  |
| printenv | 🟢 | ✗ | ✗ |  |
| procs | 🟢 | ✗ | 🟡 | `procs`, `-a`, `-b`, `-e`, process IDs, redirected paths and error cases as the reference: MemSiz, Module & I/O, Last (2026-12-06) |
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

Commands of the reference system that Q9-Tools does not have yet (not available on any architecture yet; the aim is all three architectures). The column "Reference" tells in which line of the reference system the command exists: 68k, x86 or both.

| Tool | 68k | x86 | ARM64 | Reference | Purpose |
|---|:-:|:-:|:-:|:-:|---|
| activ | ✗ | ✗ | ✗ | x86 | resume a suspended process |
| alias | ✗ | ✗ | ✗ | x86 | set path list aliases |
| backup | ✗ | ✗ | ✗ | 68k + x86 | disk backup |
| bfed | ✗ | ✗ | ✗ | 68k + x86 | unknown |
| bootgen | ✗ | ✗ | ✗ | 68k + x86 | write the bootstrap / boot file to a device (68k: other name) |
| cachechk | ✗ | ✗ | ✗ | x86 | measure memory and cache transfer speed |
| cdeject | ✗ | ✗ | ✗ | x86 | eject a CD |
| cfp | ✗ | ✗ | ✗ | 68k + x86 | command file processor |
| cio | ✗ | — | — | 68k | C I/O trap module (module, no command); not possible on x86, ARM64: 68k trap module |
| cmdd | ✗ | ✗ | ✗ | x86 | unknown |
| code | ✗ | ✗ | ✗ | 68k + x86 | show key codes |
| com | ✗ | ✗ | ✗ | 68k | unknown |
| compress | ✗ | ✗ | ✗ | 68k + x86 | compress text files |
| csl | ✗ | ✗ | ✗ | 68k + x86 | shared C library module (module, no command) |
| cudo | ✗ | ✗ | ✗ | 68k + x86 | unknown |
| delmdir | ✗ | ✗ | ✗ | x86 | delete a module directory |
| demoncd | ✗ | ✗ | ✗ | x86 | unknown |
| diskcache | ✗ | ✗ | ✗ | 68k + x86 | disk cache control |
| dmppci | — | ✗ | ✗ | x86 | dump the PCI configuration; not possible on 68k: Q9/68k has no PCI bus |
| dosfile | ✗ | ✗ | ✗ | x86 | convert a DOS file |
| dpsplit | ✗ | ✗ | ✗ | 68k + x86 | unknown |
| dsave | ✗ | ✗ | ✗ | 68k + x86 | procedure file that copies a directory tree |
| edt | ✗ | ✗ | ✗ | 68k + x86 | line editor |
| exbin | ✗ | ✗ | ✗ | 68k + x86 | S-records to binary |
| expand | ✗ | ✗ | ✗ | 68k + x86 | expand compressed text |
| fcopy | ✗ | ✗ | ✗ | x86 | copy the files of a script to a floppy disk |
| fdisk | ✗ | ✗ | ✗ | x86 | show and change the partition table of a PC disk |
| format | ✗ | ✗ | ✗ | 68k + x86 | format a disk |
| frestore | ✗ | ✗ | ✗ | 68k + x86 | restore a file system backup |
| fsave | ✗ | ✗ | ✗ | 68k + x86 | file system backup |
| gimmeio | — | ✗ | — | x86 | unknown (the name points to x86 I/O ports); not possible on 68k, ARM64: x86 I/O ports |
| int10h | — | ✗ | — | x86 | PC BIOS video interrupt; not possible on 68k, ARM64: PC BIOS |
| irqs | ✗ | ✗ | ✗ | 68k + x86 | show the interrupt polling table |
| kermit | ✗ | ✗ | ✗ | 68k + x86 | serial file transfer |
| lmm | ✗ | ✗ | ✗ | 68k + x86 | unknown |
| ln | ✗ | ✗ | ✗ | x86 | link to a file |
| loggerd | ✗ | ✗ | ✗ | x86 | unknown |
| login | ✗ | ✗ | ✗ | 68k + x86 | user login |
| loop | ✗ | ✗ | ✗ | x86 | run programs repeatedly |
| makmdir | ✗ | ✗ | ✗ | x86 | create a module directory |
| maps | ✗ | ✗ | ✗ | 68k | process memory maps |
| math | ✗ | — | — | 68k | math trap module (module, no command); not possible on x86, ARM64: 68k trap module |
| mdattr | ✗ | ✗ | ✗ | x86 | permissions of a module directory |
| merge | ✗ | ✗ | ✗ | 68k + x86 | copy files one after the other to stdout |
| mount | ✗ | ✗ | ✗ | 68k + x86 | mount a file system |
| mouse | ✗ | ✗ | ✗ | x86 | show mouse data |
| mshell | ✗ | ✗ | ✗ | 68k + x86 | unknown |
| on | ✗ | ✗ | ✗ | 68k | unknown |
| p2init | ✗ | ✗ | ✗ | 68k + x86 | initialise extension modules |
| park | ✗ | ✗ | ✗ | x86 | park the hard disk heads |
| partdgen | ✗ | ✗ | ✗ | 68k | partition descriptors |
| partition | ✗ | ✗ | ✗ | 68k | partition a disk |
| pcformat | ✗ | ✗ | ✗ | 68k + x86 | format a PC disk |
| pciv | — | ✗ | ✗ | x86 | show PCI devices; not possible on 68k: Q9/68k has no PCI bus |
| pcmcia | — | ✗ | — | x86 | PCMCIA sockets (PC); not possible on 68k, ARM64: PC card controller of the PC |
| pinfo | ✗ | ✗ | ✗ | x86 | show partition information |
| pwrstat | ✗ | ✗ | ✗ | 68k + x86 | power status |
| rdtsc | — | ✗ | — | x86 | measure the clock tick with the x86 time stamp counter; not possible on 68k, ARM64: x86 instruction |
| rldd | ✗ | ✗ | ✗ | 68k | unknown |
| setpci | — | ✗ | ✗ | x86 | set a PCI register; not possible on 68k: Q9/68k has no PCI bus |
| shell | ✗ | ✗ | ✗ | 68k + x86 | command shell |
| slm80386 | — | ✗ | — | x86 | CPU-specific module for the 80386; not possible on 68k, ARM64: x86 CPU |
| slmmmx | — | ✗ | — | x86 | CPU-specific module for MMX processors; not possible on 68k, ARM64: x86 CPU |
| su | ✗ | ✗ | ✗ | 68k + x86 | switch user |
| suspend | ✗ | ✗ | ✗ | x86 | suspend a process |
| symbios_info | ✗ | ✗ | ✗ | x86 | SCSI controller information |
| sysgo | ✗ | ✗ | ✗ | x86 | start module (module, no command) |
| sysid | ✗ | ✗ | ✗ | x86 | show the system identification |
| tape | ✗ | ✗ | ✗ | 68k + x86 | tape control |
| tapegen | ✗ | ✗ | ✗ | 68k + x86 | write a boot tape |
| tapestart | ✗ | ✗ | ✗ | 68k | start from tape |
| tar | ✗ | ✗ | ✗ | 68k + x86 | tape archive |
| target | ✗ | ✗ | ✗ | 68k + x86 | unknown |
| tmode | ✗ | ✗ | ✗ | 68k + x86 | terminal path options (the ARM64 build of Q9-OS expects SYSTEM/tmode) |
| tsmon | ✗ | ✗ | ✗ | 68k + x86 | time-sharing monitor (login on terminals) |
| umacs | ✗ | ✗ | ✗ | 68k + x86 | screen editor |
| undel | ✗ | ✗ | ✗ | 68k + x86 | undelete files |
| unzip | ✗ | ✗ | ✗ | 68k | unpack ZIP archives |
| vidbios | — | ✗ | — | x86 | video BIOS calls (PC); not possible on 68k, ARM64: PC BIOS |
| xmode | ✗ | ✗ | ✗ | 68k + x86 | device descriptor options |
