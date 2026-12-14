# mbr

Untersucht den Aufbau einer Platte oder eines Abbilds und erzeugt passende Gerätedeskriptoren.

## Aufruf

```
mbr <device-or-image> [<pcf-templ>] [<rbf-templ>]
mbr -?
```

## Optionen

| Option | Bedeutung |
| --- | --- |
| `<device-or-image>` | Zu untersuchendes Laufwerk oder Abbild. |
| `<pcf-templ>` | PCF-Gerätedeskriptor-Vorlage für gefundene FAT-Partitionen. |
| `<rbf-templ>` | RBF-Gerätedeskriptor-Vorlage für gefundene RBF-Partitionen (ohne Angabe wird `<pcf-templ>` verwendet). |
| `-?` | Aufrufhilfe anzeigen und beenden. |

## Beschreibung

`mbr` liest LSN 0 einer Platte oder Abbilddatei und erkennt eine MBR-Partitionstabelle (samt FAT-BPB oder RBF-Bootsektor je Partition), ein direktes FAT-Dateisystem ab LSN 0 oder ein direktes RBF-Dateisystem ab LSN 0 (z. B. `/dd@`, inklusive Sektoren, Belegungstabelle, Wurzelverzeichnis, Sektorgröße mit `0` = 256 Byte und Datenträgername). GPT-Platten werden gemeldet, aber nicht unterstützt. Werden Deskriptor-Vorlagen übergeben, erzeugt `mbr` für jede FAT-Partition einen PCF-Deskriptor und für jede RBF-Partition einen RBF-Deskriptor (`d0`..`d3`). Exit-Status: `0` Aufbau gezeigt, `1` Gerät nicht lesbar, `2` falscher Aufruf, `3` kein bekannter Aufbau, `4` GPT erkannt.

## Beispiele

```
mbr /dd@
mbr disk.img pcf_tmpl rbf_tmpl
```
