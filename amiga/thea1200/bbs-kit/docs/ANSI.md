# ANSI profile (`term-ansi.prefs`)

For normal Telnet BBSes. **Validation: connection proven in Amiberry Lite on a physical THEA1200, without a picture. Picture and keyboard confirmed by an [independent THEA1200 user](EXTERNAL-VALIDATION.md).**

| Setting | Value |
|---|---|
| Device | `telser.device`, unit 0 |
| Parameters | 19200, 8N1, RTS/CTS (DSR). The speed has no effect on a network connection |
| Local echo | **off**. The tested BBS echoes what you type |
| Emulation | ANSI/VT220, 8 colours, PAL Hires |
| Telnet | handled by telser: default entry `~` in `telser.hosts` |
| Per session | *Settings > Terminal...*, tick **BBS-ANSI compliant**, *Use*. This selects the IBM PC font and 80 × 25. Without it, BBS graphics are garbled |

Dial with `ATDThost,port`, for example `ATDTbbs.silfenpath.com,23`. Hang up with *Phone > Hang up*.

## Validation

| Test | Emulation, with picture | Amiberry Lite on THEA1200, no picture |
|---|---|---|
| Dial by name, port 23 | ✅ | ✅ two cold starts |
| Bot check passed, ANSI detected, login prompt | ✅ | ✅ two cold starts |
| Typed text echoed exactly once | ✅ | ✅ two cold starts |
| BBS-ANSI compliant repairs the graphics | ✅ | not tested |
| Hang up | ✅ connection closed | ✅ command accepted |
| *Settings > Save settings* keeps the choice | not tested | not tested |
| Login or registration, file transfer | not tested | not tested |
