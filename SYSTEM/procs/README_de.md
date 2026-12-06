# Qprocs

Q9-Befehl `procs`: zeigt die Tabelle der aktiven Prozesse.
Die erzeugte Datei heißt `Qprocs`, der Modulname im Kopf ist `procs`.

```
procs [<opts>] [<pids>]
  -a    zweite Tabelle (Zähler)
  -b    beide Tabellen
  -e    auch den Systemprozess zeigen (Q9/68k); alle Prozesse (ARM64)
  -x    erweiterte Tick- und Verdrängungszähler (nur ARM64)
  -?    Aufruftext
```

Prozessnummern auf der Kommandozeile filtern jede Tabelle; Optionen lassen
sich zusammenfassen.

## Q9/68k

Jeder Prozessdeskriptor wird mit `Q$GPrDsc` kopiert; den Namen des
Hauptmoduls holt `Q$CpyMem` aus dem Systemspeicher (`procs_cpymem.a`,
derselbe Wrapper wie in `qid`). Tickrate, heutige Tagesnummer und Sekunde des
Tages stammen aus den Systemglobalen.

- `procs`: Id, PId, Grp.Usr, Prior, DatSiz, Sig, S, CPU Time, Age, Module.
- `procs -a`: Id, PId, Aging, `F$calls`, `I$calls`, Read, Written, Module.

Die Spalten entsprechen dem Referenzsystem mit diesen Unterschieden:

- `DatSiz` ist die Größe des Datenbereichs des Prozesses. Die Spalte MemSiz
  der Referenz zählt weiteren Speicher des Prozesses mit, den der Deskriptor
  nicht an einer Stelle hält; dafür wird kein Wert erfunden.
- Die E/A-Pfade hinter dem Modulnamen und die Spalte Last (`-a`, Name des
  letzten Systemaufrufs) fehlen noch.

Bau: `qmake -P AQQ all` in diesem Verzeichnis.

## ARM64

Der ARM64-Adapter (`procs_arm64.h`) zeigt dieselben Tabellen, soweit der
ARM64-Kernel die Daten liefert:

- `procs`: Id, PId, Grp.Usr, Prior, MemSiz, Sig, S, CPU Time, Age, Module & I/O.
- `procs -a`: Id, PId, Aging, `F$calls`, `I$calls`, Last, Read, Written, Module & I/O.
- `procs -b`: beide Tabellen aus denselben kopierten Deskriptoren.
- `procs -e`: alle Prozesse (das System kennt derzeit nur eine Prozessmenge).
- `procs -x`: Q9-eigene Zähler für Benutzer-/System-Ticks und Verdrängungen.

Zustandszeichen: `*` läuft, `a` bereit, `w` wartet (auch auf Konsoleneingabe),
`s` schläft, `z` beendet und noch nicht abgeholt. Sig ist bei einem lebenden
Prozess 0, bei einem nicht abgeholten sein Exit-Status. Die CPU-Zeit stammt
aus der echten Benutzer- und Systemzeiterfassung; das Alter nutzt den
physischen Zähler seit dem Prozessstart. Speicher ist die gesamte private
Belegung in KiB mit Endung `k`. `F$calls` zählt keine E/A-Aufrufe; die
Bytezähler enthalten nur erfolgreiche Übertragungen. Last zeigt den Dienst
des letzten SVC, oder `-` vor dem ersten Dienst.

Besitzer, Priorität und Alterung erscheinen als `-`, weil Q9 noch keine
Benutzerkennung und keinen Prioritäts-Scheduler hat. E/A-Pfade fehlen: die
Konsolendienste umgehen IOMan und Pfaddeskriptoren noch. Es werden keine Werte
oder Pfade erfunden, um diese Spalten zu füllen. `-x` ist eine Q9-Zählung und
kein vollständiger erweiterter Deskriptor des Referenzsystems.
