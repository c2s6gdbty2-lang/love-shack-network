# Amiga 1200 with PiStorm32 ("PowerAmiga")

| Item | Value |
|---|---|
| Accelerator | PiStorm32 Lite, Raspberry Pi 4B (1 GB) |
| Emu68 | **1.0.4.** 1.0.7 did not start, see [the notes](../notes/emu68-pistorm32lite.md) |
| Processor seen by the system | 68040 with FPU |
| Systems | CaffeineOS (Kickstart 45.57) and AmigaOS 3.2.3, chosen at start |
| Display | graphics card mode through HDMI, tested at 1920 × 1080 |
| Network | Wi-Fi, Roadshow; `AmigaShare:` read and write |
| Printing | packages A1200Power-AirPrint-OS32 and -CAFF 1.0, CONDITIONAL GO: [tested in an emulator](../../printing/power-machines.md); on this machine PENDING – PHYSICAL VALIDATION |
| Diagnostics | AmiAgent, read-only |

| Test on the real machine | Result |
|---|---|
| Network and file sharing (06-12 and 23-12-2026) | ✅ |
| [Boing Ball](../../amiga/a1200-pistorm/BoingBall/) at 1080p (06-12-2026) | ✅ 59.1 fps; sound PENDING – PHYSICAL VALIDATION |
| Mouse wheel driver (05-12-2026) | ✅ installed and checked; after a cold start PENDING – PHYSICAL VALIDATION |
| PCMCIA CD-ROM | the owner reported a freeze; not confirmed, not investigated further |

The operating systems and network packages are not published.
