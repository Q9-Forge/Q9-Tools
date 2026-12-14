# wgfx

Gemischte Text- und Grafik-Demonstration in den Fenstern `/w1` bis `/w4` anzeigen.

## Aufruf

```text
wgfx
```

## Optionen

| Option | Bedeutung |
|--------|-----------|
| `(keine)` | Dieser Befehl nimmt keine Optionen oder Argumente entgegen. |

## Beschreibung

`wgfx` öffnet `/w1`, `/w2`, `/w3` und `/w4` und sendet rohe SCF-Steuer- und Grafiksequenzen, um gemischte Fenstermodi zu demonstrieren:

- `/w1`: Textübersicht der Grafikfenster.
- `/w2`: 16-Farben-Modus `G1` (320 × 200) mit einer Küstenszene bei Sonnenuntergang und Leuchtturm.
- `/w3`: 256-Farben-Modus `G2` (320 × 200) mit einem Mandelbrot-Fraktal.
- `/w4`: Textübersicht der Fenster-Tastenkürzel (sowie `wreset` in `/w1` zum Zurücksetzen aller vier Fenster).

## Beispiele

```text
wgfx
```
