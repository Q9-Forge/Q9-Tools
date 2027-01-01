# cat

Hängt Dateien aneinander und gibt sie auf der Standardausgabe aus.

## Aufruf

```
cat [-AbeEnstTuv] [Datei ...]
```

## Optionen

| Option | Bedeutung |
| --- | --- |
| `-A` | Entspricht `-vET` |
| `-b` | Nichtleere Ausgabezeilen nummerieren |
| `-e` | Entspricht `-vE` |
| `-E` | `$` am Ende jeder Zeile anzeigen |
| `-n` | Alle Ausgabezeilen nummerieren |
| `-s` | Aufeinanderfolgende Leerzeilen zusammenfassen |
| `-t` | Entspricht `-vT` |
| `-T` | Tabulatoren als `^I` darstellen |
| `-u` | Ignoriert (POSIX-Kompatibilität) |
| `-v` | Steuerzeichen in `^`- und `M-`-Schreibweise anzeigen |
| `-?` | Hilfe anzeigen und beenden |

## Beschreibung

Liest alle angegebenen Dateien der Reihe nach und gibt sie aus. Ohne Datei
oder bei `-` wird von der Standardeingabe gelesen. Zeilenenden mit CR (Q9) und
LF werden beide erkannt. In Dateien und Pipes gehen sie unverändert, auf einem
Terminal beginnt nach beiden eine neue Zeile. `--` beendet die Optionen.

## Beispiele

```
cat notizen.txt
cat -n teil1.txt teil2.txt
cat -A config
```
