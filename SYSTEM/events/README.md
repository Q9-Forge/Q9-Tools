# Qevents

German version: [README_de.md](README_de.md)

Shows the event table of the Q9-System or deletes a named event.
The delivered file is `Qevents`; the module header is `events`.

```
events              list the event table
events -h           values in hexadecimal
events -k[=]<name>  delete the named event
events -?           usage text
```

Every used entry shows its ID (event number in the high word, table index in
the low word), name, value, wait and signal increment and use count, in the
columns of the reference system. The table is read entry by entry with
`_os9_ev_info` (Q9-QCC PR #47).

The wait and signal increments are signed 16-bit values. `events` masks them
to 16 bits and extends the sign itself, so the result is the same whether the
compiler loads a `short` with or without sign extension (KNOWN_BUGS 15,
Q9-QCC PR #67); both variants were checked on 68k.

Build: `qmake -P AQQ all` in this directory.
