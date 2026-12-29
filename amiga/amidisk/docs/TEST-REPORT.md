# LSN AmiDisk 1.0: test report

29-12-2026. **Emulation only** (Amiberry 8.3 on a Raspberry Pi 5). **Physical hardware validation still has to take place.** Verdict: **CONDITIONAL GO**.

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

- **Any real hardware**, including real floppy drives and Gotek drives
- PiStorm/Emu68 itself, smb2-handler, RTG screen modes
- HD images (1.76 MB), WHDLoad
- Mouse operation on Workbench 2.x and CaffeineOS

## Found and fixed during testing

- The driver was first loaded in a way AmigaOS 3.2 does not tolerate.
- Two drives could get the same name.
- The uninstaller could not remove a drawer that the driver still held.
- The file system was started with the wrong stack settings.

A freeze after `Avail FLUSH` on two test systems was traced to the emulator's network driver `a2065.device`, not to AmiDisk.
