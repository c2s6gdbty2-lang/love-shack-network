# LSN Unified Boot Environment 1.0 – beta 1

*One Amiga ecosystem. Multiple generations.*

Free test software for the THEA1200. It adds start choices to a USB stick, made from **your own copies**:

- **AGS Online**: your normal AGS with access to your own file server;
- **your own Workbench** 3.1 or 3.2 disk image, with the same network access.

> **Status: Emulation Validated.** This kit has not been tested on a real THEA1200 by LSN. Use a separate stick and keep a backup. Part of the [LSN Community Beta](https://github.com/c2s6gdbty2-lang/love-shack-network/tree/main/docs/community-beta).

## What it does

- Starts your own, unchanged AGS with networking switched on.
- Copies your own Workbench disk image to the stick and makes a configuration for it.
- Connects one or two SMB2/SMB3 shares when you ask for it, from a NAS, a Raspberry Pi or a PC.
- Checks a stick, repairs its own start files, and removes itself.

No server is required. Without one, everything starts as usual.

## What is not in the package

AGS, Kickstart, Workbench, games, Pandory, IBrowse and the SMB2 driver. You supply your own lawful copies; the two free driver archives you download yourself. See the [licence overview](docs/LICENCES.md).

## Getting started

1. Make a backup, or better: use a second stick.
2. Read [Install](docs/INSTALL.md). You need about 15 minutes.
3. Try it with the [testing guide](docs/TESTING-GUIDE.md) and send us the result, also when it fails.

## Documents

| | |
|---|---|
| [Install, repair, remove](docs/INSTALL.md) | Step by step for macOS, Linux and Windows |
| [FAQ](docs/FAQ.md) | For beginners and advanced users |
| [Known issues](docs/KNOWN-ISSUES.md) | With workarounds |
| [Compatibility](docs/COMPATIBILITY.md) | What was tested, where and how |
| [Testing guide](docs/TESTING-GUIDE.md) | For beta testers |
| [Licences](docs/LICENCES.md) | Every component |

## Other LSN software

These have their own releases and are not part of this package: [AmiDisk](https://github.com/c2s6gdbty2-lang/love-shack-network/tree/main/amiga/amidisk), [AmiAgent](https://github.com/c2s6gdbty2-lang/love-shack-network/tree/main/amiga/a500-pistorm/AmiAgent), the [BBS-Kit](https://github.com/c2s6gdbty2-lang/love-shack-network/tree/main/amiga/thea1200/bbs-kit) and [network printing](https://github.com/c2s6gdbty2-lang/love-shack-network/blob/main/amiga/thea1200/airprint.md).

## Build it yourself

In the repository: `python3 -I build.py OUT_DIR` with m68k-amigaos-gcc 6.5.0b and amitools. The same sources give the same zip, byte for byte. `tests/test_tool.py` tests the tool on a copy of a stick.

Not affiliated with the makers of the THEA1200, AGS or Pandory. Names belong to their owners. MIT licence, no warranty.
