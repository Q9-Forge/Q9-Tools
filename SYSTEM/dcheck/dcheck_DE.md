# dcheck

Prüft grundlegende RBF-Datenträgerparameter auf einem Gerät (nur lesend).

## Aufruf

```text
dcheck [<opts>] {<device>}
```

## Optionen

| Option | Bedeutung |
| --- | --- |
| `-q` | Stiller Modus; normale Parameterausgabe unterdrücken und nur Fehler melden |
| `-?` | Aufrufhilfe anzeigen |

## Beschreibung

`dcheck` öffnet jedes angegebene Gerät im Lesemodus, liest Sektor 0 und gibt Datenträgernamen, Sektoranzahl, Clustergröße sowie die Bitmap-Größe in Bytes aus. Ist einer dieser Grundparameter null oder lässt sich Sektor 0 nicht lesen, meldet `dcheck` einen Fehler und beendet mit Status `1`.

Diese Implementierung arbeitet ausschließlich lesend; eine Reparatur ist nicht aktiviert.

Auf den 64-Bit-Systemen darf das `@` hinter dem Gerätenamen fehlen. Geprüft werden nur klassische RBF-Laufwerke, keine im OS-9000-Format.

## Beispiele

```text
dcheck /h0@
dcheck -q /dd@ /h0@
```
