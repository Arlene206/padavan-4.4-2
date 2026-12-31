## Latest checkpoint — 2026-12-31

- Live `main`: `09249c84bee73d9ecf156c54e036dccdd40a204e`. Frozen backup `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807` (unchanged; read-only). Startup recovery was already completed in the earlier handoff; do not repeat it.
- This development segment added four atomic source commits:
  - `462a8677007f8bc5cec436b2835a36f1149456d1` — preserve positive errno from WAN0 runtime/default NVRAM setup after diagnostics.
  - `9088ce3b1a75516a721eb4f994df59a7dd35ba42` — preserve errno across mandatory USB-modem selection and WAN reset failure logs.
  - `66323cf546e76e009eda2b2d44d7d833783f6393` — on service-lifecycle ESRCH, rescan the complete selector inventory so a respawned same-name process is reported as CHANGED/EAGAIN, not silently missed.
  - `09249c84bee73d9ecf156c54e036dccdd40a204e` — make any vanished networkmap snapshot member invalidate the refresh batch and trigger the caller's bounded full-inventory retry.
- Exact-head CI remains in progress: on `66323cf`, Service lifecycle ESRCH race #52887553802 and Process inventory/lifecycle #52887553811 were PENDING (their jobs queued); AI handoff #52887553819 was cancelled after the later push; XY-C1 #52887554010 was queued. On current `09249c84`, Networkmap signal lifecycle #52887752411 was queued and AI handoff contract #52887752460 was PENDING; the API returned 15 runs total (4 pending, 11 queued). No PASS or FAIL has been recorded for the two newest source slices yet.
- Host compilation was not run directly in this session; the workflows provide GNU89/ASan/UBSan regression execution. No firmware Build/TRX/artifact result or physical-router L3/L4 validation is claimed.
- Main updates used complete Git trees and non-forced expected-SHA ref updates. No force push or backup write was made.

### First task for the next session

