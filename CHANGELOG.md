# Changelog

## Dual-layer diagnostics for the THEA1200 (01-01-2027)

### Added
- [Dual-layer diagnostics](docs/architecture/dual-layer-diagnostics.md): Linux over SSH and AmigaOS over AmiAgent, compared with each other. A permanent part of how LSN machines with a host system are examined.
- [`lsn-duallayer`](server/dual-layer/): read-only check of both layers in one run. It refuses to log in when the SSH host key differs from the record, and reports an open Telnet shell.
- [Hardware compatibility matrix](docs/hardware/compatibility-matrix.md), starting with USB network adapters for the THEA1200. An ULTRICS BT+AX900 (AICSemi AIC8800) connects over Wi-Fi with the Pandory v1.1 drivers and two extra steps; tested in memory only, not as an installation.

## LSN Software Ecosystem 1.0 – Community Beta 1 (01-01-2027)

Pre-release. All modules on one [product page](docs/community-beta/README.md).

- **New:** [Unified Boot Environment](amiga/thea1200/ube/) for the THEA1200: AGS Online and your own Workbench, with check, repair and remove.
- **New:** [Adaptive Desktop](amiga/adaptive-desktop/), [AmiArt](graphics/amiart/), the [AmiVirusGate scanner](server/amivirusgate/) and a [server kit](server/samba/).
- **Included, unchanged:** AmiPrint 1.0, AmiAgent 1.0.1 and WRITE-SAFE 1.0, BBS-Kit 1.0. AmiDisk 1.0.3 keeps its own release.
- **New:** [compatibility list](docs/community-beta/COMPATIBILITY.md), [known issues](docs/community-beta/KNOWN-ISSUES.md), [testing guide](docs/community-beta/TESTING-GUIDE.md), issue forms and a [security policy](SECURITY.md).
- **Not included:** the AmiWordCraft integration (on hold because of a data-loss fault in that program), the Recovery CD-ROM and web browsers.

## LSN AmiDisk 1.0.3, pre-release – CONDITIONAL GO (30-12-2026)

- **Fixed:** after *Next* or *Previous* the list still showed the files of the previous disk. Display only.
- **Fixed:** the double click on systems whose own `deficons.prefs` has no `.adf` entry, such as CaffeineOS. Shown in emulation only.
- **Fixed:** an ADF on a volume that is not mounted gave an unclear message; installing twice left an icon behind after uninstalling.
- **First PiStorm:** in use on an Amiga 600 with Emu68 and AmigaOS 3.2.3. More steps are recorded for the Amiga 600 Furia. See the [validation page](amiga/amidisk/docs/VALIDATION.md).
- 1.0.2 was not published separately; its changes are in 1.0.3. The driver did not change. The feature freeze stays in force.

## THEA1200 BBS-Kit 1.0: external user validation (30-12-2026)

Documentation only; the package and the release files are unchanged. Status stays
CONDITIONAL GO.

### Added
- [External user validation](amiga/thea1200/bbs-kit/docs/EXTERNAL-VALIDATION.md):
  Steven McWhan, an independent THEA1200 user, confirmed ANSI BBS access with
  Term 4.8 through the BBS-Kit, also after many power cycles. His own GPTerm setup
  on Telstar is shown too; it is not part of the kit.
- Three photos, used with permission, cropped and without private data or metadata.

### Still pending
- External validation of the kit's Viewdata profile, a clean installation, and
  removal of the kit.

## LSN AmiDisk: feature freeze (30-12-2026)

Documentation only; the release files did not change.
- Added a [roadmap](amiga/amidisk/ROADMAP.md): feature freeze, known faults, and Direct Game Boot as a deferred idea.
- Added a [validation protocol](amiga/amidisk/docs/VALIDATION.md) that separates results on real machines from results in emulation.
- First use on a classic Amiga: the Amiga 600 Furia with Workbench 3.1.
- **Corrected:** three emulation profiles used another Kickstart than the real machine. The compatibility page now says so.
- **Known fault:** on CaffeineOS the double click on an ADF does not work.

