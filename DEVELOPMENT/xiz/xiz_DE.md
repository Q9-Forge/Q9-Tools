# xiz

Listet, prüft und entpackt Hilfe-Bildarchive (`.xiz`).

## Aufruf

```text
xiz [<opts>] <archive.xiz>...
```

## Optionen

| Option | Bedeutung |
| --- | --- |
| `-l` | Archiveinträge auflisten (Standard) |
| `-t` | Archiv prüfen: jede Datei im Speicher entpacken sowie Größe und Prüfsumme prüfen |
| `-x` | Alle Dateien entpacken und je Archivordner ein Unterverzeichnis anlegen |
| `-d=<dir>` | Unterhalb von `<dir>` statt im aktuellen Verzeichnis entpacken |
| `-o` | Vorhandene Dateien beim Entpacken überschreiben |
| `-?` | Aufrufhilfe anzeigen |

## Beschreibung

`xiz` untersucht, prüft und entpackt `.xiz`-Hilfe-Bildarchive, die von `.hlp`-Dateien referenzierte Bilder enthalten (meist nach Sprachordnern wie `DE/` und `EN/` gegliedert). Unterstützt werden die Verfahren `lzw` (Unix-`compress`-Format), `deflate` (`gzip`-Format mit CRC-32) sowie ungepackte Einträge (`stored`).

Beim Entpacken bleiben vorhandene Dateien ohne `-o` erhalten. Unsichere Namen mit Pfadtrennern, `.` oder `..` werden nicht entpackt. Dateien mit falscher Prüfsumme werden dennoch entpackt und gemeldet.

Der Rückgabewert ist `0`, wenn alle Dateien fehlerfrei verarbeitet wurden, `1` bei Lese-, Entpack-, Prüfsummen- oder Schreibfehlern und `2` bei ungültigem Aufruf.

## Beispiele

```text
xiz -l editor.xiz
xiz -t editor.xiz
xiz -x -d=bilder editor.xiz
```
