#!/bin/bash
# Builds CDCheck (68000) with bebbo's amiga-gcc 6.5. Output: out/CDCheck
# Set CC to the full path of m68k-amigaos-gcc when it is not in PATH.
set -euo pipefail
cd "$(dirname "$0")"; mkdir -p out
"${CC:-m68k-amigaos-gcc}" -m68000 -Os -s -noixemul -Iinc -o out/CDCheck CDCheck.c
sha256sum out/CDCheck
