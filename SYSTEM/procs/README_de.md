# Qprocs

Q9-Befehl `procs`: zeigt die Tabelle der aktiven Prozesse.
Die erzeugte Datei heißt `Qprocs`, der Modulname im Kopf ist `procs`.

```
procs [<opts>] [<pids>]
  -a    zweite Tabelle (Zähler)
  -b    beide Spaltengruppen (auf Q9/68k zwei Zeilen je Prozess)
  -e    Prozesse aller Besitzer (Q9/68k); alle Prozesse (ARM64)
  -x    erweiterte Tick- und Verdrängungszähler (nur ARM64)
  -?    Aufruftext
```

Prozessnummern auf der Kommandozeile wählen die gezeigten Prozesse aus;
Optionen lassen sich zusammenfassen.

## Q9/68k

Die Prozessliste stammt aus der Blocktabelle der Prozessdeskriptoren
(`Q$GPrDBT`), jeder Deskriptor wird mit `Q$GPrDsc` kopiert. Die Wrapper in
`procs_cpymem.a` ergänzen die Dienste, für die die C-Bibliothek keine Bindung
hat: `Q$CpyMem` (Modulname, Speicherblockliste), `IQ$SGetSt` mit `QSS_DevNam`
(Gerätename eines Systempfads) und `Q$ID` (Besitzer des Aufrufers). Tickrate,
heutige Tagesnummer und Sekunde des Tages stammen aus den Systemglobalen.

- `procs`: Id, PId, Grp.Usr, Prior, MemSiz, Sig, S, CPU Time, Age, Module & I/O.
- `procs -a`: Id, PId, Aging, `F$calls`, `I$calls`, Last, Read, Written, Module & I/O.
- `procs -b`: die normale Zeile, darunter eingerückt die Spalten von `-a`.

Ausgabe und Meldungen entsprechen dem Referenzsystem:

- Die Liste beginnt bei Prozess 2; den Systemprozess (1) zeigt `procs` nur,
  wenn seine Nummer angegeben ist. Ohne `-e` erscheinen nur Prozesse mit
  Gruppe und Benutzer des Aufrufers, auch bei angegebenen Nummern; diese
  werden aufsteigend gezeigt.
- MemSiz ist die Summe der Speicherblockliste des Prozesses (ohne Liste die
  der Blockgrößentabelle im Deskriptor).
- Module & I/O: der Modulname, danach die Standardpfade. Pfade auf demselben
  Systempfad werden zusammengefasst: `<>>>term` (Eingabe, Ausgabe und
  Fehlerausgabe auf einem Pfad), `<dd >>>term`, `<>>term >dd` (Ausgabe in eine
  Datei umgeleitet).
- Last ist der Name des letzten Systemaufrufs (`???` für einen Code ohne
  Namen, `<none>`, solange der Prozess keinen Aufruf gemacht hat).
- CPU Time wechselt ab einer Minute zu `m:ss.hh` und ab einer Stunde zu
  `h:mm:ss.hh`; Age (Stunden:Minuten) wird auf die Minute gerundet, `???` bei
  nicht gesetztem Starttag.
- Unbekannte Optionen und Argumente geben den Aufruftext und eine Meldung aus
  (Status 1); eine Nummer ohne Prozess gibt nur die Kopfzeile aus.

Der Aufruftext (`-?`) folgt dem Stil der Q9-Werkzeuge.

Bau: `qmake -P AQQ all` in diesem Verzeichnis.

## Gemeinsame Laufzeit

ARM64, Xtensa und x86 verwenden dieselbe Prozess-Snapshot-Implementierung.
Vom Kernel nicht gelieferte Werte werden als nicht verfügbar angezeigt:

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
