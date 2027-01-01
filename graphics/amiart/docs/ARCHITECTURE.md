# AmiArt 1.0 - architecture

    file -> load (by content) -> RGB + pixel aspect -> layout (enlarge, fit, fill) -> engine (encode, record) -> files
                                                          |                              |
                                                       restore                 palette, ilbm, sheet

| Module | Task | Depends on |
|---|---|---|
| `ilbm` | read ILBM and PBM, write ILBM | numpy |
| `load` | recognise and decode, pixel aspect | ilbm, Pillow |
| `restore` | dither smoothing, steered enlargement, feedback, edges | numpy |
| `layout` | fit without distortion, fill, provenance per pixel | restore |
| `palette` | palettes, dithering, EHB, HAM | numpy, Pillow |
| `profiles` | screens, machines, memory estimate | - |
| `sheet` | comparison sheet, provenance overlay | Pillow |
| `engine` | one picture to many profiles, metadata, checksums | all above |
| `theme` | optional: LSN Adaptive Desktop package | - |
| `cli` | commands | engine, theme |

Rules: no network, no writing outside the output directory, no overwriting, no randomness that changes between runs, no generative AI.

## Provenance
| Class | Meaning |
|---|---|
| 2 | original pixel: same value, or repeated in whole blocks; also areas marked `keep` |
| 1 | interpolated: calculated from original pixels at that place |
| 0 | reconstructed or added: fills, borders, continued lines |

For palette profiles the class describes where the picture content comes from. Reducing colours changes values in all classes; `psnr_to_target` in the metadata shows how much.

## What runs where
Estimates follow from the work per pixel; only the items marked measured were timed.

| Function | 68000, 7 MHz | 68020-68060 | PiStorm, THEA1200 | Mac or Pi |
|---|---|---|---|---|
| Show a result (datatypes) | yes, small pictures | yes | yes | - |
| `AmiArtInfo` | yes | yes | yes | - |
| Choose a theme, check its CRC | - | yes (measured: about 0.3 s in emulation) | yes | - |
| Lossless true colour of 320x200 | possible, minutes | possible, seconds to a minute | possible, seconds | measured: under 0.1 s |
| Palette and dithering at 640x512 | no: hours | slow: many minutes | possible | measured: seconds |
| Restore to 1280x720 | no | no: memory and time | technically possible, not worth it | measured: about 3 s on a Mac |
| HAM8 encoding | no | no | possible | measured: seconds |

Conclusion: heavy work belongs on the Mac or the server. On the Amiga itself only showing, choosing, checking and information make sense. A later native converter could start with lossless true colour and simple palettes for 68020 and up.
