# Q9-Tools NETWORK – Status

English version: [STATUS.md](STATUS.md)

Übersicht: [../STATUS_de.md](../STATUS_de.md)

Stand: 2026-12-03. 68k: gebaut mit Profil `AQQ` gegen die C-Bibliothek aus Q9-QCC `main` (a682602) mit der Korrektur aus Q9-QCC PR #43, geprüft im Emulator Q9-Flux (68030).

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
| beam | 🟡 | ✗ | ✗ | sendet wie vorgesehen Anzahl + 1 Pakete (Startpaket 0 bis Endpaket); Empfang nicht geprüft |
| bootptest | 🟡 | ✗ | ✗ | nur Start geprüft (kein BOOTP-Server) |
| bootpwait | 🟡 | ✗ | ✗ | nur Start geprüft (kein BOOTP-Server) |
| host | 🟢 | ✗ | ✗ | `localhost` → 127.0.0.1 |
| hostconf | 🔴 | ✗ | ✗ | baut nicht: `endhostconfent` (Ursache 2) |
| ifconfig | 🟢 | ✗ | ✗ | enet0 (Standard) und lo0 geprüft; braucht Q9-QCC PR #44 (Strukturfeld als Wert), vorher 0.0.0.0 oder Absturz |
| inetd | 🔴 | ✗ | ✗ | baut nicht: `getinetdent` (Ursache 2) |
| intent | 🔴 | ✗ | ✗ | baut nicht: `endintent` (Ursache 2) |
| mrecv | 🟢 | ✗ | ✗ | empfängt die Nachricht von msend über Multicast (braucht die Korrektur zu Ursache 1) |
| msend | 🟢 | ✗ | ✗ | Nachricht kommt bei mrecv an |
| netstat | 🔴 | ✗ | ✗ | baut nicht: `endroutent` (Ursache 2) |
| ping | 🟢 | ✗ | ✗ | Antwort von 127.0.0.1; braucht Q9-QCC PR #44 (Strukturfeld als Wert), vorher 0.0.0.0 |
| proto | 🟢 | ✗ | ✗ | `tcp` → 6 |
| rdir | 🔴 | ✗ | ✗ | baut nicht: `clnt_call` (Ursache 3) |
| rmsg | 🔴 | ✗ | ✗ | baut nicht: `clnt_call` (Ursache 3) |
| route | 🔴 | ✗ | ✗ | baut nicht: `endroutent` (Ursache 2) |
| routectl | 🔴 | ✗ | ✗ | baut nicht: `delroutent` (Ursache 2) |
| rpcinfo | 🔴 | ✗ | ✗ | baut nicht: `clnt_call` (Ursache 3) |
| rpcmap | 🔴 | ✗ | ✗ | baut nicht: `pmap_getmaps` (Ursache 3) |
| rpcnull | 🔴 | ✗ | ✗ | baut nicht: `clnt_call` (Ursache 3) |
| rpcport | 🔴 | ✗ | ✗ | baut nicht: `pmap_getport` (Ursache 3) |
| rpcscan | 🔴 | ✗ | ✗ | baut nicht: `pmap_getport` (Ursache 3) |
| rpcudp | 🔴 | ✗ | ✗ | baut nicht: `clnt_call` (Ursache 3) |
| rsort | 🔴 | ✗ | ✗ | baut nicht: `clnt_call` (Ursache 3) |
| service | 🟢 | ✗ | ✗ | `telnet tcp` → 23 |
| tcprecv | 🟢 | ✗ | ✗ | Dateiübertragung über Loopback, Datei gleich |
| tcpsend | 🟢 | ✗ | ✗ | Dateiübertragung über Loopback, Datei gleich |
| telnet | 🟡 | ✗ | ✗ | wartet nach dem Verbindungsversuch auf Eingabe; ohne Server nicht weiter geprüft |
| tftp | 🟡 | ✗ | ✗ | nur Start geprüft (kein TFTP-Server) |

## Fehlend gegenüber dem Referenzsystem

Befehle des Referenzsystems, die es in Q9-Tools noch nicht gibt (noch auf keiner Architektur verfügbar; Ziel sind alle drei Architekturen). Die Spalte „Referenz“ sagt, in welcher Linie des Referenzsystems es den Befehl gibt: 68k, x86 oder beide.

