# Q9-Tools

Q9-Tools contains system, network, language and media utilities for the
Q9-System.

The tools are grouped by purpose:

- `SYSTEM/` — system and file commands (`dir`, `copy`, `procs`, ...)
- `APPS/` — applications and document tools ([`qe`](APPS/qe/README.md), [`md`](APPS/md/README.md))
- `UNIX/` — UNIX style commands without a Q9 counterpart of the same name (`ls`, `ps`, `rm`, ...)
- `NETWORK/` — network utilities and services (`ping`, `telnet`, `rpcinfo`, ...)
- `MEDIA/` — sound, image and video tools (`mp3play`, `modplay`, `opmplay`,
  `mixer`); see [`docs/MEDIA_TOOLS.md`](docs/MEDIA_TOOLS.md)
- `DEVELOPMENT/` — tools for the Q9-System and the cross-build hosts (`xiz`) and
  the host-side source converters (`iso2kr`, `kr2iso`); see
  [`DEVELOPMENT/README.md`](DEVELOPMENT/README.md)

The [port guide](ports/common/README.md) lists the commands selected by
the Q9-OS image builders, including the window, audio and storage utilities.
Set `Q9_TOOLS_ROOT` in Q9-OS to select this checkout.

Each standalone tool has a directory inside its group, for example `SYSTEM/dir/`. Supported groups have a `q9makefile`; `APPS` is not yet included in the group build. Status notes for the system and network tools
are in [`docs/`](docs/).

Build with `qmake` from this directory, for example `qmake all` for the target
system and network tools or `qmake macCla` for the host tools; `qmake` alone
lists the targets. The output directory is set once in the top-level
`q9makefile` and handed to every tool with `EXPORT`; the tool directories do
not set it. `EXPORT` needs a `qmake` that supports it. Where every workstation
uses the same rule, a tool's `q9makefile` has one section per compiler and
target system, for example `[target: QCC Q9 68K]` and `[target: QCC Q9 X86]`,
instead of one section per configuration; this needs qmake 0.30 or later and
its `qmake.conf` in block form (Q9-QCC `Q9-Make/README.md`).

The collection is under active development.

## License

Q9-Tools is licensed under the [MIT License](LICENSE), except for
[`DEVELOPMENT/iso2kr/iso2kr.c`](DEVELOPMENT/iso2kr/iso2kr.c) (`ansi2knr` by L. Peter
Deutsch, Aladdin Enterprises), which is distributed under the GNU General
Public License (GPL) as stated in its file header.

## ARM64 development port

The Q9 ARM64 development kernel builds `mfree`, `mdir`, `procs`, `echo` and
`sleep`, file/directory tools (including `makdir`), and module-management
commands directly from this repository. See [ports/arm64](ports/arm64/README.md)
for the runtime adapters, build invocation and current limits.

## ESP32 port

The original ESP32 target builds canonical SYSTEM commands through
[ports/esp32](ports/esp32/README.md), using the existing Q9 parameter-block
services and shared freestanding runtime. See the companion Q9-OS
`kernel/ports/esp32/README.md` for building and running the image.
