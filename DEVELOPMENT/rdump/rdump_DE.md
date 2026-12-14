# rdump

Zeigt Header, Sektionsgrößen, Symbole und Referenzen von ROF-Objekten an.

## Aufruf

```text
rdump <rof-file>
rdump -?
```

## Optionen

| Option | Bedeutung |
| --- | --- |
| `-?` | Aufrufhilfe anzeigen |

## Beschreibung

`rdump` liest eine ROF-Datei (Relocatable Object Format) oder eine Bibliothek aus aufeinanderfolgenden ROF-Membern und gibt je Member Name, Serie, Typ/Sprache, Edition sowie die Sektionsgrößen (Code, initialisierte Daten, BSS und Stack) aus. Außerdem werden globale Symbole, externe Symbolreferenzen sowie lokale Referenzen mit Rohtyp und Offset angezeigt.

Unterstützt werden die Q9-68k-Serie 249, die QCC-x86-Serie 999 sowie die nativen x86-Profile 9 und 9.2. Fehlerhafte oder nicht unterstützte Member führen zu einem Fehler. Indizierte LIB-GEN-Archive werden nicht unterstützt.

## Beispiele

```text
rdump hello.r
rdump clib.l
```
