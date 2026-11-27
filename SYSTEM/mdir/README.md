# Qmdir

Q9 `mdir` command for displaying the resident module directory.
The generated output file is `Qmdir`; the module header name is `mdir`.

The directory copy is obtained with `F$GModDr`. The listing and extended
pointer metadata are functional. Header names and type/name filtering use
the Q9 kernel `F$CpyMem` service when available.
