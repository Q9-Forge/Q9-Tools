# gplist

Listet die gemeinsam genutzten WINMAN-Grafik- und Musterpuffer auf.

## Aufruf

```text
gplist
```

## Optionen

| Option | Bedeutung |
| --- | --- |
| *(keine)* | Dieser Befehl hat keine Optionen |

## Beschreibung

`gplist` öffnet `/term` und fragt über `Q9A_SS_GPLIST` alle belegten Grafik- und Musterpuffer-Slots von WINMAN ab. Der Befehl funktioniert sowohl aus Fenster-Shells als auch aus seriellen Shells, solange WINMAN aktiv ist.

Für jeden Puffer werden Gruppen- und Pufferschlüssel (`Grp`, `Buf` hexadezimal), Puffertyp (`Cursor`, `Text`, `Pixels`, `Packed`, `Font`, `Reserved` oder `Loading`), Abmessungen (`Width x Height`) und Kapazität in Bytes ausgegeben, gefolgt von einer Zusammenfassung der genutzten und gesamten Puffer.

## Beispiele

```text
gplist
```
