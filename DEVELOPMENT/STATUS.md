# Q9-Tools DEVELOPMENT – status

German version: [STATUS_de.md](STATUS_de.md)

Overview: [../STATUS.md](../STATUS.md)

As of 2026-12-07. Verified automatically via `tools/tests/run_tool_tests.sh --target all` (host roundtrip checks for `iso2kr`, `kr2iso`, `xiz`; 68k in `Q9-Flux-68k`; ARM64 `-?` in `flux-q9-arm64 --readonly`).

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
| iso2kr | ⚪ | ⚪ | 🟡 | host tool (`--target host` PASS); ARM64 `-?` OK |
| kr2iso | ⚪ | ⚪ | 🟡 | host tool (`--target host` PASS); ARM64 `-?` OK |
| xiz | 🟢 | ✗ | ✗ | unpacking on Q9 byte-identical to host (`--target host` + `xiz/tests/run_tests.sh` PASS) |

## Missing compared with the reference system

Commands of the reference system that Q9-Tools does not have yet (not available on any architecture yet; the aim is all three architectures). The column "Reference" tells in which line of the reference system the command exists: 68k, x86 or both.

| Tool | 68k | x86 | ARM64 | Reference | Purpose |
|---|:-:|:-:|:-:|:-:|---|
| debug | ✗ | ✗ | ✗ | 68k | user-state debugger |
| editmod | ✗ | ✗ | ✗ | 68k + x86 | module editor |
| make | ✗ | ✗ | ✗ | 68k + x86 | build tool on the target (on the hosts: qmake) |
| mkdatmod | ✗ | ✗ | ✗ | 68k + x86 | data module from a file |
| moded | ✗ | ✗ | ✗ | 68k | module descriptor editor |
| padrom | ✗ | ✗ | ✗ | 68k + x86 | pad a ROM image |
| romsplit | ✗ | ✗ | ✗ | 68k + x86 | split a ROM image |
| rpcdbgen | ✗ | ✗ | ✗ | 68k + x86 | unknown |
| rpcgen | ✗ | ✗ | ✗ | 68k | RPC code generator |
