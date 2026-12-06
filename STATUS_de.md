# Q9-Tools – Status

English version: [STATUS.md](STATUS.md)

Stand: 2026-12-03. 68k: gebaut mit Profil `AQQ` gegen die C-Bibliothek aus Q9-QCC `main` (a682602) mit der Korrektur aus Q9-QCC PR #43, geprüft im Emulator Q9-Flux (68030).

Stand je Gruppe; die einzelnen Tools mit einer Spalte je Architektur stehen in der STATUS-Datei des jeweiligen Gruppenverzeichnisses.

## Legende

| Zeichen | Bedeutung |
|---|---|
| 🟢 | baut, startet, ein typischer Aufruf liefert das erwartete Ergebnis |
| 🟡 | baut und startet, aber eingeschränkt (Funktion unvollständig, Ausgabe fehlerhaft oder nur der Start geprüft) |
| 🔴 | baut nicht, oder die Kernfunktion versagt |
| ⚪ | kein Q9-Ziel (reines Host-Werkzeug) |
| ✗ | für diese Architektur noch nicht verfügbar (geplant) |
| — | auf dieser Architektur systembedingt nicht möglich |

## Gruppen

| Gruppe | Tools | 68k 🟢 | 68k 🟡 | 68k 🔴 | ⚪ Host | x86 | ARM64 | fehlend ggü. Referenz | Details |
|---|--:|--:|--:|--:|--:|:-:|:-:|--:|---|
| SYSTEM | 49 | 45 | 3 | 1 | 0 | ✗ | 🟡 15 | 80 | [SYSTEM/STATUS_de.md](SYSTEM/STATUS_de.md) |
| NETWORK | 29 | 9 | 5 | 15 | 0 | ✗ | ✗ | 56 | [NETWORK/STATUS_de.md](NETWORK/STATUS_de.md) |
| MEDIA | 4 | 0 | 4 | 0 | 0 | ✗ | ✗ | 2 | [MEDIA/STATUS_de.md](MEDIA/STATUS_de.md) |
| DEVELOPMENT | 3 | 1 | 0 | 0 | 2 | ✗ | ✗ | 9 | [DEVELOPMENT/STATUS_de.md](DEVELOPMENT/STATUS_de.md) |
| **Summe** | **85** | **55** | **12** | **16** | **2** | ✗ | 🟡 15 | **147** | |

Für Q9/x86 ist noch kein Tool verfügbar: Im SDK fehlen die x86-Header und die x86-C-Bibliothek; bisher gibt es nur Probebauten der Objekte (docs/X86_PORTING_STATUS.md).

ARM64 (SYSTEM): wird im ARM64-Build von Q9-OS mit der Kleinlaufzeit aus ports/arm64 gebaut, hier nicht geprüft.

Fehlende Befehle: Abgleich mit den Befehlssätzen beider Linien des Referenzsystems (68k und x86); die 14 Beispiel- und Testprogramme der Referenz sind nicht gezählt. Befehle, die es nur in Q9-Tools gibt, zählen nicht mit.

## Ursachen

1. `stdin`, `stdout` und `stderr` waren auf 68k nur Null-Platzhalter (`Q9-DEFS/include/stdio.h`): Text über `fputs`/`fprintf(stdout, …)` folgte keiner Umleitung und keiner Pipe, `fwrite`/`fread` auf diesen Streams übertrugen nichts. Behoben mit Q9-QCC PR #43; die Ampeln zeigen den Stand mit der Korrektur.
2. Netzwerk-Konfigurationsdatenbank (Phase D) zurückgestellt: Routen, Interfaces, inetd und host.conf fehlen in der Bibliothek; ob die Konfiguration künftig als Dateien unter `/etc` liegt, ist offen.
3. RPC-Client (Phase E) fehlt: `clnt_*` und `pmap_*` sind noch nicht in der Bibliothek.
4. Kernelstrukturen: `mdir`, `devs` und `procs` brauchen eine Kopie aus dem Kernelspeicher (`Q$CpyMem`) für Namen und vollständige Felder. Auf 68k seit 2026-12-06 mit einem kleinen Wrapper je Tool gelöst (wie in `qid`); die C-Bibliothek hat noch keine Bindung für `Q$CpyMem`. `procs` bringt zusätzlich eigene Wrapper für `IQ$SGetSt` (Gerätenamen der Pfade anderer Prozesse) und `Q$ID` mit.
5. Zeilenenden in Dateien: Die Bibliothek setzt `\n` nur am Terminal in CR um; schreibt ein Programm `\n` in eine Datei, bleibt dort LF stehen, während Q9-Textdateien ihre Zeilen mit CR beenden.
6. Der Linker meldet nur das erste fehlende Symbol; einem nicht gebauten Tool kann also mehr fehlen.

## Prüfverfahren

1. **Bau:** Jedes Tool-Verzeichnis einzeln mit `qmake -P AQQ all`; die zu messende Bibliothek liegt für den Lauf in `Q9SDK/Q9/68K/LIBS` und wird danach zurückgelegt.
2. **Start:** Jedes gebaute Tool wird im Emulator einmal mit `-?` gestartet.
3. **Funktion:** Pro Tool ein typischer, ungefährlicher Aufruf (zum Beispiel `dir -e`, `grep`, `fixmod -u`, `save` mit Vergleich, `tcpsend`/`tcprecv` über Loopback, `host localhost`). Ein Tool, das eine Gegenstelle (BOOTP, TFTP, Telnet) oder ein Gerät braucht, ist nur auf Start geprüft (🟡).
