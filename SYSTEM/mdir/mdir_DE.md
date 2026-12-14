# mdir

Listet die Einträge des residenten Modulverzeichnisses auf.

## Aufruf

```
mdir [<opts>] [<modname>...] [<opts>]
```

## Optionen

| Option | Bedeutung |
| --- | --- |
| `-e` | Erweiterte Ausgabe mit Adresse, Größe, Besitzer, Rechten, Typ, Revisionen, Edition, Linkzahl und Modulname. |
| `-a` | In der erweiterten Ausgabe die Modulsprache statt des Modultyps anzeigen. |
| `-u` | Unformatierte Ausgabe: ein Modulname pro Zeile ohne Titelzeile. |
| `-t=<type>` | Einträge nach Modultyp filtern (`Prog`, `Subr`, `Data`, `Trap`, `Sys`, `Fman`, `Driv`, `Desc`). |
| `-?` | Aufrufhilfe anzeigen und beenden. |

## Beschreibung

`mdir` zeigt die derzeit im Systemspeicher residenten Module an. Ohne Optionen werden die Modulnamen spaltenweise mit einer Titelzeile ausgegeben. Optionen können kombiniert (z. B. `-ea`) und vor oder nach den Modulnamen angegeben werden. Typfilter und Modulnamen werden unabhängig von Groß- und Kleinschreibung verglichen.

## Beispiele

```
mdir
mdir -e
mdir -ea -t=Driv
mdir -u kernel init
```
