# build

Erstellt eine Textdatei aus der Standardeingabe.

## Aufruf

```text
build <path>
build -?
```

## Optionen

| Option | Bedeutung |
| --- | --- |
| `-?` | Aufrufhilfe anzeigen |

## Beschreibung

`build` legt `<path>` neu an (oder überschreibt die Datei) und kopiert Text zeilenweise von der Standardeingabe bis zum Dateiende (EOF) in die Zieldatei. Das Kommando eignet sich für kurze Konfigurationsdateien oder Skripte direkt aus der Shell.

## Beispiele

```text
build startup
build notes.txt < template.txt
```
