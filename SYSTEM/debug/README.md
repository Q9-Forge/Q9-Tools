# Q9 ARM64 user-process debugger

`debug program [arguments]` launches a new child stopped before its first
instruction. It is a Q9 implementation with an OS-9-style command interface;
it is not Microware debugger code or an OS-9/68K binary interface.

```text
debug version
r
l
t
g
```

| Command | Action |
| --- | --- |
| `r` | Show x0–x30, SP, PC and PSTATE |
| `r x0 2a` | Set a general register; SP/PC edits are checked |
| `d address [bytes]` | Dump readable target memory |
| `e address byte [...]` | Edit private target memory |
| `l [address [count]]` | Show instruction words and decode common ARM64 instructions |
| `b address` / `b` | Set / list hardware instruction breakpoints |
| `c address` / `c` | Clear one / all breakpoints |
| `t [count]` | Single-step; blocking calls stop at their return PC |
| `g [address]` | Continue, optionally setting PC first |
| `p` | Pause a running or waiting target |
| `w` | Wait for a breakpoint, step, fault or exit |
| `q` | Terminate the target and quit |
| `?` | Help |

Numbers are hexadecimal, with optional `$` or `0x`. Addresses can use `pc`,
`sp`, `entry`, `code`, `data`, or an `xN` register, with `+`/`-` offsets.
For example, `d pc 40` displays 64 bytes. `g` and `w` wait for up to about
one second; if the target is still running, the prompt returns so `p` can stop
it. The target shares the console; this first version is primarily intended
for programs that do not compete with the debugger for console input.

Up to four hardware instruction breakpoints are available, subject to CPU
support. They are restored for the target's EL0 context and cleared for other
processes. Shared module instructions are never patched. Continuing from a
breakpoint steps over that instruction before re-enabling the breakpoint.
Fault stops report PC, ESR and FAR. Unknown instructions are shown as `.word`.

The native `q9_debug` API is declared in `ports/arm64/include/debug.h`; the
versioned structures and operations live in Q9-OS `debug_abi.h`. Requests are
limited to the debugger's child. Only its private data/stack/allocated blocks
can be edited; readable memory also includes its primary module image.
Kernel addresses, shared-text writes and privileged PSTATE edits are rejected.
The kernel kills remaining debug children if their debugger exits, including
abnormal exits. Normal target exits are reported and reaped.

This version has no kernel/system debugger, attach-to-existing-PID, symbols,
watchpoints, source lines, or complete ARM64 disassembler. The current backend
uses ARM architectural debug registers and does not add board-specific kernel
code. CPU debug facilities must be available to EL1. Real Pi hardware validation
is separate from QEMU validation.
