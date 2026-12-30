# tcpsend

Sends a file over TCP.

## Usage

```text
tcpsend host file [port]
```

## Options

| Option | Description |
| --- | --- |
| `-?` | Displays the syntax. |

## Description

`tcpsend` connects to `host` and sends the contents of `file` unchanged. The default port is 20001. `tcprecv` accepts the file on the other side, on another computer for example `nc -l 20001 > file`. The data is not encrypted; use `scp` for that.

## Examples

```text
tcpsend 192.168.1.20 /dd/readme.txt
tcpsend 192.168.1.20 /dd/readme.txt 5000
```

## See also

`tcprecv`, `scp`, `tftp`
