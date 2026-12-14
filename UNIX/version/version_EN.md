# version

Print system information.

## Usage

```
version [-amnrsv]
```

## Options

| Option | Description |
| --- | --- |
| `-a` | Print all available system information |
| `-m` | Print the machine hardware (CPU family) |
| `-n` | Print the network node host name |
| `-r` | Print the kernel release (`edition.revision` of `kernel`) |
| `-s` | Print the operating system name |
| `-v` | Print the system version (`edition` of `init`) |
| `-?` | Display help and exit |

## Description

Reports Q9 operating system and hardware details in the style of UNIX `uname`.
When invoked without options, all fields are printed (`-a`).

## Examples

```
version
version -sr
version -m
```
