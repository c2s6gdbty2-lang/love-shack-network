# Dedicated System Storage 1.0

One private network volume per retro computer, next to the shared `AmigaShare:`. On an Amiga the volume is called `Private:`.

Each machine has its own account, folder and share. A share accepts only that account, and only from the addresses in the register.

> **Read the script before you use it.** `apply` creates system accounts and changes the Samba configuration as root. It was written for one server: the paths below are fixed, and the data disk must be mounted on `/mnt/retro`.

| Item | Place |
|---|---|
| Register | `/etc/lsn-systems/systems.tsv` (start from [`systems.example.tsv`](systems.example.tsv)) |
| Script | `/usr/local/sbin/lsn-systems` |
| Generated Samba part | `/etc/samba/lsn-systems.conf` |
| Passwords | `/etc/lsn-systems/secrets/<id>.pw`, readable by root only |
| Data | `/mnt/retro/Systems/<id>` |

## Status

| Part | Result |
|---|---|
| Server (02-12-2026) | ✅ 112 of 112 checks: own volume, other volumes refused, wrong address refused, no guests, symbolic links not followed |
| Amiga 600 and Amiga 1200 | ✅ `Private:` in use on the real machines |
| Other machines | not tested |

## Set up

1. Back up first: `/etc/samba/smb.conf` and `/etc/lsn-systems` if it exists.
2. Copy the script and the register to the places above, and fill in the register. Fields are separated by tabs.
3. `lsn-systems render` prints the Samba part and changes nothing. Read it.
4. `sudo lsn-systems apply` creates accounts, folders and shares. It tests the configuration before it installs it, and reloads Samba without closing connections.
5. `sudo lsn-systems status` shows the result; `sudo lsn-systems newpass <id>` sets a new password.

A machine with `-` as its address stays closed: its share is reachable only from the server itself.

## Undo

There is no published removal script. The original one removes every account whose name starts with `lsn-`, which can also hit accounts of other services. Do it by hand:

1. Restore your own backup of `smb.conf`, remove `/etc/samba/lsn-systems.conf`, run `testparm`, reload Samba.
2. For each `<id>` in **your register**: `pdbedit -x -u lsn-<id>`, then `userdel lsn-<id>`.
3. Remove `/etc/lsn-systems` when nothing uses it any more.
4. The data in `/mnt/retro/Systems` stays until you delete it yourself.

## Amiga side

[`Private Mount`](client-amiga/Private%20Mount) and [`Private Stop`](client-amiga/Private%20Stop) are the tested scripts. They expect `smbfs` 2.22, `ping` and `Geladen` in `Work:Private/C`, and the settings `Server`, `Share`, `User`, `Machine` and `Wachtwoord` (password) in `Work:Private/Prefs`. `smbfs` and `ping` are GPL programs; download them yourself.

## Limits

- `smbfs` 2.22 needs the old SMB1 protocol (NT1). Use it only on a trusted home network.
- The password is stored as plain text on the Amiga.
- The address check is an extra barrier, not authentication: addresses can be imitated.
- Amiga protection bits and file comments are lost. Pack such files in an archive first.
- The line that keeps these accounts away from the printer shares is specific to the original server and does nothing elsewhere. Exclude the group `lsn-systems` there yourself.

Licence: MIT.
