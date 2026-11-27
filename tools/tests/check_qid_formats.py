#!/usr/bin/env python3
#--------------------------------------------------------------------------------------------------
# File:        check_qid_formats.py
#
# Description: Build and run the qid format host test (qid_formats.c) and check its output.
# Owner:       afoe / cla
# Version:     0.11
#
# This file is part of the Q9-Forge repository. See https://github.com/Q9-Forge.
#
# Edition History
#---------+-----+--------------------------------------------------------------------------+-------
# Date    | Ver.| Description                                                              | By
#---------+-----+--------------------------------------------------------------------------+-------
# 26-11-18| 0.10| Initial version                                                          | cla
# 26-11-25| 0.11| File and function headers, comments in English                           | cla
#---------+-----+--------------------------------------------------------------------------+-------
"""Check byte-order/offset decoding without a Q9 host runtime.

Only the module/ROF reporting functions are retained by the native linker.
Path operations read an in-memory fixture. This does not test kernel calls.
"""
from pathlib import Path
import subprocess
import sys
import tempfile

HERE = Path(__file__).resolve().parent
ROOT = HERE.parents[1]
QDEFS = next((p for p in (ROOT.parent / "Q9-QCC/Q9DEFS/include", ROOT.parent / "Q9-QCC-OLD/Q9DEFS/include", ROOT.parent / "Q9-SDK/Q9/DEFS") if p.is_dir()), ROOT.parent / "Q9-QCC/Q9DEFS/include")
with tempfile.TemporaryDirectory(prefix="q9-qid-formats-") as directory:
    executable = Path(directory) / "qid-formats"
    command = ["cc", "-std=c99", "-Wno-int-to-pointer-cast",
               "-Wno-pointer-to-int-cast", "-Wno-pointer-sign",
               "-I" + str(QDEFS),
               "-D__Q9_X86__=1",
               '-DQID_SOURCE="' + str(ROOT / "SYSTEM/qid/qid.c") + '"',
               "-ffunction-sections", "-fdata-sections",
               str(HERE / "qid_formats.c"),
               "-Wl,-dead_strip" if sys.platform == "darwin" else "-Wl,--gc-sections",
               "-o", str(executable)]
    subprocess.run(command, check=True)
    output = subprocess.check_output([str(executable)], text=True)
    assert all(name in output for name in ("fixture-x86", "fixture-68k", "fixture-rof")), output
    assert output.count("Execution offset: $12345678") == 2, output
    assert output.count("Data size: $23456789") == 2, output
    assert "Object code size: $3456789a" in output, output
    assert "Series: 999" in output, output
print("PASS: qid 68k/x86/ROF byte-order and offset fixtures")
