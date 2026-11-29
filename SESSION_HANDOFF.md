## 2026-11-29 — Validate wireless guest schedule syntax before arithmetic

- At parent main SHA `70c8b98d851955c0006b127a1e25252422f0a2ca`, `wireless_guest_schedule_time_allowed()` validated only string widths and then parsed all time bytes arithmetically. A seven-character date containing non-binary data or an eight-character time containing non-digits/out-of-range HHMM fields could produce an unintended guest-AP enable window.
- This atomic main commit adds exact-width validators for the seven-bit date mask and both HHMMHHMM strings, rejecting non-ASCII digits and hour/minute overflow before arithmetic. Compatibility is preserved: absent or malformed schedules continue to use the documented unrestricted default. The GNU89/Werror ASan/UBSan policy regression now covers malformed masks, letters, hour 24 and minute 60; it passed locally.
- The current change is marked THIS COMMIT in `dev_log.md`; fetch live main to resolve its resulting SHA. Exact-head iNIC source-contract and XY-C1 validation must be checked on that SHA. No L3/L4 claim is made.

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`; active development branch: `main`.
- Parent main SHA for this atomic commit: `70c8b98d851955c0006b127a1e25252422f0a2ca`. This commit contains the schedule parser, regression and source-contract changes above; fetch the live ref to obtain its exact commit SHA.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`; leave it untouched.
- Startup protocol and branch inventory were completed once in this session. Do not repeat completed bootstrap, branch comparisons, or finished audits without new evidence.

## Completed implementation

- Fixed PID 1 persisted-clock result loss in product commit `63d97c75ddb6496a75a7f96f3b633eceee2538c6`: `storage_load_time()` returns normalized errors, expected first-boot ENOENT and stale pre-baseline timestamps remain benign, first error is preserved, and `init_router()` folds real restore failures into boot DEGRADED status without stopping independent service startup.
- Added GNU89 restore-policy regression cases and source-integration assertions in `scripts/check_dev_init_boot.py`.
- Corrected the checker whitespace assertion in `1c2a9f3777d3c1a7495cb543d18e5feb06b1d1a3`.
- Validated the wireless guest schedule date mask and HHMMHHMM fields before parsing. Malformed schedules preserve the historical unrestricted fallback; the shared parser is used by both iNIC recovery and the legacy radio time check. The GNU89/Werror ASan/UBSan regression covers non-binary day masks, non-digit fields and out-of-range hours/minutes (THIS COMMIT).
- Corrected the unrelated firmware-flash scope in `scripts/check_process_lifecycle_integration.py` in `172210dedcc34df28e250574547fc381d241b4d1`: use its brace/comment/string-aware `c_function_body()` helper rather than a broad slice that included later notification-dispatch code.

## Verification boundary

- Local exact-source GNU89/Werror ASan/UBSan wireless guest schedule regression PASS for the parser and malformed-date/time cases in THIS COMMIT.
- On parent main SHA `70c8b98d851955c0006b127a1e25252422f0a2ca`, EEPROM MTD #46272333138 PASS and Process lifecycle #46272333147 PASS. XY-C1 #46272333158 was still in progress at the Build XY-C1 step; TRX verification and artifact upload were pending. Those results predate THIS COMMIT and do not verify its firmware source.
- Exact-head iNIC signal/lifecycle, AI handoff and XY-C1 Actions for THIS COMMIT must be fetched after publication. Require Build, TRX verification and artifact upload on one exact source SHA before claiming L3.
- L4 physical-router/hardware runtime remains NOT VERIFIED.

## Active task

Continue the P1 whole-repository stability queue in `REFACTOR_ROADMAP.md`, prioritizing concrete security or severe runtime defects. Do not repeat completed DHCP self-pipe, WSDD2, USB hotplug, Process inventory, MiniUPnP bounds, storage-time parser, SCUT crontab, WAN first-error, factory EEPROM exact-read, shared MTD read-status, or wireless guest schedule grammar validation. Preserve the distinction between parent-SHA Action results and current-source validation. Avoid speculative interface changes to LED/button setup calls.

## Exact first action for the next GPT

Fetch live `main`, resolve THIS COMMIT's SHA and inspect its exact-head iNIC signal/lifecycle and XY-C1 runs. The iNIC job must execute the expanded malformed-schedule GNU89 ASan/UBSan regression and source contract. Require Build, TRX verification and artifact upload on one exact source SHA before claiming L3. Then resume the P1 networkmap stability queue: inspect `trunk/user/networkmap/src/networkmap.c` and its existing parser/identity regressions for a new concrete boundary defect; do not repeat completed signal, ARP, packet-string, snapshot-output, PID-file, UDP-peer or socket-timeout work. Pending Actions must not block an independent source fix.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Every session MUST inspect the live repository state, active source SHA, exact-head CI transitions and first independent next action before ending. If all checkpoint facts and the first action are already accurate, explicitly conclude the check with no file change and no commit; do not create a no-op commit.

# Cross-session execution mandate

Continue the same authorized development work without asking what to do next or requesting repeated authorization. For each logical fix, inspect callers and error paths, add regression tests, run tests and publish one atomic main commit on the `main` branch. For multi-file changes, create all blobs, one complete tree based on the fetched main tree, and one commit with the fetched main SHA as its sole parent; update main using non-forced compare-and-swap against that exact parent. Never force-push, create development branches/PRs or modify the frozen backup. Pending Actions do not block independent tasks. Before context exhaustion, finish a safe slice, verify exact-SHA Actions and leave an accurate first next action. Never claim unrun tests, artifacts or hardware validation.
