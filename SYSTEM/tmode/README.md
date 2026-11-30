# tmode (native ARM64)

Inspect or change the options of an open SCF path. Default path: 0.
The command is packaged as the lowercase `tmode` module from this canonical
Q9-Tools source. The older 68k utility under Q9-OS/cmds is unchanged.

```text
tmode
tmode noecho upc
tmode noupc echo
tmode -w=1 nolf
tmode eof=ESC
tmode eof=^D
tmode delchrl=^H deline=^U
```

Flags: `upc`, `bsb`, `bsl`, `echo`, `lf`, prefixed with `no` to disable.
Values: `null`, `page` (`pag` alias), `bell`, `bse`, `eof`.
Values accept decimal, `0x` hexadecimal, caret controls and common ASCII names.
`eor` is displayed but read-only. The mapping display includes implemented
editing functions. Mapping changes use `delchrl=`, `deline=` or `endofile=`;
EOF changes update the input map as well as the EOF field. `eof=0` disables it.

The native `_os_gs_popt`/`_os_ss_popt` adapters use I$GetStt/I$SetStt with a
560-byte option buffer. All parameters are parsed before setting anything.
The kernel checks buffers, SCF validates the complete candidate, and rejected
updates leave the path unchanged. Separate opens have independent options;
dup and inherited references share them. Changes disappear at last close.
Descriptor defaults are unchanged. Paging and other unsupported settings are
rejected; `normal`, general mapping syntax and mapped strings are not yet
implemented. This is a supported subset, not complete Microware tmode.

Options affect SCF cooked ReadLn/formatted WritLn behavior. Raw transfers and
the shell's own raw editing preserve bytes. Standard paths 0, 1 and 2 currently
come from separate opens, so choose `-w=1` for formatted stdout settings.
Read-only EOR, runtime fields, unsupported options and mapped pointers cannot
be replaced. Changing a path during a pending read returns device busy.

[Microware utility syntax](https://manualzz.com/doc/o/1f59qh/microware-utilities-reference-manual-chapter-1--utilities)
provides the reference for flag/no-flag and value syntax. The native structure
and status-code ABI remain Q9-specific.
