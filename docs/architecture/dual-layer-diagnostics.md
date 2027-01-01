# Dual-layer diagnostics

Some Love Shack machines run AmigaOS **on top of another operating system**. A fault can sit in either one, and each hides the other. Such a machine is therefore examined on both layers, and the results are compared.

| Layer | What | Access | Shows | Cannot show |
|---|---|---|---|---|
| **0** | Linux (Pandory) | SSH, key only | USB devices and drivers, kernel messages, network link, listening ports, processes | what AmigaOS displays or has mounted |
| **1** | AmigaOS | [AmiAgent](../../amiga/a500-pistorm/AmiAgent/), read-only, with a token | Kickstart and Workbench version, screens, screenshot, memory, files | USB devices, Linux drivers, why the network is missing |

Applies to the **THEA1200**. Machines without a host system, such as the classic Amigas, have only layer 1.

```mermaid
flowchart LR
  ADM["Management computer"] -- "SSH, host key checked" --> L0
  ADM -- "SSH" --> SRV["Retro server<br/>holds the AmiAgent token"]
  SRV -- "AmiAgent, read-only" --> L1
  subgraph THEA["THEA1200"]
    L0["Layer 0: Linux / Pandory"] --- EMU["Amiberry, bsdsocket_emu"] --- L1["Layer 1: AmigaOS"]
  end
```

**Layer 1 depends on layer 0.** AmiAgent uses the network of Linux. Without Pandory Services there is no Ethernet driver and no SSH, so both layers are silent from outside, even when Workbench runs normally on the screen.

## Comparing the layers

| Linux (SSH) | Agent port open on Linux | AmiAgent answers | Meaning | Look first at |
|---|---|---|---|---|
| yes | yes | yes | both layers healthy | – |
| yes | no | no, no emulator process | console is in its own menu | nothing: normal |
| yes | no | no, emulator runs | AmigaOS is starting, or the agent is not started | wait a minute, then the agent's start script |
| yes | yes | no | AmigaOS busy or hung, wrong token, or the server route | screen of the machine, token profile |
| refused: other host key | – | – | another USB stick, or another device | the key record. **Do not log in** |
| no | – | yes | SSH not running, network fine | Pandory Services |
| no | – | no | power, cable or Pandory Services | the machine itself |

A third, independent witness helps: the Samba log on the server shows when the console opened and closed its shares.

## Rules

1. **Identity first.** Every USB stick has its own SSH host key, recorded when the stick is made. Compare it before logging in. On a difference: stop, and find out which stick is in use. Never delete the old key just to silence the warning, and never turn host key checking off.
2. **Read only.** Diagnostics load no drivers, switch no USB modes, restart nothing and change no settings. Anything else needs separate permission from the owner.
3. **No Telnet.** Pandory can open a root shell without a password on port 4444. LSN does not use it, and the check reports it as a finding. SSH with a key is the only way in.
4. **Two separate secrets.** The SSH key stays on the management computer and the AmiAgent token on the server. Neither gives access to the other layer.
5. **Home network only.** Do not forward ports 22 or 7846 to the internet.
6. **Nothing personal in public.** Addresses, fingerprints, keys, tokens, Wi-Fi profiles and raw output stay in the private site file and private reports.

**Pandory v1.1 turns SSH and Telnet off by default.** Layer 0 then needs `SSH=on` in `Pandory/services.conf`; leave `TELNET=off`. Packages also ship with a host key that everyone has: create a new one per stick, otherwise rule 1 proves nothing.

SSH on Pandory logs in as root, so rule 2 is a working agreement on layer 0. On layer 1 AmiAgent itself refuses to write.

## Tool

[`server/dual-layer/`](../../server/dual-layer/) checks the identity, reads both layers and prints the comparison in one run.

## Evidence

Measured on the real THEA1200 on 1 January 2027, over USB Ethernet:

| Situation | Result |
|---|---|
| SSH and the agent port open at the same time, shares mounted | ✅ |
| Linux up, Workbench closed: reported as normal, confirmed by the Samba log | ✅ |
| Emulator starting, agent not yet up: reported as a finding | ✅ |
| Other fingerprint, or the key of another stick: refused before login | ✅ |
| No machine at the address: reported as unknown | ✅ |
| Full run with AmiAgent answering (Workbench 3.1, Kickstart 40.68) | ✅ both layers agree |

Not tested: a hung AmigaOS with the port still open, and a console with Telnet open.

First use: a USB Wi-Fi adapter that AmigaOS could not see at all turned out, on layer 0, to be recognised as a storage device without a Wi-Fi driver. That led to a working driver: see the [compatibility matrix](../hardware/compatibility-matrix.md).
