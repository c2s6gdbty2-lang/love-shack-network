#!/bin/bash
# Builds BoingBall (AmigaOS, 68040/FPU). Output: out/BoingBall
# Needs bebbo's amiga-gcc 6.5 with the CyberGraphX headers.
# Set CC to the full path of m68k-amigaos-gcc when it is not in PATH.
#   ./build.sh          Amiga program
#   ./build.sh host     Linux test renderer
#   ./build.sh assets   regenerate src/assets.c (needs Pillow and the DejaVu fonts)
set -euo pipefail
cd "$(dirname "$0")"
CC="${CC:-m68k-amigaos-gcc}"
case "${1:-amiga}" in
  assets) python3 tools/mkassets.py src/assets.c ;;
  host) mkdir -p out
        gcc -O2 -Wall -Wno-unused-function -Wno-misleading-indentation -o out/hostboing host/hostmain.c \
          src/anim.c src/scene.c src/ball.c src/text.c src/assets.c -Isrc -lm ;;
  amiga) mkdir -p out
        "$CC" -O2 -m68040 -mhard-float -noixemul -fomit-frame-pointer -ffast-math \
          -Wall -Wno-unused-function -Wno-misleading-indentation -Wno-pointer-sign -s -o out/BoingBall \
          src/boing.c src/anim.c src/scene.c src/ball.c src/text.c src/assets.c src/display.c src/sound.c src/snd_synth.c -lm
        sha256sum out/BoingBall ;;
  *) echo "usage: $0 [amiga|host|assets]" >&2; exit 2 ;;
esac
