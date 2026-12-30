THEA1200 BBS-Kit 1.0
Your own Workbench 3.1 in Pandory's Amiberry Lite, with network, term 4.8 and BBS access.

WHY YOU SAW "Not a DOS disk in unit 0"
  Your disk is fine. Amiberry Lite starts as an Amiga 500 with Kickstart 1.3 unless you
  load a configuration, and Kickstart 1.3 cannot read these hard disks. This kit contains
  a configuration with the right machine (A1200, Kickstart 3.1).

YOU NEED
  - Pandory1200 v1.0, with a working network connection
  - term 4.8 (you may already have it)

INSTALL (on your PC or Mac)
  1. Safety first: copy thea1200_system.vhd and thea1200_work.vhd from the USB stick to your PC.
  2. Copy the folders "BBS-Kit" and "Pandory" from this package to the root of the USB stick.
     If asked, choose MERGE. Do not replace the existing Pandory folder.
     (The ".Apps" folder inside "Pandory" is hidden on a Mac: press Cmd+Shift+. to see it.)
  3. Download xemviewdata.lha from https://aminet.net/package/comm/misc/xemviewdata
     and put it, unopened, in BBS-Kit/Archives.
  4. Only if you do not have term 4.8 yet: download Term.lha from
     https://aminet.net/package/comm/term/Term and put it in BBS-Kit/Archives too.

START (on THEA1200)
  1. Start "Start Amiberry Lite (Amiga)".
  2. Open "Configurations", select "Workbench-BBS", click Load, then Start.
     (F10 opens the Amiberry menu.)
  3. Workbench appears. Open the "BBSKit" disk and double-click "Call-GlassTTY".
     The first start unpacks some files. This can take a few minutes; do not switch off.
     If it asks "Where is term 4.8?", select the drawer that holds the term program.
  4. You should see "Welcome to Telstar". Type _ (underscore) to continue.
     On this service the _ key is "send". Example: *290_ goes to page 290.

OTHER BBSes
  Double-click "Start-Term" and type:   ATDThostname,port     e.g. ATDTbbs.example.com,23
  To hang up, use Hang up in term's menu, or quit term.

GOOD TO KNOW
  - glasstty.com:6502 is a viewdata (teletext style) service, not an ANSI BBS.
    That is why xemviewdata is needed.
  - The picture looks simpler than your normal Workbench: Amiberry Lite has no room for
    the RTG graphics card, so the normal Amiga (AGA) screen is used.
  - Your System disk is not changed by this kit. xemviewdata itself creates one empty
    file, Work:view.out. You can delete it.
  - Your normal Workbench from the THEA1200 menu keeps working as before.

REMOVE
  Delete the folder "BBS-Kit" and the file
  Pandory/.Apps/Amiberry/conf/Workbench-BBS.uae from the USB stick. That is all.

CREDITS
  telser.device (c) 1994-1996 Sam Yee: original, unmodified archive. Its key file was
  released free for everyone by the author in 2000. term (c) Olaf Barthel. xemviewdata (c)
  1999 Richard Smith, shareware: please respect its terms. No ROMs or Workbench files included.
