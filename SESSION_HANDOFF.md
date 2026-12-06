# Session handoff — 2026-12-06 UTC

## Current repository state

- Parent `main` for this checkpoint: `54f4d9bfbb03b482f71bb96356b402d51ba07ace`; this checkpoint is a single atomic standalone-checker + handoff commit. Fetch live `main` before subsequent writes.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`; untouched.
- Development remains main-only. No local checkout or target firmware toolchain was available; all test/build claims below come from exact GitHub Actions runs.

## Active task

Guest AP fail-closed rollback after shared guest-isolation rebuild failures.

- Production commits `78ed13fdb7fdaad35122102f6c20f9556b64d49a`, `946b363a4a35f7e2b951d37f942706eaccac2fc5`, and `1d4dff58b41ecebde6f2b2e97f62b4fd22bc1667` added guest-AP rollback for UNKNOWN link probes, isolation reapply failures during guest control, and bridge-startup isolation failure respectively.
- New production commit `54f4d9bfbb03b482f71bb96356b402d51ba07ace` closes another shared-policy case: when a one-band wireless restart fails to rebuild guest LAN isolation, rollback all available guest AP bands, not only the band restarted. `wireless_guest_restart_isolation_rollback_mask()` computes the rollback mask; the regression covers 2.4/5 GHz availability combinations and confirms no rollback on successful isolation.
- Wireless #47592744213 on exact `54f4...` passed the GNU89/ASan/UBSan policy tests and guest-isolation aggregation, then failed because the standalone checker referenced undefined `guest_test` instead of its existing `regression` binding. Commit `8ed2fa4b60570ea0e26a61bc0f15b42992443daa` corrected the identifier; its exact Wireless run #47592886474 PASS. This checkpoint fixes the AI-handoff checker contract by restoring the required exact heading `## Active task`. No product C source changes in these two checker/docs commits.
- Prior checker hardening remains: `1a460db2836782cfbf9c689ec2a9c8092f4cf313` asserts exact propagation of `guest_isolation_status != 0` through the normalized `init_bridge()` call.

## Verification boundary

- Exact SHA `1a460db2836782cfbf9c689ec2a9c8092f4cf313`: Wireless #47592484264 PASS; Process inventory/lifecycle umbrella #47592484248 PASS; HTTPD #47592484292 PASS; 802.1x #47592484245 PASS; AI docs #47592484291 PASS; MiniUPnP select #47592484219 PASS; UDP framing #47592484270 PASS; MiniUPnP NFQUEUE #47592484295 PASS.
- Exact checker-fix SHA `8ed2fa4b60570ea0e26a61bc0f15b42992443daa`: Wireless #47592886474 PASS; HTTPD #47592886435 PASS; 802.1x #47592886613 PASS; MiniUPnP select #47592886448 PASS; UDP framing #47592886495 PASS; NFQUEUE #47592886418 PASS. Process umbrella #47592886564 was IN_PROGRESS at last poll. AI docs #47592886477 failed solely because this handoff's active-task heading was descriptive rather than the exact required `## Active task`; this checkpoint fixes the heading.
- Production SHA `946b363a4a35f7e2b951d37f942706eaccac2fc5`: XY-C1 #47591497237 COMPLETE SUCCESS through production-input detection, Build, TRX verification and artifact upload. This is L3 build evidence for that snapshot only.
- The newer production SHA `1d4dff58b41ecebde6f2b2e97f62b4fd22bc1667` added bridge-startup rollback for already-running guest APs. XY-C1 #47592066763 remained in progress at last poll.
- On production SHA `54f4d9bfbb03b482f71bb96356b402d51ba07ace`: Wireless #47592744213 FAILED only at the undefined checker identifier described above; Process lifecycle inventory #47592744313 PASS; AI handoff docs #47592744329 PASS; wireless restart NVRAM marker #47592744278 PASS; USB modem identity #47592744235 PASS; iNIC signal lifecycle #47592744247 PASS; AP/router checked consumer #47592744267 PASS; workflow-size guard #47592744273 PASS; watchdog signal lifecycle #47592744421 PASS; NVRAM audit #47592744237 PASS; HTTPD #47592744277 PASS. Process umbrella #47592744226 failed at the same old checker `NameError`. XY-C1 #47592744220 remained IN_PROGRESS at last poll.
- The exact `54f4...` XY-C1 run is the current L3 candidate because it includes the newest production C changes. Do not claim L3 for `54f4...` until #47592744220 completes firmware Build + TRX + artifact successfully.
- No physical router validation was performed. Hardware L4 remains NOT VERIFIED.

## Exact first action for the next GPT

Fetch live `main`, verify AI docs on this exact heading correction, and inspect the Process umbrella #47592886564 result. Poll production XY-C1 #47592744220 on `54f4...` for Build/TRX/artifact; continue source work while pending. All workflow conclusions must match their exact `head_sha`. Do not claim L3 for `54f4...` before #47592744220 passes Build/TRX/artifact; do not claim hardware L4 without physical-router validation.

# Cross-session execution mandate

Use one complete Git tree and one commit per logical multi-file task, then update `main` with a non-forced compare-and-swap using the exact expected parent SHA. Use small atomic commits; one atomic main commit per multi-file logical slice. Never create half-finished file-by-file commits, force-push, create development branches, or use pull requests. Never touch the frozen backup. Continue source repair, GNU89/sanitizer tests, commit, and exact-SHA Actions validation across conversations. Before context exhaustion, finish the current safe slice and update the handoff only when checkpoint facts materially change.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Every session MUST inspect the live repository state, active task, relevant exact-head Actions, validation boundary, blockers, and exact first action before ending. If all of these facts are already accurate, explicitly conclude the checkpoint with no file change and no no-op commit. Record a changed relevant exact-head Action result when it changes the active validation gate or next action.
