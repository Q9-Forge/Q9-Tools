# q9format

Inspect the SATA partition GUID or perform initial FAT32 formatting.

## Usage

```text
q9format [<guid>]
```

## Options

| Option | Description |
|--------|-------------|
| `(none)` | This command accepts no options; pass the 36-character partition GUID as the argument to confirm formatting. |

## Description

When invoked without arguments, `q9format` reads the partition ID of the SATA volume, prints the 36-character GUID, and exits without making changes.

When given the exact matching 36-character GUID (case-insensitive hexadecimal digits with hyphens), `q9format` performs an initial FAT32 format of the partition and mounts it. If the argument does not match the partition GUID, formatting is refused.

## Examples

```text
q9format
q9format 12345678-9abc-def0-1234-56789abcdef0
```
