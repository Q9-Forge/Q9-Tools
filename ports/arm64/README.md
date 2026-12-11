# Q9-Tools ARM64 runtime adapters

The Q9-OS ARM64 build compiles canonical `SYSTEM/` command sources with these
freestanding headers, `start.c`, and `runtime.c`. `commands.json` is the
build/install manifest: 37 system utilities and two C source converters.
Q9-OS builds them as independent modules and installs them in `/dd/CMDS`.
`unsupported.json` records tools that need missing native services or another
CPU architecture; these are not installed as placeholder commands.
Set `Q9_TOOLS_ROOT` there to select this checkout.

## Startup and execution ABI

Execution ABI 0xa647 passes a `q9a_fork_params` record to the raw module entry.
The assembly trampoline supplies `q9a_program(parameters, startup)`, and
`start.c` converts text into `main(argc, argv)`. It supports up to 4096 bytes
of parameter text, 32 arguments after argv[0], quoting and escapes. Too many
arguments or unmatched quotes are reported. Binary parameter payloads remain
available to native entries through the startup record; C argv processing stops
at an embedded NUL. Rebuild guest modules and their boot bundle together.

The structured fork interface supports priority inheritance, a path-slot count,
extra working-stack memory and explicit byte lengths. Kernel definitions live
in Q9-OS `kernel/kernel_arm64/abi.h`; its ABI documentation defines layouts and
limits. Code/constants are shared; initialized data and BSS are private. The
compiler reserves x28 as data base, and m_idata/m_idref describe native pointer
fixups. ELF data addresses are placeholders for the actual per-process base.

## Runtime services

The adapters provide integer formatting, strings, memory primitives, console
and read/write stdio file opens, module/memory/process snapshots, directory
queries, SCF path options, sleep and file deletion. This is a small runtime
for these tools, not a complete C library. ARM64 shares its portable runtime
and standard headers with ESP32 and x86 through `ports/common`; each target
supplies its own entry and service adapter.

`_os_open` accepts mode zero for metadata-only access and `FAM_SHARE` (0x40)
for non-sharable RFM access. `FAM_EXEC` (0x04) checks host execute permission
and selects the execution directory for relative names. `fopen` supports r/w/a, optional +, and binary modes. Block reads/writes preserve
bytes; text fgetc/fgets treat CRLF as one line ending. Native rename uses the
parent directory's SS.Rename service; moves across directories use the canonical
copy/verify/delete fallback. Larger utilities link `extra.c`, providing a private
256 KiB heap with reuse/coalescing, sorting and additional C helpers. Heap
exhaustion returns NULL. qsort and the source converters receive a 64 KiB stack.
The kernel's module snapshot API lets save write modules without exposing
arbitrary kernel memory. File-size/position limits remain those of native IOMan. The runtime
keeps `feof` separate from `ferror`, recognizing EOS_EOF (211); zero-length
`_os_read` requests succeed. File positions and sizes are currently 32 bits.

`unlinkx` calls native I$Delete (0x87), including execution-directory selection
for `del -x`. `del -z` can read filenames through redirected stdin. The shared
command's `-f` and `-e` options remain accepted but do not implement forced
deletion or secure erasure.

`_os_sleep` forwards requests unchanged. Zero is indefinite, one tick yields,
and n ticks becomes ready after n-1 interrupts. Bit 31 selects 1/256-second
units converted by the kernel's 100 Hz clock. Signal wakeups remain pending.
The process adapter exposes actual priority and queue age alongside accounting;
`procs` reports the priority passed to or inherited by each process.

## Verification

From Q9-OS, run `kernel/kernel_arm64/tests/console_test.py`, `rfm_test.py`,
`report_format_test.py`, `ident_test.py`, and `sleep_test.py` with Python.
Console/RFM tests build the actual tools and run them under QEMU; formatting
and ident tests also use deterministic host fixtures. RFM tests require the
Swift DriveWire server. See the ARM64 Q9-OS README for build prerequisites.


