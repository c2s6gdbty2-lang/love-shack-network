# Hardware compatibility matrix

What works with which system, by **chip and hardware ID**, not by product name. Products sold under one name can contain different chips.

✅ measured here on the real machine · 👥 reported by others, not tested here · 🧪 present in the software, not tested · ❌ does not work

## THEA1200: USB network adapters under Pandory

Linux 3.10.65, console firmware 1.0.0. Pandory v1.0 is the package of 23-12-2026, v1.1 that of 31-12-2026.

| Adapter / chip | USB ID | Pandory v1.0 | Pandory v1.1 drivers |
|---|---|---|---|
| TP-Link UE300, Realtek RTL8153, Ethernet | `0bda:8153` | ✅ in daily use | 🧪 same driver file as v1.0 |
| ULTRICS BT+AX900, AICSemi AIC8800 (Wi-Fi + Bluetooth) | `a69c:5721` → `a69c:8d80` → `368b:8d81` | ❌ no driver | ✅ **Wi-Fi works, with two extra steps**; Bluetooth not tested |
| Realtek RTL8811CU | `0bda:c811` | 👥 | 🧪 same driver file as v1.0 |
| Realtek RTL8188CUS | `0bda:8176` | 👥 | 🧪 same driver file as v1.0 |

### ULTRICS BT+AX900 in detail

Tested on 1 January 2027. The v1.1 drivers and firmware were loaded into memory only, on a running v1.0 system; nothing was installed.

| Step | Result |
|---|---|
| Switch from storage mode: `usb_modeswitch -v a69c -p 5721 -K` | ✅ **Extra step 1**: v1.1 does not do this for `5721` |
| Load `aic_load_fw` and the firmware | ✅ complete; chip reports `chip_id=7, chip_mcu_id=1` |
| Load `aic8800_fdrv` | adapter returns as `368b:8d81`, which the driver does not list: no `wlan0` |
| Add the ID: `echo "368b 8d81 ff" > /sys/bus/usb/drivers/aic8800_fdrv/new_id` | ✅ **Extra step 2**: `wlan0` appears at once |
| Scan | ✅ 17 networks, all on 2.4 GHz; no 5 GHz channels before connecting |
| Connect, WPA2, DHCP | ✅ in 2 seconds, on 5 GHz (channel 36) |
| Traffic, confirmed by the packet counters of `wlan0` | ✅ 330 of 330 pings, 25 MB in about 4 seconds, no interface errors |
| Wired Ethernet at the same time | ✅ not disturbed |

**Not tested:** a full installation of Pandory v1.1, reconnecting after a restart, AmigaOS programs over this Wi-Fi link, Bluetooth, and use for longer than about ten minutes. Both extra steps are lost when the console is switched off. Other adapters with this name, or with the same first ID, may behave differently.

**Noted:** after the request to disconnect, `wpa_supplicant` kept running at full processor load until it was stopped by hand. The cause is not known.

**A lesson from this test:** the first ping test looked perfect but had used the cable. Only the packet counters showed it. With two active connections, check which one carried the traffic.

## Related

- [THEA1200](thea1200.md)
- [Dual-layer diagnostics](../architecture/dual-layer-diagnostics.md), used for these measurements
- [Community Beta compatibility](../community-beta/COMPATIBILITY.md), per software module
- [AmiDisk compatibility](../../amiga/amidisk/docs/COMPATIBILITY.md)
