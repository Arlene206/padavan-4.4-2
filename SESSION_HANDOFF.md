## Latest checkpoint — 2026-12-31

- Main parent for the domain-scanner test-literal correction: `8044de1c5d1aad6d60e136be1ce009518efc76a6`. Production fix is already in that parent: common WAN/VPN custom PPP text now rejects `domain`, preventing its free-form value `ipv6` from priming the scanner's colon exception before IPCP wildcard address parsing.
- Source review of the new regression caught generator escaping mistakes: split-quote tokens had double backslashes, the NUL assertion had a double-backslash character constant, and the comment fixture used literal backslash-`n`. This follow-up corrects only the test literals; the production deny rule and Python source contract are unchanged.
- Parent exact-head PPP run #52875828952 for `8044de1c5d1aad6d60e136be1ce009518efc76a6` was queued at last observation; do not treat it as PASS or validation of the corrected fixture. Exact-head PPP and AI handoff documentation runs for the new SHA must be checked.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14` remains `72f4f157a084f8184b9597ca5bf334b8080e5807`; do not modify. Continue main-only with full-tree atomic commits.

### First task for the next session

1. Inspect parent PPP run #52875828952 and the corrected commit's exact-head PPP policy + AI docs runs. Only a PASS whose `head_sha` matches the corrected SHA validates the test.
2. On PASS, continue auditing arbitrary string-valued pppd/channel options that can prime `ipv6_argument_pending`; keep legitimate IPv6CP comma-delimited identifiers available.
3. Continue to separate host Actions from MIPS firmware and router hardware validation.

# Session Handoff

# Cross-session execution mandate

This repository is one continuing development stream across GPT conversations. Resume from live Git history and this checkpoint; do not repeat completed audits or ask the user to choose the next task. Use one atomic main commit per logical source/test slice. For multi-file work, create all blobs, one complete Git tree and one commit, then move main with a non-forced expected-SHA compare-and-swap. Before context exhaustion, finish the current safe slice, validate its exact SHA as far as Actions permit, and leave an accurate handoff.

## Current repository state
- Repository: `Arlene206/padavan-4.4-2`.
- Main parent for this test-only correction: `8044de1c5d1aad6d60e136be1ce009518efc76a6`.
- The parent production commit blocks `domain` in the shared custom-text policy and includes the workflow assertion tying the deny rule to PPPD's free-form `domain` option and regression function.
- Source review caught invalid C escaping in the new domain regression before accepting CI: double-backslash quote fragments, double-backslash NUL, and a literal backslash-`n`. This commit corrects those exact test literals only.
- Parent exact PPP run #52875828952 was queued at last poll. Corrected commit's exact-head PPP policy and AI docs runs are pending publication/verification.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`; do not touch.

## Active task
- Verify the fixed C regression for `domain ipv6 :auth.attacker.example`, equals and split-quoted spellings; comment mentions must remain inert. Valid `ipv6 ::1,::2` configuration must remain accepted.
- Production custom-text policy now reserves `domain` so the option's string argument cannot masquerade as an IPv6CP option name and bypass IPCP remote-name validation.

## Verification boundary
- Parent #8044de1c5d1aad6d60e136be1ce009518efc76a6: its exact PPP run #52875828952 was queued at last poll, not PASS.
- New corrected commit's exact-head PPP and AI handoff docs runs must be checked by SHA. No local compiler, target firmware build, image artifact, or router L4 test claimed.

## Exact first action for the next GPT
1. Inspect run #52875828952 and this corrected commit's exact-head PPP/AI docs runs.
2. On PASS, continue searching other arbitrary string argument options that can prime the IPv6 colon exception; on FAIL, inspect first causal job step.
3. Keep main-only atomic complete-tree commits; no force-push or backup branch writes.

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
