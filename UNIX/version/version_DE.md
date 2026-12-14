# version

Gibt Systeminformationen aus.

## Aufruf

```
version [-amnrsv]
```

## Optionen

| Option | Bedeutung |
| --- | --- |
| `-a` | Alle verfügbaren Systeminformationen ausgeben |
| `-m` | Maschinenarchitektur (CPU-Familie) ausgeben |
| `-n` | Netzwerk-Hostname ausgeben |
| `-r` | Kernel-Release (`Edition.Revision` des `kernel`-Moduls) ausgeben |
| `-s` | Namen des Betriebssystems ausgeben |
| `-v` | Systemversion (`Edition` des `init`-Moduls) ausgeben |
| `-?` | Hilfe anzeigen und beenden |

## Beschreibung

Zeigt Angaben zu Betriebssystem und Hardware von Q9 nach Art von UNIX `uname`.
Ohne Optionen werden sämtliche Felder ausgegeben (`-a`).

## Beispiele

```
version
version -sr
version -m
```
