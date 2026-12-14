# dir

Listet den Inhalt von Verzeichnissen oder Metadaten einzelner Dateien auf.

## Aufruf

```text
dir [<opts>] {<dir|file> [<opts>]}
```

## Optionen

| Option | Bedeutung |
| --- | --- |
| `-a` | Einträge mit führendem Punkt einschließen |
| `-u` | Unformatierte einspaltige Ausgabe mit vollständigen Pfaden |
| `-s` | Verzeichnisreihenfolge unverändert beibehalten (keine Sortierung) |
| `-e` | Erweiterte Ausgabe mit Eigentümer, Änderungsdatum, Attributen, Sektor/ID und Größe |
| `-d` | Schrägstrich `/` an Verzeichnisnamen anhängen |
| `-r` | Rekursiv in Unterverzeichnisse absteigen |
| `-r=<num>` | Rekursive Tiefe auf `<num>` Ebenen begrenzen |
| `-n` | Bei rekursiver Anzeige nicht in angegebene Verzeichnisse absteigen (klassisches Profil) |
| `-x` | Relative Pfade oder das Standardverzeichnis im Ausführungsverzeichnis auflösen |
| `-z` | Verzeichnisnamen von der Standardeingabe lesen (klassisches Profil) |
| `-z=<path>` | Verzeichnisnamen aus `<path>` lesen (klassisches Profil) |
| `-?` | Aufrufhilfe anzeigen |

## Beschreibung

`dir` listet Verzeichniseinträge auf, standardmäßig aus dem aktuellen Datenverzeichnis (oder dem Ausführungsverzeichnis bei Angabe von `-x`). Mehrere Verzeichnis- oder reguläre Dateioperanden können angegeben werden und werden in der genannten Reihenfolge verarbeitet; auf nativen Zielen lassen sich einbuchstabige Optionen gruppieren (z. B. `-au` oder `-de`).

Wenn ein Operand eine reguläre Datei statt eines Verzeichnisses bezeichnet (im nativen Laufzeitport unterstützt), gibt `dir` den Dateinamen aus bzw. bei `-e` Eigentümer, Änderungsdatum, Zugriffsrechte (`dsewrewr`) und Dateigröße in Bytes.

`-r` aktiviert das rekursive Auflisten von Unterverzeichnissen, `-r=<num>` begrenzt die Rekursion auf `<num>` Ebenen (1–32 im klassischen Profil; positive Tiefe auf nativen Zielen, Standard 32). Im klassischen Profil gibt `-n -r` Verzeichnisoperanden als einzelne Einträge aus, ohne abzusteigen, und `-z` / `-z=<path>` liest Verzeichnispfade aus einer Liste.

## Beispiele

```text
dir
dir -e /dd
dir -d -r=2 /dd/projects
dir -au /dd/src
dir -e /dd/README.md
```
