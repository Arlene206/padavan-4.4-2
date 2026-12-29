# Cross-session execution mandate

Continue development on `main`, one atomic main commit per logical source/test/checker slice. Recover once, then execute. Before context exhaustion, finish the current safe slice and leave an accurate handoff checkpoint. The backup branch is archival and immutable.

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`.
- Development branch: `main` only. Fetch the live ref before every write and use its exact SHA as `expected_sha`.
- Frozen backup: `backup/pre-plugin-overhaul-2026-11-14` at `72f4f157a084f8184b9597ca5bf334b8080e5807`. Never write, rename, reset, merge, prune, or delete it.
- Do not create development branches or PRs. Build all changed blobs into one complete Git tree, create one commit, and advance `main` non-forcibly with compare-and-swap.
- PR #1 is closed; its valid CA trust-store change was ported to `main` at `74b66ff960457379518d13c723c44a3515e6a228`. No PR action remains.

## Completed work carried forward

- Runtime protected-listener revocation preserves positive errno-style callback statuses. Firewall Startup Stability run `52526373202` passed 33/33 on `ac6dd04d08c30c0ad4ee546791d39fdcd4a14565`.
- SMB fastpath refresh failure propagation was fixed in `3aa74558728c5bc8ed5ee61e84e80fd19aba5460`; WAN DHCP callback, Firewall Startup, AI handoff, Process lifecycle and Process inventory gates passed on that product source.
- Samba daemon transition first-error capture was fixed at `35e4a2530985ed3eb6d5271563999855a7544afc`.
- Samba transaction checker was aligned at `a3c6fcfe9b36ad7330a0bc4145b62587a034b55c`; Samba share stability run `52530630989` passed.
- USB deferred-start checker whitespace contract was fixed at `eda988824a32544fd46d89caabf83b903e7eaef2`; USB storage hotplug run `52531218832` passed.
- Product source SHA `3aa74558728c5bc8ed5ee61e84e80fd19aba5460` has prior XY-C1 firmware build/TRX/artifact validation (run `52527718146`). This does not validate later wireless restart changes. No physical-router L4 claim exists.

## Active task

Product commit `488d0ef4122c4ee2c056a1eae9547da79ce84784` fixes error propagation in `restart_wifi_wl()` and `restart_wifi_rt()`: AP/WDS/AP-client short-circuit startup chains and primary/DBDC peer 802.1X failures returned a generic rollback `-1`, discarding the initiating helper status and errno. The fix captures status/errno before rollback, preserves an earlier reload-marker failure, retains established DBDC/APCLI cleanup ordering, restores errno after cleanup, and returns the normalized initiating status. A GNU89 policy regression and source-order assertions were added.

Initial exact-SHA Actions exposed two stale checker contracts, not a production test failure:
- Wireless radio state run `52535529470` on `488d0ef...` failed in `scripts/check_guest_lan_isolation_status.py`, which still expected the old direct `return wireless_radio_restart_status(...)` expression. Production now stores the final result, restores marker errno, and returns `result_status`.
- Wireless restart NVRAM marker run `52535529449` on `488d0ef...` failed in `scripts/check_wireless_auth_start_failure_cleanup.py`, which still searched for the old short-circuit DBDC peer-start token. The startup now sequences through `start_status` before the existing fail-closed cleanup.
- The policy executable, AP-client WISP identity check, DBDC peer fail-closed check, stop-failure authenticator cleanup check, and auth-start checker checks preceding the failing assertions all passed.
- This checker-only follow-up updates those two contracts; it does not alter production source. The handoff has also been rewritten because a previous partial section splice damaged its headings and body.

After these checker contracts pass on the follow-up SHA, continue the remaining bounded `net_wifi.c` audit: guest isolation, reload, APCLI WAN reconciliation, NVRAM transactions, and operation-lock release error propagation. Do not reopen the completed AP/WDS/AP-client/authenticator startup-failure branches without new evidence.

## Verification boundary

- Product/error-propagation commit: `488d0ef4122c4ee2c056a1eae9547da79ce84784`.
- On that exact SHA: AI handoff `52535529546` PASS; wireless 802.1X boot rollback `52535529469` PASS; process lifecycle inventory `52535529454` PASS.
- On that exact SHA: Wireless radio state `52535529470` FAIL at the stale guest-isolation return-expression assertion; Wireless restart NVRAM marker `52535529449` FAIL at the stale DBDC peer-start token. This checker-only follow-up is intended to resolve both; check its exact-SHA Actions.
- Wireless DBDC production cross-build `52535529416`, XY-C1 firmware validation `52535529391`, and NVRAM transaction boundary audit `52535529445` were in progress at the last poll.
- No local repository checkout, host execution, MIPS toolchain run, or physical-router test is available in this connector session. Do not claim new firmware L3 or hardware L4 validation.

## Exact first action for the next GPT

1. Check exact-SHA Wireless radio state, Wireless restart NVRAM marker, AI handoff, DBDC cross-build, XY-C1, and NVRAM transaction Actions for the newest `main` commit. Inspect first failure logs and repair only the causal checker/source defect.
2. Continue remaining `net_wifi.c` guest-isolation/reload/APCLI WAN reconciliation and lock/transaction error audit; implement only demonstrated defects with focused regression coverage.
3. Before context exhaustion, commit a complete safe slice and update this handoff and `dev_log.md` with exact SHA/test/CI status.

## Mandatory handoff checkpoint

At each session end inspect live `main`, exact-head Actions, blockers, and the first actionable next step. The checkpoint is mandatory; a document edit is conditional on facts materially changing.

## Required execution rules

- Every logical fix is one atomic main commit, assembled from a complete Git tree and advanced with a non-forced expected-SHA update.
- Before context exhaustion, finish the current safe slice and leave the precise next action here.
- Modify source, add a meaningful regression, test, commit atomically, and inspect Actions attached to that exact SHA. PENDING does not block independent work.
- Never force-push or write the frozen backup branch. Fetch live `main` immediately before every write and set `expected_sha` to that head.
- Do not claim tests, commits, CI, firmware builds, artifacts, or hardware checks that were not actually completed.
