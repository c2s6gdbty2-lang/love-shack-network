# Printing from the Amiga 600 PiStorm and the Amiga 1200 PiStorm32

**Status: CONDITIONAL GO**, awaiting tests on the real machines. The packages are not released on GitHub yet.

Three packages, version 1.0 (25-12-2026). They reuse the driver, device and preferences programs of [A600AirPrint](../amiga/a600/) and [AirPrintPS](../amiga/a500-pistorm/) byte for byte ([AmiAirPrint 1.2-ps1](amiairprint/)). The printer and the server were not changed.

| Package | Machine | System | printer.device |
|---|---|---|---|
| `A600Power-AirPrint` | Amiga 600, PiStorm | AmigaOS 3.2.3 | 47.3 |
| `A1200Power-AirPrint-OS32` | Amiga 1200, PiStorm32 Lite | AmigaOS 3.2.3 | 47.3 |
| `A1200Power-AirPrint-CAFF` | Amiga 1200, PiStorm32 Lite | CaffeineOS | 44.39 |

New compared with the older packages: the installer checks the system, makes a backup, selects the driver itself and undoes everything after an error. The previous printer choice returns when the package is removed.

## Proven in an emulator

| Test | A600 3.2.3 | A1200 3.2.3 | A1200 CaffeineOS |
|---|---|---|---|
| Install, cold restart, diagnosis 8 of 8 | ✅ | ✅ | ✅ |
| Text page, 600 dpi A4 | ✅ | ✅ | ✅ |
| Colour picture, byte-identical to the A500/A600 reference (118,971 bytes, `be169384…`) | ✅ | ✅ | ✅ |
| Remove: every file equal to before the installation | ✅ | ✅ | ✅ |
| Printed on the real printer, reported as completed, 1 page | ✅ text | ✅ picture | ✅ text |

The CaffeineOS test disk holds the CaffeineOS printing parts, not the complete system, and ran on Kickstart 47.115. The network was an emulated card, not Wi-Fi.

Also proven, each on one of the three systems: a second installation, the wrong system and a damaged package are refused; an error while copying is undone; an unreachable printer is reported as an error.

## PENDING – PHYSICAL VALIDATION

Nothing has been installed or printed on the real Amiga 600 PiStorm or Amiga 1200 PiStorm32 yet. Open: installation, diagnosis, both test pages, printing from a normal program, a cold start, and removal. Nobody has judged the three printed pages on paper yet.

## MultiView 47 prints in the background

In AmigaOS 3.2.3, the ARexx command `PRINT` of MultiView 47.17 returns before the page is ready. A script that sends `QUIT` directly afterwards gets a **blank page** (6,196 bytes) and "Error 988", while the script itself sees no error. The driver is not the cause: the same request from another program prints correctly.

The packages therefore follow the job through `airprint.device` (`APDEV_CMD_GET_STATUS`), close MultiView only when the printer has answered, and reject a job that is too small to be the picture.
