# rdump

`rdump file.r` reads a ROF object or consecutive ROF members and prints the
member names, series, edition, type and section sizes. The shared reader supports
the Q9 68k series 249, QCC x86 series 999, and the native x86 9 and 9.2 profiles.
Malformed or unsupported members cause an error. Global symbols, external and
local reference records are shown with their raw type and value or offset.
Indexed LIB-GEN archives are not yet supported.

`python3 DEVELOPMENT/rdump/test_rof.py` runs the host-side boundary checks.
