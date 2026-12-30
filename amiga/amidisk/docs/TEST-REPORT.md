# LSN AmiDisk 1.0.1: test report

30-12-2026. Emulation (Amiberry 8.3 on a Raspberry Pi 5) and **two physical machines**. Verdict: **CONDITIONAL GO**; the validation of the classic Amigas is not complete. The copy in the 1.0.1 release files is older than this page.

## Physical test: THEA1200, Workbench 3.2.3 RTG, 30-12-2026

Done by the owner, with ADF files on an SMB2 share (smb2-handler).

| Subject | Result |
|---|---|
| Install | ✅ |
| Double-click on Workbench | ❌ with 1.0, ✅ with 1.0.1, also after a restart |
| Mount, show on Workbench, refuse to write | ✅ |
| Search the library, *Next* and *Previous* in a set | ✅ |
| Eject, with another disk still mounted | ✅ |
| Diagnostics | ✅ |
| Boot from a RAM disk | ✅ |
| Boot through the THEA1200's floppy drive | ❌ not available: AmiDisk found no writable folder shared with the emulator |
| Double-click in Directory Opus 5 | ✅ |
| Three disks mounted at once | ✅ |
| Uninstall, network loss | not tested on this machine |

## Second physical machine: Amiga 600 Furia, Workbench 3.1, 30-12-2026

68020, Kickstart 40.63, Workbench 40.42, ADF files on two SMB shares (`smbfs`, Roadshow). Shown on the owner's photos: installed, two disks mounted at once with `lsnadf.device`, search, contents listed, disk icon on Workbench, diagnostics right. The owner reports it as tested and in use. Which other steps were done is not recorded; see [VALIDATION.md](VALIDATION.md).

## Added after the release: CaffeineOS and the Power600 system, in emulation

| System | Install | How DefIcons classifies an ADF | Uninstall |
|---|---|---|---|
| Power600 (AmigaOS 3.2.3) | ✅ | ✅ `adf` | ✅ system identical file by file |
| CaffeineOS | ✅ | ❌ `project`: its own `deficons.prefs` has no `.adf` entry, so **the double click does not work** | ✅ system identical file by file |

## What changed in 1.0.1

Only the installer. `AmiDisk`, `AmiDisk-Klik` and `lsnadf.device` are byte-identical to 1.0, so the core tests below still apply to them.

On AmigaOS 3.2 systems **without** a `deficons.prefs` of their own, the 1.0 installer wrote one with a wrong structure, and DefIcons then called every file a tool. The emulation tests of 1.0 used a system that already had that file, so they missed it. 1.0.1 was tested on a copy of the real THEA1200 system: upgrade from 1.0, double click, clean install and uninstall. Install and uninstall were repeated on another 3.2 system and on Workbench 3.1.

## Core tests: 180 of 180 passed

12 profiles × 15 tests, run with the published program files (`SHA256SUMS.txt`). See [COMPATIBILITY.md](COMPATIBILITY.md) for the profiles.

The 15 tests: driver detection; mount an ADF from a shared volume; list it; refuse to write to it; mount a second, local ADF; list that; eject the first; report the empty drive; mount again in the free drive; find the next disk of a set; eject everything; recognise a disk with its own loader; mount an image with a very long path; find its next disk; eject it. After every run the SHA-256 of the originals was compared: unchanged.

## Further tests

These ran on one or more profiles, some of them with an earlier build of the same day.

| Subject | Result |
|---|---|
| Install from a drawer and from the installation disk | ✅ Workbench 3.1 and 3.2.3 |
| Double-click on Workbench | ✅ 3.1 (AmiDisk-Klik) and 3.2.3 (DefIcons) |
| Double-click in Directory Opus 5.102 | ✅ on 3.2.3 |
| Start a program from a mounted ADF | ✅ |
| Swap disks of a set | ✅ sets named `A/B/C`, `_1/_2/_3` and `Disk 1 of 6` |
| Boot from a RAM disk | ✅ two AmigaDOS disks |
| Write to DF0: and boot from it | ✅ emulated drive; the result was bit-identical to the ADF, and a game with its own loader started from it |
| Boot through the emulator's floppy drive | ✅ the same game |
| Put a whole set in DF0: to DF2: | ✅ the right disks in the right drives; the game was not played |
| Real SMB share (Samba, smbfs 2.22) | ✅ Kickstart 3.0 |
| Network lost and restored | ✅ disks copied to memory stayed readable; an uncached read continued after the connection returned |
| Little memory | ✅ 68000 with about 430 KB free: two disks mounted; RAM boot refused with a clear message |
| Writable working copy | ✅ changes kept, original unchanged |
| Uninstall | ✅ system identical file by file on Workbench 3.1 and 3.2.3 |

## Not tested

- **Other classic Amigas**, real floppy drives and Gotek drives
- PiStorm/Emu68 itself
- HD images (1.76 MB), WHDLoad
- Mouse operation on Workbench 2.x and CaffeineOS

## Found and fixed during testing

- The `deficons.prefs` written by the 1.0 installer (fixed in 1.0.1).
- The driver was first loaded in a way AmigaOS 3.2 does not tolerate.
- Two drives could get the same name.
- The uninstaller could not remove a drawer that the driver still held.
- The file system was started with the wrong stack settings.

A freeze after `Avail FLUSH` on two test systems was traced to the emulator's network driver `a2065.device`, not to AmiDisk.
