# free

Zeigt den freien Speicherplatz und die Kapazität von RBF-Geräten an.

## Aufruf

```text
free [<opts>] {<device>}
```

## Optionen

| Option | Bedeutung |
| --- | --- |
| `-b[=]<size>` | Puffergröße in KiB zum Lesen der Belegungskarte (Standard `4`) |
| `-s` | Aus Kompatibilitätsgründen akzeptiert (ohne Wirkung) |
| `-?` | Aufrufhilfe anzeigen |

## Beschreibung

`free` untersucht ein oder mehrere RBF-Geräte. Lässt sich das Rohgerät (`<device>@`) öffnen, liest es Sektor 0 und die Belegungskarte (Allocation Map) und gibt Datenträgernamen, Erstellungsdatum, Gesamtkapazität (Sektoren, Sektorgröße, Clustergröße), freie Sektoren, größten zusammenhängenden freien Block sowie den freien Anteil in Prozent aus.

Kann das Rohgerät nicht geöffnet werden, weicht `free` auf die Statusabfrage des Dateimanagers (`_os9_gs_free`) aus und zeigt die Anzahl freier Sektoren an.

## Beispiele

```text
free /h0
free -b=16 /dd /h0
```
