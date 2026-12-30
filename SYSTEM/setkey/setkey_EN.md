# setkey

Show or change the keyboard layout of the console.

German version: [setkey_DE.md](setkey_DE.md)

## Usage

```text
setkey [name]
```

## Options

| Option | Description |
|--------|-------------|
| `(none)` | Show the current layout. |
| `us` | Select the US layout built into the keyboard drivers. |
| `name` | Load `/dd/SYS/KEYMAPS/name`, for example `de`. Upper case is accepted. |

## Description

`setkey` opens `/term`, which owns the keyboard, and sends the layout with
`Q$SetStt` code `Q9A_SS_KEYMAP`. The change applies to all windows at once
and lasts until the next start. Add a line such as `setkey de` to
`/dd/startup` to select a layout at every start.

A layout assigns the letter, digit and punctuation keys in three layers:
without modifier, with Shift and with AltGr (the right Alt key). The left
Alt key keeps the window shortcuts. Enter, Escape, the cursor, function
and keypad keys do not change.

The German layout `de` swaps Y and Z and puts the symbols where the key
caps show them, including `@ { } [ ] \ | ~` on AltGr and `< > |` on the
extra key next to the left Shift. Umlauts, `ß`, `§`, `°` and `€` produce no
character yet, because the console fonts lack these glyphs.

New layouts are text files in `driver/usb/keymaps` of Q9-OS. The image
build encodes them into `/dd/SYS/KEYMAPS`.

The layout works with USB keyboards on the Pi 400 and on PCs running the
native 64-bit system. Other consoles report that they have no loadable
keyboard layouts.

## Examples

```text
setkey
setkey de
setkey us
```
