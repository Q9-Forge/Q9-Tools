# q9ai

Unterhaltung mit einer KI, die auf Wunsch auch Befehle auf diesem Rechner ausführt.

## Aufruf

```text
q9ai [-p] [-r rows] [-c columns] [-d port] [question]
```

## Optionen

| Option | Beschreibung |
| --- | --- |
| `-p` | Zeilenweise Ausgabe statt des geteilten Bildschirms. |
| `-r rows` | Zeilen des Bildschirms, üblich 24. |
| `-c columns` | Spalten des Bildschirms, üblich 80. |
| `-d port` | TCP-Port, üblich 2099 (68k: Gerät, üblich `/x8`). |
| `question` | Stellt eine einzelne Frage und endet. |
| `-?` | Zeigt die Aufrufsyntax. |

## Beschreibung

Die KI läuft nicht auf Q9, sondern auf einem anderen Rechner im Netz. Dort wird das Programm `q9ai_bridge.py` aus Q9-Flux gestartet; es verbindet sich mit dem wartenden `q9ai`. Den nötigen Aufruf zeigt `q9ai` beim Start an.

Der Bildschirm ist geteilt: oben die Shell, unten die Unterhaltung. TAB wechselt zwischen beiden, Ctrl-L zeichnet neu, Ctrl-C oder `/quit` beendet. `/help` nennt weitere Befehle. Das lokale Fenster muss ANSI-Sequenzen verstehen (`wansi`).

Will die KI einen Befehl ausführen oder eine Datei lesen oder schreiben, fragt `q9ai` vorher: `y` erlaubt es einmal, `a` für den Rest der Sitzung ohne weitere Nachfrage, jede andere Taste lehnt ab.

Die Verbindung ist nicht verschlüsselt, und der erste Rechner, der sich verbindet, wird angenommen. `q9ai` zeigt seine Adresse an. Deshalb nur im eigenen Netz verwenden und `a` mit Bedacht wählen.

## Beispiele

```text
q9ai
q9ai -r 40 -c 120
q9ai Was macht der Befehl mdir
```

## Siehe auch

`wansi`, `ssh`
