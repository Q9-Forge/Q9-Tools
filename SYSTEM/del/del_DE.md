# del

Löscht eine oder mehrere Dateien im Q9-System.

## Aufruf

```text
del [<opts>] {<file> [<opts>]}
```

## Optionen

| Option | Bedeutung |
| --- | --- |
| `-z` | Dateinamen von der Standardeingabe lesen |
| `-z=<path>` | Dateinamen aus `<path>` lesen |
| `-x` | Relative Pfade im Ausführungsverzeichnis auflösen |
| `-f` | Löschen auch ohne Schreibrecht (akzeptiert, noch nicht ausgewertet) |
| `-p` | Vor jeder Datei um Bestätigung (`[y/n]`) bitten |
| `-e` | Belegte Sektoren überschreiben (akzeptiert, noch nicht ausgewertet) |
| `-q` | Fehlermeldungen für fehlende oder nicht löschbare Dateien unterdrücken |
| `-?` | Aufrufhilfe anzeigen |

## Beschreibung

`del` entfernt Dateien, die auf der Befehlszeile angegeben oder über `-z` bzw. `-z=<path>` zeilenweise eingelesen werden, mittels `unlinkx()`. Bei `-p` wird vor jeder Datei abgefragt; nur `y` oder `Y` bestätigt das Löschen, jede andere Eingabe überspringt die Datei.

`-x` löst relative Pfade im Ausführungsverzeichnis statt im aktuellen Datenverzeichnis auf. Die Optionen `-f` und `-e` werden zur Kompatibilität akzeptiert, aber noch nicht ausgewertet.

## Beispiele

```text
del temp.txt
del -p old1.log old2.log
del -x mytool
del -z=files.lst
```
