# pd

Zeigt aktuelle Verzeichnispfade oder Detailinformationen zu einem offenen Systempfad an.

## Aufruf

```
pd [<system-path-number> | -d | -x | -a]
```

## Optionen

| Option | Bedeutung |
| --- | --- |
| `<system-path-number>` | Dezimale Systempfadnummer (aus `paths`) zur Detailansicht (auf Zielen mit Pfadbericht). |
| `-d` | Aktuelles Datenverzeichnis anzeigen (Standard ohne Argumente). |
| `-x` | Aktuelles Ausführungsverzeichnis anzeigen. |
| `-a` | Sowohl Daten- als auch Ausführungsverzeichnis anzeigen (auf 68k alle aktiven Standardpfade). |
| `-?` | Aufrufhilfe anzeigen und beenden. |

## Beschreibung

`pd` gibt das aktuelle Datenverzeichnis (`-d`, Standard), das Ausführungsverzeichnis (`-x`) oder beide (`-a`) aus. Auf Zielen mit Systempfad-Bericht (ARM64, RV64, x86, ESP32) zeigt die Übergabe einer dezimalen Systempfadnummer aus `paths` den Gerätenamen, den Zugriffsmodus, den Referenzzähler, SCF-Parameter (bei SCF-Pfaden) sowie alle Prozesse mit ihren lokalen Pfaden (`0`–`31`) oder `data`/`exec`-Verzeichnisreferenzen auf diesen Systempfad an.

## Beispiele

```
pd
pd -a
pd -x
pd 3
```
