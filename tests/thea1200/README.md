# THEA1200 – test report

Real-hardware tests of the networked Workbench 3.2.3 "LSN Edition" on the actual
THEA1200, December 2026. Firmware 1.0.0 was not changed; the original game
carousel kept working. Measurements marked "agent" were read back over the
read-only [AmiAgent](../../amiga/a500-pistorm/AmiAgent/); the rest are the
owner's observations at the machine.

| # | Test | Result |
|---|---|---|
| T1 | Pandory layer + USB Ethernet (RTL8153): AmigaOS reaches the LAN (26-12-2026) | ✅ |
| T2 | Multiboot from the firmware Programs menu: Workbench 3.1 and Workbench 3.2.3 each start; the game carousel is unchanged (26-12-2026) | ✅ |
| T3 | `AmigaShare:` (read/write) and `RetroFiles:` (read-only) mount and auto-connect at boot (26-12-2026) | ✅ |
| T4 | AmiAgent read-only: `Version` = Kickstart 47.115 / Workbench 47.5; system info and screenshot returned; a write was refused (26-12-2026) | ✅ |
| T5 | RTG screen, agent-measured: **1280×720, depth 24**, mode id `0x508e1302` (27-12-2026) | ✅ |
| T6 | Full-screen 1280×720 LSN backdrop and GlowIcons render; icons laid out at the left (27-12-2026) | ✅ |
| T7 | Standard title bar with live memory figures, after one save in Prefs/Workbench (27-12-2026) | ✅ |
| T8 | IBrowse 3.1 with AmiSSL starts and loads pages over HTTPS; after registration it reports the full version (27-12-2026) | ✅ |
| T9 | Directory Opus 5 (Magellan II) on the real machine | 🛠️ built and deployed to the stick; **launch on the real machine still open** |

![Workbench 3.2.3 RTG desktop at 1280×720, 24-bit, captured over AmiAgent](screens/rtg-1280-desktop.png)

*Workbench 3.2.3 "LSN Edition": RTG 1280×720 at 24-bit, the full-screen LSN
backdrop, GlowIcons, and the mounted `AmigaShare:` and `RetroFiles:` volumes.
Captured over the read-only AmiAgent, so it is the real on-screen bitmap, not a
photo.*

## Notes

- The screenshot is the Amiga screen bitmap read back over AmiAgent, so it has no
  camera metadata and shows no surroundings.
- `bsdsocket.library` is Amiberry's `bsdsocket_emu`; there is no AmiTCP or
  Roadshow on the THEA1200.
- The RTG build could not be confirmed in a current desktop Amiberry: the classic
  `uaegfx.card` is refused there. It was therefore only tested on the console's
  own Amiberry, on the real machine.
- No credentials, tokens or real addresses are in this report.
