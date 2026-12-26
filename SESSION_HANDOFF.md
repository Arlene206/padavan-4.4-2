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

- Optware hook confinement: exact-8b1bd8 Process fail-closed #51958057743 and Storage Hotplug #51958057771 — SUCCESS. This slice is closed and must not be re-audited absent new evidence.
- iNIC LAN/switch isolation: exact-4d5170 LAN bridge/wireless settle #51959169012 and RTL8367C VLAN apply #51959168946 — SUCCESS. AI handoff #51959168920 — SUCCESS.
- Deferred callback marker fix, exact product/test SHA `9bb7954149078c4619763e2985a92e8d507344bc`:
  - WAN interface teardown #51959493448 — SUCCESS. Its job passed PPPoE-MWAN lifecycle, compiled and ran the WAN teardown, DHCP stop and deferred reconnect policy regressions under GNU89/ASan/UBSan, and passed embedded source contracts.
  - WAN DHCP callback state #51959493574 — SUCCESS.
  - AI handoff docs #51959493362 — SUCCESS, including live handoff/roadmap and batched log archive integrity validation.
  - Process lifecycle inventory (SHA-specific) #51959493366 — SUCCESS; workflow file-size guard #51959493553 — SUCCESS; DNSMasq lifecycle #51959493357 — SUCCESS; router-mode NVRAM update #51959493658 — SUCCESS.
  - WAN route operation #51959493338 — FAILURE only at stale assertion in `scripts/check_wan_deferred_watchdog_status.py:192`, which still searched for the removed generic `check_if_file_exist_status(SCRIPT_UDHCPC_WAN,...)` check. The log shows preceding C compile/run and policy checks passed. The product/test change itself passed its dedicated WAN teardown and DHCP callback workflows; the source-contract checker is being aligned in this commit.
  - XY-C1 Firmware #51959493608 was IN_PROGRESS at the `Build XY-C1` step; TRX verification and artifact upload had not started. Therefore no L3 result is claimed for 9bb. Process inventory and lifecycle fail-closed #51959493548 and NVRAM transaction audit #51959493416 were also still running at the last poll.
- The older XY-C1 job #51959168767 on parent 4d was superseded; only an exact current production-source SHA with Build, TRX verification and artifact upload all SUCCESS qualifies as L3. No physical-router L4 is claimed.
- No local firmware toolchain or router was available. GitHub Actions are the only reported test execution evidence.


## Exact first action for the next GPT

1. Fetch live `main` and check the exact-head WAN route operation run triggered by the checker update. Confirm `scripts/check_wan_deferred_watchdog_status.py` validates exact `/sbin/rc` symlink identity and no longer accepts generic path existence; repair only the first genuine failing assertion.
2. Poll XY-C1 Firmware #51959493608 on exact product SHA `9bb7954149078c4619763e2985a92e8d507344bc` through `Build XY-C1`, `Verify TRX output` and artifact upload. L3 is valid only if all three pass on this same SHA. Also complete the exact-9bb Process fail-closed #51959493548 and NVRAM boundary #51959493416 runs.
3. Continue the next caller-backed P1 network/wireless/router-state or RC/PID 1 startup-result defect from `REFACTOR_ROADMAP.md`. Do not repeat completed Optware hook confinement, PID-file/procfs, WireGuard connmark, iNIC isolation or deferred callback-marker audits.


## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Before context exhaustion, complete this check and leave an accurate first action for the next GPT. Before ending, compare live `main`, source/test baseline, exact-head Actions, validation boundary, unresolved blockers and the precise first action with this file. Inspect live repository state and record the meaningful engineering baseline, active task progress, exact-head CI state and validation boundary. If any next-session-critical fact is stale or changed, update this handoff in the same source/test milestone when possible. If every fact and the first action remain accurate, explicitly conclude the checkpoint with no file change and no commit. Keep `dev_log.md` newest-first, and update `REFACTOR_ROADMAP.md` only when module status, evidence or priority materially changes. Never create a docs-only commit merely to synchronize a SHA.
