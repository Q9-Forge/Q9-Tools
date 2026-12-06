# Q9-Tools – status

German version: [STATUS_de.md](STATUS_de.md)

As of 2026-12-03. 68k: built with profile `AQQ` against the C library of Q9-QCC `main` (a682602) with the fix of Q9-QCC PR #43, checked in the Q9-Flux emulator (68030).

Status per group; the single tools with one column per architecture are in the STATUS file of each group directory.

## Legend

| Mark | Meaning |
|---|---|
| 🟢 | builds, starts, a typical call gives the expected result |
| 🟡 | builds and starts, but limited (function incomplete, output wrong, or only the start checked) |
| 🔴 | does not build, or the core function fails |
| ⚪ | no Q9 target (host-only tool) |
| ✗ | not available yet for this architecture (planned) |
| — | not possible on this architecture for system reasons |

## Groups

| Group | Tools | 68k 🟢 | 68k 🟡 | 68k 🔴 | ⚪ host | x86 | ARM64 | missing vs. reference | Details |
|---|--:|--:|--:|--:|--:|:-:|:-:|--:|---|
| SYSTEM | 49 | 45 | 3 | 1 | 0 | ✗ | 🟡 15 | 80 | [SYSTEM/STATUS.md](SYSTEM/STATUS.md) |
| NETWORK | 29 | 9 | 5 | 15 | 0 | ✗ | ✗ | 56 | [NETWORK/STATUS.md](NETWORK/STATUS.md) |
| MEDIA | 4 | 0 | 4 | 0 | 0 | ✗ | ✗ | 2 | [MEDIA/STATUS.md](MEDIA/STATUS.md) |
| DEVELOPMENT | 3 | 1 | 0 | 0 | 2 | ✗ | ✗ | 9 | [DEVELOPMENT/STATUS.md](DEVELOPMENT/STATUS.md) |
| **Total** | **85** | **55** | **12** | **16** | **2** | ✗ | 🟡 15 | **147** | |

No Q9/x86 tool is available yet: the SDK has no x86 headers and no x86 C library; so far only test builds of the objects exist (docs/X86_PORTING_STATUS.md).

ARM64 (SYSTEM): built by the ARM64 build of Q9-OS with the small runtime of ports/arm64, not checked here.

Missing commands: compared with the command sets of both lines of the reference system (68k and x86); the 14 examples and test programs of the reference are left out. Commands that exist only in Q9-Tools are not counted.

## Common causes

1. `stdin`, `stdout` and `stderr` were only null placeholders on 68k (`Q9-DEFS/include/stdio.h`): text written with `fputs`/`fprintf(stdout, …)` ignored redirection and pipes, `fwrite`/`fread` on these streams transferred nothing. Fixed in Q9-QCC PR #43; the marks show the state with the fix.
2. Network configuration database (phase D) deferred: routes, interfaces, inetd and host.conf are missing from the library; whether the configuration moves to files under `/etc` is still open.
3. RPC client (phase E) missing: `clnt_*` and `pmap_*` are not in the library yet.
4. Kernel structures: `mdir`, `devs` and `procs` need a copy from kernel memory (`Q$CpyMem`) for names and complete fields. Solved on 68k since 2026-12-06 with a small wrapper per tool (as in `qid`); the C library still has no binding for `Q$CpyMem`. `procs` also brings its own wrappers for `IQ$SGetSt` (device names of the paths of other processes) and `Q$ID`.
5. Line ends in files: the library turns `\n` into CR only on terminals; a program that writes `\n` into a file leaves LF there, while Q9 text files end their lines with CR.
6. The linker reports only the first missing symbol, so a tool that does not build may lack more.

## How it was checked

1. **Build:** each tool directory on its own with `qmake -P AQQ all`; the library to measure is staged into `Q9SDK/Q9/68K/LIBS` for the run and put back afterwards.
2. **Start:** every built tool is started once with `-?` in the emulator.
3. **Function:** one typical, harmless call per tool (for example `dir -e`, `grep`, `fixmod -u`, `save` with a compare, `tcpsend`/`tcprecv` over loopback, `host localhost`). A tool that needs a peer (BOOTP, TFTP, Telnet) or a device is checked only for its start (🟡).
