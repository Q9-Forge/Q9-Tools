# paths

List open system paths or inspect path details for named files or devices.

## Usage

```
paths [<opts>] [<path>...]
```

## Options

| Option | Description |
| --- | --- |
| `-h` | Format numeric values in hexadecimal. |
| `-?` | Display the usage summary and exit. |

## Description

When invoked without arguments on targets that support system path reporting (ARM64, RV64, x86, ESP32), `paths` lists open system paths with their system path number, device name, access mode (`r`, `w`, `x`), and reference count; individual system path numbers can then be inspected with `pd`. When given one or more `<path>` arguments, `paths` opens each for reading and prints its local path number, device name, initial offset, and file size (`0` if unavailable).

## Examples

```
paths
paths -h
paths /dd/startup
```
