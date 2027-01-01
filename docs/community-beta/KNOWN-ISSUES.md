# Known issues – Community Beta 1

| Module | Issue | What to do |
|---|---|---|
| All | Much was tested in emulation only | Work on a copy. See [compatibility](COMPATIBILITY.md) |
| Boot kit | **A system window behind the AGS launcher freezes the screen.** Seen in emulation, also without LSN software or a network | The kit never connects by itself in AGS. Connect from the Workbench screen; disconnect before you return to the launcher |
| Boot kit | **After a server restart a window "smb2-handler" waits for you** | Click OK, once per share. The driver then connects again by itself |
| Boot kit | The Menu button on the THEA1200 rewrites configuration files | Start with Home. Use *repair* |
| Boot kit | The RTG choice may open on an AGA screen. Seen once on a THEA1200 with a private build, without Pandory; cause unknown | Switch networking on first, or use the AGA choice |
| Boot kit | Programs that keep waiting on the network, such as AmiAgent, made WHDLoad games hang | Do not start them in AGS Online |
| Boot kit, AmiAgent | Passwords and tokens are stored as readable text on your own disk | Use a separate account with limited access |
| AmiDisk | Booting a disk image from the disk drive was not possible on the THEA1200 | Use the THEA1200 menu for games |
| AmiPrint | The installers are in Dutch | See the [guide](../../printing/) |
| AmiAgent | The installer is in Dutch | See [its guide](../../amiga/a500-pistorm/AmiAgent/) |
| Adaptive Desktop | Needs a 68020. The package must fit your Workbench version | The installer chooses |
| AmiVirusGate | You must build the engines yourself, with Go 1.26 | See its page |
| Web browsers | IBrowse crashed at the start on our systems, and can hang inside AGS | Not included, and not supported in this beta |

The boot kit has [more technical detail](../../amiga/thea1200/ube/docs/KNOWN-ISSUES.md).
