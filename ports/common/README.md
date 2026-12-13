# Building Q9 utilities

All four builds use [commands.json](commands.json). Use
`q9_commands.commands(native=True)` for ARM64 and RV64 and
`commands(native=False)` for x86 and ESP32. Both profiles compile the
same 39 base utilities. The native profile also includes the device and
path reports and attach/detach commands marked `native_only`. See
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
