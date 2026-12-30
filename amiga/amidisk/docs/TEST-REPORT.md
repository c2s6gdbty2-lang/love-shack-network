# LSN AmiDisk 1.0.3: test report

30-12-2026. Emulation (Amiberry 8.3 on a Raspberry Pi 5) and **three physical machines**. Verdict: **CONDITIONAL GO**; the validation of the classic Amigas is not complete.

## THEA1200, Workbench 3.2.3 RTG, 30-12-2026 (version 1.0.1)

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

## Amiga 600 Furia, Workbench 3.1, 30-12-2026 (version 1.0.1)

68020, Kickstart 40.63, Workbench 40.42, ADF files on two SMB shares (`smbfs`, Roadshow), driver `lsnadf.device`.

- **Shown on the owner's photos:** installed, two disks mounted at once, search, contents listed, disk icon on Workbench, diagnostics right.
- **Reported by the owner:** double click on Workbench, *Next* and *Previous*, eject, write protection.
- **Not recorded:** boot from a RAM disk, uninstall, network loss.

## Amiga 600 PiStorm ("Power600"), AmigaOS 3.2.3, 30-12-2026 (versions 1.0.1 to 1.0.3)

The first PiStorm. Emu68 (68040), Kickstart 47.115, Workbench 47.5, ADF files on two SMB shares, driver `trackfile.device`.

- **Shown on the owner's photos:** installed over an older version, disks mounted from both shares, search, contents listed, disk icon on Workbench, *Info*, diagnostics right. With 1.0.2 the list was wrong after *Next*; with 1.0.3 it is right after *Next* and *Previous*.
- **Reported by the owner:** double click on Workbench, eject.
- **Not tested:** ADF from local storage, several disks at once, boot from a RAM disk, floppy or Gotek, uninstall, network loss.

## What changed

**1.0.3**
- After *Next* or *Previous* the list shows the new disk. For a disk without AmigaDOS files it is empty. The fault was in all earlier versions and concerned the display only.

**1.0.2** (not published separately; included in 1.0.3)
- If the system has its own `deficons.prefs` without an entry for `.adf`, the installer adds one line and keeps a copy of the original. Uninstalling removes only that line. A file it does not recognise stays as it is, and the installer then says that the double click will not work.
- An ADF on a volume that is not mounted now gives the message that the volume is missing.
- Installing twice no longer leaves the ADF icon behind after uninstalling.

**1.0.1**
- On AmigaOS 3.2 systems **without** a `deficons.prefs` of their own, the 1.0 installer wrote one with a wrong structure, and DefIcons then called every file a tool. The tests of 1.0 used a system that already had that file, so they missed it. Since then the tests also use a copy of the real THEA1200 system.

`AmiDisk-Klik` and `lsnadf.device` are byte-identical in all versions.

## Installer tests of 1.0.3, in emulation

| System | Install, install again | How DefIcons classifies an ADF | Uninstall |
|---|---|---|---|
| CaffeineOS | ✅ | ✅ `adf` (was `project` with 1.0.1) | ✅ system identical file by file |
| CaffeineOS, `deficons.prefs` changed by the user afterwards | ✅ | not repeated | ✅ only the added line is gone |
| CaffeineOS, unknown `deficons.prefs` | ✅ with a message | file not touched | ✅ file still the same |
| Power600 (AmigaOS 3.2.3) | ✅ | ✅ `adf` | ✅ identical |
| THEA1200 AGA (AmigaOS 3.2.3) | ✅ | not repeated | ✅ identical |
| THEA1200, Workbench 3.1 | ✅ | n/a | ✅ identical |
| 68000, Workbench 3.1 | ✅ | n/a | ✅ identical |
| Copy of the real THEA1200 RTG system, upgrade from 1.0 and from 1.0.1 | ✅ | ✅ `adf` | ✅ removed |

## Core tests: 180 of 180 passed

12 profiles × 15 tests, run with the program files of 1.0.3. See [COMPATIBILITY.md](COMPATIBILITY.md) for the profiles.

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
- CaffeineOS on a real machine
- HD images (1.76 MB), WHDLoad
- Mouse operation on Workbench 2.x and CaffeineOS

## Found and fixed during testing

- The faults listed under [What changed](#what-changed).
- The driver was first loaded in a way AmigaOS 3.2 does not tolerate.
- Two drives could get the same name.
- The uninstaller could not remove a drawer that the driver still held.
- The file system was started with the wrong stack settings.

A freeze after `Avail FLUSH` on two test systems was traced to the emulator's network driver `a2065.device`, not to AmiDisk.
