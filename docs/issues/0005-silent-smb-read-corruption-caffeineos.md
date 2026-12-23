# Issue 0005 – Silent corruption of large SMB reads on the A500 PiStorm under CaffeineOS

| | |
|---|---|
| Component | the receive side of the Amiga 500 with PiStorm under CaffeineOS: Wi-Fi driver / Emu68 → Miami TCP/IP stack → `smbfs` 2.1 |
| Status | **open.** The cause is not proven. There is no confirmed fix. |
| Measured | 09- and 10-11-2026, on the real machine, reading only |
| Not affected in the same measurement | files on the machine's own disk; SMB reads in blocks of 4 KB |

## Symptom

Files read from the network share can arrive damaged. The file length is correct and **no error is reported**. Programs, archives and pictures copied this way can be broken without anyone noticing.

## Measurements

The same files were read repeatedly through a read-only agent on the Amiga and compared with the source.

| Read | Correct | Damaged |
|---|---|---|
| From the network share, files of 16 KB and more | 29 of 45 | **16 of 45 (36 %)** |
| Same test, server option `read raw` switched off | 28 of 45 | **17 of 45 (38 %)** |
| From the Amiga's own disk (60 KB to 1.6 MB) | 27 of 27 | 0 |
| From the network share, files of 1 KB and 4 KB | 27 of 27 | 0 |
| From the network share, larger files in 4 KB pieces | 14 of 14 | 0 |

**Pattern.** Every damaged spot had the same form:
- four extra bytes appear, and the shift grows by four at each next spot;
- the spots are 1452 bytes apart, the size of a TCP segment;
- they start after roughly 17 KB within one read request;
- at each 64 KB boundary the data is correct again.

## What is excluded

| Possible cause | Why it is excluded |
|---|---|
| Source files | checksums before and after the test were equal |
| Server and Samba | the bytes captured on the server as they were sent were identical to the source |
| The SMB read command | the damage occurs with both `READ_RAW` and `READ` |
| Local disk and the measuring agent | 27 of 27 local reads were correct |

The capture was made on the server, so it does not show the data inside the Amiga. Damage in transit is unlikely, because TCP checks every segment, but the capture alone does not prove its absence there.

## What is not known

- Which part causes it: the Wi-Fi driver, Emu68, Miami or `smbfs` 2.1. Reading alone cannot separate them.
- Whether the same machine is affected with Workbench 3.1, AmiTCP and `smbfs` 2.22. That was not measured with this method.
- Whether other machines are affected. They were not tested with this method.

## What to do meanwhile

- Do not trust large copies from the share on this machine without a checksum. Compare a CRC-32 or SHA-256 after copying.
- Do not start programs directly from the share.
- Reading in 4 KB blocks was correct in all 14 tries. That is an observation, not a guarantee.

## Next step

**PENDING – PHYSICAL VALIDATION.** Change one part at a time and repeat the same test: `smbfs` 2.22 instead of 2.1, then another TCP/IP stack. The machine was switched off when this page was written.
