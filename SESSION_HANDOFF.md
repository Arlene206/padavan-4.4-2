# Cross-session execution mandate

Continue autonomous development on `main`. Use one atomic main commit per logical source/test/checker slice. Recover the repository once per handoff, then execute. Keep working until the current safe slice is complete and leave an accurate checkpoint before ending. The frozen backup branch is immutable.

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`.
- Checkpoint parent/main SHA: `870824e58fc564b4aa91f738094b1a521f78154f`. Fetch live `main` before every subsequent write and use non-forced expected-SHA compare-and-swap.
- Main is the only development branch. Do not force-push, create a development branch/PR, or alter the backup.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14` remains `72f4f157a084f8184b9597ca5bf334b8080e5807`.
- PR #1 is closed/unmerged; its CA trust-store fix is present on main at `74b66ff960457379518d13c723c44a3515e6a228`.
- No open repository Issues or PRs were found in the latest search.

## Active task

- No exact-head Actions failure is currently open on main. The latest source/checker defect was in `scripts/check_wireless_radio_control_error.py`: its three APCLI raw errno source markers expected positive equality, while the C regression's negative predicates correctly use `!=`. Commit `870824e58fc564b4aa91f738094b1a521f78154f` corrected the three markers; no product C/test behavior changed.
- Product IPv6 change `427451dd978f811feeb4530c4e04b98cf59d290a` fixes the destructive caller order in `full_restart_ipv6()`: LAN IPv6 configuration reset/snapshot now precedes the global address flush. Snapshot failure prevents the flush; after a successful snapshot, LAN reload is still attempted even if the flush reports an error. The callback regression covers order, failure gating, independent flush status and invalid callbacks.
- The product storage restore change `829844baef69806bf786dd87caf06c915cb2f96c` replays an active whole-device node as well as active child partition nodes during firmware-update-abort rollback, with success and first-error aggregation tests.
- Exact XY-C1 run #52621553025 on product-tree SHA `f136062044c0036fb9c47c73511f474293c11923` passed Build XY-C1 and TRX verification and uploaded artifact #18187921158. Artifact `XY-C1-firmware-f136062044c0036fb9c47c73511f474293c11923` is 13,070,264 bytes, not expired, digest `sha256:eda837c434607e7a1430b4c8868c971d0943319cded2b390f23572374069df6b`.
- Main `870824e58fc564b4aa91f738094b1a521f78154f` is three commits ahead of f136. The compare contains only `SESSION_HANDOFF.md`, `dev_log.md`, and `scripts/check_wireless_radio_control_error.py`; no product C/source file changed after the successful f136 firmware build. The built product source tree therefore matches current main.

## Verification boundary

- Exact main SHA `870824e58fc564b4aa91f738094b1a521f78154f`: 10/10 push workflows completed SUCCESS:
  - Wireless radio state #52622285280.
  - AI handoff documentation #52622285358.
  - HTTPD authentication/security #52622285331.
  - 802.1x event-loop/descriptor/RADIUS #52622285371.
  - MiniUPnP network/lease #52622285334, UDP #52622285336, select descriptor #52622285270, SSDP #52622285379, NFQUEUE #52622285475 and options parser #52622285496.
- Exact f136 SHA `f136062044c0036fb9c47c73511f474293c11923`: XY-C1 #52621553025 SUCCESS (Build, TRX verification and artifact upload). WAN route #52621553175, AI handoff #52621553037, workflow-size guard #52621553235, HTTPD #52621553104, 802.1x #52621552880, Process inventory #52621553220 and the listed MiniUPnP workflows all PASS.
- Exact descendant `debc7b940bda81ab3761264a52476971739e4d48`: IPv6 service-type run #52620670124 PASS, including all ten GNU89/Werror/ASan/UBSan regressions and the final source-order contract.
- L3 is VERIFIED for the product source tree represented by f136/current main: successful XY-C1 build, valid TRX and uploaded artifact. Physical-router boot/runtime L4 is NOT VERIFIED.
- Frozen backup remains `72f4f157a084f8184b9597ca5bf334b8080e5807`; it has not been modified.

## Audit note

- Read the remaining `detect_internet_main()` signal-dispatch path and its policy regressions. Managed signals are blocked during snapshot/dispatch, handlers only record `sig_atomic_t` state, termination takes priority, and probe-time unblocking is bounded; the current review did not establish a concrete defect, so no speculative code change was made.
- The WAN teardown pause-notification concern was checked against `detect_internet_operation_result()`: the notifier returns a normalized positive errno and restores `errno`, so `route_status_accumulate()` receives a meaningful first-error status. No patch was warranted.

## Exact first action for the next GPT

1. Start from live main and inspect a new bounded source slice in network/service lifecycle code for a demonstrable defect; add a regression before changing behavior. Do not reopen already closed IPv6 snapshot ordering, wireless M2U/APCLI checker markers, or the f136 firmware validation.
2. After each source/test/checker fix, test, create one complete Git tree and atomic commit, move main using expected-SHA non-force update, and inspect Actions for that exact SHA. Pending workflows do not block independent work.
3. Preserve the L3 result above only while product sources remain unchanged. Any later product C/config/build-input change requires a new exact-source XY-C1 Build/TRX/artifact. Physical-router L4 remains NOT VERIFIED.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Every session MUST inspect live repository state, exact-head Actions, validation boundaries, blockers, and the first concrete next task before ending.

## Required execution rules

- One logical source/test/checker slice per commit; create all blobs and one complete tree before the commit.
- Use a non-forced expected-SHA update to main. Never manufacture partial per-file commits, force-push, or modify the immutable backup.
- Never claim tests, Actions, firmware artifacts or hardware validation that were not directly observed.
- Keep `SESSION_HANDOFF.md` complete and `dev_log.md` within repository guard limits.
