# tmode on ARM32, ARM64, RISC-V, x86, x86-64 and ESP32

Inspect or change the options of an open SCF path. Default path: 0.
The command is packaged as the lowercase `tmode` module from this canonical
Q9-Tools source. The older 68k utility under Q9-OS/cmds is unchanged.

```text
tmode
tmode noecho upc
tmode noupc echo
tmode -w=1 nolf
tmode intr=0 quit=0
tmode intr=3 quit=5
tmode eof=ESC
tmode eof=^D
tmode delchrl=^H deline=^U
tmode insm moveleft=^B moveright=^F
tmode delchru=DEL
tmode delchrl=DEL
tmode delete=delchrl
tmode delete=default
```

Flags: `upc`, `bsb`, `bsl`, `echo`, `lf`, `insm`, prefixed with `no` to disable.
Values: `null`, `page` (`pag` alias), `bell`, `bse`, `eof`, `intr`, `quit`.
Values accept decimal, `0x` hexadecimal, caret controls and common ASCII names.
`eor` is displayed but read-only. The mapping display includes implemented
editing functions. See the [command reference](tmode_EN.md) for all mappings.
EOF changes update the input map as well as the EOF field. `eof=0` disables it.

The C runtime uses the same 560-byte option record across these targets.
A change affects the open path and all duplicate or inherited references
to it. Independent opens keep their own options. The end-of-record key
is read-only. Invalid settings leave the previous options intact.

## Binary input

Read bypasses editing. Disable interrupt and quit handling for a binary
transfer to keep bytes 3 and 5 in the input stream. Restore the original
options on success and on error. Keep the record size and input map intact.

```c
#include <modes.h>
#include <sg_codes.h>

error_code read_binary(path_id path, void *buffer, u_int32 *count)
{
    scf_path_opts saved, raw;
    error_code err = _os_gs_popt(path, &saved);
    if (err) return err;

    raw = saved;
    raw.pd_echo = raw.pd_alf = raw.pd_case = 0;
    raw.pd_pause = raw.pd_nulls = 0;
    raw.pd_intr = raw.pd_quit = 0;
    err = _os_ss_popt(path, &raw);
    if (err) return err;

    err = _os_read(path, buffer, count);
    error_code restore = _os_ss_popt(path, &saved);
    return err ? err : restore;
}
```

For a multi-frame transfer, save and set once before the loop and restore
once after it. Use ReadLn only when record editing is desired.
