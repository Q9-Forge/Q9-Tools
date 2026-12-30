# tcprecv

Empfängt eine Datei über TCP.

## Aufruf

```text
tcprecv file [port]
```

## Optionen

| Option | Beschreibung |
| --- | --- |
| `-?` | Zeigt die Aufrufsyntax. |

## Beschreibung

`tcprecv` wartet auf eine einzelne Verbindung und schreibt die empfangenen Daten unverändert nach `file`. Der übliche Port ist 20001. Jeder Rechner im Netz kann die Verbindung aufbauen, die Daten sind nicht verschlüsselt. Ctrl-C bricht das Warten ab.

## Beispiele

```text
tcprecv /dd/new.txt
```

## Siehe auch

`tcpsend`, `scp`
