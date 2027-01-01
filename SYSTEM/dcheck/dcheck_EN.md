# dcheck

Check basic RBF volume parameters on a device (read-only).

## Usage

```text
dcheck [<opts>] {<device>}
```

## Options

| Option | Description |
| --- | --- |
| `-q` | Quiet mode; suppress normal parameter output and print errors only |
| `-?` | Show usage summary |

## Description

`dcheck` opens each specified device in read-only mode, reads sector 0, and displays the volume name, total sector count, cluster size, and bitmap size in bytes. If any of these fundamental parameters is zero or the sector cannot be read, `dcheck` reports an error and exits with status `1`.

This implementation is strictly read-only; repair options are not enabled.

On the 64-bit systems the `@` after the device name is optional. Only classic RBF volumes are checked, not those in OS-9000 format.

## Examples

```text
dcheck /h0@
dcheck -q /dd@ /h0@
```
