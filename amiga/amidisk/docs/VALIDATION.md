# LSN AmiDisk 1.0.3: validation on real Amigas

Situation on 30-12-2026. **An emulator result is not proof for a real machine.** This page keeps the two apart.

| Mark | Meaning |
|---|---|
| ✅ | shown on the real machine |
| ❌ | failed on the real machine |
| 🧪 | passed in emulation only |
| ⚠️ | a known fault or doubt, see the note |
| – | not tested |
| n/a | does not apply |

## Results per machine

| Group | THEA1200 3.2.3 RTG | A600 Furia 3.1 | Power600 3.2.3 | A1200 TF1230 3.2 | A500 TF536 3.2 | Power500 3.1 | PowerAmiga 3.2.3 | PowerAmiga CaffeineOS |
|---|---|---|---|---|---|---|---|---|
| Install | ✅ | ✅ | ✅ | – | – | – | – | 🧪 |
| Mount from local storage | 🧪 | 🧪 | 🧪 | 🧪 | 🧪 | 🧪 | – | 🧪 |
| Mount from a network share | ✅ SMB2 | ✅ smbfs | ✅ smbfs | – | – | – | – | – 2 |
| Look inside, search | ✅ | ✅ | ✅ | – | – | – | – | – |
| Several disks at once | ✅ 3 | ✅ 2 | 🧪 2 | 🧪 2 | 🧪 2 | 🧪 2 | – | 🧪 2 |
| Next and Previous | ✅ | ✅ | ✅ 1.0.3 | 🧪 | 🧪 | 🧪 | – | 🧪 |
| Eject | ✅ | ✅ | ✅ | 🧪 | 🧪 | 🧪 | – | 🧪 |
| Write protection | ✅ | ✅ | 🧪 | 🧪 | 🧪 | 🧪 | – | 🧪 |
| Double click, Workbench | ✅ | ✅ | ✅ | – | – | – | – | 🧪 1 |
| Double click, Directory Opus 5 | ✅ | – | – | – | – | – | – | – |
| Boot an AmigaDOS disk from RAM | ✅ | – | – | – | – | – | – | – |
| Write to a floppy or Gotek | n/a | – | – | – | – | – | – | – |
| Network lost and restored | – | – | – | – | – | – | – | – |
| Reinstall | ✅ | – | ✅ | – | – | – | – | – |
| Uninstall, system as before | 🧪 | – | 🧪 | – | – | – | – | 🧪 |

1. Emulation showed that DefIcons recognises an ADF; the mouse was not used. On CaffeineOS this needs 1.0.3: with 1.0.1 the double click does not work there.
2. Large network reads can be silently damaged on the Power500 under CaffeineOS ([Issue 0005](../../../docs/issues/0005-silent-smb-read-corruption-caffeineos.md)). Whether the PowerAmiga has this too is not known. Under CaffeineOS, test with local files first.

**Versions used:** THEA1200 and A600 Furia 1.0.1; Power600 1.0.1, 1.0.2 and 1.0.3, each installed over the previous one. Up to 1.0.2 the list was wrong after *Next* and *Previous*.

The A600 Furia and Power600 results come from the owner's photos and statements of 30-12-2026; the [test report](TEST-REPORT.md) says which is which. The Furia reports 68020, Kickstart 40.63, Workbench 40.42 and `lsnadf.device`. The Power600 reports 68040 (Emu68), Kickstart 47.115, Workbench 47.5 and `trackfile.device`. Steps that were not reported are left open.

**Not on the list:** the A500 Chicken Lips and the A500 Plus. Their processor, memory and Kickstart are not recorded. The THEA1200's Workbench 3.1 and 3.2.3 AGA have been tested in emulation only.

### Where the emulation did not match the machine

The core tests in [COMPATIBILITY.md](COMPATIBILITY.md) used a Kickstart that differs from the real one on three machines. For these, the physical test counts extra:

| Machine | Emulated with | Recorded on the machine |
|---|---|---|
| A500 TF536 | Kickstart 47.115 | 3.1 ROM with AmigaOS 3.2 on disk |
| Power500 | Kickstart 40.63 | Kickstart 45.66 with Workbench 3.1 modules |
| PowerAmiga, CaffeineOS | Kickstart 47.115 | Kickstart 45.57 |

