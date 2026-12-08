# Q9/x86 port status

## SYSTEM checkpoint 2026-12-08

With the current `qclib-native-candidate.r`, `sh tools/build_x86_objects.sh --only SYSTEM/`
builds 49 of 52 sources and produces 40 private diagnostic links. `SYSTEM/echo` and
`SYSTEM/procs` compile
and links in this profile. These are not loadable Q9 modules: x86 startup, data addressing,
loader integration and target service validation remain outstanding.

`debug` and `tmode` need target interfaces, and `pwd` needs its target interface.
`free` now compiles with integer arithmetic but its fallback requires `_os9_gs_free`,
whose x86 status service remains unverified. Nine additional sources compile but
have unresolved runtime symbols; see `out/x86-objects/link-summary-partial.tsv` for the
current details. The common sources and 68k/ARM64 build paths remain in use.

`procs.c` also compiles to a 68k object with QCC (`--no-optimizer`). ARM64
still needs its target SDK headers for a comparable build. On x86 the I/O manager
retains directory handles, while no pathname query was found in the documented
service interface; `pwd` needs a verified way to reconstruct or obtain the path.

Checkpoint: 2026-11-18. The task covers Q9-Tools and the compiler/runtime
needed by them. Kernel sources are used only as ABI evidence.

## Reproducible inventory, objects and diagnostic links

Run from the Q9-Tools root:

```sh
sh tools/build_x86_objects.sh
# A focused rebuild keeps the full report and writes separate partial reports:
sh tools/build_x86_objects.sh --only SYSTEM/ident
```

The builder covers 82 C translation units in `SYSTEM`, `NETWORK` and `DEVELOPMENT` (`iso2kr`, `kr2iso`),
including `mbr`, `iso2kr` and `kr2iso`. Every translation unit has a distinct
output, including the RPC client/server pairs. Example and scratch C files are
not command targets.

The latest checkpoint builds **82/82 private x86 ROF objects**, with **42
successful private diagnostic links** against the CLib candidate. These
numbers describe compilation/linking, not installed or runnable Q9/x86 tools.

Reports are under `build/x86-objects/`:

- `inventory.tsv`: all tool directories.
- `summary.tsv`: each source's object result; the neighboring `.log` has the
  complete diagnostics.
- `link-summary.tsv`: private link result and unresolved-symbol diagnostic.
- Per-source `.r`, `.qmod`, `.link.log` and retained preprocessed C/IR.

The script returns nonzero when compilation or a diagnostic link remains
blocked. A linked `.qmod` is a diagnostic link output.

## Compiler and shared source work

The Q9/x86 QCC profile selects QIRX86 and QRX86. The driver supplies
`__Q9_X86__` and uses the local public headers plus Q9DEFS.

QIRX86 now has cdecl entry adapters and callback entries, correct call
cleanup and argument order, relative function pointers, global initializers,
local arrays, pointer arithmetic and byte/word access. Unsupported IR fails
with a diagnostic; debug integer output is explicitly unsupported.

The common C frontend now accepts field addresses, sizeof dereferenced
variables, hexadecimal/suffixed case constants, and character case constants.
Standard character escapes are decoded consistently. The existing 32-field
structure limit is preserved in the canonical action source. Historical K&R
main declarations and selected unsupported C idioms in tools were modernized
without adding CPU conditionals to generic command logic.

SDK-backed file-mode constants, socket options and interface/database
structures were added to the shared headers. x86 `path_id` is explicitly 32 bit;
the existing 68k `path_id` declaration is retained for a separate ABI audit.

## CLib and executed checks

The x86 CLib contains character/string/integer functions, a reusable 64-KiB
arena allocator, unbuffered streams, printf/fprintf/sprintf integer/string
formatting, qsort and bsearch, plus IPv4 address conversion and byte-order
functions. See the CLib README for reproducible checks and unsupported
interfaces.

QEMU executes code produced by QCC/QRX86/QLX86 for call ABI, callbacks,
arrays/fields/pointers, integer formatting, allocation and sorting. A host
adapter check covers short stream transfers, EOF/error, pushback and seeks.
The existing frontend smoke checks also pass.

`ident` and `fixmod` now access module files by bytes, using separate Q9/68k
and Q9/x86 field positions and byte order. Their name handling, option edits,
header parity and CRC were checked against local fixtures of both formats.

## Remaining work

- Genuine Q9/x86 startup and process-local data addressing/relocations. The
  present prototype assumes code/data/BSS in one test image; the real loader
  requires its own data-area ABI.
