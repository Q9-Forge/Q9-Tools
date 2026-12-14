# paths

Listet offene Systempfade auf oder zeigt Pfaddetails für angegebene Dateien oder Geräte an.

## Aufruf

```
paths [<opts>] [<path>...]
```

## Optionen

| Option | Bedeutung |
| --- | --- |
| `-h` | Numerische Werte hexadezimal ausgeben. |
| `-?` | Aufrufhilfe anzeigen und beenden. |

## Beschreibung

Ohne Argumente listet `paths` auf Zielen mit Systempfad-Bericht (ARM64, RV64, x86, ESP32) alle offenen Systempfade mit Systempfadnummer, Gerätenamen, Zugriffsmodus (`r`, `w`, `x`) und Referenzzähler auf; einzelne Systempfadnummern lassen sich anschließend mit `pd` genauer untersuchen. Werden ein oder mehrere `<path>`-Argumente angegeben, öffnet `paths` jeden Pfad zum Lesen und gibt lokale Pfadnummer, Gerätenamen, Anfangs-Offset und Dateigröße (`0` falls nicht verfügbar) aus.

## Beispiele

```
paths
paths -h
paths /dd/startup
```
