# SESSION HANDOFF — 2026-12-25 (runtime remote VPN listener containment)

## Cross-session execution mandate

Continue the same development workstream on `main` only. The startup protocol, branch inventory, and protected-backup check were completed earlier in this conversation; do not repeat them without new drift evidence. For each logical slice, modify source and regression coverage, run available tests, create all changed blobs plus one complete Git tree and one atomic main commit, then advance `main` with `force=false` and `expected_sha`. Never force-push, publish partial commits, use a work branch, or create a PR. Inspect push Actions for the exact resulting SHA. PENDING checks do not block independent work; triage every relevant failure. Keep the log newest-first and update this handoff only when the next action or validation boundary changes.

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`.
- Active branch: `main`; base SHA for this source slice: `888057691a6336a033b3c28c26a4300751d3154a`; resulting commit is THIS COMMIT.
- Protected backup: `backup/pre-plugin-overhaul-2026-11-14` at `72f4f157a084f8184b9597ca5bf334b8080e5807`; never modify, merge from, or delete it.
- Startup recovery and branch/PR inventory were completed once earlier in this conversation. Do not repeat broad audit without new drift evidence.

## Active task

- Runtime security gap: protected-listener revocation stopped administrative services but omitted VPN Server and WireGuard. WireGuard direct start/restart bypassed common remote authorization; VPN Server AP/disabled/reapply paths could preserve or relaunch stale remote listeners.
- THIS COMMIT adds immutable-boot + current-router-mode + current-core-firewall authorization for remote VPN listeners, revokes VPN Server/WireGuard on denial, guards WireGuard start/restart and VPN Server start/reapply, and ensures VPN Server AP/disabled start/restart/reapply paths tear down stale listener state.
- Added GNU89 policy truth-table tests and a Python source-integration checker wired into Firewall Startup push/pull_request workflows. Exact-head Actions for THIS COMMIT are the immediate next verification boundary.
- Main advanced from `bb62e719ce9f11c083e7f150e08f9c0e40595c00` to `888057691a6336a033b3c28c26a4300751d3154a` with a fast-forward process-checker/handoff repair; those changes are preserved.

## Completed source slice

- `d28183aa3add19ea0370a20f01976090298bfcd7` added strict PPPoE manual-mode policy `rc_wan_nvram_pppoe_manual_mode_status()` and GNU89 regression cases for modes 0/1/2, invalid negative/out-of-range values, read errors, and NULL output.
- `5247f7a9aebcea33734e8e62bb610efc7170ccb9` expanded the WAN DNS source checker so it checks the complete PPPoE read-failure branch instead of a fixed 600-character window. Exact-head WAN route run `51815346088` on `6e802d44dce59ff80b76dce0a6b2d7d3b612aa6b` passed.
- `6e802d44dce59ff80b76dce0a6b2d7d3b612aa6b` moved one validation call into the USB modem RAS branch and removed a duplicate from regular PPP. Both PPPoE paths now validate before AP-client wait/underlay setup; PPTP/L2TP compatibility is retained.
- This handoff's commit fixes only two misspelled references in `scripts/check_modem_wan_start_status.py`: `ppppoe_manual_mode_call` -> `pppoe_manual_mode_call`. The failure was caught by Firewall Startup run `51815346282`, job `160189620716`, step 26. The C UPnP/firewall restart regression and modem policy binary passed before the Python checker raised NameError.

## Verification boundary

- Base SHA `bb62e719ce9f11c083e7f150e08f9c0e40595c00`: Firewall Startup `51817566061` PASS; Process lifecycle `51817565888` failed only at a stale WAN auth checker assertion; XY-C1 Firmware `51817565918` was still IN_PROGRESS at its Build step.
- Process checker repair SHA `888057691a6336a033b3c28c26a4300751d3154a`: Process inventory/lifecycle run `51818212468` was IN_PROGRESS at the last poll. This repairs the checker failure but is not the production-source L3 boundary.
- PPPoE token-checker SHA `a5582be446ac353a892052a457409d87d19de978`: Firewall Startup `51816499575`, USB modem `51816499508`, AI docs `51816499665`, WAN route `51816499657`, WAN DHCP `51816499647`, 802.1x `51816499706`, HTTPD auth `51816499515`, and Process lifecycle `51816499569` passed; XY-C1 `51816499562` was still in progress at last poll.
- Production L3 for later PPPoE/WAN-auth changes remains unverified until Build, TRX verification and artifact upload pass on one exact production SHA. Prior unrelated L3 evidence applies only to `ad98e691414f32d92007b0e7bc2c6fb87741e26f`, artifact `17858549356`, SHA-256 `17a1d0d45dd429e2cd9926c45acb6c60726df6ad6e167b8da32f75933959a875`.
- Physical router testing was not performed; L4 remains NOT VERIFIED. No local checkout/tests were available in this environment.

## Exact first action for the next GPT

1. Fetch live `main` and exact `push` Actions for THIS COMMIT. Confirm the GNU89 firewall policy regression and `scripts/check_firewall_remote_service_revocation.py` pass; inspect logs and fix any demonstrated failure.
2. Poll Process lifecycle run `51818212468` on base `888057691a6336a033b3c28c26a4300751d3154a` and XY-C1 run `51817565918` on `bb62e719...`; inspect the exact Build/TRX/artifact boundary. L3 requires all firmware stages on one exact production SHA.
3. Review other remote service paths (especially ZeroTier and optional remote proxies) for proven start/revocation bypasses, with caller-backed regression coverage only.
4. Continue the highest remaining P1 roadmap task while unrelated checks are pending. Keep hardware L4 NOT VERIFIED until physical testing; never touch the protected backup.

## Stop conditions

Before handing off, ensure the live handoff contains exact active SHA, validation result, blockers, and the next concrete code action. Record any code/documentation commit in `dev_log.md`; never add a documentation-only commit solely to record CI completion. Do not claim production build or hardware success beyond exact evidence.


## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Every session MUST inspect the live repository state and compare it with this handoff before ending or handing off. Verify the meaningful source baseline, active task/progress, relevant exact-head Actions state, validation boundary, unresolved blockers, and exact first action. If any next-session-critical fact is stale or missing, update this handoff in place. If all facts and the first action remain accurate, explicitly conclude the check with no file change and no commit. Before context exhaustion, finish the current safe slice, atomically commit it, inspect exact-SHA Actions, and preserve the next concrete action.
