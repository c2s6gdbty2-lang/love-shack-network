# LSN AmiDisk 1.0.3 (pre-release)

> **Status: 🧪 CONDITIONAL GO.** 180 of 180 core tests passed **in emulation**, on 12 profiles. **In use on three real machines since 30-12-2026:** a THEA1200 with Workbench 3.2.3 (RTG), an Amiga 600 with a 68020 and Workbench 3.1, and an Amiga 600 with a PiStorm and AmigaOS 3.2.3. None of them has completed the whole [validation](docs/VALIDATION.md) yet.

> **Feature freeze.** Only fixes and compatibility changes are accepted now. See the [roadmap](ROADMAP.md).

> **Using an older version? Install 1.0.3 over it.** 1.0 could break the double click on AmigaOS 3.2 (*Execute a file*). 1.0 and 1.0.1 kept showing the files of the previous disk after *Next* or *Previous*. Your ADF files were never affected. See the [changes](docs/TEST-REPORT.md#what-changed).

> ## ⚠️ Writing to a floppy or Gotek image destroys its contents
> *Boot...* → *Floppy* writes the ADF to the disk or Gotek image in `DF0:`. **Everything already on it is lost and cannot be recovered.** Use an empty disk or a blank Gotek image. The window asks twice; the Shell command `WRITEFLOPPY ... YES` does not ask again.

Use ADF disk images on an Amiga with a double click: from Workbench, from Directory Opus 5 or from AmiDisk's own window. Native 68000 code for Kickstart 2.04 and up. Works with local files and network volumes. The ADF files themselves are never modified.

![AmiDisk](amidisk.png)

## What it does

| | |
|---|---|
| **Mount** | Up to four virtual drives (`DA0:` to `DA3:`), write protected. A writable working copy is optional |
| **Disk sets** | *Next* finds the next disk (`Game A/B/C`, `Disk 1 of 3`, `Game_1`) and swaps it in the same drive |
| **Start programs** | Double-click a program on the mounted disk |
| **Boot from a RAM disk** | For AmigaDOS disks that want to boot themselves |
| **Boot from DF0:** | For games that drive the floppy hardware. Real Amiga: writes to a floppy or Gotek image, **see the warning above**. UAE/Amiberry: puts the set in the emulated drives, nothing is overwritten. This needs a writable folder that the emulator shares with the Amiga; on the tested THEA1200 it was not available |
| **Info** | Says whether a disk can be mounted or only booted |

A mounted image cannot run software that talks to the floppy controller directly. AmiDisk says so and points to the boot routes. If those do not work either, look for a WHDLoad version.

## Install

Unpack `LSN-AmiDisk-1.0.3.lha`, or write `LSN-AmiDisk-1.0.3.adf` to a floppy or Gotek image. Then start `Installeer` (the installer). `Verwijderen` (the uninstaller) restores everything. The texts are English; delete the file `English` before installing for Dutch. Running `AmiDisk` without installing also works.

[The manual](docs/MANUAL.txt) lists what the installer changes.

## How the double click works

- **AmigaOS 3.2:** through DefIcons, which is part of the system. The installer turns it on and adds an icon for `.adf`. If the system has its own `deficons.prefs` without an entry for `.adf`, such as CaffeineOS, the installer adds one line to it and keeps a copy of the original. If it does not recognise the file it leaves it alone and says so; open the ADF from the AmiDisk window then.
- **Workbench 2.x/3.1:** `AmiDisk-Klik` (under 2 KB) shows Workbench, and only Workbench, a virtual icon for every `.adf` file. It patches two system functions in memory and writes nothing to disk.
- **Directory Opus 5:** a file type for `.adf`.

## The driver

AmiDisk uses `trackfile.device` on AmigaOS 3.2 if it is installed. Otherwise it uses its own [`lsnadf.device`](../lsnadf-device/) (under 3 KB), a separate component with its own documentation and version. None of the drivers examined for Kickstart 2.04 to 3.1 combined write protection, disk changes, 68000 support and terms that allow it to be included here.

## Documentation

| | |
|---|---|
| [Manual](docs/MANUAL.txt) ([Dutch](docs/HANDLEIDING-NL.txt)) | how to use it |
| [Test report](docs/TEST-REPORT.md) | what was tested, and what was not |
| [Validation](docs/VALIDATION.md) | what is proven on which real machine, and the test protocol |
| [Roadmap](ROADMAP.md) | feature freeze, known faults, deferred ideas |
| [Compatibility](docs/COMPATIBILITY.md) | emulation results per machine |
| [Quick test on real hardware](docs/PHYSICAL-TEST.md) | ten minutes; reports are welcome as an issue |
| [Licences](docs/LICENCES.md) | every included component |

## Build

The driver's source is in [`../lsnadf-device/src`](../lsnadf-device/src). `src/bouw.sh` builds everything and needs m68k-amigaos-gcc 6.5 (bebbo) with the NDK 3.2 includes. The comments in the source are Dutch.

## Licence

Copyright (c) 2026 Erik Vermeer – Love Shack Network. Code [MIT](LICENSE), documentation CC BY 4.0. See [the licence overview](docs/LICENCES.md). No AmigaOS files, Kickstart ROMs or third-party disk images are included.
