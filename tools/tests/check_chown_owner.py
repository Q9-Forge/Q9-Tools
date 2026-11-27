#!/usr/bin/env python3
#--------------------------------------------------------------------------------------------------
# File:        check_chown_owner.py
#
# Description: Build and run the chown owner host test (chown_owner.c) for 68k and x86.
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
"""Check owner widths/overflow and -z-only input without changing ownership."""
from pathlib import Path
import subprocess
import tempfile

HERE=Path(__file__).resolve().parent
ROOT=HERE.parents[1]
QDEFS=next((p for p in (ROOT.parent/"Q9-QCC/Q9DEFS/include", ROOT.parent/"Q9-QCC-OLD/Q9DEFS/include", ROOT.parent/"Q9-SDK/Q9/DEFS") if p.is_dir()), ROOT.parent/"Q9-QCC/Q9DEFS/include")
with tempfile.TemporaryDirectory(prefix="q9-chown-owner-") as directory:
    work=Path(directory)
    names=work/"names"
    names.write_text("fixture\n")
    for target in ("68k","x86"):
        output=work/target
        command=["cc","-std=c99","-I"+str(QDEFS),
                 '-DCHOWN_SOURCE="'+str(ROOT/"SYSTEM/chown/chown.c")+'"',
                 str(HERE/"chown_owner.c"),"-o",str(output)]
        if target=="x86": command.insert(1,"-D__Q9_X86__=1")
        subprocess.run(command,check=True)
        subprocess.run([str(output),"-z="+str(names)],check=True)
print("PASS: 68k/x86 owner widths, overflow rejection and chown -z-only input")