| Tool | 68k | x86 | ARM64 | Referenz | Zweck |
|---|:-:|:-:|:-:|:-:|---|
| arp | ✗ | ✗ | ✗ | 68k + x86 | ARP-Tabelle |
| bootpd | ✗ | ✗ | ✗ | 68k + x86 | BOOTP-Server |
| chat | ✗ | ✗ | ✗ | 68k | Modemdialog für PPP |
| dhcp | ✗ | ✗ | ✗ | 68k + x86 | DHCP-Client |
| dird | ✗ | ✗ | ✗ | 68k | RPC-Verzeichnisserver (Gegenstück zu rdir) |
| exportfs | ✗ | ✗ | ✗ | 68k + x86 | NFS-Freigaben |
| ftp | ✗ | ✗ | ✗ | 68k + x86 | FTP-Client |
| ftpd | ✗ | ✗ | ✗ | 68k + x86 | FTP-Server |
| ftpdc | ✗ | ✗ | ✗ | 68k + x86 | FTP-Server je Verbindung |
| hawkview | ✗ | ✗ | ✗ | x86 | unklar |
| idbdump | ✗ | ✗ | ✗ | 68k + x86 | Netzwerk-Datenmodul ausgeben (hängt an der /etc-Entscheidung) |
| idbgen | ✗ | ✗ | ✗ | 68k + x86 | Netzwerk-Datenmodul erzeugen (hängt an der /etc-Entscheidung) |
| ipstart | ✗ | ✗ | ✗ | 68k + x86 | IP-Stack starten |
| mbdump | ✗ | ✗ | ✗ | 68k + x86 | Netzpuffer ausgeben |
| mbinstall | ✗ | ✗ | ✗ | 68k + x86 | Netzpuffer einrichten |
| mbinstall_csl | ✗ | ✗ | ✗ | x86 | Netzpuffer einrichten (Variante) |
| mbufsys | ✗ | ✗ | ✗ | x86 | unklar |
| mbufusr | ✗ | ✗ | ✗ | x86 | unklar |
| mountd | ✗ | ✗ | ✗ | 68k + x86 | NFS-Mount-Server |
| msgd | ✗ | ✗ | ✗ | 68k + x86 | RPC-Nachrichtenserver (Gegenstück zu rmsg) |
| ndbmod | ✗ | ✗ | ✗ | 68k + x86 | Netzwerk-Datenmodul ändern (hängt an der /etc-Entscheidung) |
| ndpio | ✗ | ✗ | ✗ | 68k + x86 | unklar |
| nfsc | ✗ | ✗ | ✗ | 68k + x86 | NFS-Client |
| nfsd | ✗ | ✗ | ✗ | 68k + x86 | NFS-Server |
| nfsstat | ✗ | ✗ | ✗ | 68k + x86 | NFS-Statistik |
| pcnfsd | ✗ | ✗ | ✗ | 68k + x86 | PC-NFS-Anmeldeserver |
| portmap | ✗ | ✗ | ✗ | 68k + x86 | RPC-Portmapper |
| pppauth | ✗ | ✗ | ✗ | 68k + x86 | PPP-Anmeldung |
| pppd | ✗ | ✗ | ✗ | 68k + x86 | PPP-Dienst |
| rcopy | ✗ | ✗ | ✗ | 68k | unklar |
| rexd | ✗ | ✗ | ✗ | 68k | Server für entfernte Ausführung |
| rexdc | ✗ | ✗ | ✗ | 68k | entfernte Ausführung je Verbindung |
| rload | ✗ | ✗ | ✗ | 68k | unklar |
| routed | ✗ | ✗ | ✗ | 68k + x86 | Routing-Dienst |
| router | ✗ | ✗ | ✗ | x86 | unklar |
| rpcdump | ✗ | ✗ | ✗ | 68k + x86 | unklar |
| rpchost | ✗ | ✗ | ✗ | 68k + x86 | unklar |
| rpr | ✗ | ✗ | ✗ | 68k | unklar |
| rstatd | ✗ | ✗ | ✗ | 68k + x86 | RPC-Statistikserver |
| rup | ✗ | ✗ | ✗ | 68k + x86 | Rechnerstatus |
| rusers | ✗ | ✗ | ✗ | 68k + x86 | entfernte Benutzer |
| rusersd | ✗ | ✗ | ✗ | 68k + x86 | Server für entfernte Benutzer |
| showmount | ✗ | ✗ | ✗ | 68k + x86 | NFS-Einhängungen |
| sortd | ✗ | ✗ | ✗ | 68k | RPC-Sortierserver (Gegenstück zu rsort) |
| spfndpd | ✗ | ✗ | ✗ | 68k + x86 | unklar |
| spfndpdc | ✗ | ✗ | ✗ | 68k + x86 | unklar |
| spfnppd | ✗ | ✗ | ✗ | 68k + x86 | unklar |
| spfnppdc | ✗ | ✗ | ✗ | 68k + x86 | unklar |
| spray | ✗ | ✗ | ✗ | 68k | RPC-Lasttest |
| sprayd | ✗ | ✗ | ✗ | 68k | RPC-Lasttest-Server |
| telnetd | ✗ | ✗ | ✗ | 68k + x86 | Telnet-Server |
| telnetdc | ✗ | ✗ | ✗ | 68k + x86 | Telnet-Server je Verbindung |
| tftpd | ✗ | ✗ | ✗ | 68k + x86 | TFTP-Server |
| tftpdc | ✗ | ✗ | ✗ | 68k + x86 | TFTP-Server je Verbindung |
| undpd | ✗ | ✗ | ✗ | 68k + x86 | unklar |
| undpdc | ✗ | ✗ | ✗ | 68k + x86 | unklar |