1. Poll exact-head Actions for `09249c84bee73d9ecf156c54e036dccdd40a204e` (especially Networkmap signal lifecycle #52887752411 and AI handoff #52887752460) and the still-pending service-lifecycle regression #52887553802 on `66323cf`. On FAIL, inspect job logs and repair; on PENDING, continue an independent P1 network/WAN state-consistency slice.
2. Do not repeat the bootstrap/branch recovery or the completed PPP option audit. Keep each source slice atomic and verify Actions against its exact commit SHA.

# Session Handoff

# Cross-session execution mandate

This repository is one continuing development stream across GPT conversations. Resume from live Git history and this checkpoint; do not repeat completed audits or ask the user to choose the next task. Use one atomic main commit per logical source/test slice. For multi-file work, create all blobs, one complete Git tree and one commit, then move main with a non-forced expected-SHA compare-and-swap. Before context exhaustion, finish the current safe slice, validate its exact SHA as far as Actions permit, and leave an accurate handoff.

## Current repository state
- Repository: `Arlene206/padavan-4.4-2`.
- Live `main`: `09249c84bee73d9ecf156c54e036dccdd40a204e`.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`; read-only.
- Startup recovery was completed once. Do not repeat it absent evidence of ref movement.
- The current commit contains the networkmap partial-ESRCH retry fix; the preceding source commit contains the service-lifecycle replacement-generation fix.

## Active task
- P1 service lifecycle and rollback review: the process-name notification path now refuses to treat a missing captured PID/start-time identity as proof the entire selector disappeared. It rescans the selector inventory after ESRCH, detects an unexpected generation, and returns CHANGED/EAGAIN. Regression: `test_esrch_notification_rejects_replacement_generation`.
- P1 network/WAN state consistency: networkmap refresh now returns ESRCH whenever any captured member disappears between preflight and signal, even if another member received SIGUSR1, so `restart_networkmap_unlocked()` rescans the entire process inventory on its bounded retry path. Regressions cover both signal syscall ESRCH and disappearance during validation.
- P1 RC/PID 1 errno propagation: WAN0, USB-modem selection, and WAN reset diagnostic paths now restore the authoritative positive errno before returning to the startup normalizer. The concurrent startup changes on main were preserved.
- These changes are committed; do not reimplement them. Continue by polling their exact-SHA workflows, then inspect a new P1 WAN route/address or wireless state-consistency caller for a reproduced source defect.

## Verification boundary
- `66323cf546e76e009eda2b2d44d7d833783f6393`: service-lifecycle ESRCH run #52887553802 PENDING and process inventory/lifecycle #52887553811 PENDING at last poll; their jobs were queued. AI handoff run #52887553819 was cancelled after the subsequent push. No PASS is claimed.
- `09249c84bee73d9ecf156c54e036dccdd40a204e`: Networkmap signal lifecycle run #52887752411 queued; AI handoff contract #52887752460 PENDING. The API returned 15 push runs total: 4 pending and 11 queued. No PASS is claimed.
- No local test/build execution was performed; exact-head Actions are the intended test runners. No firmware Build/TRX/artifact or physical-router validation is claimed.

## Exact first action for the next GPT
1. Inspect the exact-head Networkmap signal lifecycle and AI handoff jobs for `09249c84bee73d9ecf156c54e036dccdd40a204e`, plus service-lifecycle run #52887553802 for `66323cf`.
2. Fix any failing check atomically; while checks remain pending, continue the P1 WAN route/address or wireless state-consistency audit without repeating the startup or PPP work.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Before ending a session, inspect the live repository/branch state and poll Actions for the latest relevant source SHA. Reconcile relevant PENDING-to-PASS/FAIL transitions and keep the first action accurate. If all checkpoint facts and the first action are already accurate, explicitly conclude the check with no file change and no no-op commit.

## Execution rules

- One logical source/test task per atomic commit. For multi-file work, create all blobs, one complete tree and one commit, then update main using `force:false` and `expected_sha`.
- Never force-push or alter the frozen backup. Never create multi-file half-commits.
- Never fabricate tests, commits, builds, firmware artifacts or hardware results.
- Continue safe, independent work while CI is PENDING; a pending check is not a stop condition.
- Do not create no-op commits or documentation-only churn when the live state, verification boundary and first action are already accurate.

## 2026-12-30 — WAN PPP TTY command-option hardening

- Current main at handoff capture: `6fb65cc241dab068f0223606baa14337d042b48c` (`fix(pppd): harden WAN options against tty commands`).
- PPP WAN custom-options policy rejects the TTY channel execution hooks `init`, `connect`, `disconnect`, `welcome`, and `pty`, plus transport selectors `notty` and `socket`. This is deliberately scoped to the WAN custom-options writer; serial/USB modem option files do not pass through this validator.
- Regression coverage includes bare and `key=value` spellings, quoted fragments that pppd `getword()` recombines, and allowed comments/ordinary LCP tuning.
- The workflow now watches `pppd/tty.c` and asserts the actual L2TP path: xl2tpd's `pppoptfile` references `/tmp/ppp/options.wanN`; L2TP does not load the PPPoE/PPTP channel plugin; `tty_init()` selects `tty_channel` before option parsing; and TTY command options dispatch through `device_script()`.
- Source commit: `6fb65cc241dab068f0223606baa14337d042b48c`.
- Exact-head Actions: PPP option value policy: PENDING (run 52859334876; ppp-option-value-policy=in_progress). Combined status contexts: no combined status contexts returned.
- Local host compilation was not run in this session; the PPP policy workflow is the regression-test execution path. Do not report tests as PASS until the exact-head workflow completes successfully.
- Backup branch `backup/pre-plugin-overhaul-2026-11-14` remains untouched.

### First task for the next session

Check Actions for source SHA `6fb65cc241dab068f0223606baa14337d042b48c`, especially `PPP option value policy`. If it is FAIL, inspect the failing job logs, fix the regression, rerun the workflow, and commit the repair atomically. If it is PENDING or no run was returned, continue an independent PPP/WAN audit rather than waiting. Do not start with another full repository audit.