- Loader validation and a full linkable object/library/module path.
- Complete Q9/x86 file/process/module/event services. The separate edition-1
  path candidate supports reading/writing/seeking, creating files and truncating
  existing files with `SS_Size`. Append is still unsupported. Module link/unlink,
  external-memory copying and process/module-directory block builders are
  checked against a mock trap, not a guest kernel.
- Socket, network database, RPC and XDR implementations. Missing declarations
  are not replaced by functions that pretend to succeed.
- Architecture-aware process/module/directory runtime support. The 68k layouts
  cannot be copied into x86 kernel interfaces. All existing C targets, including
  `iso2kr` and the three repaired RPC server sources, now compile. RPC server
  sources share local protocol declarations with their clients.
- Commands whose C sources are absent need a dedicated Q9 implementation; a
  68k binary cannot be relinked into an x86 program.

No x86 executable installation profile is advertised while these requirements
remain open.

## 2026-11-18 continuation

- Fixed addresses of fields after array indexing in the shared frontend.
  QEMU checks include the x86 process-prefix and module-directory offsets.
- Fixed initialized-data labels following BSS in QRX86. This corrected static
  IPv4 conversion buffers and prevented overlap with stream bookkeeping.
- `qid` now decodes common headers, executable fields and ROF fields explicitly;
  68k driver/descriptor/config extensions use fixed byte offsets as well.
  Native fixture checks cover both module byte orders and ROF on a 64-bit host
  (`python3 tools/tests/check_qid_formats.py`).
- x86 `qid` uses `F$CpyMem` service 9 through the candidate runtime, preserving
  the distinct 68k assembly wrapper. Kernel pointers are never directly read.
- `F$Exit` block construction, `atexit` callback order and Attach/Detach packed
  fields pass the QEMU mock checks. Actual termination and device binding
  still need guest validation. The runtime provides `exit`/`atexit` and closes
  streams during normal exit.
- Startup, register/global-data conventions and loader relocations remain open.
- Added Gregorian calendar arithmetic and edition-1 `F_TIME`/`F_STIME`/`F_SLEEP`.
  QEMU checks include 2000-02-29, normalization, negative timestamps and signed
  32-bit boundaries. `localtime` currently uses UTC; TZ/DST remains unsupported.
- The frontend now accepts matching repeated extern prototypes followed by a
  definition, while rejecting conflicting parameter types. QEMU covers calls
  before and after the definition; existing frontend smoke checks pass.
- Q9/x86 `fd_stats` is 48 bytes with 32-bit epoch timestamps, rather than
  the 256-byte legacy RBF sector. `touch` uses its native `mtime` field. Descriptor
  GetStat/SetStat argument blocks and preserved metadata pass mock checks.
- Corrected x86 directory/nonshare/public permission bits against `modes.h`:
  directory `0x8000`, nonshare `0x4000`, public read/write/execute
  `0x100`/`0x200`/`0x400`. 68k constants remain in their separate branch. Sleep
  seconds no longer assume a fixed 60-Hz kernel clock.
- Added packed `F$Load` and `F$GBlkMp` candidates, plus `fstat`/`stat`/`chmod`
  and directory creation. Mock checks cover permissions, file size, ownership,
  timestamps and descriptor block address. `st_dev`/`st_rdev` are zeroed.
- `chown` follows the 68k read/modify/write logic with x86 16-bit group/user
  fields. The command now parses `group.user` with overflow rejection and accepts
  `-z` without additional filename arguments. Native checks cover both widths:
  `python3 tools/tests/check_chown_owner.py` (all ownership calls are mocked).
- Corrected `makdir`'s swapped access/permission arguments and execution-mode bit.
  Explicit initial directory size is still unsupported by the candidate.
- The builder writes `unresolved.tsv` (every source/symbol pair) and
  `missing-symbols.tsv` (per-symbol counts), using the series-999 private ROF
  format only.
- Open directory ABI issue: Q9/x86 RBF directory records are 64 bytes with
  44 name bytes, whereas the 68k structure has 32-byte records. PCF uses DOS
  records. The current directory runtime and `qid` scanning still need
  file-manager-aware handling; the 68k raw structure must not be reused.
- Portable memory XDR is implemented and exercised through QCC/QRX86/QLX86
  under QEMU: signed/unsigned integers, padded opaque bytes, strings, arrays,
  optional objects and freeing decoded allocations. Fixtures compare fixed
  network bytes, round-trip callback data and reject short/oversized inputs.
  Wire specification: RFC 4506.
- NetDB investigation: `inetdb` data modules plus resolver services are used
  alongside `netdb.h` trap module (`#9`) and function codes. Runtime binding
  needs the Q9/x86 trap/ABI integration; no fake successful resolver or route
  functions were substituted.
