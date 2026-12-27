# Changelog

## Unreleased

### Added
- THEA1200 machine page (`docs/hardware/thea1200.md`): networking over the Pandory package plus a USB Ethernet adapter, a custom Workbench 3.2.3 RTG build (1280×720, 24-bit), AmiAgent read-only diagnostics, `AmigaShare:` and `RetroFiles:`. Confirmed on the real machine, December 2026.

### Changed
- THEA1200 moved from "network attempt stopped" to a working machine in the README and the inventory. The earlier ESP32 route is kept in the project status as the record of that attempt.
- IBrowse 3.1 with AmiSSL is now confirmed on the real THEA1200. It stays commercial and is not distributed.

### Not included
- Pandory, Workbench 3.2.3, the Kickstart ROM, IBrowse, AmiSSL and Directory Opus (Magellan II): documented but not distributed. Use your own legally obtained copies.

## v1.1 (23-12-2026)

### Corrected
- **Amiga 500 boards.** The PiStorm is in the rev. 6A and the TF536 in the rev. 5 (owner, 23-12-2026). Earlier versions said the opposite. Dated test reports are unchanged; see the board history in `docs/hardware/inventory.md`.
- The TF536 has a proven Plipbox connection; the README still showed only the Wodem route.
- "AmiTCP everywhere" is replaced by "one active network stack at a time".

### Added
- Machine inventory, with checks marked PENDING – PHYSICAL VALIDATION.
- Pages for the Amiga 600 PiStorm, Amiga 1200 TF1230, Amiga 1200 PiStorm32 and the ZX Spectrum with Spectranext.
- Issue 0005: silent corruption of large SMB reads on the A500 PiStorm under CaffeineOS. The cause is open.
- Project status, including failed, stopped and licence-blocked projects.
- Technical notes: PFS3 repair, Emu68 on the PiStorm32 Lite, AmiTCP to Roadshow, checking disk images.
- Boing Ball 1.0 (source). The sound has not been listened to on real hardware.
- CDCheck 1.2 (source): read-only checks for install scripts.
- Dedicated System Storage 1.0: one private network volume per machine.

### Changed
- The Amiga 600 now has a Furia accelerator, a 3Com network card and Roadshow. The proven printing result belongs to its October configuration.
- The server page covers NVMe start, AmigaShare, private volumes, backups, TNFS and SFTP.

### Not included
- Anything with Roadshow, IBrowse, Wi-Fi firmware, Workbench or ROM files.
- AmigaBridge code, patches or images: no licence has been published.
- Love Shack Control Center, AmiAgent GUI-SAFE, the CD-ROM packages and THEA1200-Bridge 2.0: real tests are still open.

## amiagent-write-safe-v1.0
- AmiAgent WRITE-SAFE: file placement after permission at the machine.

## amiagent-v1.0
- AmiAgent, read-only diagnostics.

## v1.0
- First public release: A600AirPrint and AirPrintPS.
