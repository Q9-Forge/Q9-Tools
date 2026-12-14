# deiniz

Detach attached system devices.

## Usage

```text
deiniz [<opts>] {<devname>}
```

## Options

| Option | Description |
| --- | --- |
| `-z=<file>` | Read device names from `<file>` (one per line) |
| `-z` | Read device names from standard input (one per line) |
| `-?` | Show usage summary |

## Description

`deiniz` looks up each named device in the Q9 device table and detaches it from the system. Device names can be passed directly as arguments or supplied via a list file (`-z=<file>`) or standard input (`-z`).

Exit status is `0` if all devices were detached successfully, and `1` if any device could not be accessed or detached.

## Examples

```text
deiniz /t1
deiniz /r0 /r1
deiniz -z=devices.lst
```
