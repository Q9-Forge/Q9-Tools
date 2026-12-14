# deiniz

Trennt angehängte Systemgeräte.

## Aufruf

```text
deiniz [<opts>] {<devname>}
```

## Optionen

| Option | Bedeutung |
| --- | --- |
| `-z=<file>` | Gerätenamen zeilenweise aus `<file>` lesen |
| `-z` | Gerätenamen zeilenweise von der Standardeingabe lesen |
| `-?` | Aufrufhilfe anzeigen |

## Beschreibung

`deiniz` sucht jedes angegebene Gerät in der Q9-Gerätetabelle und trennt es vom System. Gerätenamen können direkt auf der Kommandozeile übergeben oder über eine Listendatei (`-z=<file>`) bzw. die Standardeingabe (`-z`) eingelesen werden.

Der Rückgabewert ist `0`, wenn alle Geräte erfolgreich getrennt wurden, und `1`, falls mindestens ein Gerät nicht erreichbar oder nicht trennbar war.

## Beispiele

```text
deiniz /t1
deiniz /r0 /r1
deiniz -z=devices.lst
```
