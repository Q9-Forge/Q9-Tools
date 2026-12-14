# iniz

Initializes and attaches one or more Q9 system devices.

## Usage

```text
iniz [<opts>] {<devname>}
```

## Options

| Option | Description |
| --- | --- |
| `-k` | Keep attached without adding another attach reference (where supported) |
| `-z` | Read device names from standard input |
| `-z=<file>` | Read device names from `<file>` |
| `-?` | Show usage help |

## Description

`iniz` attaches each named system device via `attach()` (`I$Attach`), leaving the device attached and initialized after the command exits.

Device names may be supplied on the command line or read line by line using `-z` or `-z=<file>`. On targets supporting `FAM_ATTACH_ENSURE`, `-k` ensures the device remains attached without incrementing its attach reference count if it is already attached.

## Examples

```text
iniz w2
iniz -k /w2
iniz -z=devices.lst
```
