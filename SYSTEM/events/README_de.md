# Qevents

Zeigt die Event-Tabelle des Q9-Systems oder löscht ein benanntes Event.
Die erzeugte Datei heißt `Qevents`, der Modulname im Kopf ist `events`.

```
events              Event-Tabelle zeigen
events -h           Werte hexadezimal
events -k[=]<name>  benanntes Event löschen
events -?           Aufruftext
```

Jeder benutzte Eintrag zeigt seine ID (Eventnummer im oberen Wort,
Tabellenindex im unteren), Namen, Wert, Warte- und Signal-Inkrement und
Benutzungszähler, in den Spalten des Referenzsystems. Die Tabelle wird mit
`_os9_ev_info` Eintrag für Eintrag gelesen (Q9-QCC PR #47).

Warte- und Signal-Inkrement sind vorzeichenbehaftete 16-Bit-Werte. `events`
maskiert sie auf 16 Bit und erweitert das Vorzeichen selbst; das Ergebnis ist
daher gleich, ob der Compiler ein `short` mit oder ohne Vorzeichenerweiterung
lädt (KNOWN_BUGS 15, Q9-QCC PR #67); beide Varianten wurden auf 68k geprüft.

Bau: `qmake -P AQQ all` in diesem Verzeichnis.
