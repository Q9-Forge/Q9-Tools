#!/bin/bash
#--------------------------------------------------------------------------------------------------
# File:        iso2kr.sh
# Description: Apply the local clang-format profile to a C source file.
#              Write to standard output unless an output file is specified.
#
# This file is part of the Q9-Forge repository. See https://github.com/Q9-Forge.
#
# Edition History
# Date    | Description
# 26-11-30| Document the script and its usage function.
#--------------------------------------------------------------------------------------------------

set -e

# Function:    usage
# Description: Print the accepted command-line syntax.
# Parameter:   none
# Return:      Status of the help output command.
usage() {
    echo "Usage: $(basename "$0") <input.c> [<output.c> | -o <output.c>]"
}

input_file=""
output_file=""

while [[ $# -gt 0 ]]; do
    case $1 in
        -h|--help)
            usage
            exit 0
            ;;
        -o)
            if [[ $# -lt 2 || -n "$output_file" ]]; then
                echo "Error: -o requires exactly one output file" >&2
                usage >&2
                exit 2
            fi
            output_file="$2"
            shift 2
            ;;
        *)
            if [[ -z "$input_file" ]]; then
                input_file="$1"
            elif [[ -z "$output_file" ]]; then
                output_file="$1"
            else
                echo "Error: Unexpected argument '$1'" >&2
                usage >&2
                exit 2
            fi
            shift
            ;;
    esac
done

if [[ -z "$input_file" ]]; then
    usage >&2
    exit 2
fi
if [[ ! -f "$input_file" ]]; then
    echo "Error: File '$input_file' not found" >&2
    exit 1
fi
if ! command -v clang-format >/dev/null 2>&1; then
    echo "Error: clang-format not found" >&2
    exit 1
fi

style_file="$(dirname "$0")/.clang-format"
if [[ -z "$output_file" ]]; then
    exec clang-format --style="file:$style_file" "$input_file"
fi
if [[ "$input_file" -ef "$output_file" ]]; then
    echo "Error: Input and output must be different files" >&2
    exit 1
fi

temp_file="${output_file}.tmp.$$"
trap 'rm -f "$temp_file"' EXIT HUP INT TERM
clang-format --style="file:$style_file" "$input_file" > "$temp_file"
mv -f "$temp_file" "$output_file"
trap - EXIT HUP INT TERM
echo "Formatted: $input_file -> $output_file"
