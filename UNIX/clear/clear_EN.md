# clear

Clear the terminal screen.

## Usage

```
clear [-?]
```

## Options

| Option | Description |
| --- | --- |
| `-?` | Display help and exit |

## Description

Sends ANSI escape sequences (`\033[H\033[2J\033[3J`) to move the cursor to
the top-left corner and clear both the visible terminal screen and the
scrollback buffer.

## Examples

```
clear
```
