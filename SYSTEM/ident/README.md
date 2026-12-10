# Qident

German version: [README_de.md](README_de.md)

Q9 command `ident` for showing module headers. The module name is `ident`;
the generated output file is `Qident`.

Reads the Q9 module header from files and shows name, size, edition,
type/language, access, execution offset, data size and stack size.

## Format recognition

`ident` recognizes ELF32 and ELF64 headers on all three targets, showing byte order,
file type, machine number and known processor names. Invalid identification bytes and
truncated headers are rejected. ELF recognition identifies a file header; it does not
validate the complete file or establish that a target can execute it.

The file reader also recognizes ROF object files and the library sync word
`2D00D5BC`. For libraries only the format is identified so far; index,
version, library name and module count are not decoded yet. A file with
several consecutive supported ROF members is listed as a concatenated ROF
library. Member boundaries are determined from the ROF tables and section sizes;
unsupported variants and truncated members are rejected.

Compact 8-bit modules have their own 9-byte header with sync word `$87CD`;
`ident` recognizes it and checks its header check byte. The Q9/68k and Q9/x86
header format uses `$4AFC` (on little-endian systems the bytes `FC 4A`) and
has a longer structure. These sync words tell the header families apart. For
more detailed ELF/ROF and module reports with type-dependent header
extensions, use `qid`.

Recognition is separate from the planned library support in `ql68`.

## Q9/68k

Built with `qmake -P AQQ all` against the Q9 C library. Its `stdint.h` has no
`UINT32_C`, `uint64_t` and `UINT32_MAX` yet; `ident.c` defines a fallback for
`UINT32_C` before it includes the shared parser and checks the file size
without 64-bit types.

## Native 64-bit resident modules

The ARM64 and RV64 builds compile this canonical source with a resident reader
in `ident_native64.h`. It reports the common module fields in a stable order:
name, size, owner, CRC and verification, header parity and verification,
edition, type/language and attributes/revision, permissions, followed by
execution/data/stack/initialization/reference offsets for executable modules.
The footer interprets type, language and attributes. Numeric fields normally
show both hexadecimal and decimal values; `-h` selects hexadecimal.

```text
ident -m init
ident -m ident
ident -mq init kernel
ident -ms init
ident -mh q9sh
```

`-m` selects resident modules, `-q` prints one line per module, and `-s`
prints quick output only for modules with bad CRCs. A failed parity or CRC
check returns failure status. Options may be combined or placed after names.
Unsupported options report an error. Without `-m`, absolute files are read
through IOMan/RFM, e.g. `ident /dd/module`. Existing non-ARM64 profiles are retained.

CRC-24 is recomputed over every module byte, including the stored CRC;
header parity is checked separately. Reads use the kernel's bounded module
snapshot service, without changing links or directly mapping kernel memory.
The object-code description comes from the current validated Q9 boot profile;
the module header itself contains the port-specific Q9 sync word.
The file parser is verified against representative ARMv7, PowerPC and x86 modules.
Exact ARM-specific output beyond the shared Utilities Reference is not claimed.

## Legacy module files on the host

The read-only parser in `include/q9_module_ident.h` is shared by host file
inspection and the ARM64 resident reader. It decodes bytes explicitly and
checks bounds, module names, header parity and CRC-24 independently.

Supported profiles are Q9 6809 compact (9-byte header), 68k (48-byte common
header), x86 revision 1 (80 bytes) and revision 2 (88 bytes), ARM revision 2
(88 bytes), RISC-V 64 revision 2 (88 bytes), and big-endian PowerPC revision 2
(88 bytes). Unknown revisions
are rejected rather than interpreted using a guessed layout. ARM is reported
as `ARM32/ARM64 unspecified`; the sync establishes the container family,
not instruction-set compatibility. Non-object languages do not imply a CPU.

Host usage (Xcode Clang on macOS):

```sh
xcrun clang -std=c11 -Wall -Wextra -Werror SYSTEM/ident/ident.c -o /tmp/q9-ident
/tmp/q9-ident /path/to/module
/tmp/q9-ident -q /path/to/module
python3 SYSTEM/ident/tests/module_formats_test.py [optional-reference-module ...]
```

The host reports the first module in a file. Concatenated module scanning is
not implemented. Q9 supports both resident `-m` inspection and files through IOMan/RFM. Inspection never loads or
executes foreign code. A CRC or parity failure produces a nonzero exit status.

The tests include synthetic profiles, independent parity/CRC failures,
truncation and invalid name offsets, plus a published 6809 CRC codeword.

Native ARM64 relative file names now resolve against the process's current data
directory. With the default RFM share, `ident init.mod` works from `/dd`.
`chd` changes that directory, while resident `ident -m init` is independent
of file directories. Disk-backed execution/search remains separate work.
