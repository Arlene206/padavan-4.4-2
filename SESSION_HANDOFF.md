## Latest checkpoint — 2026-12-31

- Main parent for this test-literal correction: `4072f0835701684355d6ede0045e5ffe1e2cf6fa`; the preceding auth-policy commit added the complete auth/noauth/require/refuse denylist and matching source/workflow contracts.
- Source review of the newly inserted regression caught generator escaping errors before accepting it: embedded quote fragments had two backslashes, the comment fixture used literal backslash-`n`, and the NUL assertion used a double-backslash character constant. This follow-up fixes only those C test literals. The regression now tests actual pppd token concatenation and verifies that a line after a comment is still parsed.
- Exact PPP option policy run #52874957882 was `in_progress` at the last poll for `4072f0835701684355d6ede0045e5ffe1e2cf6fa`; it must not be treated as PASS. The exact-head PPP and AI handoff runs for this corrected commit must be checked separately.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14` remains `72f4f157a084f8184b9597ca5bf334b8080e5807`; do not modify. Continue main-only with atomic complete-tree commits.

### First task for the next session

1. Inspect the result/log for previous PPP run #52874957882 (head `4072f0835701684355d6ede0045e5ffe1e2cf6fa`) and verify the corrected commit's exact-head PPP and AI documentation runs.
2. On PASS, continue the remaining PPP auth review: confirm `login`, `papcrypt`, `allow-ip`, and `enable-session` cannot weaken peer validation under generated `noauth`. Leave them unblocked absent a demonstrated unsafe effect.
3. Continue with the next bounded PPP security slice only after the exact-head test passes; do not make L3/L4 claims from host CI.

# Session Handoff

# Cross-session execution mandate

This repository is one continuing development stream across GPT conversations. Resume from live Git history and this checkpoint; do not repeat completed audits or ask the user to choose the next task. Use one atomic main commit per logical source/test slice. For multi-file work, create all blobs, one complete Git tree and one commit, then move main with a non-forced expected-SHA compare-and-swap. Before context exhaustion, finish the current safe slice, validate its exact SHA as far as Actions permit, and leave an accurate handoff.

## Current repository state
- Repository: `Arlene206/padavan-4.4-2`.
- Main parent for the literal-correction commit: `4072f0835701684355d6ede0045e5ffe1e2cf6fa`.
- The preceding commit `4072f0835701684355d6ede0045e5ffe1e2cf6fa` reserves the PPP auth-negotiation option family in the shared custom-text policy and adds the matching GNU89 regression/workflow contract.
- This follow-up corrects the new C fixture's embedded-quote, newline and NUL-character escaping. Split-quoted auth names now use valid C quoting; comment regression input contains a real C newline. Production policy is unchanged.
- Previous PPP run #52874957882 on `4072f0835701684355d6ede0045e5ffe1e2cf6fa` was in progress at last observation. Exact-head runs for this correction are pending verification.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`. Startup branch recovery completed once; main is the only development ref.

## Active task
- Verify the auth-negotiation regression after correcting C literal escaping. It covers all 20 RC-owned auth option aliases, split-quoted names, inert comments and a valid trailing link-tuning option.
- The common policy is used by WAN and VPN custom text. The focused workflow verifies each denied token against PPPD `auth_options[]` and both RC writers' auth baseline.

## Verification boundary
- Exact PPP run #52874957882 on `4072f0835701684355d6ede0045e5ffe1e2cf6fa` had not completed at last poll; no PASS is claimed for that SHA.
- Corrected commit's exact PPP policy and AI handoff documentation runs are pending publication/verification. No local compiler, MIPS build, firmware artifact, or router hardware L4 result is claimed.

## Exact first action for the next GPT
1. Check run #52874957882 and the new commit's exact-head push Actions, including PPP policy and AI docs.
2. On corrected exact-head PASS, review the remaining server-side auth controls under `noauth`; on FAIL, inspect the exact failing job log.
3. Keep source, tests and workflow assertions atomic; no feature branches, force-pushes or backup writes.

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
