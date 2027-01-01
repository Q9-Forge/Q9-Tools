# touch

Änderungszeitstempel von Dateien auf die aktuelle Zeit setzen oder leere Dateien anlegen.

## Aufruf

```text
touch [<opts>] {<path> [<opts>]}
```

## Optionen

| Option | Bedeutung |
|--------|-----------|
| `-c` | Nicht vorhandene Dateien nicht neu anlegen. |
| `-q` | Nach einem Fehler mit den weiteren Pfaden fortfahren. |
| `-?` | Aufrufsyntax und Optionen anzeigen. |

## Beschreibung

`touch` öffnet jeden angegebenen Pfad `<path>` und setzt den Änderungszeitstempel im Dateideskriptor über `_os_gs_fd()` und `_os_ss_fd()` auf die aktuelle Systemzeit.

Existiert eine Datei noch nicht, legt `touch` sie mit Lese- und Schreibrechten für den Eigentümer an, sofern `-c` nicht angegeben ist. Ohne `-q` bricht der Befehl beim ersten Fehler ab.

Ist die Uhr nicht gestellt, legt `touch` fehlende Dateien an, ändert aber keine Zeitstempel. Die Uhr stellen `sntp` oder `setime`.

## Beispiele

```text
touch notes.txt
touch -c existing.dat
touch -q file1.txt file2.txt
```
