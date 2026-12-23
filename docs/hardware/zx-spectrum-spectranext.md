# ZX Spectrum with Spectranext

The Spectrum reads and writes files on the retro server over TNFS and SFTP. Accepted on the real machine on 14-12-2026, with Spectranext firmware 2.1.

| Folder | Access | Contents |
|---|---|---|
| `Werkruimte` | read and write | own work |
| `Install` | read only | tools |
| `Bibliotheek` | read only, TNFS only | the Spectrum collection |

## How it is set up

- **TNFS** (port 16384, UDP and TCP): `tnfsd` runs as its own user, in its own root folder, without privileges. The service manager lets through only the Spectrum's address.
- **SFTP**: a separate account, locked in its folder, without a shell or forwarding.
- One data owner for both routes. With two owners, files written over one route could not be changed over the other.
- The folders are part of the nightly backup.

**Security.** TNFS has no login. An address filter is not authentication: a device that imitates the address gets the same access. A password typed in BASIC is visible on the screen.

## Results

| Test | Result |
|---|---|
| Mount, list, read and write from the Spectrum | ✅ |
| Writing to the read-only folders refused | ✅ |
| Both routes can change each other's files | ✅ |
| Restore from backup, files identical | ✅ |
| Refusal from another real computer | not tested |
| Mount after a server restart | PENDING – PHYSICAL VALIDATION. The service was seen running after a restart in December; the Spectrum was not tried |

## Lessons

- `Operation timed out` meant only that no TNFS server was running. This was shown by switching the service off and on.
- A folder path with a space was silently skipped by the service manager's optional bind option. A symbolic link without a space solved it.
- Removing a temporary address rule took effect only after a restart of the service. Always test again after undoing something.
- TNFS paths are case-sensitive.
