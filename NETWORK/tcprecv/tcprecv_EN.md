# tcprecv

Receives a file over TCP.

## Usage

```text
tcprecv file [port]
```

## Options

| Option | Description |
| --- | --- |
| `-?` | Displays the syntax. |

## Description

`tcprecv` waits for a single connection and writes the received data unchanged to `file`. The default port is 20001. Any computer on the network can connect, and the data is not encrypted. Ctrl-C ends the wait.

## Examples

```text
tcprecv /dd/new.txt
```

## See also

`tcpsend`, `scp`
