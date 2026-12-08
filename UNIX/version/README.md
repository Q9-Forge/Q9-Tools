# Qversion

German version: [README_de.md](README_de.md)

`Qversion` is the UNIX `version` for Q9, part of the group [UNIX](../README.md). The module is
named `version`, the module file `Qversion`.

Print system information (without options: all).

## Usage

```
Usage:    version [-amnrsv]
Purpose:  print system information (without options: all)
     -a   print all information
     -m   print the machine (CPU family)
     -n   print the network node host name
     -r   print the kernel release (edition.revision of the kernel module)
     -s   print the operating system name
     -v   print the system version (edition of the init module)
```

## Build

Built with `qmake -P AQQ` from the Q9-Tools root or from this directory; the module
goes to `$(TARGET_OUTPUT_DIR)` of the profile (68k).
