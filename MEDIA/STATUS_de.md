# Q9-Tools MEDIA – Status

English version: [STATUS.md](STATUS.md)

Übersicht: [../STATUS_de.md](../STATUS_de.md)

Stand: 2026-12-03. 68k: gebaut mit Profil `AQQ` gegen die C-Bibliothek aus Q9-QCC `main` (a682602) mit der Korrektur aus Q9-QCC PR #43, geprüft im Emulator Q9-Flux (68030).

Aktualisiert 2026-12-06 für devs, events, ident, mbr, mdir und procs sowie die vier MEDIA-Tools: gebaut gegen Q9-QCC `main` (a66bb22) und, als Prüfung von KNOWN_BUGS 15, gegen Q9-QCC PR #67 (6faadfd); geprüft im Emulator Q9-Flux (68030) gegen die Befehle des Referenzsystems im selben Boot.

## Legende

| Zeichen | Bedeutung |
|---|---|
| 🟢 | baut, startet, ein typischer Aufruf liefert das erwartete Ergebnis |
| 🟡 | baut und startet, aber eingeschränkt (Funktion unvollständig, Ausgabe fehlerhaft oder nur der Start geprüft) |
| 🔴 | baut nicht, oder die Kernfunktion versagt |
| ⚪ | kein Q9-Ziel (reines Host-Werkzeug) |
| ✗ | für diese Architektur noch nicht verfügbar (geplant) |
| — | auf dieser Architektur systembedingt nicht möglich |

Für Q9/x86 ist noch kein Tool verfügbar: Im SDK fehlen die x86-Header und die x86-C-Bibliothek; bisher gibt es nur Probebauten der Objekte (docs/X86_PORTING_STATUS.md).

Die in den Bemerkungen genannten Ursachen 1 bis 6 stehen in [../STATUS_de.md](../STATUS_de.md#ursachen).

## Tools

| Tool | 68k | x86 | ARM64 | Ursache / Bemerkung |
|---|:-:|:-:|:-:|---|
| mixer | 🟡 | ✗ | ✗ | auf dem Standard-Abbild fehlt das Gerät `/mix` (Fehler 221); `-?` zeigt den Aufruftext (Exit-Status 0, auch ohne `/mix`) |
| modplay | 🟡 | ✗ | ✗ | `-?` zeigt den Aufruftext (Exit-Status 0); Wiedergabe nur mit Sound-Abbild (Q9-Flux-Tests) |
| mp3play | 🟡 | ✗ | ✗ | wie modplay |
| opmplay | 🟡 | ✗ | ✗ | wie modplay |

## Fehlend gegenüber dem Referenzsystem

Befehle des Referenzsystems, die es in Q9-Tools noch nicht gibt (noch auf keiner Architektur verfügbar; Ziel sind alle drei Architekturen). Die Spalte „Referenz“ sagt, in welcher Linie des Referenzsystems es den Befehl gibt: 68k, x86 oder beide.

| Tool | 68k | x86 | ARM64 | Referenz | Zweck |
|---|:-:|:-:|:-:|:-:|---|
| cdplay | ✗ | ✗ | ✗ | x86 | Audio-CD abspielen |
| mmlib | ✗ | ✗ | ✗ | 68k + x86 | Grafik- und Multimedia-Bibliotheksmodul (Modul, kein Befehl; Referenzname nicht übernommen) |
