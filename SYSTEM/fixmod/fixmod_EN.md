# fixmod

Updates Q9 module header fields and recalculates header parity and module CRC.

## Usage

```text
fixmod [<opts>] {<module>}
```

## Options

| Option | Description |
| --- | --- |
| `-u` | Recompute module CRC and header parity |
| `-ur[=]<rev>` | Set module revision number (hexadecimal) |
| `-ue[=]<edition>` | Set module edition number (hexadecimal) |
| `-up[=]<perm>` | Set module access permission bits (hexadecimal) |
| `-us[=]<size>` | Set program stack size in bytes (hexadecimal; program/subroutine modules only) |
| `-?` | Show usage help |

## Description

`fixmod` edits Q9 module files in place, updating header parity and the 24-bit module CRC whenever `-u` or any header-modification option is given. Both big-endian (68k) and little-endian module headers are supported.

Numeric values for `-ur`, `-ue`, `-up`, and `-us` are parsed as hexadecimal and may follow `=`, appear directly after the option, or be passed as the next argument. Field updates apply to the next module operand and are cleared afterward, while `-u` stays active for all following modules.

## Examples

```text
fixmod -u myprog
fixmod -ue=10 -ur=2 myprog
fixmod -up 0555 -us 4000 myprog
```
