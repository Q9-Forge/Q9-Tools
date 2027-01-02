# Qdir

German version: [README_de.md](README_de.md)

`Qdir` lists the contents of RBF directories on the Q9-System. The source file
and Q9 module are named `dir`; the delivered file name carries the `Q` prefix.

The current C implementation supports:

- `-?` help
- `-a` include dot-prefixed entries
- `-u` unformatted one-entry-per-line output
- `-s` preserve directory enumeration order
- `-d` mark directories with `/`
- `-e` show owner, date, permission attributes, descriptor sector and size
- `-r` recursive listing
- `-r=<num>` recursive listing limited to the requested depth (1--32)
- `-n` do not descend into directories during recursive listing
- `-z` and `-z=<file>` read directory paths from standard input or a file

`-x` is accepted for compatibility with execution-directory lookups.

Multiple directory operands are accepted and listed in the order given.
The unformatted form prints complete paths, and `-n -r` treats the directory
operand as a file-like entry instead of listing its contents. A recursive
depth of zero is rejected.

## Build

Build with `qmake` from the top of Q9-Tools; the finished `Qdir` module is
placed in the target `CMDS` directory of the Q9 SDK.

## ARM64 IOMan/RFM

The canonical source selects `dir_arm64.h` for the native ARM64 profile.
It opens directories with FAM_READ|FAM_DIR through IOMan, reads the server's
32-byte OS-9 directory records, and requests SS.FDInf metadata when needed.
There is no direct server or driver access in the utility.

```text
dir
dir /dd/subdir
dir -e /dd
dir -d /dd
dir -au /dd
```

Default operand: the current data directory. `-x` selects the execution
directory, including for relative operands.
Supported switches: `-?`, `-a`, `-u`, `-s`, `-e`, `-d`, including grouped flags.
Multiple absolute or relative directory operands are supported. Names are sorted by
default; `-s` preserves enumeration order. `-u` prints full paths, `-d` appends
slashes to directories, and `-e` displays owner, modification date, attributes,
opaque ID and byte size. The ID is a server identity, not a disk sector.
The current server synthesizes owner/attribute/date information; it does not
supply the host's full ownership/security model. No fake current time is shown.

The legacy RFM directory protocol represents names in 29 bytes. This port
rejects malformed records. Directories of any size are listed, memory for more
than 512 visible entries comes from the heap. All open paths are closed on
success or failure. A recursive listing goes on with the next directory after an
error and returns status 1. Path lists are not implemented on ARM64 and are
rejected.

The real-server suite `Q9-OS/kernel/ports/arm64/tests/rfm_test.py` verifies
sorting, hidden entries, subdirectories, metadata/permissions/sizes, markers,
multiple operands, errors and repeated closes.
