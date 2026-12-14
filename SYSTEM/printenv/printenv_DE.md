# printenv

Gibt die Umgebungsvariablen des aktuellen Prozesses aus.

## Aufruf

```
printenv [<opt>]
```

## Optionen

| Option | Bedeutung |
| --- | --- |
| `-?` | Aufrufhilfe anzeigen und beenden. |

## Beschreibung

`printenv` gibt jeden Eintrag aus der Umgebung des aktuellen Prozesses zeilenweise auf die Standardausgabe aus. Jedes Argument außer `-?` wird als unbekannte Option abgewiesen.

## Beispiele

```
printenv
printenv -?
```
