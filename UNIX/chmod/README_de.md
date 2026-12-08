# Qchmod

English version: [README.md](README.md)

`Qchmod` ist das UNIX-`chmod` für Q9, Teil der Gruppe [UNIX](../README_de.md). Das Modul
heißt `chmod`, die Moduldatei `Qchmod`.

Ändert die Zugriffsrechte von Dateien, oktal oder symbolisch.

## Aufruf

```
chmod [-cfRv] mode file ...
```

| Option | Bedeutung |
|---|---|
| `-c` | wie -v, meldet aber nur Änderungen |
| `-f` | die meisten Fehlermeldungen unterdrücken |
| `-R` | Dateien und Verzeichnisse rekursiv ändern |
| `-v` | für jede bearbeitete Datei eine Meldung |
| `-?` | Kurzbeschreibung und Optionen anzeigen |

## Hinweise

Modus: oktal (z. B. `755`) oder `[ugoa][+-=][rwxX],...` (z. B. `u+x,go-w`). `u` = Eigentümer,
`o` = Öffentlich, `a` = beide. Auf 68k hat Q9 keine Gruppenrechte: dort gelten die
Eigentümerrechte für die ganze Gruppe, `g` und die mittlere Oktalziffer bleiben ohne Wirkung.
Auf Zielen mit Gruppenbits (x86) wirkt `g` auf diese.

## Build

Gebaut wird mit `qmake -P AQQ` im Wurzelverzeichnis von Q9-Tools oder in diesem
Verzeichnis; das Modul landet im `$(TARGET_OUTPUT_DIR)` des Profils (68k).
