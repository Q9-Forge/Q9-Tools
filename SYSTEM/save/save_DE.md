# save

Im Speicher residente Module in Dateien sichern.

## Aufruf

```text
save [<opts>] {<modname>}
```

## Optionen

| Option | Bedeutung |
|--------|-----------|
| `-f=<path>` | Ausgabedateipfad für das nächste Modul (Standard ist der Modulname). |
| `-r` | Vorhandene Ausgabedateien überschreiben. |
| `-x` | Ausgabedateien im Ausführungsverzeichnis anlegen. |
| `-z` | Modulnamen zeilenweise von der Standardeingabe lesen. |
| `-z=<path>` | Modulnamen zeilenweise aus `<path>` lesen. |
| `-?` | Aufrufsyntax und Optionen anzeigen. |

## Beschreibung

`save` sucht jedes angegebene im Speicher residente Modul und schreibt dessen vollständiges Modulabbild in eine Datei. Standardmäßig wird die Datei unter dem Modulnamen im aktuellen Datenverzeichnis angelegt; vorhandene Dateien werden nur mit `-r` überschrieben.

## Beispiele

```text
save shell
save -r -f=/dd/tmp/shell.mod shell
save -x -r mymod
```
