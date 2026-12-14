# gfxbench

Misst den Durchsatz bei Text-, Grafik- und Fokuswechsel-Operationen des Q9-Fenstersystems.

## Aufruf

```text
gfxbench [stack]
```

## Optionen

| Option | Bedeutung |
| --- | --- |
| `stack` | Durchsatz beim Fokuswechsel über die Fenster `/w1` bis `/w4` messen |
| *(keine)* | Text- und Grafik-Benchmarks auf `/w1` ausführen |

## Beschreibung

`gfxbench` misst abgeschlossene synchrone `I$Write`-Aufrufe über das Fensterprotokoll mithilfe des Kernel-Tick-Zählers (100 Ticks/s).

Ohne Argumente setzt `gfxbench` ein auf 80x24 eingestelltes `/w1` (`w80`) voraus und misst nacheinander sechs Lastfälle: Textzeichen-Ausgabe, Zeilen-Scrolling, 128x64-Rechteckfüllungen im Modus G2 (320x200), Vollbild-Streifentransfers (320x200), 128x64-Bildschirmkopien und 32x32-Sprite-Darstellung; anschließend wird der Textmodus wiederhergestellt. Mit `stack` prüft es das `wstack`-Layout auf `/w1`–`/w4` und misst die Rate der Fenster-Fokuswechsel.

## Beispiele

```text
gfxbench
gfxbench stack
```
