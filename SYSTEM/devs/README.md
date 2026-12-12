# Qdevs

German version: [README_de.md](README_de.md)

Displays the system device table of the Q9-System.
The delivered file is `Qdevs`; the module header is `devs`.

```
devs        list the used entries of the device table
devs -?     usage text
```

## Q9/ARM64

Run `devs` to list initialized devices. Use `devs -a` to include idle
descriptors and selectors. Neither command opens the devices it reports.

| Column | Meaning |
| --- | --- |
| Device | Descriptor name with a leading slash |
| Driver | Driver module, or a dash for devices such as pipes |
| Manager | File manager module |
| Paths | Distinct open system paths |
| Refs | References to those paths, including duplicates and inherited paths |
| Attach | Explicit attachments held by commands such as `iniz` |
| Status | Active for a registered device, Idle for a descriptor alone, Selector for a descriptor such as `/w` |

On a freshly booted Pi 400, run `iniz w2`, `devs`, `deiniz w2` and
`devs` to see the device appear and disappear. Run
`devs >/w2` with the window attached to see the output path itself.
The ARM64 command requires a kernel and IOMan with Q9A_DEVICE support.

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
