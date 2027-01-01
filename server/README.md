# Retro server

Hardware, services and a diagram: [`docs/hardware/retroserver.md`](../docs/hardware/retroserver.md).

## Print watchers ([`retro-print/`](retro-print/))

Each 8-bit machine gets a small shell script, run by a systemd timer. Each script:
- **polls** the device;
- **downloads** the print-out;
- **deduplicates** it, and prints it through the local CUPS queue;
- **archives** the result.

When a device is switched off, only the state change is logged.

| Script | Device | Interval | Dedup / safety |
|---|---|---|---|
| `fujinet/fujinet-print-watch.sh` | FujiNet, `GET http://<fujinet>/print` | 45 s | SHA-1 of the PDF (FujiNet keeps returning the last print-out) |
| `c64ultimate/c64ultimate-print-spooler.sh` | Ultimate, FTP `USB1/` | 30 s | prints only after two identical downloads, then deletes the remote file; ignores files older than a set time |
| `meatloaf/meatloaf-print-watch.sh` + `repair_meatloaf_pdf.py` | Meatloaf, HTTP from the SD card | 60 s | rebuilds a valid PDF from the text lines |

**Only the PDF repair tool is published here.** The watcher scripts were withdrawn on 30-12-2026, because it is not recorded who ported them to the server. They keep running on the server. What is known: [`retro-print/PROVENANCE.md`](retro-print/PROVENANCE.md).

## Kits

- [`samba/`](samba/): example shares with SMB2 and SMB3, for new users.
- [`amivirusgate/`](amivirusgate/): a scanner for Amiga files.
- [`lsn-systems/`](lsn-systems/): one private volume per machine.

## Samba layout

| Share | Path | Access |
|---|---|---|
| `AmigaLibrary` | `retro-files/Amiga/amiga` | the Amiga account, **read-only**; this is `Retro:` |
| `RetroFiles` | `retro-files` | owner, read/write |
| `PrintServer` | `printserver` | owner, read/write (spool drop for the planned fallback) |

Use the SMB1/NT1 dialect for smbfs 2.22 (`PROTOCOL=nt1`), and limit that to the LAN.
