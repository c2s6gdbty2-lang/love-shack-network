# LSN AmiDisk 1.0: licence overview

Copyright (c) 2026 Erik Vermeer – Love Shack Network, for the original contributions. Code: MIT. Documentation: CC BY 4.0. Checked 29-12-2026 against the linker maps of the published files.

| Component | Contains | Licence |
|---|---|---|
| `AmiDisk` | own code; C runtime **libnix**, linked statically | MIT; libnix is public domain |
| `Installeer`, `Verwijderen` (same program) | own code; libnix | MIT; public domain |
| `lsnadf.device`, the disk driver | own code only, no library linked | MIT |
| `AmiDisk-Klik` | own code only, no library linked | MIT |
| Icons, screenshot | drawn by this project's own scripts; screenshot of the own program on Workbench | MIT |
| Manuals and reports | own text | CC BY 4.0 |

This software was written with AI assistance (Claude Code) under the direction of Erik Vermeer. The copyright notice covers the human-authored contributions as far as the law protects them; the MIT licence applies to everything the project can license.

`lsnadf.device` is an independent implementation of the documented `trackdisk.device` interface. See its [own page](../../lsnadf-device/). It contains no code from `fmsdisk.device`, DiskMimic, `diskimage.device` or `trackfile.device`.

**Used when already present, not included:** `trackfile.device` and DefIcons (parts of AmigaOS 3.2, Hyperion), Directory Opus 5, WHDLoad.

**Examined, not used, not included:** DiskMimic 1.0 (opens images for writing and never reports write protection), `diskimage.device` 37.7 (needs a 68020; redistribution only as the unchanged package), `fmsdisk.device` (no disk changes), GoADF! (shareware).

**Not included:** AmigaOS files, Kickstart ROMs, disk images of other software.

## Third-party notices

- **libnix**: public domain according to its own README; part of bebbo's amiga-gcc. No notice is required.
- No other third-party code is contained in the published binaries. `libamiga.a` and `libgcc.a` were offered to the linker, but nothing from them was used.
- Amiga, AmigaOS and Workbench are trademarks of their owners. This project is not affiliated with them.
