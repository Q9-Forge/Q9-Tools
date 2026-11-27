# Qdir

English version: [README.md](README.md)

`Qdir` listet den Inhalt von RBF-Verzeichnissen im Q9-System auf. Quelldatei
und Q9-Modul heißen `dir`; der ausgelieferte Dateiname trägt das Präfix `Q`.

Die aktuelle C-Implementierung unterstützt:

- `-?` Hilfe anzeigen
- `-a` Einträge mit führendem Punkt einschließen
- `-u` unformatierte Ausgabe (ein Eintrag pro Zeile mit vollständigem Pfad)
- `-s` Reihenfolge aus dem Verzeichnis unverändert lassen (keine Sortierung)
- `-d` Verzeichnisse mit `/` kennzeichnen
- `-e` erweiterte Anzeige mit Eigentümer, Datum, Zugriffsattributen, Deskriptorsektor und Größe
- `-r` rekursive Anzeige
- `-r=<num>` rekursive Anzeige bis zur angegebenen Tiefe (1–32)
- `-n` bei rekursiver Anzeige nicht in Unterverzeichnisse absteigen
- `-z` und `-z=<file>` Verzeichnisnamen von der Standardeingabe oder aus einer Datei lesen

`-x` wird für Abfragen im Execution-Directory akzeptiert.

Mehrere Verzeichnisse können angegeben werden und werden in der genannten
Reihenfolge ausgegeben. Die unformatierte Ausgabe zeigt vollständige Pfade,
und `-n -r` behandelt ein angegebenes Verzeichnis wie einen einzelnen Eintrag,
statt seinen Inhalt aufzulisten. Eine Rekursionstiefe von null wird abgelehnt.

## Build

Gebaut wird mit `qmake` aus dem Wurzelverzeichnis von Q9-Tools; das fertige
Modul `Qdir` wird im `CMDS`-Zielverzeichnis des Q9-SDK abgelegt.
