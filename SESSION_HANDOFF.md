## Latest checkpoint — 2026-12-31

- Current `main`: `dbb1de9689c38cc3ef9dfb9e738bcefbb046c7cf`. The preceding source/test validation SHA `4730c5d861dde85fdda707b28fd7e7b9b3ff7eaf` has exact-head PPP option policy #52875911373 PASS and AI handoff documentation #52875911407 PASS. All 17 push workflows on that source-validation SHA completed successfully.
- The first handoff bookkeeping commit `dbb1de9689c38cc3ef9dfb9e738bcefbb046c7cf` updated this checkpoint but its AI docs run #52876664917 FAILED because the replacement accidentally omitted the required `## Active task` section. This commit restores the required section and corrects the recorded live main SHA; no product source changed in the docs-only repair.
- PPP domain/IPv6-token issue is closed: custom `domain ipv6 :peer.example` previously primed the scanner's colon allowance, then PPPD parsed the colon value as IPCP wildcard address and changed `remote_name`. The deny rule and corrected C regression are covered by exact-head PPP PASS on `4730c5d`.
- PPPoL2TP/xl2tpd review found no active transport-channel override in the shipped Padavan path. Kernel mode binds an AF_PPPOX L2TP socket to the current tunnel/session tuple before passing its FD to `pppol2tp.so`; the PTY fallback selects a TTY instead. The PPPoL2TP device setter rejects a second channel assignment, and custom text already blocks `plugin`, interface-name and LNS-mode controls. The OpenL2TP callback hook consumes tunnel/session option IDs, but the firmware package copies only `pppol2tp.so`, not `openl2tp.so`; no shipped callback path exists to exploit those IDs. Do not add speculative ID-deny rules without a shipped caller.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14` remains `72f4f157a084f8184b9597ca5bf334b8080e5807`; startup recovery was already completed once. Continue main-only, complete-tree, expected-SHA non-force commits. XY-C1 validation on the preceding source SHA was host-only; its Build/TRX/artifact steps were skipped, and no new firmware/hardware L3/L4 claim is made.

### First task for the next session

1. Resume from the live module status matrix, not the closed PPP audit. Continue the P1 RC/PID 1 startup-result propagation review; trace one caller path and find a reproducible status/cleanup defect before changing source.
2. For each source slice, add a focused GNU89/ASan/UBSan regression and semantic workflow contract, make one atomic commit, and verify Actions for its exact `head_sha`.
3. Keep firmware L3 (Build + TRX + artifact on the same production SHA) distinct from physical-router L4; neither is established by the latest PPP host workflows.

# Session Handoff

# Cross-session execution mandate

This repository is one continuing development stream across GPT conversations. Resume from live Git history and this checkpoint; do not repeat completed audits or ask the user to choose the next task. Use one atomic main commit per logical source/test slice. For multi-file work, create all blobs, one complete Git tree and one commit, then move main with a non-forced expected-SHA compare-and-swap. Before context exhaustion, finish the current safe slice, validate its exact SHA as far as Actions permit, and leave an accurate handoff.

## Current repository state
- Repository: `Arlene206/padavan-4.4-2`.
- Live main at this checkpoint: `dbb1de9689c38cc3ef9dfb9e738bcefbb046c7cf`.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`; read-only.
- Previous source/test SHA `4730c5d861dde85fdda707b28fd7e7b9b3ff7eaf` is the tested parent of this checkpoint's documentation commits. Exact PPP policy #52875911373 PASS and AI docs #52875911407 PASS on that SHA.
- Current doc checkpoint SHA `dbb1de9689c38cc3ef9dfb9e738bcefbb046c7cf` previously failed AI handoff docs #52876664917 because `## Active task` was missing. This commit restores the section and records the actual live ref. New exact-head AI docs run must be inspected.
- Startup ref recovery completed once; do not repeat without evidence of ref movement.

## Active task
- PPP custom option audit is complete for this slice. The auth/noauth require/refuse family and `domain` are reserved; the domain regression is compiled and executed on exact PPP policy PASS.
- The PPPoL2TP channel/identity audit did not find a shipped override: XL2TPD pins a kernel PPPoX socket to the active tunnel/session before PPPD; duplicate device selection fails; the PTY fallback does not load the PPPoL2TP plugin; and Padavan's package does not install the OpenL2TP callback plugin. Do not add speculative `pppol2tp_tunnel_id/session_id` denials.
- Next source task is the P1 RC/PID 1 startup-result propagation review, selecting a caller-backed defect from the live roadmap.

## Verification boundary
- Exact PPP production/test SHA `4730c5d861dde85fdda707b28fd7e7b9b3ff7eaf`: PPP policy #52875911373 PASS; AI docs #52875911407 PASS; the 17 returned push workflows completed successfully.
- The following docs-only SHA `dbb1de9689c38cc3ef9dfb9e738bcefbb046c7cf` AI docs #52876664917 FAILED due missing `## Active task`; this correction addresses that contract violation.
- XY-C1 validation for the PPP SHA was host-only, with Build/TRX/artifact steps skipped. No MIPS firmware L3 or router hardware L4 result is claimed.

## Exact first action for the next GPT
1. Inspect this documentation repair's exact-head AI handoff docs Actions.
2. Then inspect the P1 RC/PID 1 startup-result callers and implement only a reproduced source defect with a focused regression.
3. Use one complete Git tree and one expected-SHA non-force main update per logical slice.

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
