# Qprocs

Q9 `procs` command for displaying the active process table.
The generated output file is `Qprocs`; the module header name is `procs`.

The implementation uses `F$GPrDBT` and `F$GPrDsc` to copy process descriptors
into the user address space. Kernel pointers in a copied descriptor are
displayed as addresses without direct user-space dereferencing.
