# reboot

Restart the system.

## Usage

```text
reboot
```

## Options

| Option | Description |
|--------|-------------|
| `-?` | Display the command syntax. |

Any other argument is rejected with a parameter error.

## Description

`reboot` restarts the computer like a reset. Unsaved data in running programs is lost. The kernel checks that the caller may do this.

## See also

`halt`, `reboot`, `update`, `usbstat`, `sdinfo`
