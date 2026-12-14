# window

Q9-Terminal- und Grafikfenster abfragen, auswählen, anordnen und konfigurieren.

## Aufruf

```text
window [/w1..24] [select|size|title <name>|mouse|text|g1|g2|cascade|mosaic|grid|horizontal|vertical|dev|128|80|40|<x> <y> <w> <h>]
```

## Optionen

| Option | Bedeutung |
|--------|-----------|
| `/w1..24` | Zielfenster-Gerät (Standard ist die Standardausgabe, Pfad `1`). |
| `select` | Zielfenster auswählen und aktivieren (Standard ohne Unterbefehl). |
| `size` | Aktuelle Fenstergröße in Spalten und Zeilen ausgeben (`<cols> x <rows>`). |
| `title <name>` | Fenstertitel setzen (bis zu 12 Zeichen). |
| `mouse` | Mauskoordinaten, Tastenstatus, Mausrad-Delta und aktives Fenster abfragen und ausgeben. |
| `text` / `g1` / `g2` | Anzeigemodus auf Text, 16-Farben-`G1` oder 256-Farben-`G2` umschalten. |
| `cascade` / `mosaic` / `grid` / `horizontal` / `vertical` / `dev` | Entsprechende Mehrfenster-Anordnung anwenden. |
| `128` / `80` / `40` | Voreingestellte Text-Spaltenbreite umschalten. |
| `<x> <y> <w> <h>` | Fensterposition und -größe setzen (`w >= 4`, `h >= 3`, `x + w <= 128`, `y + h <= 48`). |

## Beschreibung

`window` fragt ein Q9-Fenster über Gerätestatus-Aufrufe und SCF-Steuersequenzen ab oder steuert es. Wird `/w1` bis `/w24` als erstes Argument angegeben, wird dieses Fenster geöffnet und adressiert; andernfalls wirkt der Befehl auf den aktuellen Ausgabepfad.

## Beispiele

```text
window /w2 select
window size
window /w1 title MainShell
window /w2 g1
window /w3 10 4 60 20
window cascade
```
