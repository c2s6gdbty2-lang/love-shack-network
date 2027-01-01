# The Love Shack Network

> ### *Combining the future with the past, in the now.*
> ### *Keeping the soul of the machine alive.*

**A unified software and networking ecosystem for classic and modern Amiga systems. One Amiga ecosystem. Multiple generations.**

## 🧪 Community Beta 1: free, and looking for testers

**[Download](https://github.com/c2s6gdbty2-lang/love-shack-network/releases/tag/community-beta-1)** · [Product overview](docs/community-beta/README.md) · [Getting started](docs/community-beta/GETTING-STARTED.md) · [Compatibility](docs/community-beta/COMPATIBILITY.md) · [Known issues](docs/community-beta/KNOWN-ISSUES.md) · [Testing guide](docs/community-beta/TESTING-GUIDE.md) · [Report a result](https://github.com/c2s6gdbty2-lang/love-shack-network/issues/new/choose)

| Module | What it does |
|---|---|
| [Unified Boot Environment](amiga/thea1200/ube/) | Start choices for a THEA1200: your own AGS and your own Workbench, with network shares |
| [AmiDisk](amiga/amidisk/) | ADF disk images with a double click |
| [AmiPrint](printing/) | Direct printing to a network printer |
| [AmiAgent](amiga/a500-pistorm/AmiAgent/) | Read-only remote look at a real Amiga |
| [Adaptive Desktop](amiga/adaptive-desktop/) | A background that follows the calendar |
| [AmiArt](graphics/amiart/) | Pictures for every Amiga generation |
| [AmiVirusGate scanner](server/amivirusgate/) | Checks Amiga files with two engines |
| [BBS-Kit](amiga/thea1200/bbs-kit/) | Bulletin boards on a THEA1200 |
| [Server kit](server/samba/) | Optional file shares for your Amigas |

Every module works on its own, and no central server is needed. Much was tested in emulation only: use a copy, and keep a backup. Testing is voluntary.

## About

The Love Shack Network is a home network of original retro computers built around a Raspberry Pi 5 retro server:
- Commodore Amiga 500, 600 and 1200 computers, most of them with an accelerator;
- a ZX Spectrum with Spectranext;
- an Atari 800XL with FujiNet;
- a Commodore 64 Ultimate.

It documents working, reproducible ways to give classic machines modern network features: shared file storage, and direct printing to a current network printer.

Every solution here was first built and tested in an emulator. It is called *proven* or *Officially Validated* only after it ran on the real machine.

## Principles

The two lines at the top are the project's guiding principles. In practice they mean:

1. **Preserve the original hardware.** No permanent modifications. Every installer can be undone and leaves the existing configuration untouched.
2. **Standalone first.** Each machine still works fully without a network. Networking is an extension you start by hand.
3. **Local protocols and open standards.**
   - SMB for files.
   - IPP with PWG Raster for printing.
   - Plipbox, PCMCIA Ethernet, Wi-Fi and SLIP for transport.
   - No cloud services.
4. **Reproducible.** Every package comes with:
   - a build script and checksums;
   - a read-only pre-check;
   - an installer that makes a backup first;
   - a remover that restores the previous state.
5. **Honest status.** Each feature is labelled with one of these statuses:

| Status | Meaning |
|---|---|
| ✅ **Proven** | Built, tested in an emulator, and confirmed on real hardware |
| 🧪 **Emulator-tested** | Works in Amiberry; real-hardware test still open |
| 🛠️ **Built** | Package exists; testing incomplete |
| 📋 **Planned** | Design or idea only |

## What works today

| Machine | Network | Files | Printing | Status |
|---|---|---|---|---|
| Amiga 500 rev. 6A with PiStorm ("Power500", Emu68) | Wi-Fi WPA2, AmiTCP 3.0b2 | `Retro:`, [AmigaShare:](docs/AmigaShare.md) | AmiAirPrint → IPP → printer | ✅ on Workbench 3.1. ⚠️ Under CaffeineOS, large SMB reads can be silently corrupted: [Issue 0005](docs/issues/0005-silent-smb-read-corruption-caffeineos.md) |
| Amiga 500 rev. 5 with TerribleFire TF536 | Plipbox, AmiTCP 3.0b2 | `Retro:`, AmigaShare: | – | ✅ Plipbox. 🧪 Wodem package; the serial port of this board must be checked first |
| Amiga 600 with Furia (68020) | 3Com 3C589D PCMCIA, Roadshow | `Retro:`, AmigaShare: | AmiAirPrint, proven in October 2026 with the earlier 68000 + Plipbox; not retested | ✅ network and files |
| Amiga 600 with PiStorm ("Power600") | Wi-Fi, Roadshow | AmigaShare: | – | Working according to the owner; occasional freezes, cause open |
| Amiga 1200 with TF1230 | Plipbox or 3Com 3C589D, AmiTCP 3.0b2 | `Retro:`, AmigaShare: | – | ✅ |
| Amiga 1200 with PiStorm32 ("PowerAmiga") | Wi-Fi, Roadshow | AmigaShare: | – | ✅ |
| ZX Spectrum with Spectranext | Spectranext | TNFS, SFTP | – | ✅ |
| Atari 800XL, FujiNet | Wi-Fi (FujiNet) | FujiNet | FujiNet printer → server watcher → CUPS | ✅ |
| Commodore 64 Ultimate | Ultimate network | FTP | Ultimate printer → server spooler → CUPS | ✅ |
| [THEA1200](docs/hardware/thea1200.md) (Amiga emulation on ARM) | Pandory + USB Ethernet (UE300), `bsdsocket` | AmigaShare:, RetroFiles: (**[SMB 3.1.1](amiga/thea1200/smb2-networking.md)** or legacy smbfs) | – | ✅ network and files, on custom Workbench 3.2.3 RTG/AGA and 3.1 builds (RTG 1280×720, 24-bit). The earlier ESP32 route stopped; see [project status](docs/projects/README.md) |
| Raspberry Pi 5 retro server | LAN | Samba, FTP, TNFS, SFTP | CUPS queue, print watchers | ✅ |

**New:** [LSN AmiDisk](amiga/amidisk/) opens ADF disk images with a double click on an Amiga. CONDITIONAL GO: in use on a THEA1200 and an Amiga 600; the [validation](amiga/amidisk/docs/VALIDATION.md) is not complete.

The full list, with boards, processors, systems and open checks, is in the [machine inventory](docs/hardware/inventory.md). ✅ means confirmed on the real machine on the date given in its page. All Amigas were switched off when this version was prepared, so nothing was re-measured for it.

**What did not work** is described too: see [project status, including failed and stopped projects](docs/projects/README.md).

**AI-assisted diagnostics.** [AmiAgent](amiga/a500-pistorm/AmiAgent/) lets Claude Code look at the real A500 PiStorm through MCP: system information, files, screenshots. The agent is compiled read-only, so it cannot change anything. ✅ on the real A500 for read-only diagnostics; the agent's own write refusal without the filter is 🧪 emulator-tested.

**Local-permission file placement.** [AmiAgent WRITE-SAFE](amiga/a600/AmiAgent-WriteSafe/) is an optional second binary: after someone says yes at the machine, the assistant may place new files in one folder for a limited time. Proven on the real A600; the read-only agent stays the default.

See [`docs/AmigaShare.md`](docs/AmigaShare.md) for the shared read/write volume, [`docs/architecture/`](docs/architecture/) for the network architecture, [`docs/hardware/`](docs/hardware/) for each machine and [`docs/issues/`](docs/issues/) for known technical issues.

## Computerfluid Computing

> ***Born on one platform. Free to compute as another.***

**Computerfluid** *(adjective, computing)*: a state or characteristic of a computer system in which its functional platform identity is not exclusively determined by its original hardware architecture, allowing it to operate as, emulate, or interact with multiple computing platforms.

The Love Shack Network puts this into practice. For example, the Amiga 500 with PiStorm runs AmigaOS on an emulated 68000 CPU, provided by a Raspberry Pi in its CPU socket. The original Amigas also share one file library with modern computers.

*The Love Shack Network: Where All Tastes of Computers Meet.*

Read the full definition, the Dutch definition, the three identities (hardware, software and network), realised and possible examples, and the origin of the term and the project name in [`docs/COMPUTERFLUID.md`](docs/COMPUTERFLUID.md).

## Featured examples

### [Amiga 600: direct IPP printing over a Plipbox, no coprocessor](amiga/a600/)
A stock 68000 Amiga 600 (the machine as it was in October 2026, before its accelerator) prints from any Workbench program straight to the network printer.
- **Proven** on the real machine, on paper.
- The public disk image was **retested in a clean emulator**: its print jobs are byte-identical to those of the tested original.

### [Amiga 500 with PiStorm: Wi-Fi, RetroMount and direct printing](amiga/a500-pistorm/)
- WPA2 Wi-Fi through the Pi's own wireless chip.
- `Retro:` from the server.
- The same printing route as on the A600.

Making this work required two documented fixes: a Wi-Fi driver fix and an OS 3.1 fix for the printer driver.

### [Boing Ball 1.0 for the PowerAmiga](amiga/a1200-pistorm/BoingBall/)
A 1080p version of the classic demo, computed on the Amiga itself: 59.1 fps on the real machine. Source code only; the sound has not been listened to on real hardware.

### [THEA1200: a networked Workbench 3.2.3 in RTG](amiga/thea1200/)
A modern Amiga-1200 recreation, given a real network and a custom Workbench 3.2.3
in RTG (1280×720, 24-bit), launched next to its original game carousel.
- **Proven** on the real machine: network, files, RTG, AmiAgent and IBrowse over HTTPS.
- The route that worked after the ESP32 attempt was stopped: the Pandory layer with a USB Ethernet adapter.
- **[SMB2/3 networking](amiga/thea1200/smb2-networking.md)** (`smb2-handler` +
  `filesysbox`): replaces the ~5-minute `smbfs`/SMB1 mount freeze under Amiberry
  with **SMB 3.1.1** that mounts in seconds without freezing the Workbench.
  Validated on Workbench 3.2.3 RTG, 3.2.3 AGA and 3.1; the `smbfs` route is kept
  as rollback.
- **[Direct IPP printing](amiga/thea1200/airprint.md)** — text *and colour* to
  the network printer on all three systems. Workbench 3.1 uses the reused
  AmiAirPrint driver; Workbench 3.2.3 (AGA and RTG) uses **MintPRINT**'s V44
  driver, because the OS 3.2 `printer.device` needs a V44 PED that the OS-3.1
  AmiAirPrint driver lacks (which caused an "Error 988" blank page for colour).

### [LSN AmiDisk 1.0.3 (pre-release): ADF disk images with a double click](amiga/amidisk/)
Mount, swap, start and boot ADF images from Workbench, Directory Opus 5 or its own window. Kickstart 2.04 and up, any 68000 or better.
- 🧪 **CONDITIONAL GO:** 180 of 180 core tests passed in emulation, on 12 profiles. In use on a real THEA1200 (3.2.3), an Amiga 600 (3.1) and an Amiga 600 with PiStorm (3.2.3). [What is proven per machine](amiga/amidisk/docs/VALIDATION.md).
- **Feature freeze:** fixes and compatibility only. See the [roadmap](amiga/amidisk/ROADMAP.md).
- ⚠️ **Writing to a floppy or Gotek image destroys everything already on it.**
- Includes its own disk driver, [`lsnadf.device`](amiga/lsnadf-device/), as a separate component.

### [THEA1200 BBS-Kit 1.0: Term 4.8 on internet BBSes](amiga/thea1200/bbs-kit/)
Starts the THEA1200's own Workbench 3.1 in Pandory's Amiberry Lite and lets an unmodified Term 4.8 dial BBSes: Term 4.8 → `telser.device` → `bsdsocket.library` → TCP/IP → BBS. Works without the rest of this network.
- **CONDITIONAL GO.** ✅ [Externally validated](amiga/thea1200/bbs-kit/docs/EXTERNAL-VALIDATION.md) by an independent THEA1200 user for ANSI BBS access with Term 4.8, also after many power cycles.
- Own tests: two successful cold starts per profile in Amiberry Lite on a physical THEA1200, without a picture. The visible use of the Viewdata profile is 🧪 emulator-tested only.
- Separate [ANSI](amiga/thea1200/bbs-kit/docs/ANSI.md) and [Viewdata](amiga/thea1200/bbs-kit/docs/VIEWDATA.md) profiles.

### [Dedicated System Storage 1.0](server/lsn-systems/)
One private network volume for each retro computer, in use on the real A600 and A1200.

## Releases

**[LSN Software Ecosystem 1.0 – Community Beta 1](https://github.com/c2s6gdbty2-lang/love-shack-network/releases/tag/community-beta-1)** (pre-release) has the current modules on one page. Earlier and separate files:

| Image | Contents |
|---|---|
| `A600AirPrint-public.adf` | A600AirPrint 1.0. The printer address is a placeholder; rebuild the image with [`amiga/build/build_public.py`](amiga/build/), or set the address after installation. |
| `AirPrintPS-public.adf` | AirPrintPS 1.0, direct route only. Same configuration method. |
| `LSN-AmiDisk-1.0.3.lha`, `LSN-AmiDisk-1.0.3.adf` | LSN AmiDisk 1.0.3, **pre-release**, tested in emulation; in use on a THEA1200 and two Amiga 600s. English and Dutch. |
| `lsnadf.device-1.0.lha` | The AmiDisk disk driver on its own, with its programming documentation. |
| `THEA1200-BBS-Kit-1.0.zip` | THEA1200 BBS-Kit 1.0, **pre-release**, CONDITIONAL GO. Contains the unmodified Aminet archives of telser 1.40 and its free key; the package may not be sold. |

The two printing images contain only this project's files plus the MIT-licensed AmiAirPrint binaries. The AmiDisk files contain only this project's own programs, with the public-domain runtime libnix. The BBS-Kit contains this project's scripts and settings plus the two telser archives. All of them contain **no** Workbench files, ROMs, TCP/IP stack or credentials.

## Repository layout

```
docs/community-beta/ product overview, getting started, compatibility, known issues, testing guide
docs/COMPUTERFLUID.md  the Computerfluid Computing concept
docs/architecture/   network architecture, diagrams, address plan
docs/hardware/       machine inventory and machine pages
docs/projects/       project status, including failed and stopped projects
docs/notes/          technical notes: PFS3, Emu68, Roadshow, disk image checks
docs/issues/         known technical issues (analysis, no unapproved fixes)
amiga/a600/          A600AirPrint package (tested files, network details as tokens) + guide
                     AmiAgent-WriteSafe/ local-permission file placement (optional, separate binary)
amiga/a500-pistorm/  AirPrintPS package + guide (Wi-Fi and RetroMount documented);
                     AmiAgent/ read-only AI diagnostics (amiagent patches, filter, installer, tests)
amiga/a1200-pistorm/ BoingBall source
amiga/a500-tf536/    status only (not in this release)
amiga/thea1200/      THEA1200 install guide (networked Workbench 3.2.3 in RTG);
                     documentation only, nothing copyrighted is distributed
                     bbs-kit/ Term 4.8 on internet BBSes: scripts, settings, tests (pre-release)
                     ube/ Unified Boot Environment: setup tool, boot disk source, tests (beta)
amiga/adaptive-desktop/ calendar background for Workbench: source, installer, package maker (beta)
amiga/amidisk/       LSN AmiDisk: source, manual, test report (pre-release)
amiga/lsnadf-device/ lsnadf.device, the AmiDisk disk driver: source and documentation
amiga/build/         build_public.py and network.example.ini
amiga/common/tools/  icon.py (Amiga icons), asm68k.py (small 68000 assembler),
                     WiFiVraag/Geladen/VrijKB sources + build_tools.py;
                     CDCheck/ read-only checks for install scripts (source)
printing/            print routes; AmiAirPrint patch, licence, provenance
networking/          AmiTCP, Plipbox, Wi-Fi patch + WiFiLink, RetroMount
server/              retro server: Samba layout, PDF repair tool;
                     lsn-systems/ one private volume per machine;
                     samba/ example shares; amivirusgate/ scanner for Amiga files (beta)
graphics/amiart/     AmiArt, picture converter (beta)
tests/               anonymised test reports and screenshots
images/              photos of the real-hardware tests (metadata removed)
tools/               publish-check.py, the pre-publication scanner
```

## Not in this repository

- **Commercial software.** Roadshow and IBrowse are used on some machines but are not distributed. Buy your own licence.
- **AmigaBridge code, patches or images.** Upstream has not published a licence.
- **Kickstart ROMs or Workbench files.** Use your own legally obtained copies.
- **Third-party binaries in git, except the MIT-licensed AmiAirPrint.**
  - AmiTCP, plipbox.device, smbfs, smb2-handler and WirelessManager are GPL; filesysbox.library uses the AROS Public License. Download them; [`THIRD_PARTY.md`](THIRD_PARTY.md) lists sources and the SHA-256 of each tested version.
  - The Wi-Fi driver fix is only referenced (upstream PR #1), because its licence terms are not established.
  - telser is freely distributable shareware. It is not in git; only the BBS-Kit release package contains its original archives.
- **Credentials or private network data.**
  - Scripts use `@@PASSWORD@@`.
  - Addresses in the documentation are examples (`192.168.1.x`).
  - `tools/publish-check.py` scans every commit, including inside ADFs and archives.

## Language

The Amiga scripts and their on-screen texts are **Dutch**. They are the exact files that were tested on real hardware, and they are deliberately not translated. LSN AmiDisk has English and Dutch texts. The Unified Boot Environment and Adaptive Desktop are in English. The documentation is in English and explains every message.

## Licence

| Part | Licence |
|---|---|
| Original code | MIT, see [`LICENSE`](LICENSE) |
| Original documentation and photos | CC BY 4.0, see [`LICENSE-docs`](LICENSE-docs) |
| `images/thea1200/bbs-kit/`: photos by an external user | © Steven McWhan, used with permission; not CC BY |
| [`docs/COMPUTERFLUID.md`](docs/COMPUTERFLUID.md) | MIT, see [`LICENSE`](LICENSE) |
| Third-party components | their own licences, see [`THIRD_PARTY.md`](THIRD_PARTY.md) |

The full overview per component is in [`LICENSING.md`](LICENSING.md).

## Trademarks

- Amiga is a trademark of Amiga Corporation. The bouncing ball is a well-known Amiga symbol; this project claims no rights to it. Atari and Commodore are trademarks of their respective owners.
- **AirPrint is a trademark of Apple Inc.** The package names A600AirPrint and AirPrintPS come from AmiAirPrint, on which they are based. The printing route uses the open IPP/2.0 standard with PWG Raster. It is **not supported or certified by Apple**.
- This project is not affiliated with any of these companies.
