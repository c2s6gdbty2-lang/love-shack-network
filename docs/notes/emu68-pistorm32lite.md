# Emu68 on a PiStorm32 Lite with a Raspberry Pi 4B

Combination: Amiga 1200, PiStorm32 Lite, Raspberry Pi 4B (1 GB). December 2026.

| Emu68 | Result on the real machine |
|---|---|
| 1.0.7 | ❌ start jingle, then the Emu68 logo on HDMI; no further start |
| 1.0.4 (`cf4b8f9`) | ✅ starts; network and display work |

Only these versions were tried here. Other hardware can behave differently.

**The cause is not proven.** Between the two versions the FPGA firmware for the PiStorm32 Lite and the use of two Raspberry Pi 4 pins changed. Emu68 issue 264 describes a similar problem.

## What went wrong in our investigation

An earlier theory blamed the choice of kernel in the start configuration. The correction built on it did not help, and it could not have helped: it selected the very same kernel. The start jingle had already shown that this kernel was running. The quickest test, replacing only the version by one known to work, should have come first.

## Also useful

One system image downloads its activation data over FTP. The home internet connection blocked outgoing FTP (TCP port 21), so activation failed until another connection was used. If only FTP fails, test the port before you suspect the Amiga.
