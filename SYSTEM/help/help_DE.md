# help

Gibt eine oder mehrere Hilfedateien auf der Standardausgabe aus.

## Aufruf

```text
help {<file>}
```

## Optionen

| Option | Bedeutung |
| --- | --- |
| `-?` | Aufrufhilfe anzeigen |
| `-h` | Aufrufhilfe anzeigen |

## Beschreibung

`help` öffnet jede angegebene Hilfedatei der Reihe nach und kopiert ihren Inhalt auf die Standardausgabe. Kann eine Datei nicht geöffnet werden, erscheint eine Fehlermeldung auf der Standardfehlerausgabe und der Rückgabestatus ist ungleich null.

## Beispiele

```text
help /dd/SYS/HELP/dir.hlp
help /dd/help1.txt /dd/help2.txt
```
