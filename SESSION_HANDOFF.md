# Session handoff — 2026-12-06 UTC

## Current repository state

- Parent `main` for this checkpoint: `946b363a4a35f7e2b951d37f942706eaccac2fc5`. The current commit is a checker correction for the wireless guest-isolation rollback slice; fetch live `main` again at the next takeover.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`; untouched.
- Development remains main-only. No local checkout or target firmware toolchain was available in this session; host tests and CI claims below are based on the exact GitHub Actions evidence.

## Active task

- Complete fail-closed guest AP recovery in `trunk/user/rc/src/net_wifi.c`. Production commit `78ed13fdb7fdaad35122102f6c20f9556b64d49a` rolls back a requested enable when either the main-radio or guest-VIF link probe is UNKNOWN. Follow-up production commit `946b363a4a35f7e2b951d37f942706eaccac2fc5` also rolls back when guest LAN isolation cannot be reapplied, including a guest AP that was already up before the call.
- Policy and regression are in `wireless_guest_isolation_policy.h` and `tests/wireless_guest_isolation_policy.c`: `wireless_guest_activation_unknown_requires_rollback()` and `wireless_guest_activation_isolation_failure_requires_rollback()`. The rollback requests AP down, detaches possible bridge membership, and independently verifies down.
- The Wireless action on `946b363a4a35f7e2b951d37f942706eaccac2fc5` (#47591497238) failed only at an obsolete checker assertion in `scripts/check_guest_lan_isolation_status.py` (it still expected the old two-flag rollback expression). Its compiled policy tests and earlier source checks passed. The first correction added the new rollback predicate but the exact-head run #47591620672 showed that its call spans multiple C lines, so a literal whitespace-sensitive matcher still failed. This checkpoint updates both the standalone checker and duplicate inline workflow assertion to compare whitespace-normalized function bodies. No product C source changes in this checkpoint.

## Verification boundary

- On exact source SHA `946b363a4a35f7e2b951d37f942706eaccac2fc5`, AI handoff docs #47591497248 PASS; workflow-size guard #47591497164 PASS; Process lifecycle inventory #47591497219 PASS; watchdog signal lifecycle #47591497255 PASS; iNIC signal lifecycle #47591497197 PASS; wireless restart marker #47591497191 PASS; AP/router checked-consumer #47591497214 PASS.
- Wireless radio state #47591497238 on `946b363a4a35f7e2b951d37f942706eaccac2fc5` failed at the obsolete two-flag assertion. Its rerun #47591620672 on `efe84a0c839f2af5f7bacd22870fe28b284128fc` passed earlier policy binaries but failed because the newly added predicate assertion did not normalize the production call's line break. This checkpoint updates both copies of that assertion; rerun Wireless on the resulting SHA.
- Process inventory/lifecycle #47591497167, NVRAM transaction audit #47591497226, USB modem identity #47591497228, HTTPD security #47591497212 and XY-C1 firmware #47591497237 were IN_PROGRESS at the last poll. Reconcile them only against their exact `head_sha`.
- The earlier exact e5653738213fc193eb249e8d1351e02794f37dd0 Wireless, HTTPD and workflow-size runs passed. Its XY-C1 run was host-only: production-input detector marked no firmware inputs changed, so Build/TRX/artifact were skipped. Do not use that host-only run as L3 evidence.
- No physical router validation was performed. Hardware L4 remains NOT VERIFIED.

## Exact first action for the next GPT

Fetch live `main`, then inspect the exact-head Wireless radio-state run triggered by the whitespace-normalized matcher and all remaining pending exact-head runs. If Wireless fails, inspect the first causal assertion/log and repair the actual contract without weakening runtime checks. If any run is PENDING, continue independent source work rather than waiting. Do not mark this guest-isolation slice complete until its GNU89/sanitizer regression, source contract, and exact-head Actions pass; confirm Build/TRX/artifact on a commit that actually changes firmware production inputs before claiming L3.

# Cross-session execution mandate

Use one complete Git tree and one commit per logical multi-file task, then update `main` with a non-forced compare-and-swap using the exact expected parent SHA. Use small atomic commits; one atomic main commit per multi-file logical slice. Never create half-finished file-by-file commits, force-push, create development branches, or use pull requests. Never touch the frozen backup. Continue source repair, GNU89/sanitizer tests, commit, and exact-SHA Actions validation across conversations. Before context exhaustion, finish the current safe slice and update the handoff only when checkpoint facts materially change.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Every session MUST inspect the live repository state, active task, relevant exact-head Actions, validation boundary, blockers, and exact first action before ending. If all of these facts are already accurate, explicitly conclude the checkpoint with no file change and no no-op commit. Record a changed relevant exact-head Action result when it changes the active validation gate or next action.
