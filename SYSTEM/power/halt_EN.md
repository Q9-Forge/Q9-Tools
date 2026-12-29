# halt

Halt the system.

## Usage

```text
halt
```

## Options

| Option | Description |
|--------|-------------|
| `-?` | Display the command syntax. |

Any other argument is rejected with a parameter error.

## Description

`halt` stops all processes and halts the processor. The kernel checks that the caller may do this. Switch the computer off or reset it afterwards.

## See also

`halt`, `reboot`, `update`, `usbstat`, `sdinfo`
