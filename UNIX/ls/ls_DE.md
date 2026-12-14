# ls

Listet Verzeichnisinhalte und Dateiinformationen auf.

## Aufruf

```
ls [-1aACdfFhilnpRrsSt] [Datei ...]
```

## Optionen

| Option | Bedeutung |
| --- | --- |
| `-1` | Einen Eintrag pro Zeile ausgeben |
| `-a` | Auch Einträge mit führendem `.` anzeigen |
| `-A` | Wie `-a`, aber ohne `.` und `..` |
| `-C` | Einträge in Spalten ausgeben (Standard) |
| `-d` | Verzeichnisse selbst auflisten statt ihres Inhalts |
| `-f` | Nicht sortieren, in Verzeichnisreihenfolge (setzt `-a`) |
| `-F` | Typzeichen anhängen (`/` Verzeichnis, `*` ausführbar) |
| `-h` | Mit `-l` oder `-s` Größen wie `1K`, `234M`, `2G` |
| `-i` | Deskriptorsektor (Inode) jeder Datei anzeigen |
| `-l` | Ausführliches Langformat verwenden |
| `-n` | Wie `-l`, Eigentümer als `Gruppe.Benutzer` |
| `-p` | `/` an Verzeichnisnamen anhängen |
| `-r` | Sortierreihenfolge umkehren |
| `-R` | Unterverzeichnisse rekursiv auflisten |
| `-s` | Belegte Größe jeder Datei in KiB ausgeben |
| `-S` | Nach Dateigröße sortieren, größte zuerst |
| `-t` | Nach Änderungszeit sortieren, neueste zuerst |
| `-?` | Hilfe anzeigen und beenden |

## Beschreibung

Listet Dateien und Verzeichnisse auf (Standard: aktuelles Verzeichnis). Im
Langformat (`-l`) stehen die Rechte als `rwxrwxrwx`: Benutzer entspricht den
Eigentümerrechten, Andere den öffentlichen Rechten; auf 68k zeigt die Gruppe
die Eigentümerrechte. Eigentümernamen stammen aus `/dd/SYS/password`, die Gruppe
erscheint als Zahl.

## Beispiele

```
ls -la
ls -lhS /dd/CMDS
ls -R /dd/SRC
```
