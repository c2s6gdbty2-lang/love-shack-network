# THEA1200 BBS-Kit 1.0

**Release status: CONDITIONAL GO. [Externally validated](docs/EXTERNAL-VALIDATION.md) for ANSI BBS access; other functions are still pending.**

Runs the THEA1200's own Workbench 3.1 in Pandory's Amiberry Lite and lets an unmodified **Term 4.8** call internet BBSes through a virtual modem. It needs no server and no other part of the Love Shack Network.

| Part | Status |
|---|---|
| Boot, network, dialling and hanging up in Amiberry Lite 5.9.6 on a physical THEA1200 | ✅ measured **without a picture**, on copies of the disks, including two successful cold starts per profile |
| Picture, mouse and icons | 🧪 emulator-tested (Amiberry 8.3) |
| ANSI BBS access with Term 4.8 by an independent THEA1200 user, with picture and keyboard | ✅ [confirmed](docs/EXTERNAL-VALIDATION.md), 30-12-2026, also after many power cycles |
| Visible run on the project's own THEA1200, and the kit's Viewdata profile at an external user | **Pending** |

See the [test report](docs/TEST-REPORT.md) for what was and was not tested.

## Architecture

```mermaid
flowchart LR
  T["Term 4.8<br/>(unmodified)"] --> S["telser.device<br/>virtual Hayes modem"]
  S --> B["bsdsocket.library<br/>(Amiberry Lite)"]
  B --> N["TCP/IP<br/>(Pandory, Linux)"]
  N --> H["BBS"]
```

- **Term 4.8** sees a normal modem and dials with `ATDThost,port`.
- **telser.device** turns that into a TCP connection. It handles Telnet, or passes raw TCP for services that are not Telnet.
- **bsdsocket.library** comes from Amiberry Lite. There is no Amiga TCP/IP stack.

`serial.device` cannot do this. Amiberry Lite's own TCP serial option only listens for incoming connections (read from its source code).

## What happens to your disks

- `BBSKit:` is a folder on the USB stick, mounted as an extra disk. All assigns are temporary.
- With `Workbench-BBS.uae` it boots first, hides the RTG monitor driver for that session, and then runs your own unmodified `Startup-Sequence`. Amiberry Lite has no room for the RTG board on the THEA1200.
- One exception: the optional `xemviewdata.library` creates an empty file `Work:view.out`.

To remove the kit, delete `BBS-Kit` and `Pandory/.Apps/Amiberry/conf/Workbench-BBS.uae`.

## Two profiles

| | [ANSI](docs/ANSI.md) | [Viewdata](docs/VIEWDATA.md) |
|---|---|---|
| Start with | `Start-Term` | `Call-GlassTTY` |
| Settings file | `term-ansi.prefs` | `term-viewdata.prefs` |
| Protocol | Telnet | raw TCP |
| Tested with | `bbs.silfenpath.com`, port 23 | `glasstty.com`, port 6502 |
| Extra download | none | `xemviewdata.lha` |

## Known problems and their solution

**"Not a DOS disk in unit 0".** Amiberry Lite starts as an Amiga 500 with Kickstart 1.3, which cannot read these disks. Load a configuration with Kickstart 3.1. The disks need no conversion.

**No text appears when typing: the RTS/CTS question.** With `serial.device`, 9600 baud and handshaking *None*, Term asks at startup whether to enable RTS/CTS. While that window is open, the status line says "Ready", but nothing is shown or sent.

- Answer **No**: typing and local echo work again.
- **Yes** leads to a second blocking window, "No DSR signal detected!".
- **The kit avoids the question.** Its settings use RTS/CTS (DSR) with `telser.device`, and no such window appeared in the tests. Start Term with the kit's icons, not with its own icon.

This is a proven cause of the symptom, not necessarily the only one.

**Term freezes right after connecting.** Sound is off. Term waits for its connect beep, which Amiberry Lite never finishes with `sound_output=none`. Set sound to *Enabled*.

## Files

| Path | Contents |
|---|---|
| [`GUIDE-SilfenPath.txt`](GUIDE-SilfenPath.txt) | step-by-step guide for an ANSI BBS |
| [`kit/`](kit/) | the package, without the two telser archives |
| [`examples/`](examples/) | `Workbench-Minimal.uae`: only Workbench, without the kit |
| [`docs/`](docs/) | profiles, test report, external validation, licences |
| [`build.py`](build.py) | rebuilds the package and checks every file against `SHA256SUMS.txt` |

Own code: [MIT](../../../LICENSE). Documentation: [CC BY 4.0](../../../LICENSE-docs). Third-party parts: [licence overview](docs/LICENCES.md).
