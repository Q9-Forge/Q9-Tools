# tmode

Inspect or change the options of an open SCF terminal path.

## Usage

```text
tmode [-w=<path>] [<option> ...]
```

## Options

| Option | Description |
|--------|-------------|
| `-w=<path>` | Select the SCF path number (`0`–`31`; default is `0`). |
| `-?` | Display the command syntax and options. |
| `upc` / `noupc` | Enable or disable uppercase character conversion. |
| `bsb` / `nobsb` | Enable or disable backspace-space-backspace erase sequence. |
| `bsl` / `nobsl` | Enable or disable backspace line erase. |
| `echo` / `noecho` | Enable or disable input character echoing. |
| `lf` / `nolf` | Enable or disable automatic line feed after carriage return. |
| `pause` / `nopause` | Enable or disable page pause (if supported by the driver). |
| `null=<val>` | Set the null padding count (`0`–`255`). |
| `page=<val>` | Set the page length (`pag=<val>` alias). |
| `bell=<val>` | Set the bell character. |
| `bse=<val>` | Set the backspace echo character. |
| `eof=<val>` | Set the end-of-file character (`0` disables it; also updates `endofile`). |
| `intr=<val>` | Set the keyboard interrupt character (`0` disables it). |
| `quit=<val>` | Set the keyboard quit character (`0` disables it). |
| `insm` / `noinsm` | Insert or overwrite characters |
| `moveleft=<val>` / `moveright=<val>` | Move left or right |
| `movebeg=<val>` / `moveend=<val>` | Move to start or end |
| `reprint=<val>` | Reprint through the cursor |
| `truncate=<val>` | Remove the rest of the line |
| `delchrl=<val>` / `delchru=<val>` | Delete left or under the cursor |
| `delwrdl=<val>` / `delwrdr=<val>` | Delete word left or right |
| `deline=<val>` | Clear the line |
| `insrtmode=<val>` | Toggle insert mode |
| `endofile=<val>` | End of file (1–31, 0 disables) |
| `endorec` | End of record (read-only) |

## Description

When invoked without setting options, `tmode` displays all current flags, character/numeric values (including the read-only `eor` field), and active input editing mappings for the selected SCF path (default path `0`).

Numeric and character values accept decimal numbers, `0x` hexadecimal numbers, caret control notation (`^C`, `^D`, `^H`, `^?`), and ASCII mnemonics (`NUL`, `EOT`, `BEL`, `BS`, `HT`, `LF`, `CR`, `ESC`, `DEL`). Changes apply to the open path and any duplicated or inherited references to it; invalid or unsupported settings leave the previous options unchanged.

## Shell navigation keys

The shell uses SCF's navigation map on HDMI, serial and SSH. Use
`tmode key=action` to change a binding on the current path, or
`tmode key=default` to restore it. Key and action names ignore case.

| Key | Default action |
| --- | --- |
| left / right | moveleft / moveright |
| home / end | movebeg / moveend |
| insert | insrtmode |
| delete | delchru |
| up / down | prev / next |

Choose any editing action above except endorec and endofile. The shell
also supports prev and next for command history. Tab requests completion
at the prompt. The control map shown above the shell keys describes
ordinary ReadLn. For example, `delchrl=DEL` maps byte 127, while
`delete=delchrl` makes the forward Delete key act like Backspace.
A terminal must send distinct sequences for those keys to be distinguished.

With Num Lock enabled, the numeric keypad enters digits and a decimal
point. With Num Lock off, the corresponding navigation keys use the
same bindings as the dedicated keys. Shift temporarily reverses Num Lock.

## Examples

```text
tmode
tmode noecho upc
tmode -w=1 nolf
tmode intr=3 quit=5
tmode eof=^D
tmode delchrl=^H deline=^U
```
