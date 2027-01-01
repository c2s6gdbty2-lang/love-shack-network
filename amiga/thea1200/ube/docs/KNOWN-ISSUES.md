# Known issues – 1.0 beta 1

| # | Issue | What to do |
|---|---|---|
| 1 | **Not tested on a real THEA1200.** All results come from emulation on a Raspberry Pi | Use a separate stick |
| 2 | **A system window behind the AGS launcher freezes the screen.** Seen in emulation with any system window, also without LSN software or a network | The kit therefore never connects by itself. Connect from the Workbench screen, and use Disconnect before you return to the launcher. If it happens: switch off and on |
| 3 | **After a server restart a window "smb2-handler" can appear.** The driver waits for your click | Click OK, once per share. The driver connects again by itself |
| 4 | The Menu button on the THEA1200 rewrites configuration files | Start with Home. Repair with the tool |
| 5 | The web browser inside AGS can hang with this kind of networking | Do not use it in AGS Online |
| 6 | Programs that keep waiting on the network, such as AmiAgent, made WHDLoad games hang | Do not start them in AGS Online. On your own Workbench this is no problem |
| 7 | Networking must be switched on again after every cold start | Use Pandory's *Activate Pandory Services* |
| 8 | The password is stored as readable text on the stick | Use a separate account with access to one share |
| 9 | The setup tool was not tested on Windows | Please report your result |
| 10 | The RTG choice can open on an AGA screen. Seen once on a THEA1200 with an earlier private build, without Pandory. Cause unknown | Switch networking on first, or use the AGA choice |
| 11 | A disk image with the same volume name and creation date as another one is the same disk for AmigaOS | Do not start with two copies of one image at once |

## Cause of issue 3

In `smb2-handler` 53.10 for AmigaOS 3, the function `handle_connection_fault()` calls `request_error()`, and that opens a window with `EasyRequestArgs()`. The driver does nothing else until you click OK. There is no option to switch the window off; `RECONNECTREQ` only adds a second question. In the AmigaOS 4 version the window does not block and closes after 30 seconds. We use the driver unchanged.

Pulling the power or the stick while the Amiga is writing can damage a disk image, as with every THEA1200 stick.
