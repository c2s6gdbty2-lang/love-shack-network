# Compatibility and memory
"Emulation" = Amiberry on a Raspberry Pi. Physical tests are listed separately and are open unless stated.

| Profile | Screen | Bitmap | For | Tested |
|---|---|---|---|---|
| ocs-lowres | 320x256, 32 colours | 50 KB Chip | OCS and up | emulation, 68000: PASS |
| ocs-ehb | 320x256, 64 colours | 60 KB Chip | OCS and up, not the first Amiga 1000 | emulation, 68000: PASS |
| ocs-ham6 | 320x256, HAM6 | 60 KB Chip | OCS and up, viewing only | emulation, 68000: PASS |
| ecs-hires | 640x256, 16 colours | 80 KB Chip | OCS/ECS Workbench | emulation, 68000: PASS |
| ecs-laced | 640x512, 16 colours | 160 KB Chip | OCS/ECS Workbench, flickers | emulation, 68000: PASS |
| ecs-mini | 320x200, 8 colours | 23 KB Chip | little Chip RAM | emulation, 68000: PASS |
| aga-laced | 640x512, 224 colours | 320 KB Chip, about twice while loading | AGA Workbench 3.1, 3.2 | emulation: PASS |
| aga-panel | 300x320, 64 colours | 71 KB, 95 KB on a 256-colour screen | AGA with little Chip RAM | emulation: PASS |
| aga-ham8 | 640x512, HAM8 | 320 KB Chip | AGA, viewing only | file format: PASS; not shown on an Amiga yet |
| rtg-* | 640x480 to 1920x1080 | 0.9 to 6 MB Fast or card | graphics cards, PiStorm, THEA1200 | reading: PASS; RTG screen: physical test open |

## Limits
- A Workbench backdrop is converted to the depth of the screen. Fewer colours save Chip RAM only on a screen with fewer colours; a smaller picture always saves.
- `ecs-*`, `aga-laced` and `rtg-1280x720` are made for a Workbench window: the last rows and columns repeat the edge and hide behind the border. Use the other profiles to view a picture full screen.
- `ecs-mini` is meant as a panel on a hires Workbench; opened on its own screen it looks too wide.
- Colours per pen: icons need free pens. `aga-laced` therefore uses 224 colours.
- Not supported: animations, colour cycling, 16-bit per channel, ILBM with a mask plane as transparency (the mask is ignored), DEEP, RGB8, RGBN, ACBM, PowerPacker.
- `extend` continues lines; it does not invent content. Look at the result.
- Very large pictures need memory: about 150 bytes per output pixel with `restore`.
