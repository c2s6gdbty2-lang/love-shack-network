# Amiga 600 with PiStorm ("Power600")

> Separate machine. Do not confuse it with the [Amiga 600 with Furia](a600.md).

| Item | Value | Source |
|---|---|---|
| Accelerator | PiStorm 600 with a Raspberry Pi 3A+, Emu68 1.0.7 | owner; read from the machine 23-12-2026 |
| Kickstart / system | 47.115, AmigaOS 3.2.3 | read from the machine 23-12-2026 |
| Chip memory | 2 MB | read from the machine 23-12-2026 |
| Network | Wi-Fi, Roadshow. Cold start with automatic network and `AmigaShare:` works | reported by the owner, 22/23-12-2026 |
| Printing | package A600Power-AirPrint 1.0, CONDITIONAL GO: [tested in an emulator](../../printing/power-machines.md); on this machine PENDING – PHYSICAL VALIDATION | 25-12-2026 |
| Diagnostics | AmiAgent, read-only | in use 23-12-2026 |

## PCMCIA CD-ROM test, 23-12-2026

A Sony VAIO PCMCIA CD-ROM drive (Toshiba XM-7002B mechanism) was tested on the real machine.

| Test | Result |
|---|---|
| Card recognised, drive identified | ✅ |
| Reading a disc twice, equal results | ✅ 764 KB/s |
| `CD0:` on the Workbench, one disc change, cold start | ✅ |
| 359 network pings in one hour | ✅ none missed; what the machine was doing was not recorded |
| CD → RAM, and RAM → network share, separately | ✅ |
| **CD → network share directly** | ❌ stopped after more than 260 files; the machine left the network |
| Joliet names, long use | PENDING – PHYSICAL VALIDATION |

The owner reports that this machine also froze without a PCMCIA card. The CD-ROM is therefore not proven to be the cause. **The cause is open.**

The network package contains Roadshow and Wi-Fi firmware and is not published.
