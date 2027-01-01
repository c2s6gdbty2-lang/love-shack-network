# LSN Software Ecosystem 1.0 – Community Beta 1

**Love Shack Network – A unified software and networking ecosystem for classic and modern Amiga systems.**

*One Amiga ecosystem. Multiple generations.*

Free test software. Every module works on its own, and none of them needs a central server. Testing is voluntary, and it is how this software gets better: LSN is developed on a small number of machines, and yours is different.

> **This is a beta.** Much of it was tested in emulation only. Use a copy or a separate stick or card, and keep a backup. Look at the [compatibility list](COMPATIBILITY.md) first.

**[Download the modules](https://github.com/c2s6gdbty2-lang/love-shack-network/releases/tag/community-beta-1)** · [Getting started](GETTING-STARTED.md) · [Known issues](KNOWN-ISSUES.md) · [Testing guide](TESTING-GUIDE.md) · [Report a result](https://github.com/c2s6gdbty2-lang/love-shack-network/issues/new/choose)

## Modules

| Module | What it does | For | Status |
|---|---|---|---|
| [Unified Boot Environment](../../amiga/thea1200/ube/) | Adds start choices to a THEA1200 stick: AGS Online, and your own Workbench 3.1 or 3.2 with network shares | THEA1200 | Emulation Validated |
| [AmiDisk 1.0.3](../../amiga/amidisk/) | Opens ADF disk images with a double click | Amiga, THEA1200 | [Officially Validated on some machines](../../amiga/amidisk/docs/VALIDATION.md) |
| [AmiPrint](../../printing/) | Prints from Workbench straight to a network printer (AmiAirPrint) | A500 PiStorm, A600 | Officially Validated on these two |
| [AmiAgent 1.0.1](../../amiga/a500-pistorm/AmiAgent/) | Lets a computer look at the Amiga, read-only | A500 PiStorm | Officially Validated on this machine |
| [AmiAgent WRITE-SAFE](../../amiga/a600/AmiAgent-WriteSafe/) | The same, and can place new files after a yes at the Amiga | A600 | See its page |
| [Adaptive Desktop](../../amiga/adaptive-desktop/) | A Workbench background that follows the calendar | Workbench 3.1, 3.2, 68020+ | Emulation Validated |
| [AmiArt](../../graphics/amiart/) | Converts pictures for every Amiga generation | Mac, Linux | Emulation Validated; RTG Experimental |
| [AmiVirusGate scanner](../../server/amivirusgate/) | Checks Amiga files with two engines | Linux | Experimental |
| [BBS-Kit 1.0](../../amiga/thea1200/bbs-kit/) | Term and BBS access | THEA1200 with Pandory | Community Validated for ANSI |
| [Server kit](../../server/samba/) | Example for file shares, and a private volume per machine | Linux | Officially Validated on one server |

## Bring your own software

LSN distributes only its own work, and work that may be passed on. You supply your own lawful copies of AGS, Kickstart, Workbench, Pandory, games and commercial programs. Please do not ask for them here.

## Not in this beta

| Component | Reason |
|---|---|
| AmiWordCraft integration | **HOLD.** AmiWordCraft is made by someone else. Version 0.6.12 can lose a document with a name of 30 or more characters on an Amiga disk. We wait for a fix |
| Recovery & Utilities CD-ROM | Contains software that we may not distribute. The boot kit has its own *check*, *repair* and *remove* |
| Pandory | Third party. You install it yourself; see the [boot kit](../../amiga/thea1200/ube/docs/INSTALL.md) |
| AmiVirusGate gate service | Built around one specific server. The scanner is included |
| Web browsers | **HOLD** for IBrowse: a crash at the start was reproduced on our systems |
| THEA500 Mini support | No tested version yet. We collect information, see the [testing guide](TESTING-GUIDE.md) |

Licences: MIT for our software, CC BY 4.0 for our documents, and the original licence for everything else. See [LICENSING.md](../../LICENSING.md).
