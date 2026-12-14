# merge

Fügt Binärdateien unverändert aneinander und schreibt sie auf die Standardausgabe.

## Aufruf

```
merge <file> [<file>...]
```

## Optionen

| Option | Bedeutung |
| --- | --- |
| *(keine)* | Dieser Befehl kennt keine Optionen; alle Argumente werden als Eingabedateipfade interpretiert. |

## Beschreibung

`merge` öffnet jede angegebene Datei der Reihe nach und schreibt ihren unveränderten Bytestrom direkt auf die Standardausgabe, ohne Zeilenbearbeitung oder Zeilenende-Umwandlung. Mindestens eine Eingabedatei muss angegeben werden; kann eine Datei nicht geöffnet oder gelesen werden, bricht `merge` mit einem Fehlercode ungleich Null ab.

## Beispiele

```
merge part1.bin part2.bin >combined.bin
merge header.dat payload.dat footer.dat >image.bin
```
