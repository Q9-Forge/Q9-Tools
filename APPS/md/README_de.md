# md

`md` stellt Markdown-Dateien (oder Standardeingabe) mit Standard-16-Farben-ANSI-Sequenzen
im Terminal dar (Überschriften, **Fett**, *Kursiv*, `Code`, Listen, Zitate und Codeblöcke).

## Aufruf

```
md [-r] [datei ...]
```

- `-r`: Rohtext ohne ANSI-Escape-Sequenzen
- `-?`: Hilfe anzeigen

## Beispiele

```
md /dd/SYS/MAN/DE/dir.1
md /dd/SYS/MAN/DE/dir.1 | more
```
