# count

Zählt Zeilen, Wörter und Zeichen in Dateien oder von der Standardeingabe.

## Aufruf

```text
count [<opts>] {<path> [<opts>]}
```

## Optionen

| Option | Bedeutung |
| --- | --- |
| `-l` | Zeilenanzahl ausgeben (Standard) |
| `-w` | Wortanzahl ausgeben |
| `-c` | Zeichen- bzw. Byteanzahl ausgeben |
| `-b` | Zeilen, Wörter und Zeichen gemeinsam ausgeben |
| `-d[=]<n>` | Zeilenanzahl in Blöcke zu je `<n>` Zeilen teilen (aufgerundet, `<n> >= 1`) |
| `-z=<path>` | Dateipfade zeilenweise aus `<path>` lesen |
| `-z` | Dateipfade zeilenweise von der Standardeingabe lesen |
| `-?` | Aufrufhilfe anzeigen |

## Beschreibung

`count` liest jede angegebene Datei und gibt je nach gewählter Option die Zeilen-, Wort- oder Zeichenanzahl aus. Sowohl CR- als auch LF-Zeilenenden werden erkannt.

Werden weder Dateioperanden noch eine `-z`-Liste übergeben, liest `count` von der Standardeingabe und eignet sich damit für Pipelines. Mit `-z` wird die Standardeingabe weiterhin als Liste von Dateinamen interpretiert.

## Beispiele

```text
count notes.txt
count -b main.c util.c
count -l -d=60 report.txt
echo hello ! count -l
```
