#!/bin/bash
# SPDX-License-Identifier: MIT
# Copyright (c) 2026 Erik Vermeer - Love Shack Network
# bouw.sh - builds everything into ../out. Needs m68k-amigaos-gcc 6.5 (bebbo) with the NDK 3.2 includes.
# Set M68K_TC to the bin directory of the toolchain if it is not in the PATH.
set -e; cd "$(dirname "$0")"; export PATH=${M68K_TC:+$M68K_TC:}$PATH; D=.; [ -d ../../lsnadf-device/src ] && D=../../lsnadf-device/src; O=../out; mkdir -p $O; W="-Wall -Wno-pointer-sign -Wno-int-conversion -Wno-misleading-indentation -Wno-unused-but-set-variable -Wno-parentheses"
m68k-amigaos-gcc -m68000 -Os $W -fomit-frame-pointer -fno-builtin -nostdlib -nostartfiles -s -o $O/lsnadf.device $D/romtag.S $D/lsnadf.c $D/eind.S -lgcc
[ -f amidisk.c ] && m68k-amigaos-gcc -noixemul -m68000 -Os $W -s -o $O/AmiDisk -I$D amidisk.c backend.c
[ -f setup.c ] && m68k-amigaos-gcc -noixemul -m68000 -Os $W -s -o $O/Setup setup.c
[ -f klik.c ] && m68k-amigaos-gcc -m68000 -Os $W -fomit-frame-pointer -fno-builtin -fno-toplevel-reorder -nostdlib -nostartfiles -s -o $O/AmiDisk-Klik klik.c
ls -l $O
