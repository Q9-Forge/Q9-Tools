# ps

Zeigt eine Momentaufnahme der laufenden Prozesse.

## Aufruf

```
ps [-aAefl] [-p PID,...] [-t TTY,...] [-u Benutzer,...] [--no-headers]
ps [aux]
```

## Optionen

| Option | Bedeutung |
| --- | --- |
| `-A`, `-e` | Alle Prozesse auswählen |
| `-a` | Alle Prozesse mit zugeordnetem Terminal auswählen |
| `-f` | Volles Format (`UID PID PPID C STIME TTY TIME CMD`) |
| `-l` | Langes Format (`S UID PID PPID PRI SZ TTY TIME CMD`) |
| `-p Liste` | Prozesse nach Prozessnummer (PID) auswählen |
| `-t Liste` | Prozesse nach Terminal auswählen |
| `-u Liste` | Prozesse nach Benutzername oder `Gruppe.Benutzer` auswählen |
| `--no-headers` | Kopfzeile weglassen |
| `a` | BSD-Stil: alle Prozesse mit Terminal |
| `u` | BSD-Stil: benutzerorientiertes Ausgabeformat |
| `x` | BSD-Stil: auch Prozesse ohne Terminal einbeziehen |
| `-?` | Hilfe anzeigen und beenden |

## Beschreibung

Listet aktive Q9-Prozesse auf. Standardmäßig erscheinen nur Prozesse des
Aufrufers am selben Terminal. `SZ` und `MEM` geben den Speicherverbrauch in
KiB an, `C` ist immer `0`, und `CMD` nennt das Primärmodul (Q9 speichert keine
Aufrufargumente im Prozessdeskriptor).

## Beispiele

```
ps
ps -ef
ps aux
```
