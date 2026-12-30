# attr

Zeigt Datei- und Verzeichnisattribute (Zugriffsrechte) an oder ändert sie.

## Aufruf

```text
attr [<opts>] {<path> [<opts>] <permissions>}
```

## Optionen

| Option | Bedeutung |
| --- | --- |
| `-z=<path>` | Pfadnamen zeilenweise aus `<path>` lesen |
| `-z` | Pfadnamen zeilenweise von der Standardeingabe lesen |
| `-x` | Pfad im Execution-Directory auflösen |
| `-q` | Stiller Modus; Fehler beim Öffnen von Dateien unterdrücken |
| `-a` | Attributausgabe nach einer Änderung unterdrücken |
| `-n` | Nachfolgende Attribut-Flags löschen |
| `-` | Nachfolgende Attribut-Flags setzen |
| `-?` | Aufrufhilfe anzeigen |

## Beschreibung

`attr` zeigt Q9-Dateiattribute in der Reihenfolge `d s pe pw pr e w r` an (Verzeichnis, Shared, Public Execute/Write/Read, Owner Execute/Write/Read) oder ändert sie.

Ohne `<permissions>`-Angabe gibt `attr` die aktuellen Flags für `<path>` bzw. für jede Zeile einer `-z`-Liste aus. Wird `<permissions>` angegeben, schaltet `-` die nachfolgenden Attribute ein und `n` schaltet sie aus (z. B. `-rwe` oder `-npwpr`). Nach einer Änderung werden die aktualisierten Attribute angezeigt, sofern `-a` nicht gesetzt ist.

Eine FAT-Karte speichert nur, ob eine Datei schreibgeschützt ist. Das ist sie, sobald niemand mehr schreiben darf (`-nwnpw`). Angezeigt wird, was der Datenträger wirklich gespeichert hat.

## Beispiele

```text
attr readme.txt
attr myprog -rew
attr mydata -npwpr -a
attr -z=files.lst
```
