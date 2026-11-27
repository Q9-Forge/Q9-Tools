#!/bin/sh
#--------------------------------------------------------------------------------------------------
# File:        build_x86_objects.sh
#
# Description: Build all tools as Q9/x86 objects with QCC and write the link
#              report (wrapper for build_x86_tools.py).
# Owner:       afoe / cla
# Version:     0.11
#
# This file is part of the Q9-Forge repository. See https://github.com/Q9-Forge.
#
# Edition History
#---------+-----+--------------------------------------------------------------------------+-------
# Date    | Ver.| Description                                                              | By
#---------+-----+--------------------------------------------------------------------------+-------
# 26-11-16| 0.10| Initial version                                                          | cla
# 26-11-25| 0.11| File and function headers, comments in English                           | cla
#---------+-----+--------------------------------------------------------------------------+-------

set -eu
root=$(CDPATH= cd -- "$(dirname -- "$0")/.." && pwd)
exec python3 "$root/tools/build_x86_tools.py" "$@"
