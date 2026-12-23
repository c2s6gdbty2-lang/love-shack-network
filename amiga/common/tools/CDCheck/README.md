# CDCheck 1.2

A small command for install scripts on Kickstart 2.0 and later. Despite its name it does **not** read a CD. It answers questions a script must ask before it changes anything: is this file intact, is this driver already in use, is there a card in the slot?

It never takes ownership of the PCMCIA card. It writes only to a file you name with `INV=` and to an `ENV:` variable you name with `VAR=`.

| Option | Answer |
|---|---|
| `NAME=CD0` | 0 = no such DOS device, 5 = exists with `pcmciacd.device`, 10 = something else |
| `MEM` | 0 = PCMCIA range `$600000`–`$A5FFFF` is free, 5 = overlap with memory |
| `SLOT` | 0 = card present, 5 = empty, 10 = no `card.resource` |
| `FILEVER=file` | version of a file |
| `USES=driver` | DOS devices that use this driver |
| `CRC=file [EXPECT=hex]` | CRC-32 of a file, or a comparison |
| `VERIFY=list [BASE=dir] [FOUTVAR=name]` | checks lines of `crc size path` |
| `PROFIEL`, `OSENV`, `KS` | machine profile, system variant, Kickstart version |
| `VOLCHECK`, `SAMEVOL=path` | are the system assigns, or a path, on the `SYS:` volume? |
| `INV=file PATHS=…`, `CMP=a TO=b` | write an inventory of files, compare two inventories |
| `MOUNTSCAN=dir [DRIVER=name]` | mount files that name a driver |
| `QUIET`, `VAR=name` | no text; store the result in `ENV:` and return 0 |

`PROFIEL` recognises only the machines of this project. Output texts are Dutch.

## Status

- ✅ Used by an installer on the real Amiga 600 with PiStorm, 23-12-2026; all package checksums passed.
- The options were not each tested separately on real hardware.
- 🧪 Exercised in the emulator as part of the CD-ROM package tests.

The CD-ROM packages themselves are not published, see [project status](../../../../docs/projects/README.md).

## Build

`CC=/path/to/m68k-amigaos-gcc ./build.sh`. With amiga-gcc 6.5.0b the result is byte-identical to the binary used on the real machine: SHA-256 `9f06202fa4358194…`. Only the source is published. Licence: MIT.
