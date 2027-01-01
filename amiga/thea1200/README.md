# THEA1200: a networked Workbench 3.2.3 in RTG, alongside the original firmware

> This guide describes the THEA1200 as it was built and confirmed on the real
> machine in December 2026. The hardware summary and the open checks are on the
> [THEA1200 hardware page](../../docs/hardware/thea1200.md).

The THEA1200 (Retro Games) is a modern Amiga-1200 recreation: an ARM board that
runs AmigaOS inside Amiberry, started from its own firmware. This package adds a
real, networked **Workbench 3.2.3 "LSN Edition"** in RTG, **next to** the
console's original game carousel and built-in Workbench. Nothing on the stock
firmware is changed.

Because the THEA1200 is not original Amiga hardware, the project's "preserve the
original hardware" principle is replaced here by one rule: **the firmware and
its game carousel stay exactly as they were.** Every added system is a separate
HDF that the firmware launches from its Programs menu.

| Function | Status |
|---|---|
| Pandory layer + USB Ethernet, AmigaOS reaches the LAN | ✅ **Proven on real hardware**, 26-12-2026 |
| Multiboot: Workbench 3.1 (network) and Workbench 3.2.3 (RTG), as Programs entries | ✅ Proven, 26-12-2026 |
| `AmigaShare:` (read/write) and `RetroFiles:` (read-only), auto-connect at boot | ✅ Proven, 26-12-2026 |
| RTG / Picasso96: 1280×720, 24-bit true colour | ✅ Proven, 27-12-2026 |
| AmiAgent read-only diagnostics | ✅ Proven, 26-12-2026 |
| IBrowse 3.1 + AmiSSL over HTTPS | ✅ Proven on the real machine, 27-12-2026 (commercial, **not distributed**) |
| Automated build and distribution of the HDF | ✅ Used for every deploy in this project |
| Original game carousel and firmware 1.0.0 untouched | ✅ Confirmed |
| Directory Opus 5 (Magellan II) as a file manager | 🛠️ Built; real-machine test still open |

