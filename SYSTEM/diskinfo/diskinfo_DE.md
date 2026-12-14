# diskinfo

Zeigt die Rohgeometrie, MBR-Partitionseinträge und geprüfte GPT-Partitionen von Datenträgern an.

## Aufruf

```text
diskinfo
```

## Optionen

| Option | Bedeutung |
| --- | --- |
| *(keine)* | Dieser Befehl hat keine Optionen |

## Beschreibung

`diskinfo` prüft die Rohgeräte `/hd0` bis `/hd5`, ohne Dateisysteme einzuhängen. Für jedes erkannte Laufwerk fragt es die Medienparameter ab und gibt Modellnamen, Gesamtzahl der Sektoren und Sektorgröße in Bytes aus.

Enthält Sektor 0 eine MBR-Signatur, gibt `diskinfo` alle belegten MBR-Partitionseinträge mit Partitionstyp, Start-LBA und Sektoranzahl aus. Bei einem Protective MBR (`0xEE`) prüft es sowohl den primären als auch den Backup-GPT-Header sowie die CRC-32-Prüfsummen der Partitionstabelle, zeigt den nutzbaren LBA-Bereich und listet jede belegte GPT-Partition mit Typ, LBA-Bereich, Namen, Größe in MiB sowie erkannten EFI- oder ext-/ext4-Dateisystemdaten auf.

## Beispiele

```text
diskinfo
```
