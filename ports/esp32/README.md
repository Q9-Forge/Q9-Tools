# Q9-Tools on the original ESP32

Q9-OS `kernel/ports/esp32/modules.py` builds the canonical SYSTEM sources
against these adapters. Build and run instructions live in the Q9-OS ESP32
README. Both checkouts are required; Q9_TOOLS_ROOT selects this repository.

The port shares the common freestanding formatter in `ports/common`, strings, file API,
calendar conversion, argv parser, and portable command implementations. It does
not execute ARM64 code or use ARM64 system calls. `../common/paramblock_backend.h` translates the
runtime's internal requests into Q9's existing parameter-block ABI.

Modules use Xtensa call0 with a12 reserved for each process's private runtime
state. The entry trampoline initializes it; Q9 context switching preserves it.
The first 256 bytes hold file status and calendar storage. `dir` receives an
additional 512-entry directory buffer. Linker checks reject unadapted writable
globals. `arithmetic.c` supplies call0 integer helpers because the Espressif
compiler's libgcc uses the windowed ABI.

The [generated command list](../common/COMMANDS.md) shows which programs
the parameter-block profile builds. Read/write stdio and allocation support copy's verification
mode. Line input accepts CR and CRLF. Unknown runtime services return errors.
The ESP32 backend reports available process fields; unavailable preemption,
age and byte accounting fields display `-`, as do unknown last-service names.
Process memory includes the image, both stacks, descriptor/data records and
outstanding SRqMem blocks; shared modules and IOMan storage are excluded.
SCF options are translated to the existing 32-byte path options; unsupported
paging, delete echo, null padding and bell settings are rejected. Local time is UTC.

Tests are in Q9-OS `kernel/ports/esp32/tests/system_test.py`; they compile and
exercise actual command sources, options, concurrent pipe processes, RBF writes,
module identification, and timer preemption in Espressif QEMU.

The module snapshot uses paged Q$GModDr edition 3 to retain directory-slot order.
It streams nodes with a cursor, including when subdirectories exceed the old
fixed snapshot capacity. It does not sort command output. ESP32 mdir/mfree format addresses as eight
hex digits; the ARM64 displays retain sixteen digits. The kernel itself is a
registered flash module, so mdir and ident use the same path for it as for tools.
