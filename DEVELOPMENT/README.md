# DEVELOPMENT

Tools that are not only for the Q9-System but also for the cross-build
systems: each tool here builds for the host profiles (macOS, Linux, Windows)
and for Q9/68k, so the same command is available on the development machine
and on the Q9.

German version: [README_de.md](README_de.md)

| Tool  | Purpose                                              | Profiles |
|-------|------------------------------------------------------|----------|
| `xiz` | list, test and unpack help picture archives (`.xiz`) | ACA, ACI, LGL, WCW; AQQ, LQQ, WQQ, QQQ |
| `iso2kr` | convert ISO C to K&R C (host-side source converter) | ACA, ACI, ICI, LGL, RGR, HGH, WCW |
| `kr2iso` | convert K&R C to ISO C (host-side source converter) | ACA, ACI, ICI, LGL, RGR, HGH, WCW |

Build from this directory with `qmake -P <profile> all`, for example
`qmake -P ACA all` for macOS or `qmake -P AQQ all` for Q9/68k. Host tools go to
`HOST_OUTPUT_DIR`, Q9 modules to `TARGET_OUTPUT_DIR` of the profile.
