#!/bin/bash
# lsn-duallayer 1.0 - read-only health check of a THEA1200 on both management layers.
#   Layer 0: Linux/Pandory over SSH (key only, pinned host key)
#   Layer 1: AmigaOS over AmiAgent (READONLY build, token stays on the helper server)
# Usage: lsn-duallayer.sh site.conf     Exit: 0 consistent, 1 finding, 2 not verified/unreachable
# It writes nothing on the console and never falls back to Telnet or an unknown host key.
set -u
DIR=$(cd "$(dirname "$0")" && pwd)
CONF="${1:?usage: lsn-duallayer.sh site.conf}"
. "$CONF"
: "${THEA_HOST:?}" "${THEA_HOSTKEY_FILE:?}" "${THEA_FINGERPRINT:?}" "${HELPER_SSH:?}" "${HELPER_CLIENT:?}" "${HELPER_TOKENS:?}"
rc=0
say() { printf '%-9s %-22s %s\n' "$1" "$2" "$3"; }
bad() { say "$1" "$2" "$3"; [ "$rc" -lt "$4" ] && rc=$4; }

# --- identity first: compare the key the console offers with the recorded fingerprint
offered=$(ssh-keyscan -T 6 -t ed25519 "$THEA_HOST" 2>/dev/null | ssh-keygen -lf - 2>/dev/null | awk '{print $2}')
pinned=$(ssh-keygen -lf "$THEA_HOSTKEY_FILE" 2>/dev/null | awk '{print $2}' | head -1)
l0=""
if [ -z "$offered" ]; then bad UNKNOWN "L0 ssh" "no answer on port 22 (is Pandory Services running?)" 2
elif [ "$offered" != "$THEA_FINGERPRINT" ] || [ "$pinned" != "$THEA_FINGERPRINT" ]; then
  bad STOP "L0 identity" "host key differs from the record; not logging in" 2
else
  say OK "L0 identity" "host key matches the record"
  l0=$(ssh -o BatchMode=yes -o ConnectTimeout=8 -o StrictHostKeyChecking=yes -o UserKnownHostsFile="$THEA_HOSTKEY_FILE" \
    "root@$THEA_HOST" 'sh -s' < "$DIR/layer0-read.sh") || bad UNKNOWN "L0 ssh" "login or command failed" 2
fi
g() { printf '%s\n' "$l0" | sed -n "s/^$1=//p"; }
if [ -n "$l0" ]; then
  say INFO "L0 kernel" "$(g kernel), up $(g uptime) s"
  for n in $(g net); do say INFO "L0 network" "$n (name:state:rx/tx errors)"; done
  g net | grep -q ':up:' || bad FINDING "L0 network" "no active network interface" 1
  for u in $(g usb); do say INFO "L0 usb" "$u"; done
  g port | grep -qx 23 && bad FINDING "L0 telnet" "port 23 listens" 1
  if g port | grep -qx 4444; then bad FINDING "L0 telnet" "passwordless root shell on port 4444" 1; else say OK "L0 telnet" "no Telnet listener"; fi
fi

# --- layer 1, through the helper that owns the token
l1=$(ssh -o BatchMode=yes -o ConnectTimeout=8 -o StrictHostKeyChecking=yes "$HELPER_SSH" \
  "python3 -I - $HELPER_CLIENT $THEA_HOST ${AGENT_PORT:-7846} $HELPER_TOKENS" < "$DIR/layer1-read.py" 2>/dev/null)
if printf '%s\n' "$l1" | grep -q '^agent=ok'; then
  say OK "L1 AmiAgent" "answers, token accepted"
  printf '%s\n' "$l1" | grep -v '^agent=' | while IFS= read -r x; do say INFO "L1 AmigaOS" "$x"; done
  a=1
else say INFO "L1 AmiAgent" "no answer (${l1:-helper not reached})"; a=0; fi

# --- correlation
if [ -z "$l0" ]; then
  if [ $a = 1 ]; then bad FINDING "correlation" "AmigaOS answers, Linux does not: look at SSH/host key, not at the network" 2
  else bad UNKNOWN "correlation" "both layers silent: power, cable or Pandory Services" 2; fi
else
  p=0; g port | grep -qx "${AGENT_PORT:-7846}" && p=1
  case "$(g emulator)$p$a" in
    111) say OK "correlation" "emulator, socket and agent agree" ;;
    *11) say OK "correlation" "socket and agent agree; emulator process not visible from here" ;;
    *10) bad FINDING "correlation" "Linux listens on the agent port but the agent does not answer: AmigaOS busy/hung, token or helper route" 1 ;;
    100) bad FINDING "correlation" "emulator runs without agent: still starting, agent not started, or bsdsocket off" 1 ;;
    000) say INFO "correlation" "Linux up, no Amiga session: normal in the firmware menu" ;;
    *) bad FINDING "correlation" "unexpected combination $(g emulator)$p$a" 1 ;;
  esac
fi
exit $rc
