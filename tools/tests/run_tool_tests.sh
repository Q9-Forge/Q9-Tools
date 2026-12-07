#!/bin/sh
#--------------------------------------------------------------------------------------------------
# File:        run_tool_tests.sh
#
# Description: Shell entry point for the Q9-Tools automated start and function test suite
#              (tools/tests/test_all_tools.py). Optionally loads local target configuration from
#              ${Q9_ENV_FILE:-$HOME/.config/q9/target_env.sh} without hard-coding user paths.
# Owner:       gud / afoe
# Version:     0.10
#
# This file is part of the Q9-Forge repository. See https://github.com/Q9-Forge.
#
# Edition History
#---------+-----+--------------------------------------------------------------------------+------
# Date    | Ver.| Description                                                              | By
#---------+-----+--------------------------------------------------------------------------+------
# 26-12-07| 0.10| Initial version                                                          | gud
#---------+-----+--------------------------------------------------------------------------+------
#
# Usage: sh tools/tests/run_tool_tests.sh [--target host|68k|arm64|all] [--group ...] [--tool ...]
set -eu

here=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
env_file=${Q9_ENV_FILE:-"$HOME/.config/q9/target_env.sh"}

if [ -f "$env_file" ]; then
    set -a
    # shellcheck disable=SC1090
    . "$env_file"
    set +a
fi

exec python3 "$here/test_all_tools.py" "$@"
