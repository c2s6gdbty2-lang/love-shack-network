# From AmiTCP to Roadshow on the Amiga 600

The Amiga 600 with Furia and a 3Com 3C589D card changed from AmiTCP 3.0b2 to Roadshow 1.15 on 12-12-2026. **Roadshow is commercial software. Neither it nor the package made for it is published here.**

| Measurement on the real machine | AmiTCP 3.0b2 | Roadshow 1.15 |
|---|---|---|
| TCP send | 232 KB/s | 339 KB/s |
| TCP receive | 250 KB/s | 508 KB/s |
| FTP download, 1 MB | 100 KB/s | 156 KB/s |
| Extra fast memory in use | – | about 0.4 MB |

One machine, one card, one day. Treat the numbers as an indication.

## What worked

- Roadshow in its own folder, added with temporary assigns. The AmiTCP installation stayed untouched.
- One start icon that reads which stack to use. Never two stacks at once.
- Checks after installation, warm start, cold start and reinstallation: all passed.

## What did not

- The first rollback run failed at one step, because a called script overwrote a variable. The second run succeeded.
- A second rollback run did not find its backup folder without being told where it was.
- An older mount script still asked for the volume `AmiTCP:`; *Cancel* let it continue.

These faults were still open on 23-12-2026. **Lesson:** test the way back as thoroughly as the way there.
