# rdump

Display headers, section sizes, symbols, and references of ROF objects.

## Usage

```text
rdump <rof-file>
rdump -?
```

## Options

| Option | Description |
| --- | --- |
| `-?` | Show usage summary |

## Description

`rdump` reads a ROF (Relocatable Object Format) file or a library of consecutive ROF members and prints each member's name, series, type/language, edition, and section sizes (code, initialized data, BSS, and stack). It also lists global symbols, external symbol reference counts and records, and local references with their raw type and offset values.

The reader supports Q9 68k series 249, QCC x86 series 999, and native x86 profiles 9 and 9.2. Malformed or unsupported members cause an error. Indexed LIB-GEN archives are not supported.

## Examples

```text
rdump hello.r
rdump clib.l
```
