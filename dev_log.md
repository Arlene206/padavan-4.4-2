## 2026-12-03 05:48 CST — Gate early mdev coldplug on its configuration link

- `dev_init.sh` previously ignored the status of `ln -sf /etc_ro/mdev.conf /etc/mdev.conf` and immediately ran `mdev -s`. If link creation failed, the initial coldplug scan could proceed without the intended rule set while required device initialization still appeared successful.
- Added a required symlink helper and made failure stop boot setup before `mdev -s`. The shell regression injects a failing `ln` and proves the helper returns failure; the Python source contract verifies the required call precedes coldplug. Existing Process lifecycle path filters already cover the source, test and checker.
- Restored the exact `## Active task` handoff heading after exact-SHA AI handoff run #46976961786 identified the previous docs checkpoint's heading mismatch. This is an independent PID 1 boot-prerequisite hardening slice based on `5f3417ea7c7a0872751a796dbae6d5aec1273ce1`.
- No local shell/test/build environment was available; exact-head Process lifecycle, AI handoff and XY-C1 Actions are the validation gates. Firmware L3 and physical-router L4 are not claimed.

---

## 2026-12-03 05:40 CST — Validate aggregate WAN readiness checker on exact main SHA

- Exact-SHA commit `cbc029dea7a255e81e41d6c0ce7403758390436e` corrected the remaining embedded assertion in `.github/workflows/wan-route-status.yml`, which still required the removed `switch_vlan_setup_status`. The WAN-route workflow passed in full: #46976415097 SUCCESS, including “Verify route result propagation and cleanup ordering”.
- Other exact-SHA checks completed SUCCESS: AI handoff #46976415099, workflow-size guard #46976415062, 802.1x #46976415108, MiniUPnP select #46976415090, MiniUPnP UDP #46976415098 and NFQUEUE #46976415202.
- XY-C1 workflow #46976415321 completed SUCCESS as a host-only validation run. The production-input detector found no firmware production input changes, so Build XY-C1, TRX verification and artifact upload were SKIPPED. Firmware L3 is therefore NOT VERIFIED.
- Parent exact SHA `e912ba667cec5897e4cded4acd0fc828d86a0109` had Process lifecycle, Firewall startup and Wireless radio SUCCESS. The cbc correction changed only the WAN-route workflow and handoff docs; those parent results are not current-SHA code-build evidence.
- Source audit of remaining NVRAM legacy calls found the obvious LAN `has_lan_gw4()` helper has no in-repository caller surfaced by search, and `front_led_wan` affects LED presentation only. No source change was made without a demonstrated critical call path. No local checkout/compiler was available.

---

