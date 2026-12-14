# tree

Zeigt Verzeichnisinhalte als Baumstruktur an.

## Aufruf

```
tree [-adfhirst] [-L Ebene] [--noreport] [Verzeichnis ...]
```

## Optionen

| Option | Bedeutung |
| --- | --- |
| `-a` | Alle Dateien auflisten, auch Namen mit führendem `.` |
| `-d` | Nur Verzeichnisse anzeigen |
| `-f` | Vollständigen Pfad für jeden Eintrag ausgeben |
| `-h` | Größen menschenlesbar ausgeben (schließt `-s` ein) |
| `-i` | Einrückungslinien weglassen |
| `-L Ebene` | Maximal `Ebene` Verzeichnisebenen tief absteigen |
| `-r` | Umgekehrt alphabetisch sortieren |
| `-s` | Dateigröße in Bytes für jeden Eintrag ausgeben |
| `-t` | Einträge nach letzter Änderungszeit sortieren |
| `--noreport` | Abschließende Zusammenfassung weglassen |
| `-?` | Hilfe anzeigen und beenden |

## Beschreibung

Stellt Verzeichnisbäume rekursiv mit ASCII-Linien dar (Standard: aktuelles
Verzeichnis). Ohne `--noreport` folgt am Ende eine Zusammenfassung mit der
Anzahl der Verzeichnisse und Dateien.

## Beispiele

```
tree
tree -L 2 -d /dd
tree -ah --noreport /dd/SRC
```
