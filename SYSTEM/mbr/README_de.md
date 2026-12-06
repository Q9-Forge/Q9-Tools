# Qmbr

Zeigt den Aufbau einer Platte oder eines Abbilds und erzeugt passende
Gerätedeskriptoren. Die erzeugte Datei heißt `Qmbr`, der Modulname im Kopf ist
`mbr`.

```
mbr <gerät-oder-abbild> [<pcf-vorlage>] [<rbf-vorlage>]
mbr -?
```

`mbr` liest LSN 0 und erkennt:

- eine MBR-Partitionstabelle: jede Partition mit ihrem Bootsektor (FAT-BPB);
- ein FAT-Dateisystem ab LSN 0 (ohne MBR);
- ein RBF-Dateisystem ab LSN 0 (ohne MBR), zum Beispiel die rohe Systemplatte
  `/dd@`: Sektoren, Belegungstabelle, Wurzelverzeichnis, Sektorgröße,
  Datenträgername. Festplatten haben große Werte für die Sektoren pro Spur;
  eine Sektorgröße 0 in LSN 0 bedeutet 256 Byte.

GPT-Platten werden gemeldet, aber nicht unterstützt. Mit einer
Deskriptor-Vorlage schreibt `mbr` für jede FAT-Partition einen PCF- und für
jede RBF-Partition einen RBF-Deskriptor (`d0`..`d3`; ohne `<rbf-vorlage>` dient
die PCF-Vorlage für beide). Exit-Status: 0 Aufbau gezeigt, 1 Gerät nicht
lesbar, 2 falscher Aufruf, 3 kein bekannter Aufbau, 4 GPT.

Bau: `qmake -P AQQ all` in diesem Verzeichnis.
