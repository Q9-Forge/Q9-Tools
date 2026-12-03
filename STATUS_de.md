# Q9-Tools – Status

English version: [STATUS.md](STATUS.md)

Stand: 2026-12-03. Gebaut mit Profil `AQQ` gegen die C-Bibliothek aus Q9-QCC `main` (fe519a0), geprüft
im Emulator Q9-Flux (68030) auf dem Standard-Abbild.

## Ampel

| Zeichen | Bedeutung |
|---|---|
| 🟢 | baut, startet, ein typischer Aufruf liefert das erwartete Ergebnis |
| 🟡 | baut und startet, aber eingeschränkt: Funktion unvollständig, Ausgabe fehlerhaft oder nur der Start geprüft (Gegenstelle oder Gerät fehlt) |
| 🔴 | baut nicht, oder die Kernfunktion versagt |
| ⚪ | kein Q9-Ziel (reines Host-Werkzeug), hier nicht geprüft |

## Übersicht

| Gruppe | 🟢 | 🟡 | 🔴 | ⚪ | Summe |
|---|---:|---:|---:|---:|---:|
| SYSTEM | 34 | 7 | 7 | 0 | 48 |
| NETWORK | 5 | 8 | 16 | 0 | 29 |
| MEDIA | 0 | 4 | 0 | 0 | 4 |
| DEVELOPMENT | 1 | 0 | 0 | 2 | 3 |
| **Summe** | **40** | **19** | **23** | **2** | **84** |

Gebaut werden 66 von 82 Q9-Tools. Alle 66 starten im Emulator ohne Absturz.

## Übergreifende Ursachen

1. **`stdin`, `stdout` und `stderr` sind auf 68k nur Platzhalter.** In `Q9-QCC/Q9-DEFS/include/stdio.h`
   stehen sie für 68k als `static FILE *stdout;` usw., also als Nullzeiger. Folgen:
   - Text, der mit `fputs`/`fprintf(stdout, …)` geschrieben wird, erscheint zwar auf dem Terminal, folgt
     aber keiner Umleitung und keiner Pipe (`Qecho abc >datei` schreibt die Wörter auf den Bildschirm).
   - `fwrite`/`fread` auf `stdout`/`stdin` übertragen nichts: `list` und `tee` geben nichts aus.
   - Ausgaben mit `printf` sind nicht betroffen (`date >datei`, `printenv >datei` funktionieren).

   Das betrifft fast alle Tools mindestens bei den Hilfetexten. Die Behebung gehört in Q9-QCC: Die drei
   Streams müssen auf die Stream-Tabelle `_iob` der Bibliothek zeigen.
2. **Netzwerk-Konfigurationsdatenbank (Phase D) zurückgestellt:** Routen, Interfaces, inetd und
   host.conf fehlen in der Bibliothek. Es ist noch offen, ob die Konfiguration künftig dateibasiert unter
   `/etc` liegt.
3. **RPC-Client (Phase E) fehlt:** `clnt_*` und `pmap_*` sind in der Bibliothek noch nicht vorhanden.
4. **Kernelstrukturen:** `mdir`, `devs` und `procs` brauchen eine Kopie aus dem Kernelspeicher
   (`Q$CpyMem`) für Namen und vollständige Felder.

Der Linker meldet nur das erste fehlende Symbol. Bei den nicht gebauten Tools kann also mehr fehlen.

## SYSTEM

| Tool | Ampel | Ursache / Bemerkung |
|---|---|---|
| attr | 🟢 | |
| binex | 🟢 | S-Records geprüft |
| break | 🟡 | nur Start geprüft (ruft den Systemdebugger) |
| chown | 🟢 | |
| cmp | 🟢 | |
| copy | 🟢 | |
| count | 🟢 | |
| date | 🟢 | |
| dcheck | 🟡 | nur lesend, keine Reparatur; arbeitet mit `/dd@`, mit `/dd` Fehler 214 |
| deiniz | 🟢 | |
| del | 🟢 | `-z` liest von `stdin` (Ursache 1) |
| deldir | 🔴 | ein frisch angelegtes leeres Verzeichnis: „unable to remove directory“ – Fehler 214 |
| devs | 🟡 | keine Treiber- und Deskriptornamen (Ursache 4) |
| dir | 🟢 | `dir`, `dir -e` |
| dump | 🟢 | |
| echo | 🔴 | Wörter gehen nicht in Umleitung oder Pipe (Ursache 1) |
| events | 🔴 | nicht umgesetzt: „requires the Q9 event-table query service“ |
| fixmod | 🟢 | `-u` geprüft |
| free | 🔴 | Fehler 208: Der Dateimanager kennt den Statuscode $43 (freier Platz) nicht |
| grep | 🟢 | |
| help | 🟡 | nicht mit einer Hilfedatei geprüft; schreibt über `stdout` (Ursache 1) |
| hostname | 🔴 | baut nicht: `sethostname` fehlt (müsste ins Datenmodul `inetdb` schreiben, oder später nach `/etc`) |
| ident | 🟢 | gibt im Formattext noch einen fremden Systemnamen aus (Namensregel) |
| iniz | 🟢 | |
| link | 🟢 | |
| list | 🔴 | gibt nichts aus (`fwrite` auf `stdout`, Ursache 1) |
| load | 🟢 | |
| makdir | 🟢 | |
| mbr | 🟡 | erkennt auf `/dd@` kein Format, obwohl RBF; Texte noch deutsch statt englisch |
| mdir | 🟡 | keine Modulnamen, Größen falsch (Ursache 4) |
| mfree | 🟢 | |
| mv | 🟢 | |
| paths | 🟢 | |
| pd | 🟢 | |
| pr | 🟢 | |
| printenv | 🟢 | |
| procs | 🟡 | Spalten verschoben (Priorität/Alter), keine Modulnamen (Ursache 4) |
| qid | 🟢 | |
| qsort | 🟢 | |
| rename | 🟢 | |
| save | 🟢 | gespeichertes Modul gleicht der Datei |
| setime | 🟢 | |
| sleep | 🟢 | |
| tee | 🔴 | schreibt nichts (`fread`/`fwrite` auf `stdin`/`stdout`, Ursache 1) |
| touch | 🟢 | |
| tr | 🟢 | |
| unlink | 🟢 | |
| what | 🟢 | |