The PowerAmiga's AmigaOS 3.2.3 side has not been emulated as a profile of its own.

## Test protocol

About 25 minutes per machine. Work from top to bottom, **stop at the first failure** and note what is on the screen. Use only disks you may lose.

You need: an ADF of an AmigaDOS disk, a set of at least two ADFs, and both on local storage and on the network share.

### A. Before you start

| Step | Do | Good if |
|---|---|---|
| V01 | Note processor, memory, Kickstart, Workbench, file system, network software | the list is complete |
| V02 | Back up `SYS:WBStartup`, `ENVARC:Sys` and, if present, `ENVARC:deficons.prefs` | the copies are on another volume |
| V03 | Note `Avail` | – |

### B. Install

| Step | Do | Good if |
|---|---|---|
| V04 | Start `Installeer` | it ends with DONE |
| V05 | Restart | Workbench starts as before |
| V06 | AmiDisk menu, Diagnostics | processor, Kickstart and shares are right |
| V07 | Start `Installeer` again | DONE, and AmiDisk still works |

### C. Mount

| Step | Do | Good if |
|---|---|---|
| V08 | Mount an ADF from **local** storage | the disk appears on Workbench |
| V09 | Mount an ADF from the **network share** | same |
| V10 | Look inside and open a file; start a small program from the disk | it works |
| V11 | Click Info on an AmigaDOS disk and on a disk with its own loader | the advice is right |
| V12 | Mount four disks at once | all four are usable |
| V13 | In a set, click Next and Previous | the right disk appears, and the list shows its files |
| V14 | Eject one disk | the others stay |

### D. Protection

| Step | Do | Good if |
|---|---|---|
| V15 | Copy a file to a mounted disk | it is refused |
| V16 | Mount with a working copy and save a file on it | the file is still there after ejecting and mounting the copy again |
| V17 | Compare the checksum of the original ADF with the one from before the test | equal |

### E. Workbench and Directory Opus

| Step | Do | Good if |
|---|---|---|
| V18 | Double-click an ADF on Workbench (AmigaOS 3.2: Window, Show, All Files) | AmiDisk opens the disk |
| V19 | Look at other files without an icon | a text file does not look like a program |
| V20 | Double-click an ADF in Directory Opus 5, if installed | AmiDisk opens the disk |
| V21 | Restart and repeat V18 | same |

### F. Boot an AmigaDOS disk

Only disks that start through AmigaDOS. Games with their own loader are outside this test.

| Step | Do | Good if |
|---|---|---|
| V22 | Boot, RAM disk | the disk starts |
| V23 | Switch the machine off and on | the normal Workbench is back |
| V24 | Optional. Boot, Floppy, with an **empty** floppy or **blank** Gotek image. Everything on it is erased | the disk is written and starts |

### G. Stability

| Step | Do | Good if |
|---|---|---|
| V25 | Unplug the network while a disk is mounted; plug it in after a minute | Workbench keeps working |
| V26 | Mount and eject twenty times, then compare with V03 | no steady loss of memory |

### H. Remove and restore

| Step | Do | Good if |
|---|---|---|
| V27 | Start `Verwijderen` and restart | AmiDisk is gone; the files from V02 are as before |
| V28 | Install again | everything works again |
| V29 | Only if V27 failed: put the copies from V02 back | the system is as before |

## When is a machine validated?

- **Validated:** V01 to V23, V25, V27 and V28 pass on the real machine. V20 is skipped without Directory Opus.
- **Operational, partly validated:** the daily functions work, but steps are still open. This is the present state of the THEA1200, the A600 Furia and the Power600.

## When is this version ready for a stable release?

1. At least one classic Amiga with Workbench 3.1 and one with AmigaOS 3.2 are validated.
2. At least one of them uses a PiStorm, or PiStorm is named as untested.
3. No open fault can damage data.
4. The fix for CaffeineOS is shown on the real machine, or named as tested in emulation only.
5. The project owner approves it.
