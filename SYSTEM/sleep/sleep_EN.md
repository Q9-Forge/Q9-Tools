# sleep

Suspend execution for a specified duration or until a signal arrives.

## Usage

```text
sleep [<opts>] [<count>] [<opts>]
```

## Options

| Option | Description |
|--------|-------------|
| `-s` | Interpret `<count>` as seconds instead of clock ticks (maximum `8388607`). |
| `-?` | Display the command syntax and options. |

## Description

`sleep` pauses the current process for `<count>` Q9 system clock ticks (or seconds when `-s` is specified). If `<count>` is omitted or `0`, the process sleeps indefinitely until a signal arrives.

## Examples

```text
sleep 100
sleep -s 5
sleep 0
```
