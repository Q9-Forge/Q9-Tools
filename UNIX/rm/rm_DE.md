# rm

Entfernt Dateien oder Verzeichnisse.

## Aufruf

```
rm [-dfiRrv] Datei ...
```

## Optionen

| Option | Bedeutung |
| --- | --- |
| `-d` | Leere Verzeichnisse entfernen |
| `-f` | Fehlende Dateien ignorieren und nie nachfragen |
| `-i` | Vor jedem Entfernen um Bestätigung fragen |
| `-r`, `-R` | Verzeichnisse samt Inhalt rekursiv entfernen |
| `-v` | Jeden Löschvorgang ausführlich melden |
| `-?` | Hilfe anzeigen und beenden |

## Beschreibung

Löscht die angegebenen Dateien. `.` und `..` werden niemals entfernt.
Verzeichnisse werden wie bei `deldir` gelöscht, indem zuerst das
Verzeichnisattribut entfernt und der Eintrag danach gelöscht wird. `--`
beendet die Optionen.

## Beispiele

```
rm alt.txt
rm -i *.bak
rm -rf build_tmp
```
