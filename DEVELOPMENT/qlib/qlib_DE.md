# qlib

Verwaltet Bibliotheken aus aufeinanderfolgenden ROF-Objektmembern.

## Aufruf

```text
qlib list <library>
qlib create <output> <input>...
qlib add <library> <input> <output>
qlib extract <library> <member> <output>
qlib remove <library> <member> <output>
qlib replace <library> <member> <input> <output>
qlib -?
```

## Optionen

| Option | Bedeutung |
| --- | --- |
| `list <library>` | Membernamen, Serie und Bytegrößen auflisten |
| `create <output> <input>...` | Neue Bibliothek aus einer oder mehreren ROF-Eingabedateien erstellen |
| `add <library> <input> <output>` | `<input>` an `<library>` anhängen und nach `<output>` schreiben |
| `extract <library> <member> <output>` | `<member>` aus `<library>` nach `<output>` extrahieren |
| `remove <library> <member> <output>` | `<output>` aus `<library>` ohne `<member>` schreiben |
| `replace <library> <member> <input> <output>` | `<member>` an seiner Position durch `<input>` ersetzen |
| `-?` | Aufrufhilfe anzeigen |

## Beschreibung

`qlib` verwaltet ROF-Bibliotheken (Relocatable Object Format), die aus aufeinanderfolgenden ROF-Membern bestehen. Alle Eingabeobjekte und -bibliotheken werden vor dem Kopieren jedes Members validiert.

`<output>` muss ein neuer Dateipfad sein; vorhandene Dateien werden nicht überschrieben. Bei einem Schreibfehler wird eine unvollständige Ausgabedatei nach Möglichkeit entfernt. `extract`, `remove` und `replace` erfordern genau einen Member mit dem angegebenen PSECT-Namen `<member>`. Die Reihenfolge der Member bleibt für den 68k-Linker erhalten. Indizierte LIB-GEN-Archive werden nicht unterstützt.

## Beispiele

```text
qlib list clib.l
qlib create mylib.l init.r io.r util.r
qlib add mylib.l math.r mylib2.l
qlib extract mylib2.l util util.r
qlib replace mylib2.l util util_new.r mylib3.l
```
