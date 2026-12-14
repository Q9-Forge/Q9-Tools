# debug

Interaktiver ARM64-Benutzerprozess-Debugger.

## Aufruf

```text
debug <program> [<arguments>...]
debug -?
```

## Optionen

| Option | Bedeutung |
| --- | --- |
| `-?` | Aufruf- und Befehlsübersicht anzeigen |

## Beschreibung

`debug` startet `<program>` als Kindprozess, hält es vor dem ersten Befehl an und öffnet eine interaktive `debug>`-Eingabeaufforderung.

Interaktive Befehle:

- `r [x0..x30|sp|pc [value]]` — alle Register anzeigen, ein Register abfragen oder setzen
- `d [address [bytes]]` — lesbaren Zielspeicher hexadezimal ausgeben (Standard: `pc`, 64 Bytes; max. 256)
- `e address byte [...]` — privaten Zielspeicher (Daten, Stack, allokierte Blöcke) bearbeiten
- `l [address [count]]` — Befehlswörter anzeigen und gängige ARM64-Befehle dekodieren (Standard: `pc`, 8 Befehle)
- `b [address]` — Hardware-Befehlshaltepunkte auflisten oder setzen (bis zu 4, je nach CPU)
- `c [address]` — einen oder alle Haltepunkte löschen
- `t [count]` — Einzelschritt ausführen (Standard: 1, max. 1000)
- `g [address]` — Ausführung fortsetzen, optional mit vorherigem Setzen von `pc` (wartet bis zu ca. 1 Sekunde)
- `p` — laufendes oder wartendes Ziel anhalten
- `w` — bis zu ca. 1 Sekunde auf Haltepunkt, Einzelschritt, Fehler oder Beendigung warten
- `q` — Zielprozess beenden und Debugger verlassen
- `?` — Befehlsübersicht anzeigen

Zahlen sind hexadezimal (optional mit `$` oder `0x`). Adressen können `pc`, `sp`, `entry`, `code`, `data`, `.` oder `xN` samt `+`/`-`-Offsets nutzen. Schreibzugriffe auf gemeinsam genutzten Code sowie Kernel-Debugging, Symbole, Watchpoints und Anhängen an eine PID werden nicht unterstützt.

## Beispiele

```text
debug version
debug> r
debug> l
debug> t
debug> g
debug> q
```
