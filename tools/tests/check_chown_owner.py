#!/usr/bin/env python3
#--------------------------------------------------------------------------------------------------
# File:        check_chown_owner.py
#
# Description: Build and run the chown owner host test (chown_owner.c) for 68k and x86.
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
"""Check owner widths/overflow and -z-only input without changing ownership."""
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
    # Check sibling repos relative to both the worktree root and the common git repo parent.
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
        if p.is_dir() and (p / "modes.h").is_file():
            return p
    sys.exit("Error: Q9-DEFS/include not found (set Q9_DEFS, Q9_QCC_DIR or Q9SDK)")


QDEFS = find_qdefs()
with tempfile.TemporaryDirectory(prefix="q9-chown-owner-") as directory:
    work = Path(directory)
    names = work / "names"
    names.write_text("fixture\n", encoding="utf-8")
    for target in ("68k", "x86"):
        output = work / target
        command = [
            "cc", "-std=c99", "-idirafter", str(QDEFS),
            '-DCHOWN_SOURCE="' + str(ROOT / "SYSTEM/chown/chown.c") + '"',
            str(HERE / "chown_owner.c"), "-o", str(output),
        ]
        if target == "x86":
            command.insert(1, "-D__Q9_X86__=1")
        subprocess.run(command, check=True)
        subprocess.run([str(output), "-z=" + str(names)], check=True)
print("PASS: 68k/x86 owner widths, overflow rejection and chown -z-only input")
