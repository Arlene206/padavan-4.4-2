# Session Handoff

# Cross-session execution mandate

Continue as the same maintainer on live `main`. Use one atomic main commit per logical source/test milestone. Startup recovery was completed once in this development stream; do not repeat the broad audit. Keep making bounded source/test changes, atomic commits, and exact-SHA Actions checks. A PENDING workflow is not a gate on independent work. Do not ask the user what to do next.

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`. Only writable branch: `main`. This checkpoint is based on parent `4877df0dd023f467cbfb2317208967040855eff8`; fetch the live `main` ref before the next write.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`. It remains read-only and must never be updated.
- Startup protocol, bootstrap prompt, development protocol, handoff records, and branch states were restored once. Recovery is complete.
- PR #1 remains closed/unmerged and stale. Do not use, advance, or delete legacy `work/*` refs.
- Keep GNU89, MIPS/uClibc, ABI/board compatibility, startup order, protected-listener authorization, process identity, rollback, and fail-closed semantics intact.
- `dev_log.md` was 40,674 characters with 37 dated headings before this checkpoint; the new entry below brings it to 38. It is below the 120-record / 384-KiB rotation guard. The existing archive index and archived parts through `part-096` remain unchanged; do not rotate now.
- `REFACTOR_ROADMAP.md` and its whole-repository module status remain the canonical queue/dashboard. Do not change the dashboard unless implementation materially changes a task's status.

## Active task

- The previous IPv6 follow-up changed `trunk/user/rc/src/net6.c::full_restart_ipv6()` to preserve the first nonzero operation status and normalized errno across cleanup/restart calls, including DHCPv6-stop failure, lock release/reacquisition, WAN restart and later diagnostics. The C policy regression for first `-1/ENOSPC` preservation passed on the earlier exact-head run.
- Follow-up commit `4877df0dd023f467cbfb2317208967040855eff8` corrected three cross-workflow consumers (DHCPv6 callback presence, IPv6 service-type, and modem/WAN checker). Two remaining stale contracts were exposed by exact-head WAN route and Process runs; this commit updates those two checks only. Product source is unchanged in this checker correction.
- Do not re-open already corrected source paths or weaken checks: callers must continue to verify the recorder, restored errno, returned first status, and absence of the obsolete aggregate helper.

## Verification boundary

- Parent `4877df0dd023f467cbfb2317208967040855eff8` exact-head push Actions: **15 PASS, 2 FAIL, 1 PENDING** at the last check. The failures were:
  - WAN route run #52736950492, step 70 `Verify route result propagation and cleanup ordering`: stale inline assertion expected `rc_first_service_start_status` in `full_restart_ipv6()`; the production code now records both status and errno through `rc_service_start_record_first_failure()`.
  - Process lifecycle run #52736950767, step 52 `Compile and run PID 1 clock initialization policy regression`: `scripts/check_dev_init_boot.py` still expected at least two old aggregate-helper calls. The preceding compile/regression work in the job completed before this source-contract failure.
- XY-C1 firmware validation run #52736950563 on `4877df0dd023f467cbfb2317208967040855eff8` was **IN_PROGRESS/PENDING** at this checkpoint. Do not claim a same-SHA firmware build/TRX/artifact pass until its final conclusion and steps are verified.
- The corrected WAN route and Process workflows are expected to rerun on this commit; check their exact new SHA runs. Hardware/router L4 remains NOT VERIFIED. No local firmware build was performed.

## Exact first action for the next GPT

Fetch the live `main` ref and inspect exact-SHA Actions for this checker-correction commit, especially WAN route and Process lifecycle. If either fails, inspect the exact failing assertion/log and repair only the actual mismatch. Once both pass, continue the first still-open caller-backed P1 item in `REFACTOR_ROADMAP.md`, following source → GNU89 regression → atomic commit → exact-SHA Actions. Do not repeat startup recovery or the completed broad audit.

## Mandatory handoff checkpoint — end-of-session accuracy

Every session MUST perform a handoff checkpoint before ending. Recheck live refs and relevant exact-head Actions, including PENDING-to-PASS/FAIL changes, and write down the first exact action for the next GPT. The checkpoint is mandatory; a document edit is conditional. If all checkpoint facts and the first action are already accurate, explicitly conclude the check with no file change and no commit. Do not manufacture documentation churn or no-op commits.

## Before context exhaustion

Finish the current safe slice, commit and verify it. Update this file and `dev_log.md` with the exact next task, parent/commit SHA, test commands and Actions states. Do not claim tests, firmware artifacts, or hardware validation that were not observed.

## Execution constraints

- Read-only recovery by default. Do not commit merely because a GPT has taken over; make source/test progress or record a material, accurate handoff change.
- For multi-file changes create every blob and a complete Git tree before one commit; update `main` non-forced with `expected_sha`. Never force push or update the frozen backup.
- If an exact-SHA Action is PENDING, continue independent work. If it FAILS, inspect the failing job and logs, fix the actual cause, retest, and commit.
- Keep regression tests GNU89-compatible. Never weaken architecture, compatibility, security, or lifecycle guarantees to satisfy a checker.
- No speculative checker rewrites: follow the production function/caller and assert its actual contract.
