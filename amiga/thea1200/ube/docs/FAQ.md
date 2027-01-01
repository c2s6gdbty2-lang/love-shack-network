# FAQ

## Beginners

**Is this a complete Amiga stick?**
No. You need your own stick, with your own AGS or Workbench. This kit adds start choices with networking.

**Can you send me AGS, Kickstart or Workbench?**
No. They belong to others. Please do not ask for them or share them in our issues.

**Does it cost anything?**
No. It is free, and taking part in the beta is voluntary.

**Do I need a server?**
No. Without a server AGS Online works like normal AGS. LSN runs no server and the kit sends nothing to us.

**Can it damage my AGS?**
The tool does not write in the AGS folder, and only copies your Workbench image. AGS itself saves settings and games there, as always. Still keep a backup.

**Is this a virus scanner?**
No. To check files, use the separate [AmiVirusGate scanner](https://github.com/c2s6gdbty2-lang/love-shack-network/tree/main/server/amivirusgate) on a Linux computer.

**It does not start. What now?**
Use the normal Amiga Game Selector. Then try *repair*, or *remove*. Please send a report.

## Advanced

**Which network hardware works?**
Whatever your firmware or Pandory supports. Amiberry passes the host network to AmigaOS through `bsdsocket.library`.

**Why not connect automatically?**
A wrong password or a stopped server opens a system window. Behind the AGS launcher that froze the screen in our tests.

**Which SMB versions?**
SMB2 and SMB3. SMB 3.1.1 was used with Samba. SMB1 is not needed; leave it switched off.

**Can I use other share names?**
Yes, if the name has no spaces and is not already the name of an AGS disk.

**Is Pandory safe on my network?**
Pandory is not ours. Some versions can open a telnet shell without a password when you start its network services. Use it only on a home network you trust, and never forward ports to it.

**Does it work on a THEA500 Mini, a real Amiga or a PiStorm?**
Not this kit: the paths and the configuration are for the THEA1200. For real Amigas see the other LSN packages.

**Why Python and not an app?**
You can read everything it does, and it needs no installation or administrator rights.
