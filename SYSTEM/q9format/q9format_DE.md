# q9format

SATA-Partitions-GUID anzeigen oder eine erstmalige FAT32-Formatierung durchführen.

## Aufruf

```text
q9format [<guid>]
```

## Optionen

| Option | Bedeutung |
|--------|-----------|
| `(keine)` | Dieser Befehl kennt keine Optionen; zur Bestätigung der Formatierung wird die 36-stellige Partitions-GUID als Argument übergeben. |

## Beschreibung

Ohne Argumente liest `q9format` die Partitions-ID des SATA-Datenträgers, gibt die 36-stellige GUID aus und beendet sich ohne Änderungen.

Wird exakt die passende 36-stellige GUID übergeben (Hexadezimalziffern unabhängig von Groß-/Kleinschreibung mit Bindestrichen), führt `q9format` die erstmalige FAT32-Formatierung der Partition durch und bindet sie ein. Stimmt das Argument nicht mit der Partitions-GUID überein, wird die Formatierung verweigert.

## Beispiele

```text
q9format
q9format 12345678-9abc-def0-1234-56789abcdef0
```
