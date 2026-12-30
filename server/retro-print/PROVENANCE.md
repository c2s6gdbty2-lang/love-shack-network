# Provenance of the print watchers

Investigated on 17-10-2026 and again on 30-12-2026. **The watcher scripts are not published, because the origin of one step is not recorded.** Releases v1.0 to v1.4 still contain them.

## What is known

| Date | What | Who | Evidence |
|---|---|---|---|
| 20 and 22-06-2026 | The macOS originals: `meatloaf-print-watch.sh`, `repair_meatloaf_pdf.py` and `c64ultimate-print-spooler.sh` | written by an AI coding assistant (Codex) at the owner's request | the session logs, and the original files on the owner's Mac |
| 03-10-2026, 18:22 | Port of these scripts to the server, with systemd units | **not recorded** | only file dates and header comments |
| 03-10-2026, 18:45 | `fujinet-print-watch.sh`, new | **not recorded** | only file dates |
| 06-10-2026 | Quieter logging | an AI coding assistant (Claude) at the owner's request | session log and backup |

Searched for 03-10-2026 without result: session logs on the Mac and the server, shell history, the system journal (it starts on 06-10), Git history and backups. The port itself is small: 20 and 12 changed lines in the two scripts, mainly macOS commands replaced by Linux ones and new paths.

## Per file

| File | Published | Reason |
|---|---|---|
| `meatloaf/repair_meatloaf_pdf.py` | **yes**, MIT | byte-identical to the original of 20-06-2026 (SHA-256 `8a5448595342…`) |
| `meatloaf/meatloaf-print-watch.sh`, `c64ultimate/*` | no | contain the port of 03-10 |
| `fujinet/*`, `systemd/*` | no | made on 03-10, maker not recorded |

No licence header, copyright notice or link to an outside source was found in any of these files. That is not proof of their origin. They can return when the origin is shown, or when they are written again from the June originals.
