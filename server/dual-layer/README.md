# lsn-duallayer

Read-only check of a THEA1200 on [both management layers](../../docs/architecture/dual-layer-diagnostics.md): Linux over SSH and AmigaOS over AmiAgent.

| File | Purpose |
|---|---|
| `lsn-duallayer.sh` | runs on your computer; checks the host key, reads both layers, compares them |
| `layer0-read.sh` | read commands for Linux, sent over SSH; not stored on the console |
| `layer1-read.py` | AmiAgent query, sent to the server that holds the token; not stored there |
| `site.example.conf` | settings to copy |

## Use

1. Copy `site.example.conf` to a private place outside the repository, run `chmod 600` on it and fill it in. It contains no passwords or tokens, but it does contain your addresses.
2. Put the console's public host key in `THEA_HOSTKEY_FILE` and its recorded fingerprint in `THEA_FINGERPRINT`. Take the fingerprint from the record of the USB stick, not from the network.
3. Run `bash lsn-duallayer.sh /path/to/site.conf`

| Exit code | Meaning |
|---|---|
| 0 | consistent, including "no Amiga session" |
| 1 | finding: read the lines marked `FINDING` |
| 2 | not reachable, or the identity is not confirmed |

Needs: Bash, OpenSSH, key access to both machines, Python 3 and the [amimcp](https://github.com/thomas-luebker/amimcp) client on the server. Pandory Services must run on the console.

It installs nothing and changes no settings. Like any login, it leaves lines in the SSH logs, and AmiAgent keeps the output of `Version` in `T:` for a moment. To undo it, delete this folder.

Licence: MIT.
