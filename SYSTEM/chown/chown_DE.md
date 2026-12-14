# chown

Ändert den Eigentümer (`group.user`) von Dateien.

## Aufruf

```text
chown [<opts>] <grp>.<usr> {<path>}
```

## Optionen

| Option | Bedeutung |
| --- | --- |
| `-s` | Stiller Modus; Dateinamen und Fehlermeldungen unterdrücken |
| `-z=<file>` | Dateipfade zeilenweise aus `<file>` lesen |
| `-z` | Dateipfade zeilenweise von der Standardeingabe lesen |
| `-?` | Aufrufhilfe anzeigen |

## Beschreibung

`chown` setzt den Eigentümer einer oder mehrerer Dateien über `chown()`. Das erste Nicht-Optionsargument gibt den neuen Eigentümer dezimal im Format `<grp>.<usr>` an (0–255 je Feld unter 68k, 0–65535 je Feld unter x86).

Dateipfade können direkt auf der Kommandozeile übergeben, über `-z=<file>` aus einer Datei gelesen oder über `-z` von der Standardeingabe bezogen werden. Ohne `-s` wird jeder geänderte Pfad ausgegeben.

## Beispiele

```text
chown 0.10 notes.txt
chown -s 1.2 file1 file2
chown 0.0 -z=files.lst
```
