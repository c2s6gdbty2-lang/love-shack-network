# THEA1200: direct IPP printing (AmiAirPrint + MintPRINT)

> Status: **validated on the real machine, 28-12-2026.** Text **and colour**
> printing work on all three THEA1200 systems — Workbench 3.1, 3.2.3 AGA and
> 3.2.3 RTG — straight to the network printer over IPP. Two complementary,
> reused drivers cover the two printer-system generations. This page sits next to
> the [THEA1200 guide](README.md) and the [SMB2/3 networking page](smb2-networking.md).

Any program → `PRT:` → `printer.device` → an IPP printer driver → an IPP/2.0
`Print-Job` sent directly to the printer (`image/pwg-raster`, JPEG, etc.). The Pi
is not involved; the TCP side is Amiberry's `bsdsocket_emu`.

Tested printer: Brother MFC-L8390CDW (IPP/2.0, PWG Raster 600 dpi,
`sgray_8`/`srgb_8`, also JPEG and URF). **This is not Apple AirPrint and is not
certified by Apple.**

## Two drivers, by printer-system generation

The AmigaOS `printer.device` changed its printer-driver ABI at **V44** (OS 3.2):
the `PrinterExtendedData` (PED) gained extended fields, flagged by a **PED
version of 44**. A pre-V44 driver (PED version 43) still prints **text** under OS
3.2, but its **graphic dump path is rejected** — this is exactly the "Error 988 /
blank page" seen when colour-printing with the OS-3.1 driver on Workbench 3.2.3
(see [the detail below](#why-two-drivers-the-os-32-ped-change)).

So the THEA1200 uses the driver that matches each system — **reusing existing,
validated software, with no new driver development**:

| THEA1200 system | `printer.device` | Driver | Text | Colour |
|---|---|---|---|---|
| Workbench 3.1 | 39.6 | **AmiAirPrint** 1.2-ps1 (PED 43) | ✅ | ✅ |
| Workbench 3.2.3 AGA | 47.3 | **MintPRINT** V44 (PED 44) | ✅ | ✅ |
| Workbench 3.2.3 RTG | 47.3 | **MintPRINT** V44 (PED 44) | ✅ | ✅ |

All three also have SMB2/3 networking (see the [networking page](smb2-networking.md)).

## Workbench 3.1 — AmiAirPrint (reuse of the A500/A600 driver)

`THEA1200AirPrint` reuses the **byte-identical** AmiAirPrint 1.2-ps1 binaries from
the [A600AirPrint](../a600/A600AirPrint/) / [AirPrintPS](../a500-pistorm/AirPrintPS/)
packages (same `airprint.device`, `AirPrint` driver, prefs and probe — verified
by SHA-256). Only the installer is THEA-specific (allows `printer.device` v39 and
v47, no Plipbox/AmiTCP, OS-aware prefs, no startup processes). It installs
`DEVS:airprint.device`, `DEVS:Printers/AirPrint`, `SYS:Prefs/AmiAirPrint`,
`ENVARC:AirPrint.prefs` and a `SYS:THEA1200AirPrint` tools drawer, backing up to
`SYS:AmiAirPrint-Backup`.

- Delivered on `AmigaShare:Install/THEA1200AirPrint`.
- Diagnosis: **ControleerPrinter** (IPP query, prints nothing).
- Rollback: **Verwijderen** (restores the backup and removes the files).

On Workbench 3.1 AmiAirPrint prints text **and colour** (confirmed, like the
A500/A600). It is kept **only** for the 3.1 system; it is *not* used on 3.2.3.

## Workbench 3.2.3 — MintPRINT (V44)

[MintPRINT](https://github.com/boingball/MintPRINT) (MIT, © Darren Banfi) is an
IPP/AirPrint `DEVS:Printers/` driver that **ships separate OS 3.1 and OS 3.2
(V44) builds** and auto-installs the matching one. Its V44 driver declares the
**PED version 44** extended layout, so OS 3.2's `printer.device` drives its
graphic dump correctly — text, greyscale and colour all render. It converts to
PWG Raster / Apple Raster / JPEG / PDF / PostScript and submits the IPP
`Print-Job` directly over `bsdsocket` (so it runs under `bsdsocket_emu`). It uses
an **async spooler**, so the Workbench stays responsive while a page renders.

- Delivered on `AmigaShare:Install/MintPRINT` (the unmodified Aminet 1.4.2
  package plus a ready `Unit0` for the Brother). Documented and distributed per
  its MIT licence; see [`THIRD_PARTY.md`](../../THIRD_PARTY.md).
- **Install:** run `MintPrintSettings` (it detects OS 3.2 → installs the V44
  driver to `DEVS:Printers/MintPRINT`), enter the printer IPv4 + `/ipp/print`,
  **Query Printer**, **Save**, then in **Prefs/Printer** choose **MintPRINT**,
  port **Serial**, **Save**, and **reboot** (a resident driver segment is not
  replaced until then).
- **Diagnosis:** **Query Printer** reads the printer's IPP capabilities and even
  the toner levels — no paper used.
- **Rollback:** in **Prefs/Printer** select a different driver and **Save**;
  MintPRINT only adds `DEVS:Printers/MintPRINT` and `ENVARC:MintPRINT/`, which can
  be deleted. The AmiAirPrint installs are untouched.

Validated 28-12-2026 on **both** Workbench 3.2.3 AGA and RTG: the MintPRINT
**colour test page** prints (full CMY/RGB + greyscale bars, 600 dpi, A4) with
**no Error 988**.

## Why two drivers: the OS 3.2 PED change

The AmiAirPrint driver presents a classic `PrinterExtendedData` of **PED version
43** (`printertag.s`: `dc.w 43`), the OS 3.1-era layout. MintPRINT's V44 driver
presents **PED version 44** (`printertag.s`: `.word 44`, commented *"Version must
stay 44 — it is printer.device's own ABI marker for the V44 extended PED tags"*),
and keeps a separate pre-V44 build for OS 3.1.

Under OS 3.2's `printer.device` 47.3, the version-43 driver's **graphic** dump is
not driven correctly — a colour `PRINT` fails with an **"Error 988"** requester
and a blank page, on AGA *and* RTG (so it is not an RTG/Picasso96 issue). Testing
proved the text path is unaffected and that Workbench 3.1 (printer.device 39.6)
prints colour fine with the same driver. **"Error 988" is not one of the
AmiAirPrint driver's own return codes** (it returns only small `PDERR_*` values
0–8), which placed the fault in `printer.device`'s handling of the pre-V44 PED
rather than inside the driver — matching the PED-version difference exactly.

This was resolved by **reusing MintPRINT's existing V44 driver**, not by new
driver development. The existing OS 3.1 AmiAirPrint installations (A500, A600 and
THEA1200 Workbench 3.1) are preserved unchanged.
