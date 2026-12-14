# gplist

Lists the shared WINMAN graphics and pattern buffers.

## Usage

```text
gplist
```

## Options

| Option | Description |
| --- | --- |
| *(none)* | This command takes no options |

## Description

`gplist` opens `/term` and queries WINMAN via `Q9A_SS_GPLIST` to inspect all allocated graphics and pattern buffer slots, working from both window shells and serial shells when WINMAN is active.

For each buffer, it prints the hexadecimal group and buffer key (`Grp`, `Buf`), buffer type (`Cursor`, `Text`, `Pixels`, `Packed`, `Font`, `Reserved`, or `Loading`), dimensions (`Width x Height`), and capacity in bytes, followed by a summary of used slots and total buffers.

## Examples

```text
gplist
```
