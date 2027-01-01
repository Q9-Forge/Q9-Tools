# code

Zeigt den Hexadezimalwert jedes Bytes, das eine Taste sendet.

## Aufruf

```text
code
```

## Optionen

| Option | Beschreibung |
|--------|--------------|
| `-?` | Zeigt die Aufrufsyntax. |

## Beschreibung

`code` schaltet die Standardeingabe auf rohes Lesen einzelner Bytes um: kein Echo, keine Pause, kein Dateiende-Zeichen, und die Zeichen für Abbruch und Quit werden durchgereicht. Für jedes empfangene Byte gibt `code` eine Zeile aus: das Zeichen (Steuerzeichen als `^X`, Bytes ab `80` ohne Zeichen) und danach seinen Wert hexadezimal.

Eine Taste, die eine Escape-Folge sendet, etwa eine Cursortaste, ergibt eine Zeile je Byte. Eine Taste, die nichts sendet, ergibt keine Ausgabe. Damit eignet sich `code`, um Tastaturbelegungen (`setkey`) und die Bytes von Sonderzeichen wie Umlauten zu prüfen.

Das Abbruch- oder Quit-Zeichen des Terminals (meist `^C` oder `^E`) beendet `code`. Danach gelten wieder die vorherigen Terminaloptionen.

## Beispiele

```text
code
Press keys; ^C or ^E ends.
a  -> 61
^[ -> 1B
[  -> 5B
A  -> 41
```

Die letzten drei Zeilen sind die Taste Cursor hoch.
