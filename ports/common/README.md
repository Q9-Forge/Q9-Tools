# Building Q9 utilities

See [the generated command list](COMMANDS.md) for the programs selected by
each image builder. [commands.json](commands.json) defines standard tools,
stack requirements, parameter-block storage overrides and compiler exceptions.
Use `q9_commands.commands(native=True)` on ARM64 and RV64 and
`commands(native=False)` on x86 and ESP32.

[profiles.json](profiles.json) defines specialized programs and their entry
variants. It also records why each remaining directory provides support code,
belongs to a legacy build or needs an unavailable service. Each directory
containing sources under SYSTEM, UNIX, NETWORK, MEDIA and DEVELOPMENT must
have exactly one classification, including directories with nested sources.
From the Q9-Tools root, validate the catalog and refresh the list with

```sh
python3 ports/common/q9_commands.py --write-docs
python3 -m unittest discover -s ports/common/tests
```

The QCC diagnostic builder in `tools/build_x86_tools.py` produces ROF
and link reports for its own selection of inputs. The OS builders determine
which programs ship on disk.

## Runtime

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

Use `include/q9_tool_abi.h` to select shared runtime features or
parameter-block behavior. The x86 runtime locates private storage through
the process descriptor. Xtensa reserves a register. Q9-Games builds directly
against the common native sources and headers.

Specialized programs use Q9-OS `lib/q9rt`. The shared power command passes
an operation to the kernel. Hardware reset belongs in the platform module.

For an explicit device hold, `iniz -k` reuses an existing hold and
`deiniz` releases one. The runtime passes an opaque device handle between
attach and detach. IOMan owns the reference counts.
