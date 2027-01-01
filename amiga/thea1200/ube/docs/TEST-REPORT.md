# Test report – boot kit 1.0 beta 1

1 January 2027. **Emulation only for the Amiga side.** Nothing in this report was done on a real THEA1200.

## Setup

- Amiberry 8.3 on a Raspberry Pi 5, and the configurations that the kit itself makes. Only paths, sound, and a serial test shell were changed. The games were tested with the JIT compiler off.
- A full copy of AGS 3.1, A1200 edition; our own Workbench 3.1, 3.2.3 AGA and 3.2.3 RTG images. Shares on a separate Samba test server.

## Setup tool

Linux: 52 of 52 tests PASS, with `tests/test_tool.py`.
- After remove, the stick is the same as before, byte for byte.
- A write error halfway removes the new files again, and leaves earlier choices alone.
- Changed driver archives, unsafe names and passwords, changed AGS configurations and damaged disk images are refused.
- Remove keeps your own Workbench images.

macOS: install, own Workbench, repair, check and remove PASS on an exFAT disk image, with Python 3.9. Windows: NOT TESTED.

## AGS Online

| Test | Result |
|---|---|
| Start, AGS disks present, launcher works | PASS |
| Start without server; start without the settings folder | PASS |
| Connect, read and write share 1, read share 2 | PASS |
| Writing to share 2 and to the settings folder is refused | PASS |
| Disconnect and connect again | PASS |
| Diagnose holds no address, name or password | PASS |
| Wrong login details: the driver shows a window, OK, continue | PASS on the Workbench screen |
| Server restart: shares usable again after OK in the driver window | PASS on the Workbench screen |
| Server comes back after a start without it | PASS |
| Back in the launcher with a connected share, server restarted, 5 minutes | PASS, as long as nothing opens the share |
| Turrican II, SuperFrog and PacMania with a connected share: play 40 seconds, quit, use the share | PASS, twice each |

## Your own Workbench

| Test | 3.1 | 3.2.3 AGA | 3.2.3 RTG |
|---|---|---|---|
| Start, Diagnose, Connect, read, write, Disconnect | PASS | PASS | PASS, without the RTG screen |

## Found during testing

- **Any system window behind the AGS launcher froze the screen**, also without a network and without the SMB2 driver. The first version connected by itself and could therefore freeze with wrong login details. Since then you connect by hand, from the Workbench screen. See [known issue 2](KNOWN-ISSUES.md).
- Characters sent to our serial test shell while a game ran made that shell hang after the game, with and without a network. That is a fault of the test setup, not of the kit.

## Not tested

A real THEA1200, Pandory with this kit, other firmware, other sticks, long sessions, sound, Wi-Fi, NAS and Windows servers.
