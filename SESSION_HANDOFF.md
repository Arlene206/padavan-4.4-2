# Cross-session execution mandate

Continue as the same autonomous maintainer on live `main`. Recover repository state once per conversation, then implement concrete defects. Each logical task is one atomic main commit: create all blobs, one complete Git tree and one commit, then update `main` with `force=false` and `expected_sha`. Never force-push, create development branches or PRs, publish partial multi-file changes, or modify the frozen backup.

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`; development ref: `main`.
- The parent of this implementation/checkpoint is `964b9ed86b25839817f94be64f0ed5eea5d033b1`; fetch live `main` before any operation.
- Frozen archive: `backup/pre-plugin-overhaul-2026-11-14` = `72f4f157a084f8184b9597ca5bf334b8080e5807`. Never modify, recreate, rename, delete or develop from it.
- Legacy `work/*` refs are not workspaces. Closed PR #1 remains closed/unmerged; its valid AliDDNS work is already on main.
- Work loop: modify source, add focused regression, commit one complete Git tree, inspect Actions attached to that exact SHA. A PENDING run does not block independent work. Keep L3 (target firmware build, TRX verification and artifact) separate from L4 (physical router).

## Active task

The current source change addresses a runtime LAN/switch VLAN status-loss bug in `trunk/user/rc/src/net_lan.c`:
- `rc_bridge_init_inic_isolation_reset_required()` requires reset when the iNIC main interface is up and checked `mlme_radio_rt` is enabled.
- The caller previously logged `phy_isolate_inic(0)` failure as optional and returned success. This dropped real backend errors, including the MTK backend's explicit positive `EOPNOTSUPP` for unsupported iNIC isolation.
- The fix preserves positive backend errno, maps negative errno-style failures to `EIO`, and returns the required reset failure. `restart_switch_config_vlan()` then retains first-error reporting and does not restore WAN forwarding after that failure.
- Tests cover required/not-required reset status, `EOPNOTSUPP`, `EIO`, negative status and invalid policy input. `scripts/check_bridge_init_waits.py` binds these assertions to the production call ordering.
- Modified paths in this logical slice: `trunk/user/rc/src/net_lan.c`, `trunk/user/rc/src/bridge_init_policy.h`, `trunk/user/rc/src/tests/bridge_init_policy.c`, `scripts/check_bridge_init_waits.py`, plus this handoff and `dev_log.md`.

Previously completed work that must not be re-audited without new evidence:
- Optware mount/start/stop/revoke path validation and hook target confinement: exact-8b1bd8 Process fail-closed and Storage Hotplug checks passed.
- Optware service hooks canonicalize symlinks under mounted `/opt`, allow intentional in-tree package symlinks, and reject outside-root targets.
- Storage Optware revoke waits for both direct worker reap and process-group disappearance before permitting restart.
- WireGuard connmark cleanup is scoped to tunnel-owned connmark rules.
- Earlier PID-file/procfs inventory work has been covered by its corresponding tests.

## Verification boundary

- On `8b1bd8dd4c4dbd8d1463abe3f120502003a09075`, Process fail-closed #51958057743 and Storage Hotplug #51958057771 completed SUCCESS. This closes the Optware checker and BusyBox ash regression slice; do not re-audit it absent new evidence.
- On `964b9ed86b25839817f94be64f0ed5eea5d033b1`, AI handoff documentation #51958888373 completed SUCCESS. MiniUPnP UDP #51958888349, SSDP M-SEARCH #51958888430, network/lease #51958888356, NFQUEUE #51958888461, options parser #51958888331, 802.1x #51958888350 also completed SUCCESS. MiniUPnP select descriptor #51958888380 was still IN_PROGRESS at the last poll.
- Prior AI handoff run #51958332334 on `d0c3dd644b3c03c294cb29efd18e98468695de5c` failed because the handoff lacked the exact `Before context exhaustion` phrase; the current handoff now contains the required checkpoint contract and the exact-head AI check passed on 964b.
- The LAN bridge regression workflow is triggered by the current source, policy, test and checker paths. The new exact-SHA result must be polled; do not claim PASS before it completes.
- XY-C1 run #51957297681 is tied to the older product source SHA `1d6284b4ec49b6f6e4baca50ff827d53884c995e`. L3 requires Build, TRX verification and artifact upload to pass on the same product-source SHA. No L3 or physical-router L4 result is currently claimed.
- No local firmware toolchain/device validation was available in this session. The regression source and checker were changed, but their execution result must come from the triggered GitHub Actions run.

## Exact first action for the next GPT

1. Fetch live `main`, verify that it points to the new implementation commit, and inspect exact-SHA `LAN bridge and wireless settle wait regression` Actions. If compilation, the bridge policy test, or the source checker fails, diagnose the first causal log and repair that specific regression.
2. Check the exact commit's other triggered workflows; distinguish SUCCESS, FAILURE and PENDING, and continue independent work while a run is pending.
3. Poll XY-C1 only as evidence for its recorded product-source SHA. Do not claim the new iNIC source change has L3 until a build, TRX verification and artifact upload cover that same source SHA.
4. Continue the next caller-backed P1 network/wireless/router-state or RC/PID 1 startup-result defect from `REFACTOR_ROADMAP.md`. Do not repeat completed Optware, PID-file/procfs or WireGuard connmark audits.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Before context exhaustion, complete this check and leave an accurate first action for the next GPT. Before ending, compare live `main`, source/test baseline, exact-head Actions, validation boundary, unresolved blockers and the precise first action with this file. Inspect live repository state and record the meaningful engineering baseline, active task progress, exact-head CI state and validation boundary. If any next-session-critical fact is stale or changed, update this handoff in the same source/test milestone when possible. If every fact and the first action remain accurate, explicitly conclude the checkpoint with no file change and no commit. Keep `dev_log.md` newest-first, and update `REFACTOR_ROADMAP.md` only when module status, evidence or priority materially changes. Never create a docs-only commit merely to synchronize a SHA.
