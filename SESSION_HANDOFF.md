## Latest checkpoint — 2026-12-30

- Live `main`: `76690db1b7e12e56ea86c33e8612424971656060` (`docs(handoff): record WAN PPP tty policy work`). Frozen backup `backup/pre-plugin-overhaul-2026-11-14` remains `72f4f157a084f8184b9597ca5bf334b8080e5807`; do not modify it.
- Source security change under review: `6fb65cc241dab068f0223606baa14337d042b48c` blocks WAN-custom `init`, `connect`, `disconnect`, `welcome`, `pty`, `notty`, and `socket` options. GNU89 C regression compilation and ASan/UBSan execution passed in its exact-head run.
- Exact source SHA Actions: PPP option value policy run `52859334876` FAILED in the Python source-contract step at its L2TP range extraction (`ValueError: substring not found`); the C regression step PASSED. The failure is an assertion-harness bug, not a C test failure. Earlier source SHA `8f87c4ba4769e353f91712762cf3d69ef14fea1b` had a preceding `NameError` in that same source-contract step. Run `52859334786` AI handoff docs and `52859334852` workflow-size guard PASS; HTTPD run `52859334940` PASS. These are exact facts for the source SHA and docs checkpoint above.
- Important transport distinction established from source: xl2tpd is compiled with `USE_KERNEL`, but chooses kernel PPPoL2TP only when `forceuserspace` is false and an `AF_PPPOX` socket is available. Its kernel path inserts `plugin pppol2tp.so` before the LAC `file <pppoptfile>` argument; its forced/unavailable-kernel fallback attaches PPPD to a PTY, leaving `tty_channel` active. Therefore do not claim that all L2TP sessions use `tty_channel`; the WAN denylist closes the privileged TTY execution path in the userspace fallback. Serial/USB modem options remain outside the WAN custom-options validator.
- The next source-contract repair must verify both xl2tpd runtime branches and how the LAC appends its `pppoptfile`, as well as fix the launch-range selector. The prior selector looked for the first PPPoE condition before the L2TP writer block; identify the last L2TP block in the `launch_wan_pppd_locked` function and then the subsequent PPPoE branch.
- No hardware-router or firmware build result is claimed. Backup remains untouched.

### First task for the next session

Finish the L2TP channel-aware PPP workflow contract and rerun the exact SHA Actions. Do not revisit the already-passing C denylist regression or repeat the startup audit. If the corrected workflow passes, continue the next independent PPP/WAN source audit and update this checkpoint with exact SHA and CI states.

# Session Handoff

# Cross-session execution mandate

This repository is one continuing development stream across GPT conversations. Resume from live Git history and this checkpoint; do not repeat completed audits or ask the user to choose the next task. Use one atomic main commit per logical source/test slice. For multi-file work, create all blobs, one complete Git tree and one commit, then move main with a non-forced expected-SHA compare-and-swap. Before context exhaustion, finish the current safe slice, validate its exact SHA as far as Actions permit, and leave an accurate handoff.

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`; live main at checkpoint: `f286495ca3928a3d3638df413906db037bb78e10`.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`; immutable/read-only. Startup recovery and branch audit were completed once; do not repeat them.
- Preserve GNU89, MIPS/uClibc ABI, Linux 4.4 compatibility, board support, startup ordering and fail-closed semantics.
- Whole-repository module status and historical evidence are in `REFACTOR_ROADMAP.md`. Physical-router L4 is NOT VERIFIED.

## Active task

### Completed security slice — PPPD custom plugin loading blocked

- Production policy: `trunk/user/rc/src/ppp_option_value_policy.h` now rejects custom `plugin` directives after serialization/PPPD-compatible token decoding. The PPPD option table marks plugin loading privileged; its loader dynamically loads the object and invokes its initialization function.
- Regression: `trunk/user/rc/src/tests/ppp_option_value_policy.c` covers direct, equals, quote-fragment and quoted option names, plus escaped lookalikes and comment text.
- Workflow: `.github/workflows/ppp-option-value-policy.yml` verifies the forbidden-option list, test presence, actual PPPD plugin loader and trusted generated-plugin ordering.
- Commit: `f286495ca3928a3d3638df413906db037bb78e10`; exact PPP option policy Action #52855465682 PASS. Do not reopen this completed slice without a new failing test or source evidence.

## Verification boundary

- Exact `f286495ca3928a3d3638df413906db037bb78e10`: PPP option policy #52855465682 PASS; Process inventory #52855465634 PASS; AP/router #52855465678 PASS; workflow size guard #52855465657 PASS; AI handoff docs #52855465705 PASS; HTTPD #52855465736 PASS; VPN lifecycle #52855465660 PASS; WAN route status #52855465734 PASS.
- Exact-SHA Process lifecycle umbrella #52855465695, XY-C1 firmware #52855465628 and Wireless DBDC #52855465679 were still IN_PROGRESS at the last poll. NVRAM transaction boundary audit #52855465759 was CANCELLED. Recheck those existing runs before starting another overlapping equivalent job; pending CI is not a gate on independent work.
- No local toolchain build or physical-router test was run in this pass. The PPP host compilation/sanitizer execution above was performed by GitHub Actions. Firmware L3 and hardware L4 are not claimed.

## Exact first action for the next GPT

1. Continue the PPPD custom-option trust-boundary review without re-auditing the completed `plugin` fix. Trace where `tty_options` (`init`, `connect`, `disconnect`, `welcome`, `pty`, `socket`) are registered and whether they can execute through the firmware's PPPoE/PPTP/L2TP channel selection. Distinguish parsed-but-inert tty options from active command execution. Only add a deny rule if an actual production execution path is confirmed; preserve intended serial/USB-modem compatibility and add GNU89 regressions plus an exact source-contract check.
2. Keep the backup branch frozen. Continue the required modify → test → atomic commit → exact-SHA Actions loop; work on independent items while unrelated Actions are pending.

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
