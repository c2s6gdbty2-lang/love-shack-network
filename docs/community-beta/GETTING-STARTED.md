# Getting started

## 1. Make a copy

Use a second USB stick, card or disk image. Check that your backup starts before you begin.

## 2. Choose a module

| You have | Start with |
|---|---|
| A THEA1200 with AGS | [Unified Boot Environment](../../amiga/thea1200/ube/docs/INSTALL.md), choice *AGS Online* |
| A THEA1200 and your own Workbench disk image | The same kit, choice *your own Workbench* |
| A classic Amiga with Workbench 3.1 or newer | [AmiDisk](../../amiga/amidisk/) |
| An Amiga 500 with PiStorm, or an Amiga 600, and a network printer | [AmiPrint](../../printing/) |
| Workbench 3.1 or 3.2 on a 68020 or faster | [Adaptive Desktop](../../amiga/adaptive-desktop/) |
| A Mac or Linux computer | [AmiArt](../../graphics/amiart/) |
| A Linux computer and many old Amiga files | [AmiVirusGate scanner](../../server/amivirusgate/) |

You do not need a server. If you want network shares, use a NAS you already have, or the [server kit](../../server/samba/).

## 3. Download and check

Download the file from the [release page](https://github.com/c2s6gdbty2-lang/love-shack-network/releases/tag/community-beta-1) and compare its SHA-256 with `SHA256SUMS.txt`:

| System | Command |
|---|---|
| macOS | `shasum -a 256 FILE` |
| Linux | `sha256sum FILE` |
| Windows | `certutil -hashfile FILE SHA256` |

## 4. Install

Follow the page of the module. It also tells you how to remove it.

Kits with network access ask for your own server name, user name and password. Make a separate account with access to one share: the password is stored as readable text on your stick or disk. Nothing is sent to us.

## 5. Tell us

Use the [testing guide](TESTING-GUIDE.md) and the issue forms. Something does not work? Check the [known issues](KNOWN-ISSUES.md) first.
