# lsnadf.device 1.0

> **Status: 🧪 CONDITIONAL GO.** Tested in emulation, as part of [LSN AmiDisk](../amidisk/). Validation on physical hardware still has to take place.

A small AmigaOS device driver that presents an ADF disk image as a removable floppy disk. Kickstart 2.04 and up, any 68000 or better, under 3 KB.

| | |
|---|---|
| Component | Love Shack Network, `lsnadf.device` |
| Version | 1.0 (`Version lsnadf.device`), see [CHANGELOG](CHANGELOG.md) |
| Licence | MIT, Copyright (c) 2026 Erik Vermeer – Love Shack Network, see [LICENSE](LICENSE). Documentation CC BY 4.0 |
| Source | [`src/`](src/): `lsnadf.c`, `lsnadf.h`, `romtag.S`, `eind.S`, `bouw.sh` |
| SHA-256 of the binary | see [`SHA256`](SHA256) |

## Why it exists

AmigaOS 3.2 has `trackfile.device`. For Kickstart 2.04 to 3.1, none of the drivers examined combined write protection, disk changes, 68000 support and terms that allow inclusion in LSN AmiDisk. See [the comparison](../amidisk/docs/LICENCES.md).

## Behaviour

- Units 0 to 3. Opening a unit for the first time starts one process for it.
- A disk is an 880 KB image (901,120 bytes) or a 1.76 MB image (1,802,240 bytes, not tested).
- **Write protected by default.** Writes return `TDERR_WriteProt` unless the caller asked for a writable disk.
- The image is read from the open file through a cache of four tracks (22 KB per unit), or copied to memory completely.
- Disk changes are reported through `TD_ADDCHANGEINT` and `TD_REMOVE`, as `trackdisk.device` does.

## Programming interface

Standard commands: `CMD_READ`, `CMD_WRITE`, `TD_FORMAT`, their `ETD_` forms, `TD_CHANGENUM`, `TD_CHANGESTATE`, `TD_PROTSTATUS`, `TD_GETDRIVETYPE`, `TD_GETNUMTRACKS`, `TD_GETGEOMETRY`, `TD_REMOVE`, `TD_ADDCHANGEINT`, `TD_REMCHANGEINT`. `TD_MOTOR`, `TD_SEEK`, `CMD_UPDATE`, `CMD_CLEAR`, `CMD_FLUSH`, `CMD_START`, `CMD_STOP` and `CMD_RESET` succeed without doing anything. Everything else returns `IOERR_NOCMD`. Offsets and lengths must be multiples of 512.

Own commands (`lsnadf.h`):

| Command | `io_Data` | Effect |
|---|---|---|
| `LAC_INSERT` (0x4C01) | `struct LAInsert *` | inserts a disk; replaces the one that is in the drive |
| `LAC_EJECT` (0x4C02) | – | ejects the disk |
| `LAC_STATUS` (0x4C03) | `struct LAStatus *` | present, flags, size, change count and name |

```c
struct LAInsert { BPTR la_File; ULONG la_Flags; STRPTR la_Name; };
/* LAF_WRITE 1: allow writing    LAF_RAM 2: keep the whole image in memory */
```

`la_File` is an open file handle. **The driver takes it over and closes it**, also when `LAC_INSERT` fails because the size is wrong. `la_Name` is copied, up to 511 characters.

### Example

```c
/* io: a struct IOExtTD from CreateIORequest(); call this from a process, not from a task */
if (!OpenDevice("lsnadf.device", 0, (struct IORequest *)io, 0)) {
    struct LAInsert in;
    in.la_File = Open("Work:Game.adf", MODE_OLDFILE);
    in.la_Flags = 0;                      /* write protected */
    in.la_Name = "Work:Game.adf";
    if (in.la_File) {
        io->iotd_Req.io_Command = LAC_INSERT;
        io->iotd_Req.io_Data = &in;
        DoIO((struct IORequest *)io);     /* 0 = inserted */
    }
    CloseDevice((struct IORequest *)io);
}
```

To see the disk in AmigaDOS, add a drive with `MakeDosNode()` and `AddDosNode()`: 2 heads, 80 cylinders, 11 blocks per track, 2 reserved blocks, DosType `DOS\0`. With the file system from ROM use `dn_GlobalVec = 0`, `dn_StackSize = 600` and `dn_SegList = rn_FileHandlerSegment`. `dos_erbij()` in AmiDisk's [`backend.c`](../amidisk/src/backend.c) is a complete example.

## Can other programs use it?

**Yes, as it is.** It has its own interface and version, needs nothing from AmiDisk and links no library. Assessed by reading the code; the only program tested with it so far is AmiDisk. Limits to know about:

- Four units, not handed out automatically: programs that share the driver must check `LAC_STATUS` first.
- A `DEVS:DOSDrivers` entry alone gives an empty drive. A program has to insert the disk.
- The first `OpenDevice()` of a unit must come from a process.
- Once a unit has been used, the driver stays in memory until the next reset.
- It is not a boot device, and it does not emulate the floppy hardware. Programs that bypass `trackdisk.device` do not see these disks.
- If the driver is not in `DEVS:`, open it with its **full path** so that the system loads it. Loading it by hand with `InitResident()` led to a freeze on AmigaOS 3.2.

## Origin of the code

Written for this project in December 2026, with AI assistance (Claude Code) under the direction of Erik Vermeer.

| Used | For | In the binary? |
|---|---|---|
| Public interface of `trackdisk.device` (NDK headers and autodocs) | command numbers and structures | no copied code |
| NDK 3.2 include files | compiling | no; not redistributed |
| m68k-amigaos-gcc 6.5 | compiling | no compiler library is linked (checked in the linker map) |

`fmsdisk.device`, DiskMimic, `diskimage.device` and `trackfile.device` were examined to decide whether a new driver was needed. No code was taken from them. One finding from Hyperion's published DAControl source is used in AmiDisk, not in this driver: the start values for the ROM file system named above.

## Build

`src/bouw.sh` with m68k-amigaos-gcc in the `PATH` or `M68K_TC` set. The result is byte-identical to the published binary with the compiler version above.
