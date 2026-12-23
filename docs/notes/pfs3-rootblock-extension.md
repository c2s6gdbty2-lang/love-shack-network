# PFS3: "Rootblock extension invalid"

An Amiga 600 showed this message for its second partition at every start, followed by "Disk update failed". The partition was then read-only with one error. Investigated and solved in December 2026.

## Meaning

- PFS3 keeps some administration in a separate block, the rootblock extension. The message means the block could be **read**, but its contents were not an extension.
- The block holds no user files. In the emulator, all 104 test files stayed readable and identical with a damaged extension.
- PFS3AIO 19.2 did not repair the block in our test. It wrote nothing, so the message came back at every start.

## Side effect: wrong screen mode

The Workbench also opened in the wrong mode. An error window that is open early in the start keeps the default screen in use. Intuition then asks to close all windows. With *Cancel* the wrong mode stays; with *Retry*, after closing the error windows, the right mode returns. This was reproduced in the emulator.

## Repair

Only ever on a **copy** of the card:

1. Switch off after ten seconds without disk activity. Make a full image and read the card twice; the checksums must match.
2. Find older copies of the extension. PFS3 writes it to a new place each time, so earlier ones often survive.
3. Point the rootblock to the newest good copy **and** correct the block allocation map. The older block was already marked as free; changing only the pointer would let PFS3 overwrite it.
4. Mount the copy, compare a list of checksums of all files, restart several times and check again.

In a separate emulator test, PFSDoctor with `REPAIR` also restored a deliberately damaged copy.

## Result

The repaired data was written to a new 16 GB CompactFlash card. On 14-12-2026 the real Amiga 600 started from it without messages. Both partitions were read/write with 0 errors.

**The original cause is not proven.** An interrupted write fits best. Note that `Info` in Workbench 3.1 shows a negative size for partitions above 2 GB; that is a display fault.
