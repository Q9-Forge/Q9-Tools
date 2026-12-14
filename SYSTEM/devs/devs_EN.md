# devs

Displays the Q9 system device table.

## Usage

```text
devs [<opts>]
```

## Options

| Option | Description |
| --- | --- |
| `-a` | Include idle descriptors and selectors (native device-report targets) |
| `-?` | Show usage help |

## Description

`devs` lists entries from the system device table without opening the reported devices.

On native targets with device reporting (`ARM64`, `x86`, `Xtensa`), `devs` displays initialized devices with columns for `Device`, `Driver`, `Manager`, `Paths`, `Refs`, `Attach`, and `Status` (`Active`, `Idle`, or `Selector`). Passing `-a` includes idle descriptors and selectors such as `/w`.

On 68k, `devs` reads the system device table from system globals and copies descriptor, driver, and file manager module names from system memory, printing `Device`, `Driver`, `File Mgr`, `Data Ptr`, and `Links` for all active entries.

## Examples

```text
devs
devs -a
devs >/w2
```
