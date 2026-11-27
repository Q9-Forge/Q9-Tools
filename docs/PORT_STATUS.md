# Q9-Tools Entwicklungsstatus

## Grundsatz

Die Tools werden für das Q9-System (`Q9/68k` und `Q9/x86`) mit `qcc` und
`qmake` gebaut und gegen den Q9-Kernel bzw. im Q9-Flux-Emulator getestet.

## Offene Systemfunktionen

- `mdir` und `devs`: Die vollständige Anzeige braucht `F$CpyMem`, um
  Kernelstrukturen in den Prozessspeicher zu kopieren. Unsere sicheren
  Varianten zeigen ohne `F$CpyMem` nur die direkt zugänglichen Metadaten.
- `del -e`: Das vollständige Löschen der belegten Disksektoren benötigt noch
  einen Low-Level-Aufruf; `unlinkx()` allein reicht nicht.
- `del -f`: Das Erzwingen des Löschens bei fehlenden Schreibrechten muss noch
  gegen das Q9-Attribut-/Löschverhalten geprüft werden.
- `touch`: Das Setzen des Änderungsdatums nutzt den Q9-Setstat-Aufruf
  `_os_ss_fd()`; `stdio` stellt dafür keine ausreichende Funktion bereit.
- `-x` bei mehreren Tools: Die Option wird akzeptiert, die gemeinsame
  Execution-Directory-Auflösung wird noch zentral ergänzt.

## Gebaute Tools

`Qdate`, `Qdevs`, `Qdir`, `Qlink`, `Qload`, `Qmdir`, `Qmfree`, `Qprocs`,
`Qsleep`, `Qattr`, `Qmakdir`, `Qdel`, `Qlist`, `Qident` und `Qrename` wurden
gebaut und per `Qident` / `qid` auf Header, Parität und CRC geprüft.

Zusätzlich gebaut und geprüft: `Qwhat`, `Qcmp`, `Qtee`, `Qcount`, `Qtr`,
`Qgrep`, `Qunlink`, `Qhostname`, `Qpr` und `Qdeldir`.
Außerdem: `Qmv`, `Qchown` und `Qbuild`.
Zusätzlich als funktionsfähige Basis: `Qcopy`.
Ergänzt: `Qhelp`, `Qdump` und `Qfree`; alle drei wurden gebaut und auf
Modulheader geprüft.
Zusätzlich gebaut und geprüft: `Qiniz` und `Qdeiniz`.
Zusätzlich gebaut und geprüft: `Qsetime`, `Qsave`, `Qpd` und `Qevents`.
Zusätzlich gebaut und geprüft: `Qtouch` und `Qpaths`.
Zusätzlich gebaut und geprüft: `Qfixmod`.
Zusätzlich gebaut und geprüft: `Qdcheck` als read-only RBF-Basis.
Zusätzlich gebaut und geprüft: `Qbinex` als S-Record-Konverter.
Zusätzlich gebaut und geprüft: `Qbreak` als Systemdebugger-Aufruf.

`Qprintenv` verwendet die C-Laufzeit-Umgebungsvariablen-Schnittstelle
`_environ`.

Ergänzt und geprüft: `Qecho` als fertiges Modul mit `-?`, `-n`, `-r`
und `-z`; außerdem `Qqsort` mit `-f`, `-c`, `-z` und `-?`, `Qmbr` sowie `qid`.

## Nächster 20er-Block

Geprüft bzw. eingeordnet wurden: `build`, `chown`, `copy`, `deldir`, `free`,
`login`, `makdir`, `maps`, `mv`, `paths`, `pd`, `printenv`, `pr`, `save`,
`setime`, `touch`, `undel`, `events`, `help`, `hostname`, `grep` und `unlink`.

Die noch offenen Kandidaten sind absichtlich getrennt: `copy` benötigt die
vollständige Pfad-/Attributlogik, `free` und `maps` greifen auf Dateisystem-
bzw. Prozessdatenstrukturen zu, `login` und `setime` sind Systemverwaltung,
`touch` braucht Setstat, `undel` benötigt Dateisystem-Metadaten und `events`,
`paths`, `pd`, `save` und `help` benötigen jeweils eigene Q9-Systemtabellen.

### Priorität des aktuellen 20er-Blocks

Direkt als C-Programme weiterbearbeiten: `expand`, `dump` (Dateimodus),
`build`-Erweiterungen und `help`.

Mit vorhandenen Q9-C-Laufzeitfunktionen umsetzen: `pd`, `paths`, `setime`,
`touch`, `free` und `chown`-Erweiterungen.

Später mit Dateisystem-/Archivlogik: `copy`-Erweiterungen, `backup`,
`frestore`, `tar`, `dcheck`, `undel` und `fixmod`.

System-/Netzwerkabhängig und deshalb zurückgestellt: `login`, `maps`,
`events`, `mount` und `dird`.
