## Latest checkpoint — 2026-12-31 (evening)

- This checkpoint is anchored to parent `1ef729c5a3e8c64c2d96a4b2d928e24de6e6631e`, which is a handoff-only commit; last code-bearing main commit remains `09249c84bee73d9ecf156c54e036dccdd40a204e`. The checkpoint edit itself advances `main`; at the next session start, read the live ref once and continue from it rather than assuming this parent is still HEAD.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807` (unchanged; read-only). Startup recovery was completed earlier; do not repeat it.
- Relevant atomic source commits:
  - `462a8677007f8bc5cec436b2835a36f1149456d1` — preserve positive errno from WAN0 runtime/default NVRAM setup after diagnostics.
  - `9088ce3b1a75516a721eb4f994df59a7dd35ba42` — preserve errno across mandatory USB-modem selection and WAN reset failure logs.
  - `66323cf546e76e009eda2b2d44d7d833783f6393` — on service-lifecycle ESRCH, rescan the complete selector inventory so a respawned same-name process is reported as CHANGED/EAGAIN.
  - `09249c84bee73d9ecf156c54e036dccdd40a204e` — make any vanished networkmap snapshot member invalidate the refresh batch and trigger the bounded full-inventory retry.
- Exact-head CI at last poll:
  - Service lifecycle ESRCH race #52887553802 on `66323cf`: PASS.
  - Process inventory/lifecycle #52887553811 on `66323cf`: IN_PROGRESS.
  - XY-C1 Firmware Validation #52887554010 on `66323cf`: QUEUED.
  - Networkmap signal lifecycle #52887752411 on `09249c84`: QUEUED.
  - AI handoff contract #52887752460 on `09249c84`: CANCELLED after a later push.
  - AI handoff contract #52888756108 on parent `1ef729c5a3e8c64c2d96a4b2d928e24de6e6631e`: QUEUED.
  Queued/in-progress checks are not PASS or FAIL.
- Continued P1 WAN/IPv6 review through route-flush caller behavior and native IPv6 startup/teardown. No reproducible production defect was confirmed in that slice, so no speculative source change or test-only commit was made.
- Direct host compilation was not run. No firmware Build/TRX/artifact or physical-router validation is claimed. All source commits use complete Git trees and non-forced expected-SHA ref updates; frozen backup remains untouched.

### First task for the next session

1. Poll #52888756108 for this handoff checkpoint, #52887752411 for networkmap, and #52887553811 / #52887554010 for process inventory and XY-C1. Inspect exact failing job logs; do not wait on queued jobs.
2. Continue the P1 WAN route/address and IPv6 state-consistency audit from the live ref after reading it. Avoid repeating the completed PPP option, service-lifecycle ESRCH, networkmap partial-ESRCH, and startup errno work.

# Session Handoff

# Cross-session execution mandate

This repository is one continuing development stream across GPT conversations. Resume from live Git history and this checkpoint; do not repeat completed audits or ask the user to choose the next task. Use one atomic main commit per logical source/test slice. For multi-file work, create all blobs, one complete Git tree and one commit, then move main with a non-forced expected-SHA compare-and-swap. Before context exhaustion, finish the current safe slice, validate its exact SHA as far as Actions permit, and leave an accurate handoff.

## Current repository state
- Repository: `Arlene206/padavan-4.4-2`.
- Parent at this checkpoint refresh: `1ef729c5a3e8c64c2d96a4b2d928e24de6e6631e` (handoff-only); last code-bearing commit: `09249c84bee73d9ecf156c54e036dccdd40a204e`.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`; read-only.
- Startup recovery was completed once. At the next session start, inspect live `main` once and do not repeat the recovery audit absent branch movement.
- Source tree includes the committed service-lifecycle ESRCH and networkmap partial-ESRCH fixes; this checkpoint only changes handoff documentation.

## Active task
- P1 service lifecycle: the process-name notification path rescans the selector inventory after ESRCH, detects a replacement generation, and returns CHANGED/EAGAIN instead of silently missing the respawned same-name process. Exact regression #52887553802 is PASS.
- P1 networkmap refresh: any vanished captured snapshot member invalidates the refresh batch and triggers the bounded complete-inventory retry. Exact workflow #52887752411 remains QUEUED; do not claim PASS.
- P1 WAN/IPv6 state consistency: continue reviewing route flush, startup/teardown rollback, and interface/address ownership. The current pass inspected the WAN route-flush helper/caller and native IPv6 startup/teardown without reproducing a further defect. Do not convert unverified errno hypotheses into changes.
- P1 RC/PID 1 errno propagation changes are committed; do not reimplement them. PPP custom-option hardening is closed; do not repeat that audit.

## Verification boundary
- `66323cf546e76e009eda2b2d44d7d833783f6393`: Service lifecycle ESRCH race #52887553802 PASS; Process inventory/lifecycle #52887553811 IN_PROGRESS; XY-C1 Firmware Validation #52887554010 QUEUED.
- `09249c84bee73d9ecf156c54e036dccdd40a204e`: Networkmap signal lifecycle #52887752411 QUEUED; AI handoff contract #52887752460 CANCELLED.
- `1ef729c5a3e8c64c2d96a4b2d928e24de6e6631e`: AI handoff documentation contract #52888756108 QUEUED.
- Direct host compilation was not run. No firmware Build/TRX/artifact or physical-router validation is claimed.

## Exact first action for the next GPT
1. Read the live `main` ref once, then poll #52888756108 for the handoff parent `1ef729c5a3e8c64c2d96a4b2d928e24de6e6631e`, #52887752411 for networkmap source `09249c84`, and #52887553811 / #52887554010 for source `66323cf`.
2. Repair exact-head failures from job logs. While jobs are queued/in-progress, continue the P1 WAN/IPv6 route/address ownership and rollback audit from the latest code-bearing source. Do not repeat startup recovery or completed PPP/service/networkmap slices.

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
