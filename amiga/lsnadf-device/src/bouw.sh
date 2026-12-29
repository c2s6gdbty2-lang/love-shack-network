#!/bin/bash
# SPDX-License-Identifier: MIT
# Copyright (c) 2026 Erik Vermeer - Love Shack Network
# bouw.sh - builds ../out/lsnadf.device. Set M68K_TC to the bin directory of the toolchain if it is not in the PATH.
set -e; cd "$(dirname "$0")"; export PATH=${M68K_TC:+$M68K_TC:}$PATH; mkdir -p ../out
m68k-amigaos-gcc -m68000 -Os -Wall -Wno-pointer-sign -Wno-int-conversion -fomit-frame-pointer -fno-builtin -nostdlib -nostartfiles -s -o ../out/lsnadf.device romtag.S lsnadf.c eind.S -lgcc
ls -l ../out
