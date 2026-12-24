# SESSION HANDOFF — Padavan 4.4 maintenance

Updated: 2026-12-24

## Mandatory handoff checkpoint

Every session MUST inspect the live repository state before ending. The checkpoint is mandatory; a document edit is conditional. If the current facts and first action remain accurate, leave this file untouched and do not create a no-op commit.

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`.
- Development branch: `main`.
- Main immediately before this handoff commit: `ae0db079d67282e9855968df23be513cbdcd25c6`.
- Frozen backup: `backup/pre-plugin-overhaul-2026-11-14` at `72f4f157a084f8184b9597ca5bf334b8080e5807`; read-only, never move or rewrite.
- Changes are written as one complete Git tree and one commit, then main is updated with `force:false` and `expected_sha`. Never force-push.
- Startup recovery has been completed for this thread. On the next session, restore once from this record and verify the live refs; do not repeat prior audits.

## Active task

The active maintenance stream is process lifecycle and lock ownership hardening. The following source slices were completed in this session:

1. `c4881a8bb2de1041cea8fbc8addc25fe4b302b42` — PPPD UUCP stale-device lock serialization. A persistent sidecar flock now protects stale-PID inspection, stale-lock unlink, O_EXCL publication and PID write as one critical section. Guard validation rejects unsafe inode substitutions. LOCKLIB is unchanged.
2. `e3196cf38ff9da20dd903f67f3b643b9012c1d0b` — rp-l2tp reaps the exact pppd child if `Event_HandleChildExit()` cannot register its exit callback. The rollback kills/reaps the child before releasing PTY/session state. Added the GNU89 cleanup policy regression.
3. `33ccfa88a9a43ac0d0808d26acd21be36ce69f95` — corrected the rp-l2tp source checker to match the intended ESRCH-tolerant condition. The prior failure was checker-only; the policy compile/test had passed.
4. `9144a3ce37f7da074193dd1412d13835dd3b968b` — ebtables now waits for the exact modprobe PID, retries EINTR, validates the child exit status, and uses `_exit(127)` if exec fails. Added an injectable GNU89 regression and source checker.
5. `1d9b62a033e8bea8a14260beccf0e0a4e890c768` — extended the ebtables workflow to build and execute the packaged static binary, rather than only compiling the isolated policy test.
6. `ae0db079d67282e9855968df23be513cbdcd25c6` — repaired that full-build failure by restoring the `<netinet/ether.h>` declaration include in `useful_functions.c`; the workflow now tracks and checks this production source file.

No further source defect was proven during this session's focused review of LPRng child reaping, vsftpd wait/ptrace handling, Lua nixio, 802.1x startup child handling, and related inventory candidates. Do not repeat those reviews without new evidence. Continue with unreviewed active process-control paths only when a concrete caller/postcondition defect is established.

## Verification boundary

- PPPD commit `c4881a8`: focused PPPD bounded PID-file I/O retry run `51566692375`, workflow-size `51566692414`, 802.1x `51566692422`, process inventory `51566692430`, AI handoff `51566692406`, HTTPD security `51566692433`, and the listed MiniUPnP regression workflows passed. Its NVRAM run was cancelled; the latest descendant SHA's NVRAM workflow subsequently passed.
- rp-l2tp commit `e3196cf`: first focused run `51567189239` failed only because the static checker incorrectly expected `errno == ESRCH`; the C policy regression passed. Checker correction commit `33ccfa8` passed focused run `51567355521`. XY-C1 run `51567189518` completed SUCCESS for the earlier `e3196cf` production input.
- ebtables commit `9144a3c`: exact-child policy test, process inventory, workflow-size, AI handoff, HTTPD and NVRAM checks passed (focused run `51569269897`; inventory `51569270007`; NVRAM `51569269977`).
- ebtables full-build follow-up `1d9b62a`: focused workflow `51569874490` failed during the newly added static build because `useful_functions.c` had the Ethernet API include commented out. The isolated exact-child regression still passed. This was a real package-build compatibility issue, not a test-only issue.
- Current source SHA `ae0db079d67282e9855968df23be513cbdcd25c6`: ebtables regression and packaged static executable build `51570109552` PASS; process lifecycle inventory `51570109493` PASS; HTTPD security `51570109564` PASS; workflow-size `51570109555` PASS; AI handoff `51570109540` PASS; NVRAM transaction audit `51570109480` PASS.
- The ebtables static executable built and its `--version` command ran successfully on the GitHub Actions host. XY-C1 was successful for the earlier rp-l2tp source SHA only; no firmware build is claimed for the final ebtables source SHA, and no physical-router validation is claimed.

## Exact first action for the next GPT

Fetch the live `main` and frozen-backup refs and inspect exact-head Actions for the handoff documentation commit created after `ae0db079d67282e9855968df23be513cbdcd25c6`. Then continue process lifecycle review from the process inventory, avoiding the completed LPRng, vsftpd ptrace/wait, Lua nixio, 802.1x, rp-l2tp and ebtables slices. Any new fix must have a deterministic regression and its own small atomic commit; PENDING CI does not block independent work.

## Commit discipline

- Recover once per session; then implement source fixes, tests and exact-SHA verification without repeating completed audits.
- For each logical task, create every blob, one complete tree, and one commit whose sole parent is the observed main SHA. Update main with `force:false` and `expected_sha=<observed parent>`.
- If the expected-SHA lease fails, inspect the new head and reconcile; never force-push. Keep the frozen backup read-only.
- Keep `dev_log.md` newest-first with 20–119 dated root entries; archive the oldest 100 before adding entry 120.
- Before context exhaustion, verify live refs and exact-head Actions, then leave an accurate next action here.

# Cross-session execution mandate

Continue the same repository development across GPT conversations. Complete every production slice as one atomic main commit, with regression tests and exact-SHA Actions checks. Use one atomic main commit per logical task; no half-written multi-file commits, no force-push, no PR detours. Do not ask the user what to do next.
