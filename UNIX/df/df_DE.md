# df

Zeigt Größe, Belegung und freien Speicherplatz von Dateisystemen.

## Aufruf

```
df [-hkPT] [Datei ...]
```

## Optionen

| Option | Bedeutung |
| --- | --- |
| `-h` | Größen menschenlesbar ausgeben (`1K`, `234M`, `2G`) |
| `-k` | Größen in 1K-Blöcken ausgeben (Standard) |
| `-P` | POSIX-Ausgabeformat verwenden |
| `-T` | Dateisystemtyp mit ausgeben |
| `-?` | Hilfe anzeigen und beenden |

## Beschreibung

Ohne Argumente zeigt `df` alle angemeldeten RBF-Geräte an. Mit Dateiargumenten
wird jeweils das Gerät ausgegeben, auf dem die Datei liegt. Die Größen stammen
aus Sektor 0 und der Belegungstabelle des Rohgeräts. Verschiedene Gerätenamen
für denselben Datenträger (z. B. `/dd` und `/c0`) erscheinen jeweils einzeln.

## Beispiele

```
df
df -hT
df -P /dd/SYS
```
