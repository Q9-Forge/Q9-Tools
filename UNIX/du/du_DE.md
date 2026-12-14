# du

Fasst den Speicherverbrauch von Dateien und Verzeichnissen zusammen.

## Aufruf

```
du [-abchks] [-d N] [Datei ...]
```

## Optionen

| Option | Bedeutung |
| --- | --- |
| `-a` | Auch einzelne Dateien ausgeben, nicht nur Verzeichnisse |
| `-b` | Scheinbare Dateigrößen in Bytes statt gerundeter Sektoren |
| `-c` | Gesamtsumme am Ende ausgeben |
| `-d N` | Verzeichnisse nur bis `N` Ebenen unter dem Argument ausgeben |
| `-h` | Größen menschenlesbar ausgeben (`1K`, `234M`, `2G`) |
| `-k` | Größen in KiB ausgeben (Standard) |
| `-s` | Nur eine Summe je Argument anzeigen |
| `-?` | Hilfe anzeigen und beenden |

## Beschreibung

Summiert rekursiv die Belegung der angegebenen Dateien und Verzeichnisse
(Standard: aktuelles Verzeichnis). Ohne `-b` wird jede Dateilänge auf
256-Byte-Sektoren aufgerundet.

## Beispiele

```
du -sh /dd/USR
du -ah -d 1 .
du -bc *.c
```
