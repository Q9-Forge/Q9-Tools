# power

Execute a platform power or hardware status operation via the kernel.

## Usage

```
halt
reboot
update
usbstat
sdinfo
```

## Options

| Option | Description |
| --- | --- |
| *(none)* | This command accepts no options or arguments; any parameter causes a parameter error. |

## Description

`power` is the shared utility behind platform power and hardware control commands (`halt`, `reboot`, `update`, `usbstat`, `sdinfo`). Each command invokes the corresponding kernel power operation (`q9_power`), while the kernel verifies caller permissions before executing the platform action.

## Examples

```
halt
reboot
sdinfo
```
