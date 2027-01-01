# tftp

Überträgt eine Datei mit TFTP.

## Aufruf

```text
tftp host get remote local [port]
tftp host put local remote [port]
```

## Optionen

| Option | Beschreibung |
| --- | --- |
| `get` | Holt eine Datei vom Server. |
| `put` | Sendet eine Datei zum Server. |
| `-?` | Zeigt die Aufrufsyntax. |

## Beschreibung

`tftp` überträgt Dateien unverändert (Modus `octet`) in Blöcken von 448 Byte und wiederholt verlorene Pakete. Der Server muss die Option `blksize` kennen; das ist bei den üblichen Servern der Fall. TFTP kennt weder Anmeldung noch Verschlüsselung.

## Beispiele

```text
tftp 192.168.1.20 get kernel.bin /dd/kernel.bin
tftp 192.168.1.20 put /dd/log.txt log.txt
```

## Siehe auch

`scp`, `wget`