## NETWORK

| Tool | Ampel | Ursache / Bemerkung |
|---|---|---|
| beam | 🟡 | sendet, meldet bei Anzahl 1 aber 2 gesendete Pakete |
| bootptest | 🟡 | nur Start geprüft (BOOTP-Server fehlt) |
| bootpwait | 🟡 | nur Start geprüft (BOOTP-Server fehlt) |
| host | 🟢 | `localhost` → 127.0.0.1 |
| hostconf | 🔴 | baut nicht: `endhostconfent` (Ursache 2) |
| ifconfig | 🔴 | „can't read address for en0“ – Interface-Abfrage scheitert, Ursache offen |
| inetd | 🔴 | baut nicht: `getinetdent` (Ursache 2) |
| intent | 🔴 | baut nicht: `endintent` (Ursache 2) |
| mrecv | 🟡 | nur Start geprüft; gibt Empfangenes über `fwrite(stdout)` aus (Ursache 1) |
| msend | 🟡 | sendet ohne Fehler, Empfang nicht geprüft |
| netstat | 🔴 | baut nicht: `endroutent` (Ursache 2) |
| ping | 🟡 | Antwort kommt, Absender wird aber als 0.0.0.0 statt 127.0.0.1 angezeigt |
| proto | 🟢 | `tcp` → 6 |
| rdir | 🔴 | baut nicht: `clnt_call` (Ursache 3) |
| rmsg | 🔴 | baut nicht: `clnt_call` (Ursache 3) |
| route | 🔴 | baut nicht: `endroutent` (Ursache 2) |
| routectl | 🔴 | baut nicht: `delroutent` (Ursache 2) |
| rpcinfo | 🔴 | baut nicht: `clnt_call` (Ursache 3) |
| rpcmap | 🔴 | baut nicht: `pmap_getmaps` (Ursache 3) |
| rpcnull | 🔴 | baut nicht: `clnt_call` (Ursache 3) |
| rpcport | 🔴 | baut nicht: `pmap_getport` (Ursache 3) |
| rpcscan | 🔴 | baut nicht: `pmap_getport` (Ursache 3) |
| rpcudp | 🔴 | baut nicht: `clnt_call` (Ursache 3) |
| rsort | 🔴 | baut nicht: `clnt_call` (Ursache 3) |
| service | 🟢 | `telnet tcp` → 23 |
| tcprecv | 🟢 | Dateiübertragung über Loopback, Datei gleich |
| tcpsend | 🟢 | Dateiübertragung über Loopback, Datei gleich |
| telnet | 🟡 | ohne Server keine Fehlermeldung (Status 0); Tastatureingabe über `stdin` (Ursache 1) |
| tftp | 🟡 | nur Start geprüft (TFTP-Server fehlt) |

## MEDIA

| Tool | Ampel | Ursache / Bemerkung |
|---|---|---|
| mixer | 🟡 | auf dem Standard-Abbild fehlt das Gerät `/mix` (Fehler 221); kennt `-?` nicht |
| modplay | 🟡 | kennt `-?` nicht (wird als Dateiname gelesen); Wiedergabe nur mit Sound-Abbild (Q9-Flux-Tests) |
| mp3play | 🟡 | wie modplay |
| opmplay | 🟡 | wie modplay |

## DEVELOPMENT

| Tool | Ampel | Ursache / Bemerkung |
|---|---|---|
| iso2kr | ⚪ | Host-Werkzeug ohne Q9-Profil |
| kr2iso | ⚪ | Host-Werkzeug ohne Q9-Profil |
| xiz | 🟢 | Entpacken auf Q9 byte-gleich zum Host (2026-12-02) |

## Prüfverfahren

1. **Bau:** Jedes Tool-Verzeichnis einzeln mit `qmake -P AQQ all`. Dafür liegen die neue `qclib.l` und
   `q9_start.r` vorübergehend in `Q9SDK/Q9/68K/LIBS` und werden danach zurückgelegt.
2. **Start:** Alle gebauten Tools kommen in eine Kopie des Abbilds und werden einmal mit `-?` gestartet.
3. **Funktion:** Pro Tool läuft ein typischer, ungefährlicher Aufruf, zum Beispiel `dir -e`,
   `grep hello t1`, `fixmod -u`, `save` mit Vergleich, `tcpsend`/`tcprecv` über Loopback oder
   `host localhost`. Ein Tool, das eine Gegenstelle braucht (BOOTP, TFTP, Telnet) oder ein Gerät, ist nur
   auf Start geprüft (🟡).
