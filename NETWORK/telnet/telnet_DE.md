# telnet

Verbindet das Terminal mit einem Rechner.

## Aufruf

```text
telnet host [port]
```

## Optionen

| Option | Beschreibung |
| --- | --- |
| `-?` | Zeigt die Aufrufsyntax. |

## Beschreibung

`telnet` baut eine TCP-Verbindung auf, üblicherweise zu Port 23, und überträgt jede Taste sofort. Ctrl-] beendet die Sitzung. Mit einer Portangabe lassen sich auch andere Textdienste prüfen. Die Verbindung ist nicht verschlüsselt, auch Kennwörter nicht; dafür gibt es `ssh`.

## Beispiele

```text
telnet 192.168.1.20
telnet 192.168.1.20 80
```

## Siehe auch

`ssh`, `tcpcheck`
