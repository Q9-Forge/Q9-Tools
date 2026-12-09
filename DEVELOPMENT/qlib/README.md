# qlib

Manage libraries consisting of consecutive ROF members:

```
qlib list library
qlib create output input...
qlib add library input output
qlib extract library member output
qlib remove library member output
qlib replace library member input output
```

Input objects and libraries are validated before copying each member. Output
must be a new path; existing files are not intentionally overwritten. Extract,
remove and replace require exactly one member with the specified PSECT name.
Replacement inserts the supplied ROF input at the selected member's position.
The order of members matters to the 68k linker. Indexed LIB-GEN archives are not
supported. A write failure removes the incomplete output when possible.

The host checks are in `DEVELOPMENT/rdump/test_rof.py`.
