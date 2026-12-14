# pd

Display current directory paths or detailed information for an open system path.

## Usage

```
pd [<system-path-number> | -d | -x | -a]
```

## Options

| Option | Description |
| --- | --- |
| `<system-path-number>` | Decimal system path number (from `paths`) to inspect in detail (targets with path reporting). |
| `-d` | Show the current data directory path (default when no argument is given). |
| `-x` | Show the current execution directory path. |
| `-a` | Show both data and execution directory paths (or all active standard paths on 68k). |
| `-?` | Display the usage summary and exit. |

## Description

`pd` shows the caller's current data directory (`-d`, default), execution directory (`-x`), or both (`-a`). On targets with system path reporting (ARM64, RV64, x86, ESP32), passing a decimal system path number obtained from `paths` displays the device name, access mode, reference count, SCF terminal parameters (for SCF paths), and every process holding local paths (`0`–`31`) or `data`/`exec` directory references to that system path.

## Examples

```
pd
pd -a
pd -x
pd 3
```
