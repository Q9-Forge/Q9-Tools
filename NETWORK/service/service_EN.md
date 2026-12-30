# service

Displays the port of a network service.

## Usage

```text
service name protocol
```

## Options

| Option | Description |
| --- | --- |
| `-?` | Displays the syntax. |

## Description

`service` prints the usual port of a service, for example `ssh`, `telnet` or `http`. The protocol is `tcp` or `udp`.

## Examples

```text
service telnet tcp
```

## See also

`proto`, `tcpcheck`
