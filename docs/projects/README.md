# Project status, including what failed or stopped

Not everything works, and a failed attempt can save someone else time. Situation on 23-12-2026.

## Stopped or failed

| Project | Outcome | What is known |
|---|---|---|
| **THEA1200 network through an ESP32** | **Stopped by the owner, 22-12-2026** | See below |
| Emu68 1.0.7 on the PowerAmiga | Failed; replaced by 1.0.4 | [Notes](../notes/emu68-pistorm32lite.md) |
| Workbench in RAM from floppy (RAMWB31) on the TF536 | Failed on the real machine: "bad loadfile hunk" | Cause not proven. [TF536 page](../hardware/a500-tf536.md) |
| Wi-Fi client bridge for the Plipbox | Failed; replaced by a cable | [Issue 0003](../issues/0003-wifi-client-bridge-mesh.md) |
| Server switch `read raw = no` against file corruption | No effect; undone | [Issue 0005](../issues/0005-silent-smb-read-corruption-caffeineos.md) |
| 3Com package 1.1, first installation on the A600 | Failed; undone by its own script, fixed in 1.2 | Copying a folder with `ALL` from an `smbfs` 2.22 volume kept repeating the same files. The emulator test had used a local folder instead of real `smbfs`. Copy by name |
| Newer web browser on the A1200 (NetSurf) | Not possible with this stack | Needs a newer `bsdsocket.library` than AmiTCP 3.0b2 has |

### THEA1200 with an ESP32

The plan: an ESP32 on a USB port of the THEA1200 as a serial modem, with PPP to the home network.

| Test | Result |
|---|---|
| ESP32 connected to a Mac: Wi-Fi, PPP, internet, 30 minutes stable | ✅ |
| ESP32 on the THEA1200, two USB ports | ❌ powered and on Wi-Fi, but **no serial port appeared** |
| Reading the firmware version | 1.0.0 |

- **The cause was not found.** Whether the console's kernel lacks the driver was not measured.
- No fault in the equipment was found. The project stopped because later USB measurements on the Mac could not be interpreted and contradicted a setup that was already known.
- A network connection from AmigaOS on the THEA1200 was never shown to work *over this ESP32 route*. A different route (Pandory) did work later; see the note below.
- Our own documents first named firmware 1.0.5. That was wrong.
- Third parties report another serial USB device working on firmware 1.0.0. We did not test that.

**Lesson:** a measurement without a positive control proves little. First show that a device that should appear does appear.

**Later update (December 2026): a different route worked.** The ESP32 modem was abandoned, but AmigaOS on the THEA1200 now has a network over the **Pandory** package plus a USB Ethernet adapter: `AmigaShare:` (read/write) and `RetroFiles:` (read-only), on a custom Workbench 3.2.3 RTG build. See the [THEA1200 page](../hardware/thea1200.md). The ESP32 result above is kept as the record of that earlier attempt.

## Blocked by a licence

| Project | Reason |
|---|---|
| **THEA1200 with AmigaBridge** | The AmigaBridge project has published no licence. We asked its author; there was no answer by 23-12-2026. No code, patches or images are published here. |
| Roadshow packages (A600, PowerAmiga, Power600) | Roadshow is commercial |
| IBrowse 3.1 with AmiSSL | IBrowse is commercial. Now confirmed on the real THEA1200 (December 2026): loads pages over HTTPS. Still not distributed — buy your own licence |
| AWeb package for the A600 | Works on the real machine, but contains classes licensed for private use only |
| Start floppy for CompactFlash on the Power600 with its original Kickstart 2.05 (37.299), before the PiStorm | Contains Workbench 2.05 |

## Not finished

| Project | Status |
|---|---|
| THEA1200-Bridge 2.0, a read-only USB stick with network updates | Own code. All tests passed in a virtual machine. **Never used on the real THEA1200**; it may refuse a write-protected stick |
| Building a Raspberry Pi Zero W into the THEA1200 | Desk study only; nothing was opened or fitted. Zero W alone: possibly. Together with a floppy controller on one port: no, the power peak is too high |
| Sony VAIO PCMCIA CD-ROM | Works partly on the [Power600](../hardware/a600-pistorm.md). The general packages have not passed a real test |
| Love Shack Control Center | Alpha, emulator only |
| AmiAgent GUI-SAFE | Version 2 passed on the real A600, with a known limitation. Version 2.1 addresses it but is tested in the emulator only |
| Read-only C64 collection for the C64 Ultimate | Server part tested; two of eight tests done on the real machine |

## Deferred

| Project | Status |
|---|---|
| AmiDisk: Direct Game Boot | **DEFERRED – COMMUNITY DEMAND DRIVEN.** Starts only on user requests and with the owner's approval. [Roadmap](../../amiga/amidisk/ROADMAP.md) |

A project moves to the README only when it has run on the real machine.
