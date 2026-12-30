# LSN AmiDisk 1.0.3: compatibility

**Status: CONDITIONAL GO. This page gives the results in emulation. They do not prove that AmiDisk works on the real machine. What is proven there is in [VALIDATION.md](VALIDATION.md).**

Each profile ran the same 15 core tests. 12 profiles × 15 tests = **180 of 180 passed**, with exactly the AmiDisk and driver files in this pre-release.

## Machines of the Love Shack Network

| Machine | Emulated as | Core tests | Verdict |
|---|---|---|---|
| Amiga 500 TF536 | 68030, Kickstart 47.115. **The real machine has a 3.1 ROM** | 15/15 | CONDITIONAL GO |
| Amiga 500 PiStorm ("Power500"), Workbench 3.1 | 68040, Kickstart 40.63. **The real machine has 45.66** | 15/15 | CONDITIONAL GO |
| Amiga 500 Rev. 3 | 68000, 1 MB, Kickstart 40.63 (assumed) | 15/15 | **HOLD**: its processor, memory and Kickstart are not recorded. Kickstart 1.3 is not supported |
| Amiga 600 Furia | 68020, 5.5 MB fast, Kickstart 40.63 | 15/15 | in use on the real machine; validation not complete |
| Amiga 600 PiStorm ("Power600") | 68030, Kickstart 47.115. **The real machine reports a 68040** | 15/15 | in use on the real machine; validation not complete |
| Amiga 1200 TF1230 | 68030, AGA, Kickstart 47.115 | 15/15 | CONDITIONAL GO |
| Amiga 1200 PiStorm32 ("PowerAmiga"), CaffeineOS | 68030, AGA, Kickstart 47.115. **The real machine has 45.57** | 15/15 | CONDITIONAL GO. The double click did not work with 1.0.1; since 1.0.3 the ADF is recognised, in emulation |
| THEA1200, Workbench 3.1 | 68020, Kickstart 40.63 | 15/15 | CONDITIONAL GO |
| THEA1200, Workbench 3.2.3 AGA | 68020, Kickstart 47.115 | 15/15 | CONDITIONAL GO |
| THEA1200, Workbench 3.2.3 RTG | 68020, Kickstart 47.115, tested on a PAL screen | 15/15 | in use on the real machine; validation not complete. Booting through its floppy drive does not work |

There are exactly two Amiga 600s: the Furia and the Power600.

## Reference profiles, not machines

| Profile | Purpose | Core tests |
|---|---|---|
| 68000, 1 MB, Kickstart 3.1 | shows that a plain 68000 is enough | 15/15 |
| 68000, 1 MB, Kickstart 2.05 | shows the lower Kickstart limit that was tested | 15/15 |

A PiStorm (Emu68) cannot be emulated; those profiles only approximate its processor, Kickstart and system software.

## What works for which disk

| Disk | Mount | Boot from RAM disk | Boot from DF0: |
|---|---|---|---|
| AmigaDOS disk | yes | yes | yes |
| Game or demo with its own loader | no | usually not | yes |

- **DF0: on a real Amiga means a real floppy or a Gotek image, and everything on it is destroyed.**
- Under UAE/Amiberry the emulator puts the set in DF0: to DF3: and nothing is overwritten. It needs a writable folder shared with the emulator. The tested THEA1200 setup has none that AmiDisk can find, so this route does not work there.
- Copy-protected originals cannot be stored in the ADF format at all.

## Driver used

| System | Driver |
|---|---|
| AmigaOS 3.2 with `DEVS:trackfile.device` | that one |
| Everything else from Kickstart 2.04 | the included `lsnadf.device` |
