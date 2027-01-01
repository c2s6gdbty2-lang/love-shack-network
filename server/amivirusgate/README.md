# LSN AmiVirusGate – scanner, 1.0 beta 1

Checks Amiga files, archives and disk images on a Linux computer, before they go to a real Amiga.

> **Status: Experimental.** The scan core is in daily use on one Raspberry Pi 5 (Debian 13, arm64). This separate command-line version is new.

- **Two engines.** AmiScan runs the real Amiga `xvs.library` in a built-in 68020. ClamAV looks for modern malware.
- **Looks inside** ADF, ADZ, DMS, HDF, LhA, LZX, Zip, 7z and more, also nested.
- **Honest about gaps.** What could not be read is `UNSCANNED` or `ERROR`, never `CLEAN`.
- **Changes nothing.** No repair, no deletion. The engines run in a sandbox without network.

`CLEAN` means that these engines found nothing. It is not a guarantee.

## Not in this package

The virus libraries and definitions belong to others. `avg-scan update` fetches them from their own sites; some are for non-commercial use only. The engines are delivered as source. See [THIRD_PARTY.md](THIRD_PARTY.md).

The LSN gate service, which checks files before they reach a shared drive, is not included: it is built around one specific server.

## Install

You need Debian 13 or a similar Linux, Git, GCC and Go 1.26 or newer (from go.dev; the version in Debian 13 is older).

```sh
sudo apt install clamav clamav-freshclam 7zip bubblewrap file git gcc
engines/build.sh bin
./avg-scan update
./avg-scan status
```

Nothing runs in the background. Definitions are stored in `~/.local/share/amivirusgate`.

## Use

```sh
./avg-scan ~/Downloads/Game.adf ~/Amiga/NewFiles
./avg-scan --json ~/Amiga/NewFiles > report.json
```

Exit code 0: everything CLEAN. 1: something found. 2: not everything could be checked. 3: the scan failed.

ClamAV needs about 2 GB of memory. Definitions older than 7 days count as an error; run `update` again.

## Remove

Delete this folder and `~/.local/share/amivirusgate`.

Found something? Do not attach infected files to an issue. See the [security policy](https://github.com/c2s6gdbty2-lang/love-shack-network/blob/main/SECURITY.md).

Licence: MIT.
