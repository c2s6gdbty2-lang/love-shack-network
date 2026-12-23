# Amiga 500 rev. 6A – PiStorm ("Power500")

> Separate machine. Do not confuse it with the [A500 rev. 5 + TF536](a500-tf536.md).
>
> Until v1.0 this page named the board as rev. 5. See the [board history](inventory.md#board-history-of-the-two-amiga-500s). The measurements below were made in October and November 2026.

| Item | Value | Source |
|---|---|---|
| Board | Amiga 500, **revision 6A** | owner, 23-12-2026 |
| Accelerator | PiStorm, Emu68. Raspberry Pi model: **PENDING – PHYSICAL VALIDATION** (recorded as 3A+ in October 2026) | owner, 23-12-2026 |
| Video | **Framethrower** | owner. ⟨**TODO:** model, firmware, settings and how it is connected⟩ |
| Kickstart | 45.66, exec 45.25 | Inventaris photo, 14-10-2026 |
| Workbench | 3.1 modules: workbench 40.5, dos 40.3, intuition 40.85, printer.device 39.6 | Inventaris photo |
| System, alternative | CaffeineOS with the Miami TCP/IP stack and `smbfs` 2.1. **Large network reads can be silently corrupted**, see [Issue 0005](../issues/0005-silent-smb-read-corruption-caffeineos.md) | measured 09/10-11-2026 |
| Network, primary | Wi-Fi through the Raspberry Pi, on Workbench 3.1: WiFiPi.device (git `1752e4f` + PR #1), WirelessManager 1.5, AmiTCP 3.0b2 | [example](../../amiga/a500-pistorm/) |
| Network, reserve | Plipbox #2 on the parallel port (PlipNet), with its own MAC address. **Since 25-10-2026 this unit is in use on the [A500 TF536](a500-tf536.md)**, so the PiStorm currently has Wi-Fi only. | not part of the first release |
| Serial port | **PENDING – PHYSICAL VALIDATION.** A defect of the receive side was measured on 08-10-2026 on the board then recorded as rev. 5; see [the TF536 page](a500-tf536.md). It belongs to the board, not to the PiStorm. | board change |
| Floppy | Gotek | owner |
| Printing | AirPrintPS 1.0, proven 14-10-2026 | [example](../../amiga/a500-pistorm/) |

Open items: the Raspberry Pi model, the serial port on this board, the Framethrower specification, the storage details, and the formal runtime test list for WiFiNet 1.1.
