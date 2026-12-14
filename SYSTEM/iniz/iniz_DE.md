# iniz

Initialisiert ein oder mehrere Q9-Systemgeräte und hängt sie ein.

## Aufruf

```text
iniz [<opts>] {<devname>}
```

## Optionen

| Option | Bedeutung |
| --- | --- |
| `-k` | Angehängt halten, ohne eine weitere Attach-Referenz hinzuzufügen (wo unterstützt) |
| `-z` | Gerätenamen von der Standardeingabe lesen |
| `-z=<file>` | Gerätenamen aus `<file>` lesen |
| `-?` | Aufrufhilfe anzeigen |

## Beschreibung

`iniz` hängt jedes angegebene Systemgerät über `attach()` (`I$Attach`) ein, sodass das Gerät nach dem Beenden des Befehls initialisiert und angehängt bleibt.

Gerätenamen können direkt auf der Befehlszeile angegeben oder zeilenweise über `-z` bzw. `-z=<file>` eingelesen werden. Auf Zielen mit Unterstützung für `FAM_ATTACH_ENSURE` stellt `-k` sicher, dass ein bereits angehängtes Gerät aktiv bleibt, ohne den Attach-Referenzzähler weiter zu erhöhen.

## Beispiele

```text
iniz w2
iniz -k /w2
iniz -z=devices.lst
```
