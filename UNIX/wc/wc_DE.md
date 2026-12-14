# wc

Zählt Zeilen, Wörter und Bytes in Dateien oder der Standardeingabe.

## Aufruf

```
wc [-clmwL] [Datei ...]
```

## Optionen

| Option | Bedeutung |
| --- | --- |
| `-c` | Anzahl der Bytes ausgeben |
| `-l` | Anzahl der Zeilen ausgeben |
| `-m` | Anzahl der Zeichen ausgeben |
| `-w` | Anzahl der Wörter ausgeben |
| `-L` | Länge der längsten Zeile ausgeben |
| `-?` | Hilfe anzeigen und beenden |

## Beschreibung

Zählt Zeilen, Wörter und Bytes für jede angegebene Datei oder bei `-` bzw.
ohne Dateiargument für die Standardeingabe. Ohne Optionen werden Zeilen, Wörter
und Bytes ausgegeben; bei mehreren Dateien folgt eine Summenzeile. `CR`, `LF`
und `CR LF` zählen jeweils als ein Zeilenende.

## Beispiele

```
wc notizen.txt
wc -l *.c
cat log.txt | wc -w
```
