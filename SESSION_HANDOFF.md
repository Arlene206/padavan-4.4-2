# Cross-session execution mandate

Continue development in one atomic main commit per logical source/test/checker slice. Recover once, then execute; before context exhaustion, leave an accurate handoff checkpoint in Git. The backup branch is archival and immutable.

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`.
- Development branch: `main` only. Current source/test baseline: `35e4a2530985ed3eb6d5271563999855a7544afc`; fetch live HEAD before every write and use exact `expected_sha`.
- Frozen backup: `backup/pre-plugin-overhaul-2026-11-14`, last confirmed at `72f4f157a084f8184b9597ca5bf334b8080e5807`. Never write, rename, reset, merge, prune or delete it.
- No development branches or PRs. Create all blobs, one complete tree, one commit, then update `main` non-forcibly with compare-and-swap.
- Closed PR #1 CA trust-store work was ported into `main` at `74b66ff960457379518d13c723c44a3515e6a228`.

## Completed this session

### Runtime protected-listener revocation errno

The runtime listener stop helper now preserves positive errno-style callback statuses. Exact-head Firewall Startup Stability passed 33/33 on `ac6dd04d08c30c0ad4ee546791d39fdcd4a14565` (run `52526373202`); AI handoff `52526373224`, Process lifecycle `52526373419`, Process inventory/lifecycle `52526373170`, and NVRAM `52526373220` passed on that SHA.

### Bounded service-stop return-contract audit

Verified the shared stop errno normalizer and known `kill_services()` callers in DNSMasq, MiniUPnP, Samba, FTP/DMS and grouped PID 1 teardown. No additional distinct stop-status loss was evidenced; do not repeat this audit without new evidence.

### SMB fastpath status propagation

Commit `3aa74558728c5bc8ed5ee61e84e80fd19aba5460` replaces the legacy void `config_smb_fastpath(1)` in `restart_all_sysctl()` with `config_smb_fastpath_status(1)`, merges its failure with `rc_first_service_start_status()`, and keeps PID 1 from acknowledging an incomplete sysctl refresh. The change includes a notification-pending regression and a WAN DHCP workflow source contract.

### USB deferred-start checker correction in progress

Commit `f1ce049db1f31c3a556c59d36f13ef229206e810` corrected one stale direct-return assertion, but exact-head run `52528866381` subsequently exposed another obsolete `return rc_first_service_start_status(..., -1)` expectation and a global-last-unlock comparison. The current workflow correction now requires the actual `result_status = rc_first_service_start_status(integrated_start_status, need_optware ? -1 : 0);` and `return result_status;`, and checks the first unlock after the integrated start call occurs before Optware launch.

### Samba daemon first-error preservation

Commit `35e4a2530985ed3eb6d5271563999855a7544afc` updates `run_samba()` to snapshot `nmbd` and `smbd` operation errno immediately, capture the post-transition checked fastpath failure, and preserve the first error at the shared `out:` path. It adds a GNU89 policy regression and source-order checks. Its Samba share stability run found a stale separate transaction-durability checker assertion; that checker is the next repair after the USB correction.

## Active task

The Samba transaction checker must reflect the different established error-capture contracts:
- `start_wins()` retains its single operation errno snapshot before transaction-lock release.
- `run_samba()` now captures each required daemon and checked fastpath error immediately, preserves the earliest nonzero `operation_errno`, and only falls back to global errno at `out:` when no earlier operation failure was saved.
- Both callers must still release the Samba transaction lock before merging cleanup status, and restore `final_errno` after diagnostics/cleanup.
- The USB deferred-start checker correction is committed in `ec1c76bf165fdb4f38f5ed53e0d83709e3471229`; its exact-head workflow was queued/in progress at the last poll.

## Verification boundary

- Product SHA `3aa74558728c5bc8ed5ee61e84e80fd19aba5460`: WAN DHCP callback stability `52527717847`, Firewall Startup Stability `52527717904`, AI handoff `52527717919`, Process lifecycle `52527717898`, and Process inventory fail-closed `52527717698` passed.
- On `3aa7455...`, XY-C1 `52527718146` passed host RC service-start and nested storage mount/unmount tests; full firmware build/TRX/artifact outcome was not confirmed and must not be claimed.
- USB hotplug on `35e4a2530985ed3eb6d5271563999855a7544afc`: run `52529607140` was still in progress at last poll. Prior run `52528866381` failed at stale stdin line 1136; this commit addresses the remaining stale return and unlock assertions.
- Samba share stability on exact SHA `35e4a2530985ed3eb6d5271563999855a7544afc`: run `52529606956` failed in `scripts/check_samba_transaction_durability.py:379`. It expected the old unconditional operation errno snapshot in `run_samba()`; the production change now captures operation errors immediately and only falls back at `out:` if no earlier error was saved. The next commit must adapt this checker without weakening lock ordering.
- No local checkout/toolchain is available. No full firmware L3/TRX or physical-router L4 resu## Exact first action for the next GPT

1. Verify exact-head Samba share stability and AI handoff Actions for this checker adaptation; inspect the first failing assertion/log if either fails.
2. Poll USB storage hotplug run `52530335641` for the preceding `ec1c76bf165fdb4f38f5ed53e0d83709e3471229` commit. If pending, check the new exact-head run triggered by this commit.
3. Then continue to the next independent service-start error boundary. Do not repeat the completed branch recovery or service-stop audit; no firmware/TRX or hardware test is claimed unless exact-head Actions complete it.

 FAILED because the rewritten handoff used markdown code formatting inside the literal required phrase `one atomic main commit`; this commit fixes the wording without weakening the validator. Other new exact-head Actions were queued/in progress.
- Product SHA `3aa74558728c5bc8ed5ee61e84e80fd19aba5460`: WAN DHCP, Firewall Startup, AI handoff, Process lifecycle and Process inventory Actions passed. XY-C1 passed the host RC startup-status and nested storage mount/unmount checks, but full firmware/TRX/artifact steps were not confirmed.
- No local checkout/toolchain is available. No full firmware L3/TRX or physical-router L4 result is claimed.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional.

At each session end inspect live `main`, relevant exact-head Actions, blockers and the first actionable next step. Update this file only when one of those facts materially changes. Do not create a no-op documentation commit for an unchanged checkpoint.

## Required execution rules

- One logical source/test/checker slice, one atomic commit: blobs → one tree → one commit → non-forced compare-and-swap.
- Modify source, test, commit and inspect Actions for the exact SHA. A PENDING run does not block independent work.
- Never force-push or write the frozen backup branch. Fetch live `main` before every write.
- Do not claim tests, commits, builds, firmware artifacts or hardware checks that were not actually performed.
