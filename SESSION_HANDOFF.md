## 2026-12-29 continuation checkpoint — current

## Current repository state

- Current `main` before this slice: `0cbb62be40bd0002f5a5fc4305ef6b4ed6fe9d57`.
- Frozen archive branch `backup/pre-plugin-overhaul-2026-11-14` remains immutable at `72f4f157a084f8184b9597ca5bf334b8080e5807`. Startup recovery and backup audit were completed earlier; do not repeat.
- The Internet probe/Router-AP same-generation snapshot fix is in `6649a0a3b21ef7bd700e369051e380949158df55`; its exact-head detect-internet signal lifecycle stability run #52461780643 passed. It is host-only verification, not a target firmware or hardware claim.
- The LAN retry source-contract whitespace correction is in `d241872af1b9a8232f91ffea5bf456ffdd6d1aad`; HTTPD run #52461993709 on current main was still IN_PROGRESS at the last poll.
- Current-head #52461993649 (PID 1 emergency shutdown) and #52461993671 (timezone environment) failed because both Python checkers still searched for the old two-argument `run_shell` declaration after production added `sigchld_handler_status`. This slice updates only those stale body-extraction selectors.
- Main-only workflow: one complete Git tree and one atomic main commit per logical task, then non-forced expected-SHA update. Re-fetch live main immediately before update. Never force push or create a work branch/PR.

## Active task

Fix stale PID 1/timezone source-contract selectors after the recovery-shell signature changed.

- Production declaration at `trunk/user/rc/src/init.c` is `run_shell(int timeout, int nowait, int sigchld_handler_status)`.
- `scripts/check_pid1_signal_contract.py` and `scripts/check_timezone_env.py` were both searching for the old two-argument signature, so each failed with `ValueError: substring not found` before substantive source assertions could run.
- Both checker selectors now use the prefix `run_shell(int timeout, int nowait,`; checks within the extracted function and production logic are unchanged.
- This four-file checker/handoff update is to be committed atomically. Replace the baseline SHA with the resulting commit SHA after the update succeeds.

## Verification boundary

- Exact new-head PID 1 emergency shutdown, timezone environment, HTTPD security and all other triggered Actions must be polled. The two stale-selector failures have not yet been confirmed fixed until new exact-SHA runs pass.
- Prior exact-head detect-internet host regression passed on SHA `6649a0a3b21ef7bd700e369051e380949158df55`.
- No target MIPS L3 build/TRX or physical-router L4 verification is asserted unless the same production SHA has successful evidence.

## Exact first action for the next GPT

Poll all Actions for the newly committed main SHA, especially PID 1 emergency shutdown, timezone environment and HTTPD security. If any substantive assertion then fails, inspect its exact job log and repair the cause. Continue with an independent source-backed defect after this CI repair; do not repeat startup recovery or closed USB-storage/wireless/firewall/IPv6/PPP reviews.

## Mandatory handoff checkpoint

Every session MUST inspect live repository state before ending. The checkpoint is mandatory; a document edit is conditional. If all facts and first action remain accurate, leave this file untouched and do not create a no-op commit.

# Cross-session execution mandate

Use one atomic main commit per logical task. Build a complete Git tree and one commit for all files, then update `main` non-forced with `expected_sha`; never expose partial multi-file state or force push. Before context exhaustion, finish and verify a safe slice, leave a factual first task for the next GPT, and keep working without asking the user what to do next.
