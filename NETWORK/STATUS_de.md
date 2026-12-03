# Q9-Tools NETWORK – Status

English version: [STATUS.md](STATUS.md)

Übersicht: [../STATUS_de.md](../STATUS_de.md)

Stand: 2026-12-03. 68k: gebaut mit Profil `AQQ` gegen die C-Bibliothek aus Q9-QCC `main` (fe519a0) mit der Korrektur aus Q9-QCC PR #43, geprüft im Emulator Q9-Flux (68030).

## Legende

| Zeichen | Bedeutung |
|---|---|
| 🟢 | baut, startet, ein typischer Aufruf liefert das erwartete Ergebnis |
| 🟡 | baut und startet, aber eingeschränkt (Funktion unvollständig, Ausgabe fehlerhaft oder nur der Start geprüft) |
| 🔴 | baut nicht, oder die Kernfunktion versagt |
| ⚪ | kein Q9-Ziel (reines Host-Werkzeug) |
| ✗ | für diese Architektur noch nicht verfügbar |

Für Q9/x86 ist noch kein Tool verfügbar: Im SDK fehlen die x86-Header und die x86-C-Bibliothek; bisher gibt es nur Probebauten der Objekte (docs/X86_PORTING_STATUS.md).

Die in den Bemerkungen genannten Ursachen 1 bis 6 stehen in [../STATUS_de.md](../STATUS_de.md#ursachen).

## Tools

| Tool | 68k | x86 | ARM64 | Ursache / Bemerkung |
|---|:-:|:-:|:-:|---|
| beam | 🟡 | ✗ | ✗ | sendet, meldet bei Anzahl 1 aber 2 gesendete Pakete |
| bootptest | 🟡 | ✗ | ✗ | nur Start geprüft (kein BOOTP-Server) |
| bootpwait | 🟡 | ✗ | ✗ | nur Start geprüft (kein BOOTP-Server) |
| host | 🟢 | ✗ | ✗ | `localhost` → 127.0.0.1 |
| hostconf | 🔴 | ✗ | ✗ | baut nicht: `endhostconfent` (Ursache 2) |
| ifconfig | 🔴 | ✗ | ✗ | „can't read address for en0“ – Interface-Abfrage scheitert, Ursache offen |
| inetd | 🔴 | ✗ | ✗ | baut nicht: `getinetdent` (Ursache 2) |
| intent | 🔴 | ✗ | ✗ | baut nicht: `endintent` (Ursache 2) |
| mrecv | 🟢 | ✗ | ✗ | empfängt die Nachricht von msend über Multicast (braucht die Korrektur zu Ursache 1) |
| msend | 🟢 | ✗ | ✗ | Nachricht kommt bei mrecv an |
| netstat | 🔴 | ✗ | ✗ | baut nicht: `endroutent` (Ursache 2) |
| ping | 🟡 | ✗ | ✗ | Antwort kommt, Absender wird aber als 0.0.0.0 angezeigt |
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

Befehle des Referenzsystems, die es in Q9-Tools noch nicht gibt (auf keiner Architektur verfügbar).

| Tool | 68k | x86 | ARM64 | Zweck |
|---|:-:|:-:|:-:|---|
| arp | ✗ | ✗ | ✗ | ARP-Tabelle |
| bootpd | ✗ | ✗ | ✗ | BOOTP-Server |
| chat | ✗ | ✗ | ✗ | Modemdialog für PPP |
| dhcp | ✗ | ✗ | ✗ | DHCP-Client |
| dird | ✗ | ✗ | ✗ | RPC-Verzeichnisserver (Gegenstück zu rdir) |
| exportfs | ✗ | ✗ | ✗ | NFS-Freigaben |
| ftp | ✗ | ✗ | ✗ | FTP-Client |
| ftpd | ✗ | ✗ | ✗ | FTP-Server |
| ftpdc | ✗ | ✗ | ✗ | FTP-Server je Verbindung |
| idbdump | ✗ | ✗ | ✗ | Netzwerk-Datenmodul ausgeben (hängt an der /etc-Entscheidung) |
| idbgen | ✗ | ✗ | ✗ | Netzwerk-Datenmodul erzeugen (hängt an der /etc-Entscheidung) |
| ipstart | ✗ | ✗ | ✗ | IP-Stack starten |
| mbdump | ✗ | ✗ | ✗ | Netzpuffer ausgeben |
| mbinstall | ✗ | ✗ | ✗ | Netzpuffer einrichten |
| mountd | ✗ | ✗ | ✗ | NFS-Mount-Server |
| msgd | ✗ | ✗ | ✗ | RPC-Nachrichtenserver (Gegenstück zu rmsg) |
| ndbmod | ✗ | ✗ | ✗ | Netzwerk-Datenmodul ändern (hängt an der /etc-Entscheidung) |
| ndpio | ✗ | ✗ | ✗ | – |
| nfsc | ✗ | ✗ | ✗ | NFS-Client |
| nfsd | ✗ | ✗ | ✗ | NFS-Server |
| nfsstat | ✗ | ✗ | ✗ | NFS-Statistik |
| pcnfsd | ✗ | ✗ | ✗ | PC-NFS-Anmeldeserver |
| portmap | ✗ | ✗ | ✗ | RPC-Portmapper |
| pppauth | ✗ | ✗ | ✗ | PPP-Anmeldung |
| pppd | ✗ | ✗ | ✗ | PPP-Dienst |
| rcopy | ✗ | ✗ | ✗ | – |
| rexd | ✗ | ✗ | ✗ | Server für entfernte Ausführung |
| rexdc | ✗ | ✗ | ✗ | entfernte Ausführung je Verbindung |
| rload | ✗ | ✗ | ✗ | – |
| routed | ✗ | ✗ | ✗ | Routing-Dienst |
| rpcdump | ✗ | ✗ | ✗ | – |
| rpchost | ✗ | ✗ | ✗ | – |
| rpr | ✗ | ✗ | ✗ | – |
| rstatd | ✗ | ✗ | ✗ | RPC-Statistikserver |
| rup | ✗ | ✗ | ✗ | Rechnerstatus |
| rusers | ✗ | ✗ | ✗ | entfernte Benutzer |
| rusersd | ✗ | ✗ | ✗ | Server für entfernte Benutzer |
| showmount | ✗ | ✗ | ✗ | NFS-Einhängungen |
| sortd | ✗ | ✗ | ✗ | RPC-Sortierserver (Gegenstück zu rsort) |
| spfndpd | ✗ | ✗ | ✗ | – |
| spfndpdc | ✗ | ✗ | ✗ | – |
| spfnppd | ✗ | ✗ | ✗ | – |
| spfnppdc | ✗ | ✗ | ✗ | – |
| spray | ✗ | ✗ | ✗ | RPC-Lasttest |
| sprayd | ✗ | ✗ | ✗ | RPC-Lasttest-Server |
| telnetd | ✗ | ✗ | ✗ | Telnet-Server |
| telnetdc | ✗ | ✗ | ✗ | Telnet-Server je Verbindung |
| tftpd | ✗ | ✗ | ✗ | TFTP-Server |
| tftpdc | ✗ | ✗ | ✗ | TFTP-Server je Verbindung |
| undpd | ✗ | ✗ | ✗ | – |
| undpdc | ✗ | ✗ | ✗ | – |
