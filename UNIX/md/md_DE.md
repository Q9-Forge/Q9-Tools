# md

Stellt Markdown-Dateien formatiert im Terminal dar.

## Aufruf

```
md [-r] [Datei ...]
```

## Optionen

| Option | Bedeutung |
| --- | --- |
| `-r` | Rohtext ohne ANSI-Escape-Sequenzen ausgeben |
| `-?` | Hilfe anzeigen und beenden |

## Beschreibung

Liest Markdown aus den angegebenen Dateien (oder bei fehlender Datei bzw. `-`
aus der Standardeingabe) und formatiert Überschriften, Fettdruck, Kursivschrift,
Inline-Code, Links, Listen, Trennlinien, Zitate, Codeblöcke und Tabellen mit
16-Farben-ANSI-Sequenzen. Für längere Texte lässt sich die Ausgabe an `more`
weiterleiten.

## Beispiele

```
md /dd/SYS/MAN/DE/ls.1
md -r notizen.md
md /dd/SYS/MAN/DE/dir.1 | more
```
