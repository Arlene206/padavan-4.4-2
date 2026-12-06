# Session handoff — 2026-12-06 UTC

## Current repository state

- This checkpoint advances `main` from `364c9bb870d266c51e9dd5f8224a2591392f5969` with one atomic regression-contract + handoff commit. Fetch live `main` before any further write or branch-sensitive action.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`; untouched.
- Development remains main-only. No local checkout or target firmware toolchain was available; test/build claims below are based on exact GitHub Actions runs.

## Active task

- Guest AP fail-closed behavior has progressed through three production commits: `78ed13fdb7fdaad35122102f6c20f9556b64d49a` rolls back a requested guest-AP enable after UNKNOWN radio/VIF link probes; `946b363a4a35f7e2b951d37f942706eaccac2fc5` also rolls back if guest LAN isolation cannot be reapplied during a guest control operation; `1d4dff58b41ecebde6f2b2e97f62b4fd22bc1667` extends bridge-startup rollback so an isolation failure also takes down guest APs that were already active before bridge initialization.
- `wireless_guest_bridge_startup_rollback_candidate()` preserves the narrower startup-only rollback for unrelated bridge failures, but includes any potentially active guest AP when isolation failed. `init_bridge()` passes `guest_isolation_status != 0`; rollback requests AP down, detaches possible bridge membership, verifies down, then retries isolation.
- Wireless #47592066787 on `1d4d...` first failed because the checker expected the old startup rollback helper. Commit `0d837d9143b985e1af0fd9d57baaff27677895a6` fixed that assertion. Wireless #47592244467 on `0d837...` then failed because the checker mixed whitespace-compacted and raw-source offsets. Commit `364c9bb870d266c51e9dd5f8224a2591392f5969` fixed the index comparison. On exact `364c9...`, Wireless #47592361176 PASS and HTTPD #47592361125 PASS. This checkpoint strengthens the static contract one step further by asserting the complete normalized `init_bridge()` call passes `guest_isolation_status != 0` to the rollback function. No product C source changes in this test-only slice.
- Process umbrella #47592361171 on `364c9...` remained IN_PROGRESS at the last poll; inspect its exact-head result. Earlier Process inventory inventory #47592066746 on `1d4d...` passed; Process umbrella #47592066779 failed at the old checker assertion before `0d837...`.

## Verification boundary

- Exact SHA `060e62b9f9c7f08f16306cee27b37e2e5cc746d8`: Wireless #47591762758 PASS; Process inventory/lifecycle #47591762677 PASS; HTTPD security #47591762692 PASS; AI handoff docs #47591762670 PASS; MiniUPnP select #47591762699 PASS; UDP framing #47591762666 PASS; NFQUEUE #47591762647 PASS; 802.1x signal safety #47591762739 PASS; workflow-size guard #47591762619 PASS. XY-C1 #47591762715 PASS as host-only because that commit changed no firmware production inputs; it is not L3 build evidence.
- The production-input XY-C1 run #47591497237 on `946b...` remained `completed` at last poll; no final Build/TRX/artifact result is verified.
- On production SHA `1d4d...`: AP/router #47592066571 PASS; LAN bridge/wireless settle #47592066756 PASS; Process inventory #47592066746 PASS; Wireless #47592066787 failed at the old helper assertion; Process umbrella #47592066779 failed at that assertion; XY-C1 #47592066763 remained `in_progress`, with Build XY-C1 active at last poll.
- On checker commits: `0d837...` Wireless #47592244467 failed on the offset assertion; `364c9...` Wireless #47592361176 and HTTPD #47592361125 PASS, and Process umbrella #47592361171 was IN_PROGRESS at last poll. Reconcile all queued/running workflow results only against exact `head_sha`.
- No physical router validation was performed. Hardware L4 remains NOT VERIFIED.

## Exact first action for the next GPT

Fetch live `main`, then inspect Process umbrella #47592361171 and the exact-head Wireless run triggered by this contract-only change. Ensure the normalized `init_bridge()` argument assertion passes. Continue unrelated queued source work while Actions are pending. Do not claim L3 until a production-input-changing SHA completes Build + TRX + artifact successfully; do not claim hardware L4 without physical-router validation.

# Cross-session execution mandate

Use one complete Git tree and one commit per logical multi-file task, then update `main` with a non-forced compare-and-swap using the exact expected parent SHA. Use small atomic commits; one atomic main commit per multi-file logical slice. Never create half-finished file-by-file commits, force-push, create development branches, or use pull requests. Never touch the frozen backup. Continue source repair, GNU89/sanitizer tests, commit, and exact-SHA Actions validation across conversations. Before context exhaustion, finish the current safe slice and update the handoff only when checkpoint facts materially change.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Every session MUST inspect the live repository state, active task, relevant exact-head Actions, validation boundary, blockers, and exact first action before ending. If all of these facts are already accurate, explicitly conclude the checkpoint with no file change and no no-op commit. Record a changed relevant exact-head Action result when it changes the active validation gate or next action.
