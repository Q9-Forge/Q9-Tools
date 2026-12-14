# kr2iso - Formatkonverter von K&R- zu ISO-C

Konvertiert C-Code vom Stil nach Kernighan & Ritchie (K&R) in ISO-C (moderner ANSI-C-Stil).

## Funktionen

- Konvertiert Funktionsdeklarationen vom K&R-Stil in den ISO-Stil
- Behält die gesamte Programmlogik und alle Kommentare bei
- Verwendet `clang-format` mit LLVM-Konfiguration (modernes ISO)

## Installation

```bash
# Benötigt clang-format
# macOS: brew install clang-format
# Linux: apt-get install clang-format
# Windows: Download aus den LLVM-Releases
```

## Verwendung

```bash
./kr2iso.sh input.c
./kr2iso.sh input.c -o output.c
./kr2iso.sh *.c  # Stapelkonvertierung
```

## ISO-C-Stil

ISO-C-Stil (LLVM-Format):
- Öffnende geschweifte Klammer bei Funktionen in neuer Zeile
- Einrückung mit 2 Leerzeichen
- Moderne Funktionsdeklarationen mit Typen

## Beispiel

K&R-Stil:
```c
int
add(a, b)
    int a;
    int b;
{
    return a + b;
}
```

ISO-Stil:
```c
int add(int a, int b) {
    return a + b;
}
```
