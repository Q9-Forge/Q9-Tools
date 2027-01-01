# setkey

Tastaturbelegung der Konsole anzeigen oder ändern.

English version: [setkey_EN.md](setkey_EN.md)

## Aufruf

```text
setkey [name]
```

## Optionen

| Option | Bedeutung |
|--------|-----------|
| `(keine)` | Aktuelle Belegung anzeigen. |
| `us` | Die in die Tastaturtreiber eingebaute US-Belegung wählen. |
| `name` | `/dd/SYS/KEYMAPS/name` laden, zum Beispiel `de`. Großbuchstaben sind erlaubt. |

## Beschreibung

`setkey` öffnet `/term`, dem die Tastatur gehört, und schickt die Belegung
mit dem `Q$SetStt`-Code `Q9A_SS_KEYMAP`. Die Änderung gilt sofort für alle
Fenster und bis zum nächsten Start. Mit einer Zeile wie `setkey de` in
`/dd/startup` wird die Belegung bei jedem Start gewählt.

Eine Belegung legt die Buchstaben-, Ziffern- und Satzzeichentasten in drei
Ebenen fest: ohne Umschalttaste, mit Shift und mit AltGr (rechte Alt-Taste).
Die linke Alt-Taste behält die Fenster-Kürzel. Enter, Escape, Cursor-,
Funktions- und Ziffernblocktasten ändern sich nicht.

Die deutsche Belegung `de` vertauscht Y und Z und legt die Sonderzeichen
dorthin, wo sie auf den Tasten stehen, darunter `@ { } [ ] \ | ~` auf AltGr
und `< > |` auf der zusätzlichen Taste neben der linken Shift-Taste. Umlaute,
`ß`, `§`, `°` und `€` erzeugen noch kein Zeichen, weil den Konsolenschriften
diese Zeichen fehlen.

Neue Belegungen sind Textdateien in `driver/usb/keymaps` von Q9-OS. Der
Image-Bau übersetzt sie nach `/dd/SYS/KEYMAPS`.

Die Belegung wirkt für USB-Tastaturen am Pi 400 und an PCs mit dem nativen
64-Bit-System. Andere Konsolen melden, dass sie keine ladbaren
Tastaturbelegungen haben.

## Beispiele

```text
setkey
setkey de
setkey us
```
