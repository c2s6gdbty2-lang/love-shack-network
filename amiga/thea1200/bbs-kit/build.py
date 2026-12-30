#!/usr/bin/env python3
# SPDX-FileCopyrightText: 2026 The Love Shack Network contributors
# SPDX-License-Identifier: MIT
"""build.py ARCHIVE_DIR OUT.zip - rebuild THEA1200-BBS-Kit-1.0.

ARCHIVE_DIR must hold the unmodified Aminet files telser140.lha and
Telser_Keyfile.lha (comm/tcp). Every file is checked against
kit/SHA256SUMS.txt. The zip itself differs from the release in its
timestamps; the files inside are identical.
"""
import hashlib
import os
import sys
import zipfile

NAME = "THEA1200-BBS-Kit-1.0"
EXTERNAL = ("telser140.lha", "Telser_Keyfile.lha")


def main():
    if len(sys.argv) != 3:
        sys.exit(__doc__)
    kit = os.path.join(os.path.dirname(os.path.abspath(__file__)), "kit")
    with open(os.path.join(kit, "SHA256SUMS.txt"), "rb") as f:
        sums = f.read()
    files = {"SHA256SUMS.txt": sums}
    for line in sums.decode("ascii").splitlines():
        want, path = line.split(None, 1)
        if path.startswith("./"):
            path = path[2:]
        name = os.path.basename(path)
        src = os.path.join(sys.argv[1], name) if name in EXTERNAL else os.path.join(kit, path)
        with open(src, "rb") as f:
            data = f.read()
        if hashlib.sha256(data).hexdigest() != want:
            sys.exit("checksum mismatch: " + path)
        files[path] = data
    with zipfile.ZipFile(sys.argv[2], "w", zipfile.ZIP_DEFLATED) as z:
        for path in sorted(files):
            z.writestr(NAME + "/" + path, files[path])
    print(len(files), "files verified and packed")


if __name__ == "__main__":
    main()
