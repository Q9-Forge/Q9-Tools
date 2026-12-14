# makdir

Legt ein oder mehrere Verzeichnisse an.

## Aufruf

```
makdir [<opts>] {<dir> [<opts>]}
```

## Optionen

| Option | Bedeutung |
| --- | --- |
| `-p` | Fehlende übergeordnete Verzeichnisse entlang des Pfads mit anlegen. |
| `-q` | Fehlermeldungen unterdrücken. |
| `-x` | Relative Pfade im Ausführungsverzeichnis anlegen. |
| `-z` | Verzeichnisnamen zeilenweise von der Standardeingabe lesen. |
| `-z=<file>` | Verzeichnisnamen zeilenweise aus `<file>` lesen. |
| `-?` | Aufrufhilfe anzeigen und beenden. |

## Beschreibung

`makdir` erstellt die angegebenen Verzeichnisse. Existiert ein Zielverzeichnis bereits, gilt dies als Erfolg; liegt unter dem Pfad bereits eine reguläre Datei vor, wird ein Fehler gemeldet, sofern `-q` nicht gesetzt ist. Mit `-p` werden fehlende Elternverzeichnisse automatisch angelegt, mit `-x` relative Pfade im aktuellen Ausführungsverzeichnis aufgelöst.

## Beispiele

```
makdir logs
makdir -p work/2026/output
makdir -q -z=dirs.txt
```
