# Nächster 20er-Block – Reihenfolge

Die direkt umsetzbaren Werkzeuge dieses Durchlaufs sind gebaut:
`Qevents`, `Qtouch` und `Qpaths`. Alle drei wurden mit `qcc` / `qmake`
übersetzt und mit `Qident` auf CRC und Header-Parität geprüft.

Die folgenden Q9-Befehle sind als nächste Arbeiten eingeordnet:

| Tool | Einordnung | Nächster Schritt |
| --- | --- | --- |
| `expand` | eigenes Kompressionsformat | Kompressionsformat festlegen |
| `fixmod` | Modulheader/CRC | Header-Parser und kontrolliertes Neuschreiben |
| `dcheck` | RBF-Dateisystem | read-only Bitmap- und Segmentprüfung |
| `backup` | Rohsektor-Kopie | sichere RBF-Geräteprüfung, danach Kopierlauf |
| `fsave` | Dateisystem-Abbild | Format und Metadaten dokumentieren |
| `frestore` | Dateisystem-Wiederherstellung | Gegenstück zu `fsave` |
| `tar` | Archivformat | vorhandene Archivstruktur wiederverwenden |
| `format` | destruktiv | erst Emulator-Test und Schutzabfragen |
| `mount` | Geräte-/Netzwerkverwaltung | lokale RBF-Variante abtrennen |
| `undel` | RBF-Metadaten | Directory und freie Segmente wiederherstellen |
| `maps` | Kernel-/Prozessdaten | Kernel-DB-Schnittstelle klären |
| `irqs` | Kernel-/Interruptdaten | privilegierten Aufruf klären |
| `login` | Prozess-/Benutzerverwaltung | Authentifizierungsmodell dokumentieren |
| `dird` | Directory-Service | Q9-Directory-Struktur prüfen |
| `dsave` | Disk-Image | Formatvergleich mit `backup` |
| `diskcache` | Gerätestatus | SetStat-Codes und Gerätetypen bestimmen |
| `moded` | Geräteparameter | nur nach getstat/setstat-Matrix |
| `pcformat` | PC-kompatibles Medium | getrennt von RBF-`format` behandeln |
| `compress` | Kompressionswerkzeug | Verhältnis zu `expand` klären |
| `editmod` | Modul-Editor | erst gemeinsame Modul-Header-Library bauen |

`Qevents`, `Qtouch` und `Qpaths` bleiben bewusst als erste funktionsfähige
Basen dokumentiert; die vollständige Ausgabe und alle weiteren
Sonderoptionen folgen später.
