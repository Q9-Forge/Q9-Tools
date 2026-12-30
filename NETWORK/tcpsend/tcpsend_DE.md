# tcpsend

Sendet eine Datei über TCP.

## Aufruf

```text
tcpsend host file [port]
```

## Optionen

| Option | Beschreibung |
| --- | --- |
| `-?` | Zeigt die Aufrufsyntax. |

## Beschreibung

`tcpsend` verbindet sich mit `host` und sendet den Inhalt von `file` unverändert. Der übliche Port ist 20001. Auf der Gegenseite nimmt `tcprecv` die Datei an, auf einem anderen Rechner zum Beispiel `nc -l 20001 > datei`. Die Daten werden nicht verschlüsselt; dafür gibt es `scp`.

## Beispiele

```text
tcpsend 192.168.1.20 /dd/readme.txt
tcpsend 192.168.1.20 /dd/readme.txt 5000
```

## Siehe auch

`tcprecv`, `scp`, `tftp`
