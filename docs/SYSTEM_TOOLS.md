# Q9 System Tools

Die Systemtools werden mit `qcc` und `qmake` für das Q9-System gebaut und
gegen den Q9-Kernel getestet. Die erzeugten Moduldateien tragen im Dateinamen
das Präfix `Q` (außer `qid`); der interne Q9-Modulname entspricht dem
jeweiligen Kommandonamen.

## Aktueller Stand

Die folgenden Werkzeuge besitzen eine Q9-C-Implementierung und werden als
Q9-Modul gebaut:

`Qattr`, `Qbinex`, `Qbreak`, `Qbuild`, `Qchown`, `Qcmp`, `Qcopy`, `Qcount`,
`Qdate`, `Qdcheck`, `Qdeiniz`, `Qdel`, `Qdeldir`, `Qdevs`, `Qdir`, `Qdump`,
`Qecho`, `Qevents`, `Qfixmod`, `Qfree`, `Qgrep`, `Qhelp`, `Qhostname`,
`Qident`, `Qiniz`, `Qlink`, `Qlist`, `Qload`, `Qmakdir`, `Qmbr`, `Qmdir`,
`Qmfree`, `Qmv`, `Qpaths`, `Qpd`, `Qpr`, `Qprintenv`, `Qprocs`, `qid`,
`Qqsort`, `Qrename`, `Qsave`, `Qsetime`, `Qsleep`, `Qtee`, `Qtouch`, `Qtr`,
`Qunlink` und `Qwhat`.

Jedes dieser Programme besitzt `-?`. Optionen, deren Semantik noch nicht
vollständig hinterlegt ist, werden in der Hilfe ausdrücklich als
`not implemented` gekennzeichnet.

## Bewusst zurückgestellt

- Dateisystemnahe Funktionen wie `free -b`, `copy -c/-f/-w`, `dump -a/-k`
  und `mv -x` benötigen noch die erweiterte Q9-SetStat-/Pfadsemantik.
- `login`, `maps`, `mount`, `undel`, `backup`, `tar` und `frestore` greifen
  auf Systemverwaltung oder Dateisystem-Metadaten zu.

## Bauen

Der Build läuft über `qmake` und unseren Compiler `qcc`. Nach einem Build
kann das erzeugte Modul mit `Qident` oder `qid` auf Header, CRC und
Header-Parität geprüft werden. Die vollständige Optionsmatrix steht in
[`NETWORK_OPTIONS_AUDIT.md`](NETWORK_OPTIONS_AUDIT.md).

Der detailliertere Arbeitsstand und bekannte Kernelgrenzen stehen in
[`PORT_STATUS.md`](PORT_STATUS.md).

## TODO – Q9/68k-Systembibliotheken

- [ ] Eigene Q9-Bibliotheken für die bisher von `unix.l` und `sys_clib.l`
  bereitgestellten Schnittstellen bauen.
- [ ] Die externen 68k-Buildprofile auf die eigenen Bibliotheken umstellen.
- [ ] Die Include-Option im QCC-Profil abgleichen. Beim letzten Buildversuch
  hat der installierte `qcc` das Rezeptargument `-I` abgelehnt.
- [ ] Die betroffenen Systemwerkzeuge neu linken und Modulheader, CRC und
  Funktion auf Q9/68k prüfen.
