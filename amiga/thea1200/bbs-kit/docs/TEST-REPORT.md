# Test report: THEA1200 BBS-Kit 1.0

Tested 29 and 30-12-2026. **CONDITIONAL GO.** The report below describes the project's own tests; see the update at the end for the external validation.

## Levels

| Level | Setup |
|---|---|
| **Emulation** | Amiberry 8.3.0 on a Linux ARM computer, with picture, mouse and keyboard |
| **Physical THEA1200** | Pandory's own Amiberry Lite 5.9.6 program on the console, firmware 1.0.0. **Headless:** no picture, no audible sound, keys sent by software. Everything ran from RAM with copies of the disks |

The physical tests used extra test scripts to press keys and record results, and translated file paths. They prove the program, network and disk behaviour, not the visible use.

## Results

| Test | Emulation | Physical THEA1200 |
|---|---|---|
| "Not a DOS disk in unit 0" with Kickstart 1.3, solved with 3.1 | ✅ reproduced and solved | ✅ failing session in the program's own log; solved headless |
| Workbench 3.1 with System: and Work: | ✅ | ✅ |
| `bsdsocket.library` 4.1, name lookup, outgoing TCP | ✅ | ✅ |
| Term 4.8 on `telser.device`: dial | ✅ | ✅ |
| **Viewdata**, `glasstty.com:6502` | ✅ | ✅ **two successful cold starts** |
| **ANSI**, `bbs.silfenpath.com:23` | ✅ | ✅ **two successful cold starts** |
| First start: unpack the archives | ✅ | ✅ 46 seconds from RAM; expect longer from a USB stick |
| Term found in another drawer, path with a space | ✅ | not tested |
| System disk image byte-identical afterwards | ✅ | ✅ |
| Work disk image byte-identical afterwards | only without `xemviewdata` | only without `xemviewdata` |
| Remove the kit | file comparison only | not tested |

## RTS/CTS question

Settings: `serial.device`, unit 0, 9600 baud, 8N1, handshaking None, local echo on.

| State | Text shown | Characters sent |
|---|---|---|
| Question open (physical) | none | 0 |
| Answered **No** (physical, two configurations; emulation) | yes | yes |
| Answered **Yes** (emulation) | none; "No DSR signal detected!" opens | 0 |

## Rejected during testing

- **RTG board in Amiberry Lite:** crashes on the THEA1200. Only 16 MB of address space is reserved there.
- **`sound_output=none`:** Term waits forever for `audio.device` after connecting.
- **Term on the RTG screen:** black picture in the first 8-colour tests; the settings also had an empty palette. The kit uses a native PAL screen with its own palette.

## Open

- Visible run on the THEA1200: picture, sound, keyboard, mouse and the Amiberry Lite menus, from the USB stick with the final paths.
- Independent validation by an external THEA1200 user: open when this report was written; see the update.
- Firmware other than 1.0.0. Wi-Fi: only wired Ethernet was used.
- Login, registration and file transfers. The tests stopped at the login prompt or used public guest pages.
- In emulation, Term could not open its screen with a Quickstart A1200 configuration. The same setup worked in Amiberry Lite. Cause unknown.

## Update 30-12-2026: external validation

An independent THEA1200 user confirmed ANSI BBS access with Term 4.8 through the BBS-Kit, with picture and keyboard, also after many power cycles. See [the external validation](EXTERNAL-VALIDATION.md) for the exact scope. The kit's Viewdata profile and the other open points above remain open.
