# service

Zeigt den Port eines Netzwerkdienstes.

## Aufruf

```text
service name protocol
```

## Optionen

| Option | Beschreibung |
| --- | --- |
| `-?` | Zeigt die Aufrufsyntax. |

## Beschreibung

`service` nennt den üblichen Port eines Dienstes, zum Beispiel von `ssh`, `telnet` oder `http`. Als Protokoll wird `tcp` oder `udp` angegeben.

## Beispiele

```text
service telnet tcp
```

## Siehe auch

`proto`, `tcpcheck`
