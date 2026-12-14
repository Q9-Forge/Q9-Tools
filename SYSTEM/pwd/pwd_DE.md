# pwd

Gibt das aktuelle Daten- oder Ausführungsverzeichnis des aufrufenden Prozesses aus.

## Aufruf

```
pwd [-x]
pwd -?
```

## Optionen

| Option | Bedeutung |
| --- | --- |
| `-x` | Aktuelles Ausführungsverzeichnis statt des Datenverzeichnisses ausgeben. |
| `-?` | Aufrufhilfe anzeigen und beenden. |

## Beschreibung

`pwd` fragt beim IOMan die aktuellen Arbeitsverzeichnispfade des aufrufenden Prozesses ab, die beim `fork` vererbt werden. Standardmäßig wird das aktuelle Datenverzeichnis ausgegeben; mit `-x` wird das aktuelle Ausführungsverzeichnis ausgegeben. Zum Ändern der Verzeichnisse der Shell dienen die Shell-Builtins `chd` und `chx`.

## Beispiele

```
pwd
pwd -x
```
