# Boing Ball 1.0

A modern version of the 1984 bouncing ball demo, computed entirely on the Amiga. There is no render server and there are no pre-rendered frames. Only the letter shapes of the captions are stored, as alpha masks.

- A static background (stars, sunset, mountains, neon grid), drawn once at start.
- A ball of 16 × 8 segments with per-pixel lighting, a shadow and a floor reflection.
- A synthesised "boing" through `audio.device`.

## Status

| Test | Result |
|---|---|
| Real Amiga 1200, PiStorm32 Lite, Emu68 1.0.4, 1920 × 1080 (06-12-2026) | ✅ 59.1 fps against a 60 fps target, 66.6 fps without limit; the owner judged the picture smooth |
| Sound on real hardware | **Not listened to.** The program reported no audio errors, but no speaker was connected |
| Emulator, OS 3.2, uaegfx | 🧪 59.9 fps; Workbench start, window mode, keys and error cases passed |
| Other Amigas | Not tested |

There is no vertical sync, so tearing is possible.

## Requirements

- 68020 or better **with FPU**. The build script produces a 68040 binary.
- Picasso96 or CyberGraphX, 15 bits or more, with a screen mode of exactly the chosen size.
- About 20 MB of fast memory at 1920 × 1080.

## Build

```sh
CC=/path/to/m68k-amigaos-gcc ./build.sh
```

Built on 23-12-2026 with amiga-gcc 6.5.0b, the result was byte-identical to the binary measured on the real machine: SHA-256 `be343cc32fc757dc…`. Other compiler versions may give a different file. `./build.sh host` builds a Linux test renderer.

No binary is published. The licence terms of all linked runtime parts have not been checked for this program.

## Use

`BoingBall MODES` lists the usable screen modes.

| Option | Meaning |
|---|---|
| `WIDTH` / `HEIGHT` | resolution, default 1920 × 1080 (960 × 540 with `WINDOW`) |
| `WINDOW` | run in a Workbench window |
| `NOSOUND` | no sound |
| `FPS=n` | target rate, default 60; 0 = no limit |
| `BENCH=s` | stop after *s* seconds and print measurements |
| `SIZE=n` | ball radius in pixels |
| `MODEID=0x…` | exact screen mode |
| `CGX` | force the CyberGraphX route |
| `NOREFL` / `NOSHADOW` | no reflection / no shadow |
| `HUD` | show frame rate and timings |
| `LOG=file` | append results to a file |

Keys: Esc or Q quits, S sound, F timings, Space pause, R reflection.

## Safety

The program changes no system files. Start it from a local disk: on one PiStorm machine, large network reads were silently corrupted ([Issue 0005](../../../docs/issues/0005-silent-smb-read-corruption-caffeineos.md)).

## Licence

Code: MIT. The captions were rendered with the DejaVu fonts; the fonts themselves are not included. See [`THIRD_PARTY.md`](../../../THIRD_PARTY.md). The bouncing ball is a well-known Amiga symbol; this project claims no rights to it and is not affiliated with its owners.
