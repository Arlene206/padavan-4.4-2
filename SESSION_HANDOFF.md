# Cross-session execution mandate

Continue as the same autonomous maintainer on live `main`. Recover repository state once per conversation, then implement concrete defects. Each logical task is one atomic main commit: create all blobs, one complete Git tree and one commit, then update `main` with `force=false` and `expected_sha`. Never force-push, create development branches or PRs, publish partial multi-file changes, or modify the frozen backup.

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`; development ref: `main`.
- The parent of this implementation/checkpoint is `964b9ed86b25839817f94be64f0ed5eea5d033b1`; fetch live `main` before any operation.
- Frozen archive: `backup/pre-plugin-overhaul-2026-11-14` = `72f4f157a084f8184b9597ca5bf334b8080e5807`. Never modify, recreate, rename, delete or develop from it.
- Legacy `work/*` refs are not workspaces. Closed PR #1 remains closed/unmerged; its valid AliDDNS work is already on main.
- Work loop: modify source, add focused regression, commit one complete Git tree, inspect Actions attached to that exact SHA. A PENDING run does not block independent work. Keep L3 (target firmware build, TRX verification and artifact) separate from L4 (physical router).

## Active task

The prior source fix at parent `4d5170eb7f6701414df6deb1463b5feb8e330653` addresses a runtime LAN/switch VLAN status-loss bug in `trunk/user/rc/src/net_lan.c`:
- `rc_bridge_init_inic_isolation_reset_required()` requires reset when the iNIC main interface is up and checked `mlme_radio_rt` is enabled.
- The caller previously logged `phy_isolate_inic(0)` failure as optional and returned success, dropping positive backend errno such as MTK `EOPNOTSUPP`.
- The fix preserves positive backend errno, normalizes negative errno-style failures to `EIO`, and returns a required reset failure so `restart_switch_config_vlan()` does not restore WAN forwarding after it.
- The dedicated bridge policy test and `scripts/check_bridge_init_waits.py` verify the decision and production call order.

The current source/test slice hardens deferred WAN reconnect idempotency:
- `SCRIPT_UDHCPC_WAN` is `/tmp/udhcpc.script`, a managed callback symlink published by `create_cb_links()` with exact target `/sbin/rc` and effective-UID ownership.
- `deferred_wan_connect()` previously used generic file existence as proof that WAN callbacks were active. A regular file or foreign symlink planted at this predictable pathname in sticky `/tmp` was therefore treated as an already-published callback and silently suppressed deferred WAN startup. The reconnect deadline remained pending, so repeated watchdog events could continue returning success without reconnecting.
- The new code uses `ppp_callback_link_state_with()` plus `wan_deferred_reconnect_callback_ready()`: missing link allows startup; only the exact owned `/sbin/rc` symlink suppresses a duplicate; regular-file/foreign-link collisions and lookup errors return an error without consuming the deadline.
- The GNU89 regression covers absent path, planted regular file, exact callback symlink, wrong symlink target, unknown state and invalid output. The `wan-teardown-stability` workflow compiles it with ASan/UBSan and checks production ordering.

Previously completed work that must not be re-audited without new evidence:
- Optware mount/start/stop/revoke path validation and hook target confinement: exact-8b1bd8 Process fail-closed and Storage Hotplug checks passed.
- Optware service hooks canonicalize symlinks under mounted `/opt`, allow in-tree package links and reject outside-root targets.
- Storage Optware revoke waits for direct worker reap and process-group disappearance before restart.
- WireGuard connmark cleanup is scoped to tunnel-owned connmark rules.
- Earlier PID-file/procfs inventory work has been covered by its corresponding tests.


## Verification boundary

- Optware hook confinement: exact-8b1bd8 Process fail-closed #51958057743 and Storage Hotplug #51958057771 — SUCCESS. Closed; do not repeat audits absent new evidence.
- iNIC LAN/switch isolation: exact-4d5170 LAN bridge/wireless settle #51959169012 and RTL8367C VLAN apply #51959168946 — SUCCESS.
- Deferred callback marker fix:
  - On exact product/test SHA `9bb7954149078c4619763e2985a92e8d507344bc`, WAN interface teardown #51959493448, WAN DHCP callback #51959493574, AI handoff #51959493362, Process inventory #51959493366, workflow-size guard #51959493553, DNSMasq lifecycle #51959493357, router-mode NVRAM #51959493658 and NVRAM transaction audit #51959493416 — SUCCESS.
  - WAN route operation #51959493338 initially failed only because `scripts/check_wan_deferred_watchdog_status.py` still expected the removed generic file-existence check. The checker was updated in `608b41f9dfc0803c52925e318ca83042f29c2b7e`; its exact-head WAN route run #51959884422 was IN_PROGRESS at the last poll, compiling/running later IPv6 gateway-route tests after the deferred-watchdog test.
  - Process inventory and lifecycle fail-closed #51959493548 — FAILURE at a stale workflow source assertion: `.github/workflows/process-lifecycle-regression.yml` expected log text `optional iNIC isolation reset failed`, while the parent-4d production fix now emits `required iNIC isolation reset failed (status=%d); VLAN restart remains fail-closed`. The earlier lifecycle/sanitizer and LAN bridge checks had passed; this is a workflow contract mismatch, not a demonstrated runtime regression. This commit aligns that exact assertion.
  - XY-C1 Firmware #51959493608 on 9bb was still at Build XY-C1; TRX verification/artifact upload had not completed. No L3 result is claimed. No physical-router L4 is claimed.
- The older 4d parent switch CLI #51959168773, XY-C1 #51959168767 and HTTPD #51959168688 were superseded for current product-source qualification. Use only same-source Build + TRX verification + artifact success for L3.
- No local firmware toolchain or physical router was available. GitHub Actions provide the only claimed test execution evidence.


## Exact first action for the next GPT

1. Fetch live `main`; poll the exact-head Process inventory/lifecycle regression triggered by the iNIC assertion correction and the WAN route checker run after `608b41f`. Inspect only the first causal failure if either fails; the current source fix should be validated by its exact sanitizer/contract Actions.
2. Continue polling XY-C1 Firmware #51959493608 on production source SHA `9bb7954149078c4619763e2985a92e8d507344bc` through Build, TRX verification and artifact upload. L3 requires all three SUCCESS on the same product source SHA; no physical L4 is claimed.
3. Continue a distinct caller-backed P1 RC/PID 1 startup-result or network/wireless/router-state defect from `REFACTOR_ROADMAP.md`. Do not repeat completed Optware hook confinement, PID-file/procfs, WireGuard connmark, iNIC isolation or deferred callback-marker audits.


## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Before context exhaustion, complete this check and leave an accurate first action for the next GPT. Before ending, compare live `main`, source/test baseline, exact-head Actions, validation boundary, unresolved blockers and the precise first action with this file. Inspect live repository state and record the meaningful engineering baseline, active task progress, exact-head CI state and validation boundary. If any next-session-critical fact is stale or changed, update this handoff in the same source/test milestone when possible. If every fact and the first action remain accurate, explicitly conclude the checkpoint with no file change and no commit. Keep `dev_log.md` newest-first, and update `REFACTOR_ROADMAP.md` only when module status, evidence or priority materially changes. Never create a docs-only commit merely to synchronize a SHA.
