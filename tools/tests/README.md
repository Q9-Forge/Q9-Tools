# Q9-Tools Test Suite (`tools/tests/`)

German version: [README_de.md](README_de.md)

Automated start (`-?`) and functional tests for Q9-Tools across `host`, `68k` and `arm64`, plus focused unit checks.

## Scripts

| File | Purpose |
|---|---|
| `run_tool_tests.sh` | Shell entry point; optionally sources `${Q9_ENV_FILE:-$HOME/.config/q9/target_env.sh}` and invokes `test_all_tools.py` |
| `test_all_tools.py` | Configurable Python 3 test suite (`host`, `68k`, `arm64`, `all`) with JSON report output |
| `check_chown_owner.py` | Host unit test for `SYSTEM/chown` owner-width and overflow checks (68k & x86) |
| `check_qid_formats.py` | Host unit test for `SYSTEM/qid` formatting |

## Configuration

No user paths are hard-coded. Configure via CLI flags or environment variables (or `$HOME/.config/q9/target_env.sh`):

- `Q9SDK`: Q9 SDK root (default 68k binaries: `$Q9SDK/Q9/68K/CMDS_BY/AQQ`, ARM64 root: `$Q9SDK/DIST/ARM64/Pi400/DD`)
- `Q9_FLUX_68K` / `Q9_FLUX`: Q9-Flux-68k directory (`build/macos/q9.exe`)
- `Q9_TARGET_IMAGE`, `Q9_ROM_IMAGE`, `Q9_TOOLSHED`, `Q9_TARGET_USER`, `Q9_TARGET_PASSWORD`: 68k emulator image, ROM, disk utility and login (the image is always copied to a temporary file before use)
- `Q9_FLUX_PI400` / `Q9_FLUX_ARM64`, `Q9_ARM64_ROOT`, `Q9_ARM64_IMAGE`: ARM64 emulator launcher (`flux-q9-arm64 --readonly`) and image

## Examples

```sh
# Host tools only (iso2kr, kr2iso, xiz)
sh tools/tests/run_tool_tests.sh --target host

# All 68k tools in Q9-Flux-68k (using temporary image copy)
Q9SDK=/path/to/Q9SDK sh tools/tests/run_tool_tests.sh --target 68k --json /tmp/q9_68k.json

# ARM64 tools (read-only DHF root)
Q9SDK=/path/to/Q9SDK Q9_FLUX_PI400=/path/to/Q9-Flux-PI400 \
    sh tools/tests/run_tool_tests.sh --target arm64

# Filter by group or single tool
sh tools/tests/run_tool_tests.sh --target 68k --group SYSTEM --tool dir --tool grep
```

## Exit Codes

- `0`: all executed checks passed (`PASS`, `START-ONLY` or `SKIP`)
- `1`: at least one tool failed (`FAIL`)
- `2`: invalid arguments or empty tool selection
