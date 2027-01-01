# LSN Adaptive Desktop 1.0 beta 1

Gives your Workbench a background that follows the calendar: the seasons, Christmas and New Year.

> **Status: Emulation Validated** on Workbench 3.1 and 3.2.3 with an AGA screen. An earlier private version ran on a THEA1200. Graphics cards: **Experimental**. Make a backup of your system disk first.

- Needs Workbench 3.1 or 3.2 and a 68020 or faster. No network.
- Chooses once, at the start. Nothing stays in memory.
- Your own `Prefs/WBPattern` settings are not changed: only the working copy in memory is.
- Damaged or missing pictures, a wrong date or too little memory: you get a simpler pattern, or your own background.

## Install

1. Put `LSN-Adaptive-Desktop-1.0-beta1.adf` in a disk drive, a Gotek, or open it with [AmiDisk](https://github.com/c2s6gdbty2-lang/love-shack-network/tree/main/amiga/amidisk).
2. Double click **Install** and answer `y`.

It adds `SYS:Prefs/LSNTheme`, the drawer `SYS:LSN/Theme` and one marked block in `S:User-Startup`. The old file is kept as `S:User-Startup.LSNold`.

Choose another theme, or switch it off, with `SYS:Prefs/LSNTheme`.

## Your own pictures

The disk holds seven simple calculated patterns and no artwork. Make a package with your own pictures on a PC or Mac:

```sh
python3 make_pack.py MyPack --for wb32 Classic=blue.iff Winter=snow.iff
```

- Use `wb31` for Workbench 3.1, and `wb32` for 3.2.
- Pictures must be IFF ILBM and fit your screen. [AmiArt](https://github.com/c2s6gdbty2-lang/love-shack-network/tree/main/graphics/amiart) makes them.
- Use only pictures that you may use.
- Copy the content of `MyPack` to `SYS:LSN/Theme/Cache/V0002`, with the file `Complete` last. The highest complete number is used.

The dates are in the file `Calendar`. You can change them.

## Remove

Double click **Remove** on the same disk. Your own background is active again. The block in `S:User-Startup` then does nothing; you can delete it in a text editor.

## Build

`python3 -I build.py OUT.adf` with m68k-amigaos-gcc 6.5.0b and amitools. `src/test.c` tests the package and calendar code on any computer.

Licence: MIT, documents CC BY 4.0. The program contains start-up code of libnix (public domain).