## LSN AmiDisk 1.0.1, pre-release – CONDITIONAL GO

- **Fixed:** on AmigaOS 3.2 systems without their own `deficons.prefs`, the installer wrote one with a wrong structure. A double click on an ADF then showed *Execute a file*. Installing 1.0.1 over 1.0 repairs it. Only the installer changed.
- **Validated on real hardware for the first time:** THEA1200, Workbench 3.2.3 RTG, 30-12-2026. Booting through the THEA1200's floppy drive does not work there; see the [test report](amiga/amidisk/docs/TEST-REPORT.md).

## Licence and provenance update (30-12-2026)

### Added
- `LICENSING.md`, `NOTICE`, `THIRD_PARTY_LICENSES.md`, `AUTHORS.md`, and `REUSE.toml` with an SPDX licence identifier for every file. No existing licence changed.
- AmiAgent v1.0.1: the install disk now carries every required notice. The programs are byte-identical to v1.0.

### Removed
- The print-watcher scripts and systemd units in `server/retro-print/`. Who made the port of 03-10-2026 is not recorded. They stay out until that is known; see [`PROVENANCE.md`](server/retro-print/PROVENANCE.md). Earlier releases still contain them.

### Corrected
- `filesysbox.library` uses the AROS Public License 1.1, not BSD-2-Clause. It was never distributed here.
- The Wi-Fi driver fix (WiFiPi.device PR #1) was merged upstream on 26-12-2026.
- Machine inventory: the "stock" Amiga 600 in older pages is the Furia before its accelerator. There is no third Amiga 600.
- Licence links in the AmiAgent WRITE-SAFE readme now also work outside the repository.

## THEA1200 BBS-Kit 1.0, pre-release (30-12-2026) – CONDITIONAL GO

**Independent validation pending.** Proven in Amiberry Lite on a physical
THEA1200 without a picture, with two successful cold starts per profile. The
visible use is tested in emulation only.

### Added
- `amiga/thea1200/bbs-kit/`: runs the THEA1200's own Workbench 3.1 in Pandory's
  Amiberry Lite and connects an unmodified Term 4.8 to internet BBSes:
  Term 4.8 → `telser.device` → `bsdsocket.library` → TCP/IP → BBS.
- Separate ANSI (Telnet) and Viewdata (raw TCP) profiles, each with its own
  validation status.
- Guide, configuration examples, test report, licence overview and a build script
  that checks every file.
- Solutions for "Not a DOS disk in unit 0", for Term's blocking RTS/CTS question,
  and for the freeze after connecting when sound is off.
- `THIRD_PARTY.md`: telser 1.40 and its free key, Term 4.8 and xemviewdata 1.1.

### Notes
- The release package contains the unmodified Aminet archives of telser and its
  free key, and may therefore not be sold. No ROMs, Workbench files, Term or
  xemviewdata are included.

## LSN AmiDisk 1.0, pre-release (29-12-2026) – CONDITIONAL GO

**Tested in emulation only: 180 of 180 core tests passed, on 12 profiles.
Validation on physical hardware still has to take place.** The stable release
follows after that.

### Added
- `amiga/amidisk/`: LSN AmiDisk 1.0. Opens ADF disk images with a double click
  from Workbench 3.1 and 3.2.3, Directory Opus 5 or its own window. Mounts up to
  four disks, swaps the disks of a set, starts programs and boots disks.
- `amiga/lsnadf-device/`: `lsnadf.device` 1.0, the disk driver, as a separate
  component with its own version and technical documentation.
- Installer and uninstaller, English and Dutch texts, manual, test report and
  licence overview.

### Changed
- Machine inventory: there are exactly two Amiga 600s, the Furia and the
  Power600. There is no separate standard Amiga 600.

### Warning
- Writing an ADF to a floppy disk or Gotek image **destroys everything already
  on it**.

## v1.4 (28-12-2026) – THEA1200 direct IPP printing

Text **and colour** printing straight to the network printer on all three
THEA1200 systems (Workbench 3.1, 3.2.3 AGA, 3.2.3 RTG), validated on the real
machine.

### Added
- THEA1200 printing page (`amiga/thea1200/airprint.md`): the two-driver setup and
  why it is needed. Workbench 3.1 reuses the byte-identical **AmiAirPrint**
  1.2-ps1 driver (A500/A600); Workbench 3.2.3 uses **MintPRINT**'s **V44** driver.
- Documents the OS 3.2 `printer.device` **PED version** change (43 → 44): a
  pre-V44 driver prints text but its graphic dump is rejected under OS 3.2
  (the "Error 988" blank-page colour failure, reproduced on AGA *and* RTG, so not
  an RTG issue; working on Workbench 3.1 with the same driver). Resolved by
  **reusing MintPRINT's existing V44 driver — no new driver development.**
- `THIRD_PARTY.md`: MintPRINT 1.4.2 (driver 41.23, MIT © Darren Banfi), with
  source (GitHub + Aminet) and tested SHA-256 values for both bundled drivers.
- A THEA-specific AmiAirPrint installer (`THEA1200AirPrint`) that allows
  `printer.device` v39 and v47, drops the Plipbox/AmiTCP checks, and adds
  self-contained diagnosis (`ControleerPrinter`) and rollback (`Verwijderen`).

### Changed
- README THEA1200 section lists the direct-IPP printing route.
- The existing OS 3.1 AmiAirPrint installations (A500, A600) are preserved
  unchanged; no new driver was developed.

### Notes
- No credentials, personal addresses or private server data published (examples
  use placeholder hosts). Third-party drivers are documented, not shipped;
  licences (AmiAirPrint MIT, MintPRINT MIT) and sources are in `THIRD_PARTY.md`.

## v1.3 (28-12-2026) – THEA1200 SMB2/3 Networking

### Added
- THEA1200 SMB2/3 networking page (`amiga/thea1200/smb2-networking.md`): the
  structural fix for the ~5-minute `smbfs`/SMB1 mount freeze under Amiberry
  `bsdsocket_emu`. Documents the `smb2-handler` + `filesysbox.library`
  architecture, dependencies, SMB 3.1.1 negotiation (server-confirmed), the
  Mountlist mount mechanism, the migrated server paths (`/srv/amiga/…`), the HDF
  variants and auto-mount boot chain, the read-only remount deploy method, the
  test results, and the diagnostic lessons (idle CPU + constant timeouts →
  suspect a blocking protocol/handler interaction first; confirm migrated paths
  before probing).
- **Auto-mount production variants validated on the real machine (28-12-2026)**
  for Workbench 3.2.3 RTG, Workbench 3.2.3 AGA and Workbench 3.1: clean boot (no
  requesters), both shares auto-mounted over SMB 3.1.1 with icons, correct
  read/write rights, AmiAgent, IBrowse and the DOpus dual lister. Documented the
  three boot-requester pitfalls and their fixes (no `IF EXISTS` probe on a
  pending network volume; no detached mount retry; mount *after* `LoadWB` for
  icons and to avoid the read-only sidecar write), the Amiberry Lite = production
  / Amiberry 8 = experimental split, and the `rexxsupport.library` fix for the
  DOpus dual lister.
- `THIRD_PARTY.md`: `smb2-handler` (smb2fs 53.10, GPL-2.0; bundles libsmb2) and
  `filesysbox.library` (54.10, BSD-2-Clause) with tested SHA-256 values.

### Changed
- THEA1200 README and networking index cross-link the SMB2/3 page. The `smbfs`
  (SMB1) route is retained as rollback.
- README (inventory row + THEA1200 section + third-party note) and the
  architecture overview diagram now show the THEA1200 SMB 3.1.1 route.
- The SMB2/3 page gained installation instructions with config examples, a
  migration guide from `smbfs` 2.22, diagnosis and rollback instructions, and an
  explicit performance table (~5–6 min → seconds). It also states plainly that
  the fix is operationally proven while the exact internal timeout behaviour of
  `smbfs` 2.22 over `bsdsocket_emu` was not fully established.

### Notes
- No credentials, personal addresses or private server data are published;
  examples use `@@PASSWORD@@` and placeholder hosts. No copyrighted software,
  ROMs or HDF images are distributed. The original `smbfs` documentation is kept
  as the legacy and rollback reference. No other Amiga's network implementation
  was changed.

## v1.2 (27-12-2026) – THEA1200 Integration

The THEA1200 moved from "network attempt stopped" to a fully networked machine,
confirmed on real hardware in December 2026.

### Added
- THEA1200 install guide (`amiga/thea1200/`): a reproducible, English guide that
  covers the Pandory layer, multiboot Workbench 3.1 / AmigaOS 3.2.3, USB Ethernet
  and TCP/IP over `bsdsocket_emu`, automatic `AmigaShare:` and `RetroFiles:`,
  RTG/Picasso96 at 1280×720/24-bit, AmiAgent diagnostics, IBrowse, the automated
  host-side build-and-distribute method, and the untouched game carousel.
- THEA1200 hardware page (`docs/hardware/thea1200.md`).
- THEA1200 test report (`tests/thea1200/`) with a clean AmiAgent screenshot of the
  RTG desktop (no camera metadata, no surroundings).

### Changed
- THEA1200 status in the README and the inventory: now ✅ network and files on a
  custom Workbench 3.2.3 RTG build. The earlier ESP32 route is kept in the
  project status as the record of that attempt; a note points to the Pandory
  route that worked.
- IBrowse 3.1 with AmiSSL is now confirmed on the real THEA1200. It stays
  commercial and is not distributed.

### Not included
- Pandory, Workbench 3.2.3, the Kickstart ROM, IBrowse, AmiSSL and Directory Opus
  (Magellan II): documented but not distributed. Use your own legally obtained
  copies. No credentials, tokens or real addresses.

## v1.1 (23-12-2026)

### Corrected
- **Amiga 500 boards.** The PiStorm is in the rev. 6A and the TF536 in the rev. 5 (owner, 23-12-2026). Earlier versions said the opposite. Dated test reports are unchanged; see the board history in `docs/hardware/inventory.md`.
- The TF536 has a proven Plipbox connection; the README still showed only the Wodem route.
- "AmiTCP everywhere" is replaced by "one active network stack at a time".

### Added
- Machine inventory, with checks marked PENDING – PHYSICAL VALIDATION.
- Pages for the Amiga 600 PiStorm, Amiga 1200 TF1230, Amiga 1200 PiStorm32 and the ZX Spectrum with Spectranext.
- Issue 0005: silent corruption of large SMB reads on the A500 PiStorm under CaffeineOS. The cause is open.
- Project status, including failed, stopped and licence-blocked projects.
- Technical notes: PFS3 repair, Emu68 on the PiStorm32 Lite, AmiTCP to Roadshow, checking disk images.
- Boing Ball 1.0 (source). The sound has not been listened to on real hardware.
- CDCheck 1.2 (source): read-only checks for install scripts.
- Dedicated System Storage 1.0: one private network volume per machine.

### Changed
- The Amiga 600 now has a Furia accelerator, a 3Com network card and Roadshow. The proven printing result belongs to its October configuration.
- The server page covers NVMe start, AmigaShare, private volumes, backups, TNFS and SFTP.

### Not included
- Anything with Roadshow, IBrowse, Wi-Fi firmware, Workbench or ROM files.
- AmigaBridge code, patches or images: no licence has been published.
- Love Shack Control Center, AmiAgent GUI-SAFE, the CD-ROM packages and THEA1200-Bridge 2.0: real tests are still open.

## amiagent-write-safe-v1.0
- AmiAgent WRITE-SAFE: file placement after permission at the machine.

## amiagent-v1.0
- AmiAgent, read-only diagnostics.

## v1.0
- First public release: A600AirPrint and AirPrintPS.
