# Testing guide – boot kit

Thank you for helping. Testing is voluntary. A FAIL is as useful as a PASS.

## Rules for everyone

1. Use a **separate stick or card**. Never test on your only copy.
2. Make a backup and check that it works.
3. Use a separate account on your server, with access to one test share.
4. Stop when something looks wrong. Write down what you saw.
5. Do not share copyrighted files, passwords or addresses.

## AGS Online (30 minutes)

| # | Do | Expected |
|---|---|---|
| 1 | Run **check** on your computer | No PROBLEM. |
| 2 | Run **install** | "Installed" |
| 3 | Start the normal Amiga Game Selector, play one game | Works as before |
| 4 | Start AGS Online **without** networking, play one game | Works as before |
| 5 | Switch the THEA1200 off and on, activate networking, start AGS Online | The launcher appears |
| 6 | Press Esc, open LSNAGS, double click Diagnose | PASS for network and settings |
| 7 | Double click Connect, open your share, copy a small file to it and back | Works |
| 8 | Double click Disconnect, then play three games of 10 minutes | No hang |
| 9 | Run **remove** on your computer | "Removed"; the normal AGS still works |

No server? Skip 7. That is a valid test too.

## Your own Workbench (20 minutes)

| # | Do | Expected |
|---|---|---|
| 1 | Run **3** on your computer with a copy of your Workbench image | "Installed" |
| 2 | Start it on the THEA1200 | Your own Workbench |
| 3 | Open LSNAGS, double click Diagnose, then Connect | Your share appears |
| 4 | Save a file on the Workbench disk, shut down through the menu, start again | The file is there |
| 5 | Run **repair**, then **remove** | Your image is still on the stick |

## Extra tests

| If you have | Please test |
|---|---|
| Networking skills | Connect, restart the server, open the share again, click OK in the driver window. Does it recover? |
| A spare evening | Press Menu once on an LSN choice, see whether it still starts, then run **repair** |
| A Workbench with Picasso96 | The RTG choice, five cold starts, with and without networking |

More targets and the way to send your result: [Community Beta Testing Guide](https://github.com/c2s6gdbty2-lang/love-shack-network/blob/main/docs/community-beta/TESTING-GUIDE.md).
