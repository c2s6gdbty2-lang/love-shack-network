# Machine inventory

> Compiled 23-12-2026 from dated measurements and owner statements. **All Amigas were switched off that day; nothing was re-measured.** Real network addresses are deliberately left out.

✅ = confirmed on the real machine for the function named, on the date in its page. **PENDING – PHYSICAL VALIDATION** = to be checked on the real machine.

| Machine | Board / processor | System | Network | Pending – physical validation |
|---|---|---|---|---|
| [Amiga 500 PiStorm, "Power500"](a500-pistorm.md) | **Rev. 6A**; PiStorm, Emu68 | Workbench 3.1; CaffeineOS as alternative | ✅ Wi-Fi: AmiTCP on 3.1, Miami on CaffeineOS. ⚠️ [Issue 0005](../issues/0005-silent-smb-read-corruption-caffeineos.md) | Raspberry Pi model; serial port on this board |
| [Amiga 500 TF536](a500-tf536.md) | **Rev. 5**; 68030, TerribleFire TF536 | OS 3.2 on a 3.1 ROM (October 2026) | ✅ Plipbox, AmiTCP | serial port on this board; Kickstart ROM |
| Amiga 500 "Chicken Lips" | **Rev. 3** (owner, 23-12-2026) | not recorded | not recorded | everything: no measurement exists |
| Amiga 500 Plus | not recorded | not recorded | none | everything: in preparation since December 2026 |
| [Amiga 600 Furia](a600.md) | 68020 + 68882 | 3.1 (Kickstart 40.63) | ✅ 3Com PCMCIA, Roadshow | printing in the present configuration |
| [Amiga 600 PiStorm, "Power600"](a600-pistorm.md) | PiStorm 600, Pi 3A+, Emu68 1.0.7 | OS 3.2.3 | Wi-Fi, Roadshow; reported working by the owner | cause of occasional freezes; rest of the CD-ROM tests |
| [Amiga 1200 TF1230](a1200-tf1230.md) | 68030, 128 MB | OS 3.2 | ✅ Plipbox and 3Com PCMCIA, AmiTCP | second cold start with the 3Com card |
| [Amiga 1200 PiStorm32, "PowerAmiga"](a1200-pistorm.md) | PiStorm32 Lite, Pi 4B, Emu68 1.0.4 | CaffeineOS and AmigaOS 3.2.3 | ✅ Wi-Fi, Roadshow | sound of the Boing Ball demo; mouse wheel after a cold start |
| [ZX Spectrum with Spectranext](zx-spectrum-spectranext.md) | Z80 | Spectranext firmware 2.1 | ✅ TNFS and SFTP | mount after a server restart |
| [Commodore 64 Ultimate](c64-ultimate.md) | – | – | ✅ FTP | most of the read-only collection tests |
| [Atari 800XL](atari-800xl.md) | 6502 | – | ✅ FujiNet | – |
| [THEA1200](thea1200.md) | ARM, Amiga emulation; firmware 1.0.0 | custom Workbench 3.2.3 (RTG) + built-in Workbench/AGS | ✅ Pandory + USB Ethernet, `bsdsocket` | Directory Opus on the real machine; visible run of the [BBS-Kit](../../amiga/thea1200/bbs-kit/) in Amiberry Lite |
| [Raspberry Pi 5 retro server](retroserver.md) | – | Debian 13 | LAN | – (running) |

The Amiga 500 Chicken Lips and the Amiga 500 Plus are two different machines.

**There are exactly two Amiga 600s: the Furia and the Power600** (owner, 29-12-2026). There is no separate standard Amiga 600. Older pages describe a stock 68000 Amiga 600 with Kickstart 3.1: that is the Furia before it got its accelerator. Notes about an Amiga 600 with the original Kickstart 2.05 (37.299) are about the Power600 before its PiStorm. That last point is derived: on 12-12-2026 the Furia already ran Kickstart 3.1.

## Board history of the two Amiga 500s

On 23-12-2026 the owner stated: the **PiStorm is in the Rev. 6A** and the **TF536 is in the Rev. 5**. Until v1.0 this repository described it the other way round.

- The owner reported on 24-10-2026 that the TF536 had been placed in the Rev. 5. When the PiStorm moved to the Rev. 6A is not recorded.
- Test reports and guides from October 2026 name the PiStorm machine "A500 rev. 5". They describe the machine as it was recorded then, and are not rewritten.
- The tested results belong to the PiStorm and its software. Whether they were repeated after the move is not recorded.
- **The serial port belongs to the board, not to the accelerator.** The defective receive side was measured on 08-10-2026 on the board then recorded as Rev. 5. The working port was recorded for the Rev. 6A. Both need a new check.

## Notes

- Emu68 1.0.7 did not start on the PowerAmiga; 1.0.4 does. See [the notes](../notes/emu68-pistorm32lite.md).
- Roadshow and Miami are commercial or shareware products. They are not distributed here.
