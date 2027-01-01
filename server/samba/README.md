# LSN server: file shares for your Amigas

Optional. All LSN software also works without a server. You can use a NAS, a Raspberry Pi or a PC. These steps are for Debian, Ubuntu or Raspberry Pi OS.

> **Status:** the example passes `testparm`. Shares with this layout are in use on one Raspberry Pi 5 with Samba 4.22 (SMB 3.1.1). Other systems are untested.

1. Back up your settings: `sudo cp /etc/samba/smb.conf /etc/samba/smb.conf.backup`
2. Make an account that can do nothing else, with a password of its own. Then run:
   ```sh
   sudo apt install samba
   sudo useradd --system --no-create-home --shell /usr/sbin/nologin amiga
   sudo smbpasswd -a amiga
   ```
   The LSN kits store this password as readable text on your stick. Use only letters, digits and `. _ + -`.
3. Make the folders:
   ```sh
   sudo install -d -o amiga -g amiga -m 2770 /srv/amiga/AmigaShare
   sudo install -d -o amiga -g amiga -m 2750 /srv/amiga/AmigaLibrary
   ```
4. Copy `lsn-shares.conf` to `/etc/samba`, change the marked lines, and add `include = /etc/samba/lsn-shares.conf` at the end of `smb.conf`.
5. Check with `testparm -s`. Only without errors: `sudo systemctl reload smbd`.

**Safety.** Samba uses SMB2 and SMB3 by default; leave SMB1 off. Never open port 445 to the internet.

**Undo.** Restore `smb.conf.backup` and reload Samba. Your files stay.

One private volume per machine: see [Dedicated System Storage](../lsn-systems/).
