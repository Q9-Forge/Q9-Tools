# tee

Standardeingabe auf die Standardausgabe und in eine oder mehrere Dateien duplizieren.

## Aufruf

```text
tee {<path>}
```

## Optionen

| Option | Bedeutung |
|--------|-----------|
| `-?` | Aufrufsyntax und Optionen anzeigen. |

## Beschreibung

`tee` liest bis zum Dateiende von der Standardeingabe und schreibt alle gelesenen Daten sowohl auf die Standardausgabe als auch in jede angegebene Datei `<path>` (maximal 16 Ausgabedateien). Mindestens ein Ausgabepfad muss angegeben werden.

## Beispiele

```text
dir | tee dirlist.txt
echo "log entry" | tee log1.txt log2.txt
```