> **Nothing in this directory ships copyrighted software.** Workbench 3.2.3, the
> Kickstart ROM, Pandory, IBrowse, AmiSSL and Directory Opus are **documented,
> not distributed.** Supply your own legally obtained copies. See
> [What is not distributed](#what-is-not-distributed).

**Separate package:** [THEA1200 BBS-Kit 1.0](bbs-kit/) (pre-release, CONDITIONAL GO) uses the stock Workbench 3.1 instead of this custom build.

## Hardware

| Item | Value |
|---|---|
| Machine | Retro Games THEA1200, firmware **1.0.0** (unchanged) |
| Emulator | Amiberry, started by the firmware |
| Network layer | **Pandory** package: a Linux layer with Amiberry and USB-network drivers |
| Network adapter | USB Ethernet, Realtek RTL8153 (TP-Link UE300), wired to the LAN |
| Kickstart | 47.115 ROM file on the USB stick (your own copy); the 3.1 build uses the firmware ROM |
| System | separate HDFs launched from the firmware's Programs menu |
| Storage | one FAT32/exFAT USB stick: firmware package + the HDFs + a credentials sidecar |

## Architecture

```mermaid
flowchart TB
  subgraph THEA["THEA1200 (ARM, firmware 1.0.0 – untouched)"]
    FW["Firmware / game carousel"]
    subgraph PANDORY["Pandory (Linux layer)"]
      ETH["USB Ethernet driver (RTL8153)"]
      AMI["Amiberry"]
      subgraph OS["AmigaOS in Amiberry"]
        BS["bsdsocket.library<br/>(bsdsocket_emu → host)"]
        SMB["smbfs → AmigaShare:, RetroFiles:"]
        RTG["Picasso96 / uaegfx<br/>1280×720, 24-bit"]
        AGENT["AmiAgent (read-only)"]
        IB["IBrowse 3.1 + AmiSSL"]
      end
    end
  end
  UE["USB Ethernet adapter"] --> LAN["Home LAN"]
  ETH --> UE
  BS --> ETH
  SMB --> BS
  IB --> BS
  LAN --> SRV["Retro server (Samba)"]
```

The firmware launches a chosen HDF with its matching Amiberry `.cfg`. AmigaOS
has **no TCP/IP stack of its own**: `bsdsocket.library` comes from Amiberry's
`bsdsocket_emu`, which maps it onto the Linux host network that the USB Ethernet
adapter provides. `smbfs` then mounts the server shares exactly as on the other
Love Shack machines.

## What you supply

Legally obtained, never redistributed here:

- the **Pandory** package for the THEA1200 (third-party);
- **AmigaOS 3.2.3** install files and a **Kickstart 47.115** ROM;
- **IBrowse 3.1** with your registration key, and **AmiSSL**;
- optionally **Directory Opus 5** (Magellan II, open source);
- a USB stick and a USB Ethernet adapter (RTL8153 class, e.g. TP-Link UE300).

## Steps

### 1. Pandory integration

Pandory boots a small Linux layer on the THEA1200 that runs Amiberry and carries
the USB-network and USB-serial drivers the stock firmware lacks. Install it on a
USB stick as its documentation describes; it appears in the firmware's Programs
menu. This is what gives AmigaOS a path to the network at all.

### 2. Multiboot Workbench 3.1 and AmigaOS 3.2.3

Each system is an `HDF` + `.cfg` pair in `Programs/` on the stick, so the
firmware lists them next to the games:

- **LSN Netwerk Workbench** — Workbench 3.1, compact, for the network tools;
- **LSN Workbench 3.2.3** — AmigaOS 3.2.3, AGA fallback build;
- **LSN Workbench 3.2.3 RTG** — the main build, in RTG (see step 5).

The 3.2.3 builds load a Kickstart 47.115 ROM from the stick (`.cfg`
`kickstart_rom_file=…/A1200.47.115.rom`); the 3.1 build uses the firmware's own
ROM. The systems are built host-side (step 8), not with the firmware's own
installer, so the result is reproducible.

### 3. USB Ethernet and TCP/IP

Wire a USB Ethernet adapter (RTL8153) to the LAN. Pandory's Linux layer brings
it up; Amiberry's `bsdsocket_emu` exposes it to AmigaOS as `bsdsocket.library`.
No AmiTCP or Roadshow is installed on the THEA1200 — the host stack does the
work. A wired adapter was used; Wi-Fi drivers are present in Pandory but were
not needed here.

### 4. Automatic AmigaShare and RetroFiles

A small startup script (run from `User-Startup`) mounts the shares with `smbfs`
at every boot and connects without asking:

- `AmigaShare:` — the shared read/write library;
- `RetroFiles:` — a read-only volume.

Credentials are **not** stored in the HDF. They sit in a separate sidecar
directory on the stick (outside the system image); the script reads the password
from there, or asks once on the machine. In this repository such passwords are
always written as `@@PASSWORD@@`.

> **SMB2/3 update (December 2026).** The original mount uses `smbfs` (SMB1), which
> froze the Workbench for ~5 minutes per boot under Amiberry's `bsdsocket_emu`.
> The structural fix mounts the shares over **SMB 3.1.1** with `smb2-handler` +
> `filesysbox.library`; it connects in seconds. See
> [SMB2/3 network shares](smb2-networking.md). The `smbfs` route above is kept as
> rollback.

### 5. RTG / Picasso96

The RTG build runs a real Picasso96 screen, not AGA:

- the Amiberry `.cfg` declares a **ZorroIII UAE graphics board**
  (`gfxcard_type=ZorroIII`, `gfxcard_size=4`, hardware sprite on, 32-bit CPU) —
  the console's own firmware ships the same "A1200 minimal RTG configuration" as
  an example;
- the Amiga side has a Picasso96 install with `uaegfx.card`, the `rtg.library`
  set and a `DEVS:Monitors/uaegfx` monitor;
- the screen mode is **1280×720 at 24-bit**, matching the console's HDMI output,
  so there is no scaling;
- give the config enough fast RAM (a Z3 block) so the full-screen backdrop and
  the colour icons fit.

The `uaegfx.card` is tied to the emulator version. The classic 1998 card works
on the console's Amiberry but is refused by a current desktop Amiberry, so the
RTG build can only be confirmed on the real machine.

### 6. AmiAgent integration

The project's read-only [AmiAgent](../a500-pistorm/AmiAgent/) is reused on the
THEA1200 for remote, read-only diagnostics over `bsdsocket`: version, system
information and screenshots, with writes refused. It auto-starts from the LSN
network script. Its token lives in the sidecar, never in the HDF.

### 7. IBrowse

IBrowse 3.1 with AmiSSL runs in a self-contained `Internet/` drawer with its own
private MUI and AmiSSL copies; a start script sets temporary `MUI:` / `AmiSSL:`
assigns and launches it, touching nothing in `SYS:`. HTTPS works through AmiSSL.
IBrowse is commercial: supply and register your own copy. The registration key
belongs in the IBrowse program directory, named `IBrowse3Key`, and is kept out
of the distributed image.

### 8. Automated build and distribution

Every system is assembled on a host (not on the Amiga) and streamed to the
stick, so each deploy is reproducible and verifiable:

- build the `HDF` from a file tree with `xdftool` (create, format, write,
  bootblock);
- stream it compressed to the running THEA1200 over SSH
  (`gzip -c image.hdf | ssh … 'gunzip -c > …'`);
- verify the **SHA-256** of the written file against the local one before
  replacing the live copy;
- keep a dated backup of the previous image for rollback.

Remote read-only checks afterwards go through AmiAgent, and through SSH for the
Linux side: see [dual-layer diagnostics](../../docs/architecture/dual-layer-diagnostics.md). This is the same method
used for every THEA1200 deploy in this project.

### 9. Original game carousel and firmware preserved

Firmware 1.0.0 is left untouched. The added systems are only extra `HDF`+`.cfg`
pairs in `Programs/`; the game carousel, the built-in Workbench and AGS keep
working exactly as before. Removing the systems is deleting their files from the
stick.

## Status: proven, open and future

**Proven on the real machine (December 2026):** the Pandory network path, the
multiboot systems, `AmigaShare:`/`RetroFiles:`, RTG at 1280×720/24-bit, the
standard memory title bar, AmiAgent read-only diagnostics, and IBrowse 3.1 over
HTTPS.

**Still open:** Directory Opus 5 on the real machine (built, not yet launched
there); a Wi-Fi link instead of the wired adapter (shown to work in a test from
memory, see the [matrix](../../docs/hardware/compatibility-matrix.md));
promoting the RTG build to the primary entry.

**Future / ideas:** more browsers from the same source package (AWeb, Voyager);
a themed start page and bookmarks in IBrowse.

## What is not distributed

In line with the rest of this repository, the THEA1200 setup is documented but
its copyrighted or third-party parts are not published:

- **Pandory** — third-party package.
- **Workbench 3.2.3 and the Kickstart ROM** — your own legally obtained copies.
- **IBrowse 3.1 and AmiSSL** — commercial; buy and register your own licence.
- **Directory Opus 5 (Magellan II)** — open source, but not bundled here.
- **Credentials, tokens and real network addresses** — never. Scripts use
  `@@PASSWORD@@`; documentation uses example addresses.
