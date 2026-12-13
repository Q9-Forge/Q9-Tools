# Building Q9 utilities

All four builds use [commands.json](commands.json). Use
`q9_commands.commands(native=True)` for ARM64 and RV64 and
`commands(native=False)` for x86 and ESP32. Both profiles compile the
same 41 base utilities, including `iniz` and `deiniz`. The native profile
also includes `devs`, `paths` and `pd`, marked `native_only`. See
[unported.json](unported.json) for utilities outside both profiles.

The common runtime implements formatting, streams, file operations,
memory allocation and argument parsing. The build selects one service ABI.

- ARM64 and RV64 define `__Q9_NATIVE64__` and compile `native_start.c` and
  `native_runtime.c`. Q9-OS provides `native_call.h` in the CPU include path.
- x86 and ESP32 compile `paramblock/start.c` and `paramblock/arithmetic.c`.
  Both use `paramblock_backend.h`. Each target's `runtime.c` locates the
  process's private storage. Put `paramblock` before `include` in the
  compiler search path for the 32-bit types and SCF field view.

Build with the matching Q9-OS checkout. It supplies the SCF fields,
service numbers, process layouts and CPU-specific register bindings.

## Commands selected by the OS image builders

The matching Q9-OS checkout provides `lib/q9rt/` and the target ABI.
The builders select these additional programs separately from the standard
C command manifest because they have distinct entry points or device requirements.

| Sources | Consumers |
| --- | --- |
| `SYSTEM/{window,display,gplist,play,volume}` | Pi 400 and PC distributions |
| `SYSTEM/{wgfx,gfxbench,usbinstall}` | Pi 400 |
| `SYSTEM/merge` | Pi 400 and PC |
| `SYSTEM/{diskinfo,q9format,ddsync}` and `SYSTEM/reboot/x86` | PC |
| `SYSTEM/power/power.c` | ARM64 halt and reboot, plus Pi update, usbstat and sdinfo |
| `UNIX/{uptime,version}` | ARM64 uses the native console entry with `Q9_NATIVE_PROGRAM` |
| `SYSTEM/tmode/68k` and `SYSTEM/mkdatmod` | QCC builds tmode, xmode and mkdatmod |

For an explicit device hold, `iniz -k` reuses an existing hold and
`deiniz` releases one. The runtime passes an opaque device handle between
attach and detach. IOMan owns the reference counts.
