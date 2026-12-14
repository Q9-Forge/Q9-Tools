# mfree

Zeigt den freien Systemspeicher und die Übersicht der freien Speichersegmente an.

## Aufruf

```
mfree [<opt>]
```

## Optionen

| Option | Bedeutung |
| --- | --- |
| `-s` | Zusammenfassung der Speicherwerte anzeigen (minimale Allokationsgröße, Segmentanzahl, Start-RAM und freier RAM). |
| `-e` | Zusammenfassung sowie eine detaillierte Tabelle der freien Speichersegmente anzeigen (bis zu 128 Fragmente). |
| `-?` | Aufrufhilfe anzeigen und beenden. |

## Beschreibung

`mfree` fragt die Speicherblockliste des Kernels (`F$GBlkMp`) ab und zeigt den freien Systemspeicher innerhalb der Kernel-Arena an. Ohne Optionen wird der aktuell freie RAM ausgegeben (auf 68k zusätzlich Start-RAM und minimale Blockgröße). Mit `-s` werden minimale Allokationsgröße, Segmentanzahl und Start-RAM ergänzt; mit `-e` folgen Startadresse und Größe jedes freien Segments. Binäre Einheiten basieren auf 1024-Byte-Vielfachen, auf nativen Zielen auf zwei Nachkommastellen gerundet.

## Beispiele

```
mfree
mfree -s
mfree -e
```
