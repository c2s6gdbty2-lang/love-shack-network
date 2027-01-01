# Install, repair and remove

## What you need

- A THEA1200 and a USB stick that already works in it.
- For AGS Online: **your own copy of AGS** on that stick. Tested with AGS 3.1, A1200 edition.
- For your own Workbench: **your own hard disk image** (`.hdf`) with Workbench 3.1 or 3.2, and for 3.2 also your own Kickstart 3.2 file for the A1200.
- A way to switch on networking on the THEA1200. We use Pandory with a USB Ethernet adapter.
- For the shares: a file server with SMB2 or SMB3. Optional.
- A computer with Python 3.9 or newer. macOS and Linux often have it; for Windows, get it from python.org.
- 20 MB of free space on the stick, plus the size of your Workbench image.

**Work on a copy.** Copy your stick to a second one, or make a backup first.

## Prepare the server

Make a separate account with access to **one** share only. The password is stored as readable text on the stick, so never use your normal password. Use only letters, digits and `. _ + -` in the password, and no spaces in the share name.

## Install

1. Download the kit and compare its SHA-256 with the one on the release page.
   macOS: `shasum -a 256 FILE`. Linux: `sha256sum FILE`. Windows: `certutil -hashfile FILE SHA256`.
2. Unpack it. Put these two free archives in the same folder:
   - `smb2fs.m68k-amigaos.lha` from Aminet, `disk/misc`
   - `filesysbox.m68k-amigaos.lha` from github.com/salass00/filesysbox, release V54.10

   The tool accepts only the tested versions.
3. Open a terminal in the kit folder and start the tool:

   | System | Command |
   |---|---|
   | macOS, Linux | `python3 lsn_ube.py` |
   | Windows | `py lsn_ube.py` |

4. Choose **1, check**. Solve any PROBLEM first.
5. Choose **2** for AGS Online, or **3** for your own Workbench, and answer the questions. Type YES to start writing.
6. Eject the stick safely.

The tool adds the folder `LSN-Online`, and `Programs/AGS Online` or `Programs/LSN Workbench`. It does not change your AGS folder, and it copies your Workbench image: the original stays as it is.

Choose the AGA screen for Workbench 3.2 unless your image has Picasso96 with the `uaegfx` driver.

## Use AGS Online

1. Switch on networking on the THEA1200. With Pandory: *Activate Pandory Services*, after every cold start.
2. Open *Programs > AGS Online* and press **Home** on *AGS Online*. Do not press **Menu**: that button rewrites the configuration file.
3. Play as usual.
4. To use your shares: press **Esc** in the AGS launcher. The Workbench screen appears. Open the disk **LSNAGS** and double click **Connect**.
5. Double click **Disconnect** before you start the launcher again.

Your original AGS is still there and stays offline.

## Use your own Workbench

Switch on networking, open *Programs > LSN Workbench*, and press **Home** on your choice. To use your shares, open the disk **LSNAGS** and double click **Connect**. Shut down through the THEA1200 menu, so that everything is written to the stick.

## Repair

Does AGS Online no longer start, for example after the Menu button? Put the stick in your computer and choose **4, repair**. Your settings stay as they are. To change a setting, remove and install again.

If your original AGS configuration was changed as well, restore that one from your own AGS copy first.

## Remove

Choose **5, remove**. All files that the tool made are deleted, including your settings and password. **Your own Workbench images and Kickstart stay** in `Programs/LSN Workbench`, because you may have saved work on them. Delete them yourself when you no longer need them.

## Going back

Nothing of LSN starts by itself. If something gives trouble, use the normal menu choices or your backup.
