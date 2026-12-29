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
- SMB fastpath refresh failure propagation was fixed in `3aa74558728c5bc8ed5ee61e84e80fd19aba5460`; earlier WAN DHCP callback, Firewall Startup, AI handoff, Process lifecycle and Process inventory gates passed on that product source.
- Samba daemon transition first-error capture was fixed at `35e4a2530985ed3eb6d5271563999855a7544afc`.
- Samba transaction checker was aligned at `a3c6fcfe9b36ad7330a0bc4145b62587a034b55c`; Samba share stability run `52530630989` passed.
- USB deferred-start checker whitespace contract was fixed at `eda988824a32544fd46d89caabf83b903e7eaef2`; USB storage hotplug run `52531218832` passed.
- Product source SHA `3aa74558728c5bc8ed5ee61e84e80fd19aba5460` has prior XY-C1 firmware build/TRX/artifact validation (run `52527718146`). It does not validate later wireless changes. No physical-router L4 claim exists.

## Active task

Product commit `488d0ef4122c4ee2c056a1eae9547da79ce84784` fixed startup-error loss in `restart_wifi_wl()` and `restart_wifi_rt()`: AP/WDS/AP-client short-circuit startup chains and primary/DBDC peer 802.1X failures returned generic rollback `-1`, discarding the initiating status and errno. The fix captures each status/errno before rollback, preserves earlier marker failure, retains established DBDC/APCLI cleanup ordering, and returns the normalized initiating status.

Two checker-only corrections at `57b36525d35cd4f2af07e72ee789395bbdfd1518` aligned the guest-isolation return check and updated the peer-start token. Its exact Actions then exposed:
- Wireless radio state `52535968486`: the inline workflow check still expected a short-circuit AP/WDS/AP-client expression instead of the new sequential status gate.
- Wireless restart NVRAM marker `52535968518`: the auth-start checker had a Python string literal split by a newline during the previous replacement.
- AI handoff `52535968560`: the handoff checkpoint text lacked the exact required sentence `The checkpoint is mandatory; a document edit is conditional.`.

During that review a real adjacent defect was confirmed: the marker failure branch still passed its result through `wireless_radio_restart_status()`, a wait/diagnostic helper that collapses any nonzero operation result to `-EIO`. Marker failures must instead preserve the callback's negative errno-style status or normalize legacy `-1` using the errno captured immediately after the callback. This change makes that mapping explicit and adds a regression for `-1/ENOSPC`; it also updates the inline source contracts to the sequenced VIF startup.

## Verification boundary

- Product/error-propagation commit: `488d0ef4122c4ee2c056a1eae9547da79ce84784`.
- Checker/handoff commit: `57b36525d35cd4f2af07e72ee789395bbdfd1518`.
- On `488d0ef...`: AI handoff `52535529546` PASS; wireless 802.1X boot rollback `52535529469` PASS; process lifecycle inventory `52535529454` PASS. Wireless state and marker runs failed at stale checker contracts as recorded above.
- On `57b3652...`: the guest-isolation checker passed, but radio state failed at the old startup expression assertion; marker failed with Python syntax error; AI handoff failed on the exact mandatory checkpoint sentence. The current commit repairs these three failures and preserves errno-style marker results.
- DBDC cross-build `52535529416` and XY-C1 firmware validation `52535529391` for the earlier product SHA were still in progress at last poll; NVRAM boundary audit `52535529445` passed on `488d0ef...`.
- No local repository checkout, host execution, MIPS toolchain run, or physical-router test is available in this connector session. Do not claim new firmware L3 or hardware L4 validation.

## Exact first action for the next GPT

1. Check exact-SHA Wireless radio state, Wireless restart NVRAM marker, AI handoff, DBDC cross-build, XY-C1, and Process lifecycle Actions for the newest `main` SHA. Read the first failing log and fix only the causal issue.
2. Continue the remaining `net_wifi.c` guest-isolation/reload/APCLI WAN reconciliation and lock/transaction error audit; implement only demonstrated defects with focused regression coverage.
3. Before context exhaustion, commit a complete safe slice and update this handoff and `dev_log.md` with exact SHA/test/CI state.

## Mandatory handoff checkpoint

At each session end inspect the live repository state, exact-head Actions, blockers, and first actionable next step. The checkpoint is mandatory; a document edit is conditional.

## Required execution rules

- Every logical fix is one atomic main commit, assembled from a complete Git tree and advanced with a non-forced expected-SHA update.
- Before context exhaustion, finish the current safe slice and leave the precise next action here.
- Modify source, add a meaningful regression, test, commit atomically, and inspect Actions attached to that exact SHA. PENDING does not block independent work.
- Never force-push or write the frozen backup branch. Fetch live `main` immediately before every write and set `expected_sha` to that head.
- Do not claim tests, commits, CI, firmware builds, artifacts, or hardware checks that were not actually completed.
