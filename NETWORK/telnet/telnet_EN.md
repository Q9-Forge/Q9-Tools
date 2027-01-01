# telnet

Connects the terminal to a computer.

## Usage

```text
telnet host [port]
```

## Options

| Option | Description |
| --- | --- |
| `-?` | Displays the syntax. |

## Description

`telnet` opens a TCP connection, usually to port 23, and sends every key at once. Ctrl-] ends the session. With a port number it can also test other text services. The connection is not encrypted, including passwords; use `ssh` for that.

## Examples

```text
telnet 192.168.1.20
telnet 192.168.1.20 80
```

## See also

`ssh`, `tcpcheck`
