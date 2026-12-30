# LSN AmiDisk: roadmap

## Feature freeze since 30-12-2026

AmiDisk does what it was made for. Until further notice only these changes are accepted:

- fixes for faults;
- changes needed to work on a system AmiDisk already claims to support;
- tests and documentation.

Existing functions stay as they are. Stability comes before expansion. New functions are built because users need them, not only because they are possible.

## Now: validation on classic Amigas

The present version stays a **pre-release** until the classic Amigas have been tested. The plan and the results are in [docs/VALIDATION.md](docs/VALIDATION.md).

## Known faults

| Fault | Where | Status |
|---|---|---|
| The double click on an ADF does not work if the system has its own `deficons.prefs` without an entry for `.adf`. The installer leaves that file alone, but still reports that the double click works | CaffeineOS (found in emulation, 30-12-2026); possibly other customised AmigaOS 3.2 systems | open; allowed under the freeze as a compatibility fix. Until then, open the ADF from the AmiDisk window |

## Deferred: Direct Game Boot

**Status: DEFERRED – COMMUNITY DEMAND DRIVEN.** No work is being done on this. It starts only when users ask for it and the project owner approves it.

What it could be:

- start bootable game ADFs directly from AmiDisk, Workbench or Directory Opus;
- separate gaming profiles, with the right processor speed, chipset and sound;
- games on several disks, with disk swapping;
- ADF files straight from a network share, where that is technically possible;
- separate solutions for the THEA1200 and for classic Amigas, because the hardware differs.

Would you use this? [Open an issue](https://github.com/c2s6gdbty2-lang/love-shack-network/issues) and say which machine and which kind of games.

What exists today does not change: booting AmigaDOS disks from a RAM disk, and writing an ADF to a floppy or Gotek image in `DF0:`.
