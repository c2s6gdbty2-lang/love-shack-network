# Viewdata profile (`term-viewdata.prefs`)

For Prestel-style viewdata services: 40 columns, block graphics, raw TCP. **Validation: connection and page data proven in Amiberry Lite on a physical THEA1200, without a picture. Picture and menus proven in emulation only. Independent validation of this profile is pending.**

| Setting | Value |
|---|---|
| Device | `telser.device`, unit 0 |
| Emulation | external: `xemviewdata.library` 1.1, 8 colours, PAL Hires, title bar off |
| Telnet | **ignored**: bit 10 in `telser.hosts`, so the service receives plain raw TCP |
| Host entry | `glasstty` → `glasstty.com`, port 6502 |

`xemviewdata` is shareware and **not included**. Download [`xemviewdata.lha`](https://aminet.net/package/comm/misc/xemviewdata) and put it, unopened, in `BBS-Kit/Archives`. The kit unpacks it at the first start.

`Call-GlassTTY` starts Term and dials. The `_` key is "send": `_` continues, `*290_` goes to page 290.

## Validation

| Test | Emulation, with picture | Amiberry Lite on THEA1200, no picture |
|---|---|---|
| First start: unpack, start, dial | ✅ | ✅ |
| Opening page received | ✅ shown in colour | ✅ all 553 bytes, two cold starts |
| Main menu reached with the keyboard | ✅ | not tested |
| Hang up and dial again (`ATDThost,port`) | not tested | ✅ |

## Known limits

- The line "PRESS _ TO CONTINUE" on the opening page is not visible. Type `_` anyway.
- The library creates an empty file `Work:view.out`.
