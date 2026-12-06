# Qdevs

German version: [README_de.md](README_de.md)

Displays the system device table of the Q9-System.
The delivered file is `Qdevs`; the module header is `devs`.

```
devs        list the used entries of the device table
devs -?     usage text
```

## Q9/68k

Size, number and address of the table come from the system globals
(`_getsys`); the table itself and the names of the descriptor, driver and file
manager modules are copied from system memory with `Q$CpyMem`
(`devs_cpymem.a`, the same wrapper as in `qid`). Every used entry (driver set,
use count not 0) shows device, driver, file manager, static storage of the
driver ("Data Ptr") and use count, in the columns of the reference system.
The title line names the number of entries; the system name of the reference
title is not shown.

Build: `qmake -P AQQ all` in this directory.

## Q9/x86

Shows the address of the device list (`Q$GetDL`).
