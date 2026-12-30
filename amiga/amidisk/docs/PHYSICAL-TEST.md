# LSN AmiDisk 1.0.3: quick test on real hardware

The complete protocol and the results per machine are in [VALIDATION.md](VALIDATION.md).

About ten minutes per machine. Passed on the THEA1200 with Workbench 3.2.3 RTG (1.0.1): F1 to F7, F8 (RAM disk) and F9. Stop at the first failure. **Do not use disks or Gotek images you want to keep: F8 erases them.**

| Step | Do | Good if |
|---|---|---|
| F1 | Start `Installeer` | it ends with DONE |
| F2 | Restart the Amiga | it starts as before |
| F3 | Double-click an ADF on Workbench (AmigaOS 3.2: Window, Show, All Files) | AmiDisk opens and `DA0:` shows the disk name |
| F4 | Copy a file to the mounted disk | the Amiga says it is write protected |
| F5 | Mount disk 1 of a set and click Next | the disk changes, and the list shows the files of the new disk (empty if it has no AmigaDOS files) |
| F6 | Click Eject | the drive is empty |
| F7 | Directory Opus 5: restart it and double-click an ADF | AmiDisk opens |
| F8 | Optional. Boot: RAM disk, or an **empty** floppy or **blank** Gotek image | the disk starts |
| F9 | Menu AmiDisk, Diagnostics | the machine and driver are right |
| F10 | Network volume: unplug the cable while a disk is mounted, then plug it in again | Workbench keeps working |
| F11 | Start `Verwijderen` and restart | everything is as before |
