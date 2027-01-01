"""Read-only; fed to 'python3 -I -' on the helper server over SSH. Nothing is stored there.
Arguments: client_dir host port token_file [token_file ...]   Tokens are never printed."""
import os
import sys

client, host, port, tokens = sys.argv[1], sys.argv[2], int(sys.argv[3]), sys.argv[4:]
sys.path.insert(0, os.path.expanduser(client))
from amiga import Amiga  # noqa: E402  (amimcp client, same one AmiAgent uses)

reason = "no token file"
for name in tokens:
    try:
        with open(os.path.expanduser(name)) as f:
            agent = Amiga(host, port, f.read().strip(), timeout=15)
        agent.ping()
        version = agent.exec_command("Version")[1].strip()
    except Exception as e:  # unreachable, refused or wrong token: try the next profile
        reason = type(e).__name__
        continue
    print("agent=ok")
    print("profile", os.path.basename(name).replace("token-", ""))
    print(version)
    try:
        for s in agent.screens():
            print("screen", *(s[k] for k in ("title", "width", "height", "depth") if k in s))
    except Exception as e:
        print("screens not available:", type(e).__name__)
    break
else:
    print("agent=no", reason)
