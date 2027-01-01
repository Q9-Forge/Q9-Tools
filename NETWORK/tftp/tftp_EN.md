# tftp

Transfers a file with TFTP.

## Usage

```text
tftp host get remote local [port]
tftp host put local remote [port]
```

## Options

| Option | Description |
| --- | --- |
| `get` | Fetches a file from the server. |
| `put` | Sends a file to the server. |
| `-?` | Displays the syntax. |

## Description

`tftp` transfers files unchanged (mode `octet`) in blocks of 448 bytes and repeats lost packets. The server must support the `blksize` option, as the usual servers do. TFTP has neither a login nor encryption.

## Examples

```text
tftp 192.168.1.20 get kernel.bin /dd/kernel.bin
tftp 192.168.1.20 put /dd/log.txt log.txt
```

## See also

`scp`, `wget`
