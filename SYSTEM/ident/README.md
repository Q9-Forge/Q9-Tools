# Qident

Q9-Befehl `ident` zur Anzeige von Modulheadern. Der Modulname ist `ident`,
die erzeugte Ausgabedatei heißt `Qident`.

Liest den Q9-Modulheader aus Dateien und zeigt Name, Größe, Edition,
Typ/Sprache, Zugriff, Ausführungsoffset, Datengröße und Stackgröße an.

## Formaterkennung

`ident` erkennt zusätzlich ELF, ROF-Objektdateien und das libgen-Syncwort
`2D00D5BC`. Für libgen wird derzeit nur das Format identifiziert; Index,
Version, Bibliotheksname und Modulanzahl werden noch nicht dekodiert. Eine
Datei mit mehreren eingebetteten ROF-Syncwörtern wird als mögliche
zusammengefügte ROF-Bibliothek markiert. Das ist ausdrücklich ein Hinweis,
keine sichere Archivvalidierung, weil ein Syncwort auch in Nutzdaten
vorkommen kann.

Kompakte 8-Bit-Module haben ein eigenes 9-Byte-Kopfformat mit Syncwort
`$87CD`; `ident` erkennt und prüft dessen Header-Checkbyte. Das
Q9/68k- und Q9/x86-Kopfformat verwendet `$4AFC` (auf Little-Endian-Systemen
als Bytes `FC 4A`) und hat eine längere Struktur. Diese Syncwörter
unterscheiden die Headerfamilien. Für detailliertere ELF-/ROF- und
Modulberichte mit typabhängigen Header-Erweiterungen steht `qid` zur Verfügung.

Die Erkennung ist von der geplanten libgen-Unterstützung in `ql68` getrennt.

## ARM64 resident modules

The ARM64 build compiles this canonical source with a resident-reader adapter
in `ident_arm64.h`. It follows the report order and labels in Microware's
[Utilities Reference, ident, pp. 167–169](https://manualzz.com/doc/o/1f59qh/microware-utilities-reference-manual-chapter-1--utilities):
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
The AArch64 object-code description comes from the current validated Q9 boot
profile; the common header itself contains no verified ARM processor ID.
The file parser is verified against public XiSys ARMv7, PowerPC and x86 `install` modules.
Exact ARM-specific output beyond the shared Utilities Reference is not claimed.

## Foreign OS-9 files on the host

The read-only parser in `include/q9_module_ident.h` is shared by host file
inspection and the ARM64 resident reader. It decodes bytes explicitly and
checks bounds, module names, header parity and CRC-24 independently.

Supported profiles are 6809 compact (9-byte header), 68k (48-byte common
header), x86 revision 1 (80 bytes) and revision 2 (88 bytes), ARM revision 2
(88 bytes), and big-endian PowerPC revision 2 (88 bytes). Unknown revisions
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

References: [OS-9 signatures](https://raw.githubusercontent.com/file/file/master/magic/Magdir/os9),
[GNU OS-9000 i386 header](https://gnu.googlesource.com/binutils-gdb/+/refs/heads/gdb-csl-20060226-branch/include/os9k.h),
and [XiSys evaluation modules](https://www.xisys.de/en/downloads/).
The tests include synthetic profiles, independent parity/CRC failures,
truncation and invalid name offsets, plus a published 6809 CRC codeword.
Vendor reference binaries remain outside the source tree.

Native ARM64 relative file names now resolve against the process's current data
directory. With the default RFM share, `ident init.mod` works from `/dd`.
`chd` changes that directory, while resident `ident -m init` is independent
of file directories. Disk-backed execution/search remains separate work.
