# break

Enter the Q9 system-level debugger.

## Usage

```text
break
```

## Options

| Option | Description |
| --- | --- |
| *(none)* | Passing any argument prints the usage message and exits with status `1` |

## Description

`break` invokes the Q9 system debugger via the `_os_sysdbg` system call. Its behavior depends on whether a system debugger is installed and enabled in the running kernel. If no debugger is available, `break` prints an error message and exits with status `1`.

## Examples

```text
break
```
