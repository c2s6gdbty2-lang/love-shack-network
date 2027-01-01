# LSN AmiArt 1.0 beta 1 – user guide

## Install

You need Python 3.10 or newer. In the AmiArt folder:

    python3 -m venv venv
    venv/bin/pip install -r requirements.txt
    venv/bin/python -m amiart --version

On Windows use `venv\Scripts\python`. Windows was not tested yet.

## Convert one picture

    python -m amiart convert PICTURE OUTDIR -m a1200 --fill extend

`-m` chooses a machine, `-p` a single profile. `python -m amiart profiles` lists them all, with their memory use. OUTDIR must be empty: AmiArt never overwrites a file.

| File in OUTDIR | Content |
|---|---|
| `...-truecolour.png`, `...-truecolour-24.iff` | exactly the pixels of the original |
| `...-PROFILE.iff` | the picture for that Amiga |
| `...-PROFILE-provenance.png` | map of origins: 0 added, 1 calculated, 2 original pixel |
| `...-comparison.png` | comparison sheet |
| `metadata.json`, `SHA256SUMS` | details and checksums |

## Convert a folder

    python -m amiart batch INDIR OUTDIR -p aga-laced -p rtg-1280x720

Subfolders are included. Files that are not pictures are skipped; damaged pictures are refused with a reason.

## Options

| Option | Meaning |
|---|---|
| `--method restore` | smooth enlargement along lines (default) |
| `--method pixel` | keep whole pixels, whole factors only |
| `--method smooth` | plain smooth enlargement, fast |
| `--fill black` | black borders (default) |
| `--fill extend` | continue the lines and let them fade to dark |
| `--fill blur` | a blurred copy as background |
| `--fill crop` | fill the screen, edges are cut off |
| `--scale 4` | an extra enlarged PNG |
| `--colours`, `--dither` | number of colours; dither from 0 to 1 |
| `--crop y0,y1,x0,x1` | cut out a part first |
| `--area fine:y0,y1,x0,x1` | area with small detail: smooth less |
| `--area keep:y0,y1,x0,x1` | for example a signature: only enlarge |

`extend` works well with lines and plain areas at the edge. For photos use `blur` or `black`. Always look at the comparison sheet.

## On the Amiga

Copy only the `.iff` files. Open them with MultiView, or choose them in Prefs/WBPattern. HAM pictures are for viewing, not for a Workbench background. For a background that follows the calendar, see [LSN Adaptive Desktop](https://github.com/c2s6gdbty2-lang/love-shack-network/tree/main/amiga/adaptive-desktop).

## Problems

| Message | Solution |
|---|---|
| `not a recognised image` | not a supported picture format |
| `recognised but not supported` | known, but for example an animation |
| `damaged file` | the file is incomplete; find a better copy |
| `output directory is not empty` | choose a new folder |
