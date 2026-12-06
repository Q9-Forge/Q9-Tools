# Q9-Tools MEDIA – status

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

The causes 1 to 6 named in the notes are explained in [../STATUS.md](../STATUS.md#common-causes).

## Tools

| Tool | 68k | x86 | ARM64 | Cause / note |
|---|:-:|:-:|:-:|---|
| mixer | 🟡 | ✗ | ✗ | the standard image has no device `/mix` (error 221); `-?` shows the usage text (exit status 0, also without `/mix`) |
| modplay | 🟡 | ✗ | ✗ | `-?` shows the usage text (exit status 0); playback only with the sound image (Q9-Flux tests) |
| mp3play | 🟡 | ✗ | ✗ | as modplay |
| opmplay | 🟡 | ✗ | ✗ | as modplay |

## Missing compared with the reference system

Commands of the reference system that Q9-Tools does not have yet (not available on any architecture yet; the aim is all three architectures). The column "Reference" tells in which line of the reference system the command exists: 68k, x86 or both.

| Tool | 68k | x86 | ARM64 | Reference | Purpose |
|---|:-:|:-:|:-:|:-:|---|
| cdplay | ✗ | ✗ | ✗ | x86 | play an audio CD |
| mmlib | ✗ | ✗ | ✗ | 68k + x86 | graphics and multimedia library module (module, no command; reference name not used) |
