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
