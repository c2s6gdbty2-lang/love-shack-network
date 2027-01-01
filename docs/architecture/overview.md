# Network architecture

Detailed diagrams: [retro server](../hardware/retroserver.md) · [A500 PiStorm](../../amiga/a500-pistorm/README.md#architecture) · [Amiga 600](../../amiga/a600/README.md#architecture) · [address plan](address-plan.md) · [dual-layer diagnostics](dual-layer-diagnostics.md)

> The machines and their open checks are listed in the [inventory](../hardware/inventory.md).
>
> Addresses are **examples** (`192.168.1.x`). Use your own LAN range and give fixed addresses a DHCP reservation in your router.

## Overview

```mermaid
flowchart LR
  subgraph LAN["Home LAN 192.168.1.0/24 (Wi-Fi mesh router, DHCP + DNS at .1)"]
    PI["Raspberry Pi 5 – retro server<br/>Samba · FTP · TNFS · SFTP · CUPS · print watchers · Amiberry"]
    PRN["Network printer<br/>IPP/2.0 on port 631, PWG Raster 600 dpi"]
  end

  A500P["Amiga 500 rev. 6A<br/>PiStorm / Emu68<br/>AmiTCP 3.0b2"] -- "Wi-Fi WPA2<br/>WiFiPi.device + WirelessManager" --> LAN
  A600["Amiga 600 Furia<br/>Roadshow"] -- "3Com 3C589D<br/>(PCMCIA → Ethernet)" --> LAN
  P600["Amiga 600 PiStorm<br/>Roadshow"] -- "Wi-Fi" --> LAN
  A1200["Amiga 1200 TF1230<br/>AmiTCP 3.0b2"] -- "Plipbox or 3Com 3C589D" --> LAN
  PA["Amiga 1200 PiStorm32<br/>Roadshow"] -- "Wi-Fi" --> LAN
  ZX["ZX Spectrum<br/>Spectranext"] -- "network" --> LAN
  A500T["Amiga 500 rev. 5<br/>TF536"] -- "Plipbox<br/>(parallel port → Ethernet)" --> LAN
  ATARI["Atari 800XL<br/>FujiNet"] -- "Wi-Fi (FujiNet)" --> LAN
  C64["C64 Ultimate"] -- "network" --> LAN
  THEA["THEA1200<br/>Pandory, bsdsocket_emu"] -- "USB Ethernet (UE300)" --> LAN

  A500P -. "SMB (smbfs) → Retro:" .-> PI
  THEA  -. "SMB 3.1.1 (smb2-handler) → AmigaShare:, RetroFiles:" .-> PI
  A600  -. "SMB (smbfs) → Retro:" .-> PI
  A500T -. "SMB (smbfs) → Retro:" .-> PI
  A500P == "IPP Print-Job (AmiAirPrint)" ==> PRN
  A600  == "IPP Print-Job (AmiAirPrint)<br/>proven Oct 2026, 68000 + Plipbox" ==> PRN
  P600  -. "SMB → AmigaShare:" .-> PI
  A1200 -. "SMB → Retro:, AmigaShare:" .-> PI
  PA    -. "SMB → AmigaShare:" .-> PI
  ZX    -. "TNFS, SFTP" .-> PI
  PI    == "IPP (CUPS queue)" ==> PRN
  PI -. "HTTP GET /print (poll)" .-> ATARI
  PI -. "FTP (poll)" .-> C64
```

## Design rules

| Rule | How it is applied |
|---|---|
| The Amigas print directly | AmiAirPrint renders on the Amiga and sends an IPP `Print-Job` with `image/pwg-raster` straight to the printer. The Pi is not involved. |
| The Pi is a helper, never a single point of failure for the Amigas | When the Pi is off, the Amigas still boot, network and print. Only Retro: (file sharing) is unavailable. |
| One active network stack at a time | AmiTCP 3.0b2, Roadshow (commercial) or Miami, depending on the machine. Never start two stacks together. Addresses are fixed or reserved in the router. |
| Plipboxes are wired into the mesh | A Plipbox connects by Ethernet cable (through a small switch) to a Wi-Fi mesh *router* unit. Do not use a Wi-Fi client bridge: on the mesh it translates addresses and proved unreliable, see [Issue 0003](../issues/0003-wifi-client-bridge-mesh.md). |
| Machines with a host system are examined on both layers | Linux over SSH and AmigaOS over AmiAgent, both read-only and compared; host key checked first, no Telnet. See [dual-layer diagnostics](dual-layer-diagnostics.md). |
| Networking is started by hand | Icons such as *Start Plipbox*, *StartWiFi* or *Wodem Start* start it; the published packages never edit a startup-sequence. |
| Each machine can have its own volume | A private share per computer (`Sys-<id>`), restricted to that machine's account and address. |
| File sharing is read-only by default | The Amigas log in as a restricted user on a read-only share (`AmigaLibrary`). Write access is a separate share with its own account, mounted only when needed. |
| Platform-native print emulation for 8-bit machines | FujiNet and the Ultimate emulate a printer and produce a PDF or PNG. A watcher on the Pi fetches it and passes it to CUPS. |

## Print routes

| Source | Route | Format | Status |
|---|---|---|---|
| Amiga (any app → `PRT:`) | printer.device 39.6 → `AirPrint` driver → airprint.device → bsdsocket → IPP | PWG Raster, sgray_8/srgb_8, 600 dpi | ✅ A500 PiStorm, ✅ A600 (68000 + Plipbox, October 2026) |
| Amiga, fallback via Pi | `NaarDePi` → SMB share → Pi spooler → CUPS | PostScript/text | 🧪 built, **not activated** |
| Atari 800XL | FujiNet printer emulation → HTTP `/print` (PDF) → watcher (45 s poll, SHA-1 dedup) → CUPS | PDF | ✅ |
| C64 Ultimate | Ultimate printer emulation → PNG on USB → FTP → spooler (30 s poll, double-download check) → CUPS | PNG | ✅ |
| C64 Meatloaf | SD card via HTTP → PDF repair → CUPS | PDF | 🛠️ installed, no recorded print |

## Storage layout on the server

```
/mnt/retro/
  retro-files/                  SMB "RetroFiles" (owner, read/write)
    Amiga/amiga/                SMB "AmigaLibrary" (Amiga user, read-only) = Retro: on the Amigas
      Games/ Tools/ System/ Network/ Hardware/ Docs/ Online/
    Atari 8-bit/ Atari ST/ Commodore 64/ Amstrad CPC/ ZX Spectrum/ Atari 2600/
      Games/ Tools/ System/ Docs/ Downloads/ (inbox)
    _Catalogus/                 generated game catalogues (PDF)
  AmigaShare/                   SMB "AmigaShare": shared read/write volume
  Systems/<id>/                 SMB "Sys-<id>": one private volume per machine
  C64Share/                     FTP root for the C64 Ultimate (collection read-only)
  printserver/                  SMB "PrintServer": spool drop for the Pi fallback route
  amiberry/                     emulator configs, HDFs, floppies (ROMs stay private)
```

`Online/` (BBS lists) is bind-mounted read-only into the Amiga tree, so the Amigas can read it but never change it.
