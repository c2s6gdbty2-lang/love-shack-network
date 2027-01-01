# Community Beta Testing Guide

Thank you for helping. Testing is voluntary. **A FAIL is as useful as a PASS.**

## Rules for everyone

1. Use a **separate stick, card or disk image**. Never test on your only copy.
2. Check that your backup starts.
3. Test one module at a time.
4. Stop when something looks wrong. Write down what you saw.
5. Do not share copyrighted files, passwords or addresses.

## What we need most

| If you have | Test |
|---|---|
| THEA1200 | [Boot kit test](../../amiga/thea1200/ube/docs/TESTING-GUIDE.md), 30 minutes |
| A USB stick of 128 GB, or another brand | The same test, plus five cold starts in a row |
| Another USB network or Wi-Fi adapter | The network steps. Report the chip, for example RTL8153 |
| Windows | The setup tool: check, install, remove. AmiArt: convert one picture |
| A NAS or Windows server | Connect, copy a file there and back |
| A classic Amiga | AmiDisk, see below |
| A graphics card, PiStorm or RTG screen | AmiArt: show an `rtg-` picture. Adaptive Desktop: install, look, remove |
| No server | Everything, and tell us what did not work without one |
| Little computer experience | Follow only the guide. Report every step that was unclear |

## THEA500 Mini

There is no tested kit for it yet. **Do not install the THEA1200 boot kit.** Please send a compatibility report with your firmware version, your Pandory version, and the folder names on a working stick. No files.

## Classic Amigas

Use a copy of your hard disk or card.

| # | AmiDisk | Expected |
|---|---|---|
| 1 | Install from the ADF or LhA | No error |
| 2 | Double click an ADF | The disk appears |
| 3 | Next and previous disk | The list changes |
| 4 | Eject | The disk disappears |
| 5 | Restart | Everything as before |
| 6 | Remove | Your system is as before |

| # | Adaptive Desktop, 68020 or faster | Expected |
|---|---|---|
| 1 | Install from the ADF | "Installed", a coloured background |
| 2 | Restart | The background is there |
| 3 | Open `SYS:Prefs/LSNTheme`, choose another theme | It changes |
| 4 | Work normally for an hour | No new problems, enough memory |
| 5 | Remove, restart | Your own background is back |

Report the chipset (OCS, ECS or AGA), CPU or accelerator, memory, Kickstart, Workbench and screen mode.

## Send your result

Use the [issue forms](https://github.com/c2s6gdbty2-lang/love-shack-network/issues/new/choose): *Test result*, *Compatibility report* or *Bug report*. Mark every test PASS, FAIL or NOT TESTED.

**Pictures and logs.** Cover addresses, names, serial numbers, Wi-Fi names and faces with a solid block. Blurring is not enough. We publish your material only with your permission.

## What happens with it

We review every report. Only then does it enter the [compatibility list](COMPATIBILITY.md), as *Community Validated* or as a known issue. Your name is not used unless you ask for it.
