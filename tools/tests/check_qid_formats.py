#!/usr/bin/env python3
#--------------------------------------------------------------------------------------------------
# File:        check_qid_formats.py
#
# Description: Build and run the qid format host test (qid_formats.c) and check its output.
# Owner:       afoe / cla
# Version:     0.12
#
# This file is part of the Q9-Forge repository. See https://github.com/Q9-Forge.
#
# Edition History
#---------+-----+--------------------------------------------------------------------------+-------
# Date    | Ver.| Description                                                              | By
#---------+-----+--------------------------------------------------------------------------+-------
# 26-11-18| 0.10| Initial version                                                          | cla
# 26-11-25| 0.11| File and function headers, comments in English                           | cla
# 26-12-07| 0.12| Resolve Q9-DEFS/include via env/worktree and use -idirafter on host      | gud
#---------+-----+--------------------------------------------------------------------------+-------
"""Check byte-order/offset decoding without a Q9 host runtime.

Only the module/ROF reporting functions are retained by the native linker.
Path operations read an in-memory fixture. This does not test kernel calls.
"""
import os
from pathlib import Path
import subprocess
import sys
import tempfile

HERE = Path(__file__).resolve().parent
ROOT = HERE.parents[1]


def find_qdefs() -> Path:
    candidates = []
    if os.environ.get("Q9_DEFS"):
        candidates.append(Path(os.environ["Q9_DEFS"]))
    if os.environ.get("Q9_QCC_DIR"):
        qcc = Path(os.environ["Q9_QCC_DIR"])
        candidates.extend([qcc / "Q9-DEFS/include", qcc / "Q9DEFS/include"])
    if os.environ.get("Q9SDK"):
        sdk = Path(os.environ["Q9SDK"])
        candidates.extend([sdk / "Q9/68k/DEFS/QCC", sdk / "Q9/68K/DEFS/QCC", sdk / "Q9/DEFS"])
    bases = [ROOT.parent]
    try:
        common = subprocess.check_output(
            ["git", "-C", str(ROOT), "rev-parse", "--git-common-dir"],
            text=True, stderr=subprocess.DEVNULL
        ).strip()
        common_path = (ROOT / common).resolve()
        bases.append(common_path.parents[1])
    except Exception:
        pass
    for base in bases:
        candidates.extend([
            base / "Q9-QCC/Q9-DEFS/include",
            base / "Q9-QCC/Q9DEFS/include",
            base / "Q9SDK/Q9/68k/DEFS/QCC",
            base / "Q9SDK/Q9/68K/DEFS/QCC",
            base / "Q9SDK/Q9/DEFS",
        ])
    for p in candidates:
        if p.is_dir() and (p / "module.h").is_file():
            return p
    sys.exit("Error: Q9-DEFS/include not found (set Q9_DEFS, Q9_QCC_DIR or Q9SDK)")


QDEFS = find_qdefs()
with tempfile.TemporaryDirectory(prefix="q9-qid-formats-") as directory:
    executable = Path(directory) / "qid-formats"
    command = [
        "cc", "-std=c99", "-Wno-int-to-pointer-cast",
        "-Wno-pointer-to-int-cast", "-Wno-pointer-sign",
        "-idirafter", str(QDEFS),
        "-D__Q9_X86__=1",
        '-DQID_SOURCE="' + str(ROOT / "SYSTEM/qid/qid.c") + '"',
        "-ffunction-sections", "-fdata-sections",
        str(HERE / "qid_formats.c"),
        "-Wl,-dead_strip" if sys.platform == "darwin" else "-Wl,--gc-sections",
        "-o", str(executable),
    ]
    subprocess.run(command, check=True)
    output = subprocess.check_output([str(executable)], text=True)
    assert all(name in output for name in ("fixture-x86", "fixture-68k", "fixture-rof")), output
    assert output.count("Execution offset: $12345678") == 2, output
    assert output.count("Data size: $23456789") == 2, output
    assert "Object code size: $3456789a" in output, output
    assert "Series: 999" in output, output
print("PASS: qid 68k/x86/ROF byte-order and offset fixtures")