The canonical `SYSTEM/load/load.c` uses `q9_load_resident` on ARM64. This
uses ordinary Q$Load: every explicit reference survives utility exit and is
released explicitly by Q$UnLoad or Q$UnLink. Module read permissions apply;
KEEP flags and superuser privilege are not required for normal load/link. The utility supports execution/data directory loading,
multiple and quoted filenames, list input, continued errors and path output.
`load -s` requests effective sticky residency for loaded modules. They remain at
zero links until an additional unlink or idle-group pressure reclaim; `mdir`
displays signed counts. Memory colors remain unsupported. The source
bounds-checks assembled paths before copying them.


The canonical `link`/`unlink` sources use `q9_link_resident` and
`q9_unload_resident`. `link` retains a resident reference after utility exit;
`unlink` releases one explicit reference without taking a temporary extra link,
including a reference created by another process. Primary module references
and kernel/device references remain protected.
Both accept multiple names, stdin/file lists and help. Forced removal is
unsupported, and a missing unlink list file reports an error. They are disk
commands, with no q9sh built-ins. Normal Q$Link enforces its 16-bit type/language selector and creates the same
module-wide explicit reference. Faults, kills and Chain preserve explicit links
as well. Legacy KEEP bits are accepted as no-ops by the updated kernel.


Shared command diagnostics use `include/q9_error.h` for OS-9000 grouped
errors (`000:216`, `007:001`). The header preserves both 16-bit fields and
uses minimum three-digit widths. Verify formatting with
`python3 include/tests/error_format_test.py` from the repository root
(on macOS, set `SDKROOT=$(xcrun --show-sdk-path)` if needed).


`procs` displays live group/user ownership and queue age from the native
process snapshots and names the ID, SPrior, SUser and Chain services in its
alternate report. The owner column accommodates full 16-bit group/user IDs.


`procs` marks Q9A_SUSPENDED processes with `h` and recognizes AProc, SSpd,
GetSys and SetSys in last-service reports. Suspend/activate and the selected
scheduler-global interfaces are documented by the companion kernel ABI.


The canonical makdir utility uses native I$MakDir, including execution-relative
creation and parent/stdin/file-list options. The small stat adapter supplies only
file/directory identity and size for that utility; it is not a complete POSIX stat
implementation. Rebuilt two-argument create helpers explicitly supply default
permissions (0x113 / host 0644) and size zero. Native four-argument Create takes
explicit permissions and size; FAM_SIZE (0x2000) enables initial sizing. All
modules and boot bundles must be rebuilt for 0xa647; older modules are rejected.


The shared deldir source has an ARM64 traversal implementation with the
reference's Delete/List/Quit prompt, recursive deletion, -x and list support.
It uses _os_delete with FAM_DIR and _os_gs_fd/_os_gs_fdinf for types. Device
roots and directory symlinks are refused before traversal. Name encoding,
legacy 29-byte fields and 24 levels bound traversal; failures stop without
removing the current parent. It gets a 64 KiB stack in the Q9-OS build.
Other ports retain their existing deletion implementation.


The shared date source now runs through the ARM64 time()/gmtime()/localtime()
adapters backed by native F_TIME. Calendar conversion uses Q9's existing
Gregorian inverse arithmetic and accepts the full unsigned 32-bit OS-9000
seconds range (1970–2106). localtime currently means UTC; timezone/DST
configuration is not implemented. date supports the existing -m/-j/-? options.

ARM64 `mdir` streams module entries with `q9_module_entry` and has no 256-entry
snapshot limit. `_os_get_moddir` still supports caller-provided sized buffers.
The kernel's module directory expands with available arena memory; module indexes
and link/group ownership survive entry-table relocation.

The ARM64 `debug` utility launches a stopped child and provides register/memory
inspection, private-memory edits, hardware breakpoints and single-step. See
[`SYSTEM/debug/README.md`](../../SYSTEM/debug/README.md) for commands and limits.
