# Cross-session execution mandate

Continue as the same autonomous maintainer on live `main`. Recover repository state once per conversation, then implement concrete defects. Each logical task is one atomic main commit: create all blobs, one complete Git tree and one commit, then update `main` with `force=false` and `expected_sha`. Never force-push, create development branches or PRs, publish partial multi-file changes, or modify the frozen backup.

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`; development ref: `main`.
- Main parent for the source/test slice committed with this checkpoint: `b51998e6a5f162f0e3f1697e2fc59a3469484533`. The immediately preceding source baseline is `11b05b534f5527ae583e0c3f7645b9ed7804a835`; the intermediate documentation/checker commits did not change firmware production inputs.
- Frozen archive: `backup/pre-plugin-overhaul-2026-11-14` = `72f4f157a084f8184b9597ca5bf334b8080e5807`. Preserve it exactly; do not modify, recreate, rename, delete, or develop from it.
- Legacy PR #1 is closed/unmerged. Its valid AliDDNS work is already on main. Do not use PRs for development or validation.
- All development, commits and push validation belong on `main` only. Fetch live main immediately before every write; use one full tree/commit and a non-forced expected-SHA ref update for multi-file slices.

## Engineering baseline

- The shared `rc_service_start_status_with_errno()` helper preserves the first nonzero boot result, keeps positive errno-style service statuses authoritative, and maps a negative legacy result to the operation's captured errno (or `EIO`). The GNU89 service-start policy regression in `trunk/user/rc/src/tests/service_start_status.c` covers negative-status errno propagation and first-error preservation.
- Recent PID 1 fixes already cover numerous lifecycle-lock-backed services and shell launchers (HTTPD, telnetd, SSH, VPN server, crond, networkmap, rstats, LLTD, SkipDBv2, SQM, SCUT/MentoHUST, protected listeners, and IAPPD/TPROXY). Do not repeat those completed caller reviews without new evidence.
- This checkpoint fixes the WireGuard boot call site in `start_services_once()`: both the firewall-authorized `start_wireguard()` path and firewall-rejected containment `stop_wireguard()` path can surface a shell-launcher `-1` with the cause in `errno`. PID 1 now clears and snapshots errno immediately around either call, before failure diagnostics, then uses the shared errno-aware first-error aggregator. Firewall gating, positive wait statuses, and the existing first-failure rule are unchanged.
- The dedicated `scripts/check_wireguard_boot_start.py` contract asserts errno capture before diagnostics for both branches and rejects the former raw aggregation. The existing GNU89 service-start regression remains the semantic test of the helper. `.github/workflows/wireguard-lifecycle.yml` already covers `services.c` and this checker; `.github/workflows/process-lifecycle-regression.yml` covers `services.c` and the shared status regression.

## Exact-SHA CI and validation boundary

- On the preceding source SHA `11b05b534f5527ae583e0c3f7645b9ed7804a835`, the last observed push runs included WireGuard lifecycle #51998808439 (queued), Process lifecycle inventory #51998808542 (queued), Process inventory/fail-closed #51998808115 (pending), and XY-C1 #51998808197 (queued). These were not PASS and do not validate this new source slice.
- The intervening checker-repair tip `b51998e6a5f162f0e3f1697e2fc59a3469484533` had Process inventory/fail-closed #51999015670 queued, Process inventory fail-closed race #51999015799 pending, HTTPD #51999015700 pending and AI handoff #51999015659 queued at the last poll. These are not evidence for the new WireGuard change. Re-query push Actions for the exact source/test commit created with this checkpoint; inspect failures from job logs and never infer success from ancestor or unrelated runs. A PENDING run does not block independent work.
- No local cross-toolchain build or host test command was executed in this environment. No L3 claim is made for the current production source; the older XY-C1 build evidence at production SHA `9bb7954149078c4619763e2985a92e8d507344bc` does not cover later source changes. No physical-router flash/boot or hardware L4 test was performed.

## Active task and next action

1. Validate this WireGuard slice on its exact pushed SHA: inspect WireGuard lifecycle and Process lifecycle Actions; also record the XY-C1 result separately. If a run fails, inspect the first causal failure, fix it on main, retest, and commit atomically.
2. Continue the ranked P1 RC/WAN result-propagation work with one bounded trace in `trunk/user/rc/src/net_wan.c`: inspect the `notify_run_detect_internet(60)` call inside `start_wan_internal()`, trace its helper and process-launch result convention, and determine whether a negative status with errno is lost or overwritten before the WAN first-error aggregate. Make another source/test fix only if that caller-backed defect is confirmed.
3. Keep L3 (target build, TRX verification and artifact) separate from L4 (physical router). Do not claim either without exact evidence.

## Mandatory handoff checkpoint

Before ending, compare live `main`, meaningful source/test baseline, exact-head Actions, validation boundary, blockers and the exact next action with this file. Update the handoff only when those facts materially change; do not create a follow-up SHA-synchronization commit. Keep `dev_log.md` newest-first and update the roadmap only when repository-wide module state, evidence, or priority materially changes.
