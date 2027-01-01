# Licences – UBE kit 1.0 beta 1

## In the package

| Component | Origin | Licence |
|---|---|---|
| `lsn_ube.py`, `src/` scripts, `src/portcheck.c`, `build.py` in the repository | LSN | MIT |
| `AGS Online.hdf`: the scripts, `PortCheck`, icons, `LICENSE` | LSN, built from `src/` | MIT |
| inside `PortCheck`: libnix start-up code | amiga-gcc (bebbo) | public domain |
| inside `PortCheck`: libgcc routines, if used | GCC 6.5.0b | GPL-3.0 with the GCC Runtime Library Exception |
| Documents | LSN | CC BY 4.0 |

The boot disk `AGS Online.hdf` holds no Commodore, Hyperion or AGS file. Its start script uses the commands on your own AGS disk.

## Not in the package, you download it

| Component | Version | Licence |
|---|---|---|
| `smb2-handler`, with libsmb2 | 53.10 | GPL-2.0-or-later, LGPL-2.1 |
| `filesysbox.library`, `FbxDismount` | 54.10 | AROS Public License 1.1 |

The setup tool also copies your own Workbench image and Kickstart, only to your own stick.

The setup tool copies three unchanged files from these archives to your own stick.

## Never distributed by LSN

| Component | Reason |
|---|---|
| AGS and its contents | Belongs to others; no permission |
| Kickstart, Workbench | Proprietary |
| Pandory | Third party; no permission |
| IBrowse, Roadshow, games | Commercial or protected |
| Protected artwork | No permission |

AGS, THEA1200, Pandory, Amiga and Workbench are names of their owners. LSN is not connected with them.
