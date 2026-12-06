## 2026-12-06 — Preserve unknown NDIS interface-probe errors during WAN teardown

- Found that `stop_wan_usbnet()` used `is_interface_exist()`, which returns false for both `ENODEV` and all other probe failures. A permission or I/O error therefore skipped both modem control-session stop and `ifconfig down`, then returned success.
- Added `usb_modem_wan_interface_presence_status()`: a successful flags query means present even when the link is down; only `ENODEV` means conclusively absent; other failures preserve their errno or normalize to `EIO`.
- Updated `stop_wan_usbnet()` to use the tri-state probe and return a failure before claiming successful teardown when the interface state is unknown. Updated `launch_wan_usbnet()` similarly so a probe error is surfaced distinctly from missing NDIS metadata.
- Added regression cases for valid-but-down, ENODEV, EACCES, EIO, missing errno and invalid arguments. Extended `check_modem_wan_start_status.py` to require the tri-state calls in startup/teardown and the policy regression.
- Earlier exact-head host results: 00db DHCPv6 parser #47671360769 PASS; udhcpc #47671360641 PASS; Process inventory #47671360670 PASS; NVRAM #47671360741 PASS; USB hotplug #47671360691 PASS; HTTPD #47671360795 PASS; AI docs #47671360687 PASS. XY-C1 #47671360743 host-only; Build/TRX/artifact SKIPPED.
- XY-C1 #47670948018 for product SHA `25b081cc60dda8abb70548a2eeb7fc787fab9f53` has since completed SUCCESS; inspect its individual build steps before recording L3. Physical router L4 NOT VERIFIED.

---

