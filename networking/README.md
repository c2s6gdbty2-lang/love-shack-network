# Networking

The solutions published here use **AmiTCP/IP 3.0b2** with a fixed address. The stack has no DHCP client and no mDNS. Some machines now use Roadshow (commercial) or Miami instead, see the [inventory](../docs/hardware/inventory.md). Each machine reaches the home LAN in a different way:

| Route | Machine | Hardware | Driver | Status |
|---|---|---|---|---|
| Plipbox | A500 TF536, A1200 TF1230; earlier the A600 and the A500 PiStorm | Plipbox on the parallel port (parallel ↔ Ethernet) | plipbox.device 0.6 (SANA-II) | ✅ |
| PCMCIA Ethernet | A600 Furia, A1200 TF1230 | 3Com 3C589D card | 3c589.device (GPL, not included) | ✅ |
| Wi-Fi | A500 PiStorm | the Raspberry Pi's Wi-Fi | WiFiPi.device + upstream PR #1 ([notes](wifi/)), WirelessManager 1.5 | ✅ |
| SLIP | A500 TF536 | Wodem on the serial port, 19200 baud | slip.device + 8n1.device | 🧪 |

| Topic | Page |
|---|---|
| RetroMount: `Retro:` over SMB | [`retromount/`](retromount/) |
| SMB2/3 shares on the THEA1200 (smb2-handler) | [`../amiga/thea1200/smb2-networking.md`](../amiga/thea1200/smb2-networking.md) |
| AmiTCP configuration notes | [`amitcp/`](amitcp/) |
| Plipbox notes (MAC address, ports) | [`plipbox/`](plipbox/) |
| Wi-Fi driver fix (upstream reference) and the WiFiLink tool | [`wifi/`](wifi/) |
