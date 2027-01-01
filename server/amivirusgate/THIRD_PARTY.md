# Third-party software

| Part | Licence | In this package? | Source |
|---|---|---|---|
| AmiScan 0.1b1 (commit `4d5dc68`), Tobias Karlsson | MIT | no, `engines/build.sh` fetches and builds it; it includes Musashi (Karl Stenerud, MIT-style), SoftFloat (John R. Hauser), rardecode (BSD-2), sevenzip, xz and golang.org/x (BSD-3) | https://github.com/creep-ltx/amiscan |
| `avgunpack` | MIT (this project), linked with AmiScan's readers (MIT) | source | `engines/avgunpack` |
| ClamAV | GPL-2.0 | no, installed from Debian | https://www.clamav.net |
| ClamAV definitions | GPL-2.0 | no, fetched by `freshclam` | database.clamav.net |
| xvs.library 33.49, Georg Wittmann, Alex van Niel, Jan Erik Olausen | freeware, non-commercial; only as the whole archive | **no**, fetched from the author's site, PGP signature checked | https://www.vht-dk.dk/amiga/xvs/xvs.htm |
| xfdmaster.library, Georg Hörmann, Dirk Stöcker | freely distributable, non-commercial | **no**, fetched from Aminet | https://aminet.net/package/util/pack/xfdmaster |
| xpkmaster.library and packers | freely distributable, non-commercial | **no**, fetched from Aminet | https://aminet.net/package/util/pack/xpk_User |
| Amiga Bootblock Reader database, Jason and Jordan Smith | no licence published | **no**, fetched from its own repository | https://github.com/jasonthesmith79/AmigaBootBlockReader |
| 7-Zip, bubblewrap, file | LGPL / LGPL / BSD | no, installed from Debian | Debian |

VirusZ III and CheckX use the same xvs.library. They were looked at (and CheckX
under vamos was used as an independent check during development), but they are not
part of this package. Never add the freeware libraries or virus samples to a
repository.
