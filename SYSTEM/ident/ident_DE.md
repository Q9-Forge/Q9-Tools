# ident

Zeigt Q9-Modulkopfinformationen an und erkennt Objekt- sowie Archivformate.

## Aufruf

```text
ident [<opts>] {<file|module> [<opts>]}
```

## Optionen

| Option | Bedeutung |
| --- | --- |
| `-m` | Residente Module im Speicher anhand ihres Namens prüfen (native Laufzeitports) |
| `-h` | Zahlenfelder nur hexadezimal ausgeben (native Laufzeitports) |
| `-s` | Kurzausgabe nur für Module mit fehlerhafter CRC ausgeben (native Laufzeitports) |
| `-q` | Einzeilige Kurzausgabe pro Modul oder Datei |
| `-z` | Modulpfade von der Standardeingabe lesen (Dateimodus-Ports) |
| `-z=<file>` | Modulpfade aus `<file>` lesen (Dateimodus-Ports) |
| `-?` | Aufrufhilfe anzeigen |

## Beschreibung

`ident` liest Q9-Modulköpfe aus Dateien – oder mit `-m` aus dem residenten Speicher – und zeigt Modulformat, Namen, Größe, Eigentümer, CRC-24-Prüfung, Header-Paritätsprüfung, Edition, Typ/Sprache, Attribute/Revision, Zugriffsrechte sowie Ausführungs-, Daten- und Stack-Offsets an. Die Prüfung erfolgt rein lesend und lädt oder startet niemals fremden Code. Eine fehlgeschlagene CRC- oder Paritätsprüfung liefert einen Exit-Status ungleich null.

Neben Q9-Modulen (kompakte 8-Bit-Köpfe `$87CD`, 68k `$4AFC`, x86, ARM, RISC-V 64, Xtensa und PowerPC) erkennt `ident` ELF32/ELF64-Header, relozierbare Q9-ROF-Objektdateien sowie zusammengefügte ROF-Bibliotheken und LIB-GEN-Bibliotheksarchive (`2D00D5BC`). Relative Dateinamen werden gegen das aktuelle Datenverzeichnis aufgelöst.

## Beispiele

```text
ident /dd/module
ident -q /dd/CMDS/dir
ident -m init
ident -mq init kernel
ident -mh q9sh
```
