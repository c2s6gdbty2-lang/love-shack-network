# THEA1200: SMB2/3 network shares (smb2-handler)

> Status: **structural fix validated on the real machine, 28-12-2026.** The
> auto-mount production variant is built and deployed; its cold-boot timing and
> stability checks are the open physical-validation items (see
> [Status](#status-and-open-items)). This page sits next to the main
> [THEA1200 guide](README.md), which still documents the original `smbfs` route.

## Why this exists

On the THEA1200 the network shares were mounted with **`smbfs` 2.22** (SMB1 /
NT1), the same client the other Love Shack machines use on real hardware. On the
THEA1200 — AmigaOS running inside **Amiberry** with `bsdsocket_emu` instead of a
native TCP/IP stack — this mount behaved pathologically:

- after the TCP handshake and a tiny initial exchange, the mount sat **~5 minutes
  fully idle** before the volumes appeared;
- the host CPU was idle during the freeze (**waiting, not computing**);
- the whole single-threaded Workbench froze until the mount finished;
- the same symptom appeared on a **Workbench 3.1 (Kickstart V40)** image too, so
  it is **ROM- and OS-version independent**: not caused by 3.2.3, RTG, the
  renderer, the CPU model, or the storage card.

The cause was isolated to the **`smbfs` 2.22 ↔ Amiberry `bsdsocket_emu`
interaction over SMB1**. The structural fix is to stop using SMB1 and mount the
shares with a real **SMB2/3 client**.

## The fix: smb2-handler + filesysbox

```mermaid
flowchart TB
  subgraph OS["AmigaOS 3.2.3 in Amiberry"]
    MNT["Mount (Mountlist entry)"]
    H["L:smb2-handler<br/>(libsmb2, SMB 2/3)"]
    FB["filesysbox.library<br/>(FUSE-style file-system API)"]
    BS["bsdsocket.library<br/>(Amiberry bsdsocket_emu)"]
    MNT --> H
    H --> FB
    H --> BS
  end
  BS --> HOST["Amiberry host network → USB Ethernet"]
  HOST --> LAN["Home LAN"]
  LAN --> SRV["Retro server (Samba 4.22)"]
```

`smb2-handler` is an AmigaDOS file-system handler built on **libsmb2**. It talks
**SMB 2/3** to the server, and presents the share to AmigaOS as a normal volume
through **`filesysbox.library`** (a FUSE-style file-system API for AmigaOS). It
uses the same `bsdsocket.library` that Amiberry already provides, so no TCP/IP
stack is added on the Amiga side.

### Dependencies

| Component | Version | Licence | Source | Notes |
|---|---|---|---|---|
| `smb2-handler` (smb2fs) | 53.10, `.020` build | **GPL-2.0** © Fredrik Wikström (salass00) | Aminet `disk/misc/smb2fs.m68k-amigaos.lha` | the handler itself |
| libsmb2 | (bundled, static) | **LGPL-2.1** | github.com/sahlberg/libsmb2 | statically linked into the handler |
| `filesysbox.library` | **54.10**, `.020` build | **BSD-2-Clause** © Fredrik Wikström | github.com/salass00/filesysbox, release `V54.10` | required; the old Aminet `util/libs/filesysbox.lha` (v0.730) is **too old** |
| `FbxDismount` | with filesysbox 54.10 | BSD-2-Clause | same archive | clean unmount command |
| `bsdsocket.library` | Amiberry `bsdsocket_emu` | — | emulator | already present on the THEA1200 |

- The `.020` (68020) builds are used; `cpu_type` on the THEA1200 is `68020/68881`.
- **No `newlib`** is needed — the 020 handler is statically linked.
- **`reqtools.library` is not needed** — credentials are passed to the mount, so
  the handler never has to pop a requester.

> As everywhere in this repository, these binaries are **documented, not
> distributed.** Fetch them from the sources above; see
> [`THIRD_PARTY.md`](../../THIRD_PARTY.md).

## Protocol negotiation (confirmed)

With the server at Samba 4.22 (no protocol floor configured, so SMB2/3 is
available), the handler negotiates **SMB 3.1.1**. Confirmed server-side with
`smbstatus` during a live mount:

| Share | Protocol | Signing | Access |
|---|---|---|---|
| `AmigaShare:` | **SMB3_11** (SMB 3.1.1) | partial, AES-128-CMAC | read/write |
| `RetroFiles:` (share `AmigaLibrary`) | **SMB3_11** (SMB 3.1.1) | partial, AES-128-CMAC | read-only |

Compared with `smbfs` 2.22, which negotiates **NT1 (SMB1)**. Both shares connect
**within seconds, with no Workbench freeze.**

## Mount mechanism

The handler is mounted with a standard AmigaDOS **Mountlist** entry (not a bare
DOSDriver file — `Mount <name>: FROM <file>` requires the labelled Mountlist
form, i.e. a `Name:` line and a closing `#`). The connection details go in the
`Startup` string as an `smb://` URL plus keywords:

```
AmigaShare:
    Handler   = L:smb2-handler
    StackSize = 65536
    Priority  = 5
    GlobVec   = -1
    Startup   = "smb://SERVER/AmigaShare USER=amiga PASSWORD=@@PASSWORD@@ VOLUME=AmigaShare"
    Activate  = 1
#
```

For the read-only volume the `Startup` string ends with `READONLY` and sets
`VOLUME=RetroFiles` while the server share name is `AmigaLibrary`.

- **No password is stored in the HDF.** It is read at mount time from the
  credentials sidecar on the USB stick (`LSNCRED:amiga.pw`), outside the system
  image. In this repository passwords are always written as `@@PASSWORD@@`.
- Read-only is enforced by the handler: a write to `RetroFiles:` returns
  AmigaDOS error **214, "disk is write-protected"**, as it should.
- Unmount is `C:FbxDismount <volume>:`.

### Server paths

The shares live on the retro server; the Samba share definitions are unchanged
by this work (**no server changes were made**). The on-disk paths after the
December 2026 storage migration to the Kingston NVMe are:

| Volume (Amiga) | Samba share | Server path |
|---|---|---|
| `AmigaShare:` (r/w) | `AmigaShare` | `/srv/amiga/AmigaShare` |
| `RetroFiles:` (ro) | `AmigaLibrary` | `/srv/amiga/RetroFiles` |

> The earlier path `/mnt/retro/AmigaShare` is **stale** since the migration.
> Always confirm the live path from the migration notes before testing, not from
> memory — see [Diagnostic lessons](#diagnostic-lessons).

## Variants and boot integration

All variants are separate `HDF` + `.cfg` pairs in `Programs/`; the original
images are kept untouched for rollback. Each HDF has **two launchers**, and the
distinction is deliberate:

- **Amiberry Lite, from the firmware carousel — the production environment.**
  Every variant must be **directly selectable** here, so each HDF ships its own
  companion `.cfg` in `Programs/` (indexed when the firmware restarts). This is
  the supported way to run the machine.
- **Amiberry 8 (`AmiberryFull`) — experimental.** A matching `.uae` in
  `.Apps/AmiberryFull/Configurations/` holds the correct configuration. Its
  resolution autoswitch renders the 1280×720 RTG screen faster than Lite, but it
  is a testbed, not the production path.

| Variant | Role | Mount | Keep |
|---|---|---|---|
| `…RTG` (original) | production `smbfs` | auto at boot, SMB1 | ✅ rollback |
| `…RTG ManualMount` | diagnostic | manual, `smbfs`, no boot wait | ✅ recovery/diagnosis |
| `…RTG SMB2` | SMB2 manual test | manual, via *Connect SMB2* icon | validated |
| `…RTG SMB2 Auto` | **SMB2 production** | **auto at boot, SMB 3.1.1** | new |

The auto-mount is driven by the boot script chain:

- `S:User-Startup` → `Run Execute SYS:LSN/Start` (unchanged entry point);
- **`LSN/Start` 4.0-SMB2Auto** — waits for `bsdsocket.library` (max ~10 s),
  starts AmiAgent, then launches the mount **detached** (`Run Execute
  SYS:LSN/MountSMB2`) so the Workbench never blocks;
- **`LSN/MountSMB2`** — the shared, idempotent mount core: reads the sidecar
  password and the `LSN/Prefs/*` values, writes the two Mountlist entries and
  `Mount`s `AmigaShare:` (r/w) and `RetroFiles:` (ro). It only mounts what is not
  already present, so it is safe to re-run.
- The desktop **`Connect SMB2`** / **`Disconnect SMB2`** icons remain for manual
  control.

### Deploy mechanism

The USB stick is mounted **read-only** at the firmware menu and during an
emulation session; the firmware does not remount it read-write on its own. To
replace an HDF host-side, the deploy step remounts the card, writes, syncs and
restores read-only:

```sh
mount -o remount,rw /dev/sda1 /mnt
cp -f image.hdf "/mnt/Programs/<name>.hdf"
sync
mount -o remount,ro /dev/sda1 /mnt
```

The SHA-256 of the written file is verified against the local build before the
live copy is trusted. A new carousel entry only appears after a firmware restart
(the menu indexes `Programs/` at start); an existing entry's `.cfg`/`.hdf` is
re-read on launch.

## Test results (28-12-2026, real machine)

Manual SMB2 variant, full read/write/delete round-trip, server-verified on the
live NVMe paths:

| Test | Expected | Result |
|---|---|---|
| Mount both shares | seconds, no freeze | ✅ both up within seconds, SMB 3.1.1 |
| Read `AmigaShare:` | directory lists fast | ✅ fast |
| Read `RetroFiles:` | directory lists fast | ✅ instant |
| Write `AmigaShare:` (new drawer + icon) | committed to server | ✅ created on `/srv/amiga/AmigaShare`, read back |
| Delete on `AmigaShare:` | removed on server | ✅ propagated to server |
| Write `RetroFiles:` | refused (read-only) | ✅ AmigaDOS error 214, "disk is write-protected" |

## Diagnostic lessons

Recorded so the next slow-mount or timeout investigation starts in the right
place:

1. **Constant timeouts with an idle processor point at a blocking protocol or
   handler interaction, not at CPU, renderer or storage.** Here the host CPU was
   idle for the whole ~5-minute freeze: the system was *waiting* on an SMB1
   round-trip pattern that `bsdsocket_emu` served slowly, not computing. Measure
   where the time actually goes (host `/proc/stat`, server-side `ss`/`smbstatus`
   byte counters) before theorising about CPU speed, JIT, RTG rendering or disk
   I/O — all of which were ruled out here by measurement.
2. **Isolate the real variable.** The slow mount was wrongly suspected to be a
   3.2.3 / Kickstart-V47 problem until a byte-identical Workbench 3.1 (V40) image
   showed the *same* freeze. One changed variable at a time; keep every
   hypothesis open until a measurement closes it.
3. **Check existing architecture and migration notes before probing, and never
   run blind global searches.** A write test "failed" only because it was
   verified against the pre-migration path `/mnt/retro/AmigaShare`; the data was
   correctly on `/srv/amiga/AmigaShare` the whole time. Confirm the live server
   path from the migration record first.
4. **Validate against the known-good config first.** Server-side protocol and
   paths were confirmed independently (`smbstatus`, direct `ls` on the NVMe),
   not only through the component under test.

## Status and open items

**Done (host-side, deployed):** `smb2-handler` 53.10 + `filesysbox.library`
54.10 integrated; manual SMB2 variant validated 4/4; **SMB2 Auto** variant built
and deployed with carousel `.cfg` and Amiberry 8 `.uae`.

**Open — needs physical validation on the machine:**

- cold-start time until **both** shares are accessible, compared with the
  `smbfs` ~5–6 min baseline (restart the firmware once so the carousel indexes
  the new `SMB2 Auto` entry);
- Directory Opus 5, AmiAgent, IBrowse, and read/write rights under the auto
  variant;
- stability across repeated restarts.

**Planned after RTG validation:** the same SMB2 network implementation for the
original Amiberry **Lite** environments — Workbench 3.2.3 RTG, Workbench 3.2.3
AGA, and Workbench 3.1 (if `filesysbox`/`smb2-handler` run under Kickstart 3.1).

The original images and the `ManualMount` variant are kept until every new
variant is confirmed on the real machine.
