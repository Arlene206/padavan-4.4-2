# Session Handoff

# Cross-session execution mandate

Continue as the same maintainer on live `main`. Use one atomic main commit per logical source/test milestone. Startup recovery was completed once in this development stream; do not repeat the broad audit. Keep making bounded source/test changes, atomic commits, and exact-SHA Actions checks. A PENDING workflow is not a gate on independent work. Do not ask the user what to do next.

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`. Current live `main`: `2736f74ccca330b063dd0090d3f8a10fc7411515` (`fix(infosvr): normalize restart stop errno`), parent `cab0f83567412f670335b1332bb798da12d0ffbe`. Fetch the live ref before every write.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`. It remains read-only and must never be updated.
- Startup protocol, bootstrap prompt, development protocol, handoff records, and branch states were restored once. Recovery is complete.
- PR #1 remains closed/unmerged and stale. Do not use, advance, or delete legacy `work/*` refs.
- Keep GNU89, MIPS/uClibc, ABI/board compatibility, startup order, protected-listener authorization, process identity, rollback, and fail-closed semantics intact.
- `dev_log.md` currently has 39 dated records and is 42,903 characters; the new entry below brings it to 40. It remains well below the 120-record / 384-KiB rotation guard. The existing archive index and archived parts through `part-096` remain unchanged; do not rotate.
- `REFACTOR_ROADMAP.md` and its whole-repository module status remain the canonical queue/dashboard. The InfoSVR row was refreshed to current exact-SHA L2 evidence; do not broadly rewrite historical module rows.

## Active task

- Latest current-main production change: `trunk/user/rc/src/services.c::restart_infosvr_unlocked()` now clears stale `errno` immediately before `stop_infosvr_unlocked()`, captures and normalizes the stop result through `infosvr_lifecycle_stop_errno()`, and keeps that primary cause available across process-inventory and diagnostic paths. It only launches a replacement when complete process inventory confirms the prior daemon is absent; an uncertain/running state remains fail-closed.
- The change is accompanied by `trunk/user/rc/src/tests/infosvr_lifecycle_errno_policy.c` regression cases for errno surviving logging, EIO fallback when a stop failure has no errno, stop-status normalization, and preservation across later process scan/lock cleanup. `scripts/check_infosvr_lifecycle.py` checks the actual stop/reset/capture/restart ordering.
- Earlier IPv6 follow-up `6a6a90a4907d241837a9244e63e0290804fa51d6` preserves the first status and errno through `full_restart_ipv6()`; subsequent commits `f5cfa898bd6812b2962dabdbc1e141acd69cc34e`, `4877df0dd023f467cbfb2317208967040855eff8`, `a6f4d72a97bc87432728f334d29dbef2667b089f`, and `cab0f83567412f670335b1332bb798da12d0ffbe` corrected related preflight and cross-workflow contracts. Do not reopen those closed paths without new reproducible evidence.
- Continue the first distinct caller-backed P1 task in `REFACTOR_ROADMAP.md` (RC/PID 1 startup-result propagation, then service lifecycle/rollback). The previous broad source review did not establish another safe production defect; do not invent changes or make checker-only churn without a concrete failing contract.

## Verification boundary

- Exact current-main SHA `2736f74ccca330b063dd0090d3f8a10fc7411515`: **46 push workflow runs total; 44 PASS, 0 FAIL, 2 IN_PROGRESS** at this checkpoint.
- Relevant exact-head passes:
  - InfoSVR packet/signal lifecycle #52738167205 — PASS.
  - Process inventory and lifecycle fail-closed umbrella #52738167191 — PASS; its complete job includes all compiled PID 1, service-start aggregation, process-inventory, notification, watchdog-module, and lifecycle regressions.
  - Repository process lifecycle inventory audit #52738167361 — PASS.
  - WAN route operation status #52738166925 — PASS.
- Exact-head pending workflows:
  - XY-C1 Firmware Validation #52738167058, job #163224410268 — IN_PROGRESS at `Build XY-C1`; all preceding input/source checks completed successfully. Current-source L3 is not verified until the same SHA completes Build, TRX verification, and artifact upload successfully.
  - Wireless DBDC production cross-build #52738167282 — JCG-Q10Pro / MT7915 job #163224410724 completed Build, TRX verification, and artifact upload successfully; JCG-836PRO / MT7615 job #163224411390 remains IN_PROGRESS at `Cross-build firmware`.
- No current-head workflow failure was observed. Continue independent work while these runs are pending; if any finishes failed, inspect its exact job log and fix only the actual cause.
- No local firmware build or physical-router test was performed in this connector-only pass. Hardware/router L4 remains NOT VERIFIED.

## Exact first action for the next GPT

Fetch the live `main` ref, then poll exact-SHA runs #52738167058 and #52738167282 (including their jobs) for state changes. Do not wait idle: continue the first still-open caller-backed P1 item in `REFACTOR_ROADMAP.md`, tracing the production caller, return/status aggregation, errno capture, and rollback before editing. Add a GNU89 regression for any proven defect, make one atomic main commit, and inspect Actions for that exact new SHA. Do not repeat startup recovery or the completed broad process audit.

## Mandatory handoff checkpoint — end-of-session accuracy

Every session MUST perform a handoff checkpoint before ending. Recheck live refs and relevant exact-head Actions, including PENDING-to-PASS/FAIL changes, and write down the first exact action for the next GPT. The checkpoint is mandatory; a document edit is conditional. If all checkpoint facts and the first action are already accurate, explicitly conclude the check with no file change and no commit. Do not manufacture documentation churn or no-op commits.

## Before context exhaustion

Finish the current safe slice, commit and verify it. Update this file and `dev_log.md` with the exact next task, parent/commit SHA, test and Actions state. Do not claim tests, firmware artifacts, or hardware validation that were not observed.

## Execution constraints

- Read-only recovery by default. Do not commit merely because a GPT has taken over; make source/test progress or record a material, accurate handoff change.
- For multi-file changes create every blob and a complete Git tree before one commit; update `main` non-forced with `expected_sha`. Never force push or update the frozen backup.
- If an exact-SHA Action is PENDING, continue independent work. If it FAILS, inspect the failing job and logs, fix the actual cause, retest, and commit.
- Keep regression tests GNU89-compatible. Never weaken architecture, compatibility, security, or lifecycle guarantees to satisfy a checker.
- No speculative checker rewrites: follow the production function/caller and assert its actual contract.
