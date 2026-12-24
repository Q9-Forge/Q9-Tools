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

`power` is the shared utility behind platform power and hardware control commands (`halt`, `reboot`, `update`, `usbstat`, `sdinfo`). On Pi 400, `sdinfo` opens `/dd`, requests a read-only block report with GetStat and writes it to standard output. It requires a system user and a mounted volume with report support. The other commands use `q9_power`.

## Examples

```
halt
reboot
sdinfo
```
