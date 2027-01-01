# Compatibility – Community Beta 1

| Status | Meaning |
|---|---|
| **Officially Validated** | Tested by LSN on the real machine |
| **Community Validated** | Tested by a user on the real machine, and reviewed by LSN |
| **Emulation Validated** | Passed our tests in an emulator. Not tested on the real machine |
| **Experimental** | Partly tested, or new |
| **Untested** | No result yet |
| **HOLD** | Do not use, or not released |

A status counts only for the version and machine in the row. A result in emulation never becomes *validated* on a real machine without a test there.

## THEA1200

| Module | Status | Remarks |
|---|---|---|
| Boot kit: AGS Online, AGS 3.1 A1200 edition | Emulation Validated | An earlier private build worked on one THEA1200, firmware 1.0.0. That does not count for this kit |
| Boot kit: your own Workbench 3.1 | Emulation Validated | |
| Boot kit: your own Workbench 3.2, AGA screen | Emulation Validated | |
| Boot kit: your own Workbench 3.2, RTG screen | Experimental | The RTG screen itself cannot be tested in our emulator |
| AmiDisk 1.0.1 | Officially Validated | Workbench 3.2.3 RTG. Booting from the disk drive was not possible. 1.0.3 itself: Emulation Validated |
| Network printing (guide) | Officially Validated | See [printing](../../amiga/thea1200/airprint.md) |
| SMB2/3 shares (guide) | Officially Validated | See [networking](../../amiga/thea1200/smb2-networking.md) |
| BBS-Kit, ANSI | Community Validated | One user |
| BBS-Kit, Viewdata | Emulation Validated | |
| Adaptive Desktop | Emulation Validated | |
| USB sticks of 128 GB, other brands | Untested | Used: one 248 GB and one 16 GB stick |
| USB Ethernet: TP-Link UE300 | Officially Validated | Needs Pandory |
| USB Wi-Fi: ULTRICS BT+AX900 (AICSemi AIC8800, `a69c:5721`) | Experimental | Does not work with Pandory v1.0. Connected with the v1.1 drivers, loaded in memory with two extra steps. Not tested as an installation, nor from AmigaOS. See the [hardware matrix](../hardware/compatibility-matrix.md) |
| Other network adapters | Untested | Choose by chip and USB ID: [hardware matrix](../hardware/compatibility-matrix.md) |
| Firmware other than 1.0.0 | Untested | |

## Classic Amigas

| Machine | AmiDisk | AmiPrint | AmiAgent | Adaptive Desktop |
|---|---|---|---|---|
| A500, PiStorm, Workbench 3.1 | Emulation Validated | Officially Validated | Officially Validated | Untested |
| A500, TF536 | Emulation Validated | Untested | Untested | Untested |
| A600, Furia 68020, Workbench 3.1 | Officially Validated, 1.0.1 | Untested | Untested | Untested |
| A600, 68000 | Emulation Validated | Officially Validated, October 2026 | WRITE-SAFE: Officially Validated | Not supported, needs a 68020 |
| A600, PiStorm, AmigaOS 3.2.3 | Officially Validated, 1.0.3 | Untested | Untested | Untested |
| A1200, TF1230 | Emulation Validated | Untested | Untested | Untested |
| A1200, PiStorm32 | Emulation Validated | Untested | Untested | Untested |
| A1000, A2000, A3000, A4000 | Untested | Untested | Untested | Untested |
| THEA500 Mini | Untested | Untested | Untested | Untested |

AmiDisk details, per machine and step: [its validation page](../../amiga/amidisk/docs/VALIDATION.md).

## AmiArt pictures

| Screens | Status |
|---|---|
| OCS and ECS, also Extra-Halfbrite and HAM6 | Emulation Validated, on a 68000 |
| AGA, 640 x 512 | Emulation Validated |
| HAM8 | Experimental: the file format was checked |
| Graphics cards (RTG) | Experimental: not shown on a real screen yet |

## Computers

| Module | Linux | macOS | Windows |
|---|---|---|---|
| Boot kit setup tool | Officially Validated (Debian 13) | Officially Validated | Untested |
| AmiArt | Officially Validated (Debian 13) | Officially Validated | Untested |
| AmiVirusGate scanner | Experimental (Debian 13, arm64) | Not supported | Not supported |

Used file server: Samba 4.22 with SMB 3.1.1. NAS systems and Windows servers are untested.
