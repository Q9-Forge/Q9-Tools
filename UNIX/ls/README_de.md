# Qls

English version: [README.md](README.md)

`Qls` ist das UNIX-`ls` für Q9, Teil der Gruppe [UNIX](../README_de.md). Das Modul
heißt `ls`, die Moduldatei `Qls`.

Listet Verzeichnisinhalte auf: Spalten, eine Zeile je Eintrag oder Langformat.

## Aufruf

```
ls [-1aACdfFhilnpRrsSt] [file ...]
```

| Option | Bedeutung |
|---|---|
| `-1` | ein Eintrag pro Zeile |
| `-a` | auch Einträge mit führendem Punkt |
| `-A` | wie -a, aber ohne . und .. |
| `-C` | Spaltenformat (Standard) |
| `-d` | Verzeichnisse selbst auflisten, nicht ihren Inhalt |
| `-f` | nicht sortieren, Reihenfolge des Verzeichnisses (schließt -a ein) |
| `-F` | Kennzeichen anhängen (/ Verzeichnis, * ausführbar) |
| `-h` | mit -l und -s Größen wie 1K 234M 2G |
| `-i` | Deskriptorsektor (Inode) jeder Datei |
| `-l` | Langformat |
| `-n` | wie -l, Eigentümer als Gruppe.Benutzer |
| `-p` | / an Verzeichnisse anhängen |
| `-r` | Sortierung umkehren |
| `-R` | Unterverzeichnisse rekursiv |
| `-s` | belegte Größe jeder Datei in KiB |
| `-S` | nach Größe sortieren, größte zuerst |
| `-t` | nach Änderungszeit sortieren, neueste zuerst |
| `-?` | Kurzbeschreibung und Optionen anzeigen |

## Hinweise

Im Langformat stehen die Rechte als `rwxrwxrwx`: Benutzer = Eigentümerrechte, Andere =
öffentliche Rechte; die Gruppe zeigt auf 68k die Eigentümerrechte (dort gelten sie für die
ganze Gruppe). Der Eigentümername kommt aus `/dd/SYS/password`, die Gruppe steht als Zahl.

## Build

Gebaut wird mit `qmake -P AQQ` im Wurzelverzeichnis von Q9-Tools oder in diesem
Verzeichnis; das Modul landet im `$(TARGET_OUTPUT_DIR)` des Profils (68k).
