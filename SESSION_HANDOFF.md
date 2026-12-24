# SESSION HANDOFF — 2026-12-24

## Live branch state

- Main at preparation: `8e6835b939c71860fc07b79f1104090a4fa22e08`. Re-fetch `refs/heads/main` before every write because the rotator may advance it.
- Frozen backup: `backup/pre-plugin-overhaul-2026-11-14` = `72f4f157a084f8184b9597ca5bf334b8080e5807`. Read-only; never update/reset/force-push it.
- This file is the concise live handoff. Older detailed checkpoints remain in `dev_log.md`, `docs/handoffs/`, and Git history; do not copy them back into this file.

## Current source changes

1. `c75dadab95ea489c99c9ce12d1574fab810fea84` — `fix(optware): serialize direct daemon hooks with teardown`.
   - Fixed a confirmed race: unmount owned global Optware lock fd 9, but service orchestration closed fd 9 for all hooks while K95 Aria2/Transmission only acquired per-daemon fd 8. A direct start could enter between teardown stop and /opt detach.
   - Added inode-validated inherited-lock identity, explicit marker-based fd 9 handoff for only managed K95 hooks, direct nonblocking global lock acquisition, global-before-daemon order, /opt mount check, and child fd close.
   - Regression and source-contract additions are in the same atomic commit.
2. `1ca5eb21703d6b792aff22305c940c937180d303` — `fix(rc): expose MiniUPnP LAN policy on non-Samba builds`.
   - Moved `miniupnpd_lan_interface_policy.h` out of the `APP_SMBD || APP_NMBD` feature guard. Unconditional MiniUPnP functions need these declarations on targets without Samba/NMB.
   - MiniUPnP source contract now protects include ordering; DBDC workflow watches `services_ex.c` and the policy header for push/PR builds.
3. `dec6304384c610dda37910a4be89a03ffae6ad60` — initial K95 dispatch-harness adaptation. Its Process Actions run failed at Aria2 start lock/action-order comparison.
4. `eb45e1a35245c012c742da53cd99d239173c9808` — corrected the storage workflow's obsolete source contract to require `optware_lifecycle_run_service` for start/rollback/stop instead of the old direct hook invocation with fd 9 closed. No storage production code changed.
5. `8e6835b939c71860fc07b79f1104090a4fa22e08` — corrected dispatch fixture event formatting and daemon-lock contention expectation, and covered global-lock release failure. This is test-only; its exact Actions are pending/in progress.

## Exact-SHA Actions snapshot

- `eb45e1a`:
  - USB storage hotplug stability `51686898706`: COMPLETED SUCCESS. All 62 test/check steps passed, including storage eject inventory and the full caller graph/lock-order contract.
  - Storage workflow syntax `51686898670`: COMPLETED SUCCESS.
  - AI handoff documentation `51686898702`: FAILED only because `SESSION_HANDOFF.md` was 68,544 bytes against the 65,536-byte limit. This checkpoint compacts the file and must be validated by a new exact-head docs run.
- `dec6304384`:
  - Process lifecycle regression `51686808361`: COMPLETED FAILURE at `Verify Optware lifecycle lock and startup/teardown regressions`; the K95 fixture reported Aria2 start lock/action-order mismatch. Do not mark fixed until the follow-up exact-SHA run passes.
- `8e6835b`:
  - Process lifecycle regression `51687036990`: IN_PROGRESS at last poll; job `159776009047`, inventory step active. Inspect the later Optware step specifically.
  - AI handoff docs `51687037061`: FAILED on the same 68,544-byte file-size guard; new compact handoff commit must produce a fresh passing run.
  - XY-C1 validation `51687037085`: queued/in progress at last poll; no firmware result yet.
- Production validation for `1ca5eb21703d6b792aff22305c940c937180d303` (same production tree carried by later test/docs commits):
  - Wireless DBDC matrix `51686480174`: IN_PROGRESS; JCG-Q10Pro job `159774214823` and JCG-836PRO job `159774215215` were both at `Cross-build firmware`. No board result, TRX verification or artifact was complete at last poll.
  - XY-C1 build `51686479961`: IN_PROGRESS at `Build XY-C1`; no TRX/artifact result yet.
  - MiniUPnP daemon lifecycle `51686480148`: COMPLETED SUCCESS.
  - Process lifecycle regression `51686480159`: FAILED at the Optware test because the harness did not yet map `/sbin/optware_lifecycle_lock.sh`; the `dec630` fixture adapted that path, then exposed the separate event-order expectation issue.
  - Other reported MiniUPnP, HTTPD, VPN, DNSMasq, WAN, Samba and network policy checks on that SHA completed SUCCESS as listed in the GitHub run history. Re-poll exact current results rather than relying on this snapshot.
- Earlier c75 storage failure `51686221895` was isolated to stale source-check assertions; its corrected equivalent passed on `eb45e1a`. c75 Process run `51686221943` initially failed because its dispatch harness lacked the new global lock helper at `/sbin/optware_lifecycle_lock.sh`.

## Next session — first task

1. Fetch live main and frozen backup once. Then poll exact-head Process lifecycle run for the latest K95 dispatch harness, starting with run `51687036990` and its Optware step. If the new run fails, inspect expected vs actual event arrays and correct only the fixture or a proven production defect. Confirm direct acquire/release, inherited-lock reuse, global contention, per-daemon contention, missing /opt, and error propagation.
2. Poll DBDC run `51686480174` for both board outcomes. Inspect the first compile error if either fails; do not mark the MiniUPnP include fix successful for firmware until both builds, TRX checks and artifacts finish.
3. Poll XY-C1 `51686479961` and the new exact-head docs action triggered by this compact handoff commit. Confirm build, TRX and artifact before any firmware PASS claim.
4. Continue an independent source-backed defect while any unrelated Actions remain PENDING. Do not wait idle or repeat the completed Optware race/ MiniUPnP include audits.

## Current repository state

- Main contains the Optware global/per-daemon lifecycle serialization and the MiniUPnP non-Samba include-scope fix.
- The Optware test harness is being corrected against real exact-SHA failures; current test commit is `8e6835b`. Do not claim its K95 regression passes until Actions confirm.
- The storage workflow source-contract update is validated by run `51686898706` on `eb45e1a`.
- No local checkout, local firmware build, router execution, or physical-hardware test was performed in this session.

## Active task

Close the K95 direct/inherited global-lock regression on the newest main SHA. Then close production build validation for the MiniUPnP include-scope correction on both DBDC boards and XY-C1.

## Verification boundary

A passing host regression/source checker is not a full firmware build. Mark firmware validation only after the exact relevant source tree builds, TRX verification succeeds, and uploaded artifacts are present and inspected. No physical-router L4 validation is claimed without hardware execution.

## Commit and verification discipline

For each logical slice, fetch all current files; create all blobs; create one complete Git tree; create one commit with the exact parent; re-read main; update with `force=false` and `expected_sha`. Never force-push, never publish partial per-file commits, and never modify the frozen backup. Check Actions against the exact commit SHA and report PENDING/FAIL/PASS accurately.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Before context exhaustion inspect live main, the frozen backup, and relevant exact-head Actions. Record any state change from PENDING to PASS/FAIL. If all facts and the next action remain accurate, explicitly conclude the checkpoint with no file change and no commit. Do not create a no-op commit.

# Cross-session execution mandate

Continue as the same developer across conversations. Preserve completed rotator work. Recover once, then implement and test. Use one atomic main commit per logical task; PENDING Actions do not block independent work. Before context exhaustion, finish a safe slice and leave the next concrete task, exact commit SHA, test results and CI state here.
