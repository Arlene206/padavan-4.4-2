## Latest checkpoint — 2026-12-31

- Main parent for the domain/IPv6 scanner fix: `7365de4893d38c078c062e0756cccc1506becc40`. The previous PPP auth-negotiation denylist's C-literal correction has exact-head PPP run #52875194158 PASS and AI handoff documentation run #52875194164 PASS at this SHA.
- Follow-up token-flow audit found a bypass in `ppp_option_text_reject_unsafe_tokens()`: it treats any token equal to `ipv6` as the IPv6CP option, without knowing whether a previous option consumed it as a value. The unblocked free-form `domain` option can consume that token (`domain ipv6`), causing the following `:peer.example` token to be allowed and parsed by IPCP's wildcard `IP addresses` handler, which can set `remote_name` and alter CHAP secret selection. This commit denies `domain` for WAN/VPN custom text and adds regression plus workflow source contract.
- The real `ipv6 <local>,<remote>` option remains usable; the fix does not blanket-reject IPv6CP custom configuration. Exact-head PPP and AI docs Actions for this new commit must be checked.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14` remains `72f4f157a084f8184b9597ca5bf334b8080e5807`; do not modify. Continue main-only and use complete-tree atomic commits.

### First task for the next session

1. Check this commit's exact-head PPP option policy and AI handoff docs runs; match `head_sha` exactly. If PPP fails, inspect the first causal step and correct the regression or contract.
2. On PASS, continue the PPP channel-option audit for any additional unblocked string-valued options that can prime the IPv6 wildcard exception; do not change benign protocol tuning without a demonstrated bypass.
3. Continue distinguishing host CI from MIPS firmware build and router hardware L4 results.

# Session Handoff

# Cross-session execution mandate

This repository is one continuing development stream across GPT conversations. Resume from live Git history and this checkpoint; do not repeat completed audits or ask the user to choose the next task. Use one atomic main commit per logical source/test slice. For multi-file work, create all blobs, one complete Git tree and one commit, then move main with a non-forced expected-SHA compare-and-swap. Before context exhaustion, finish the current safe slice, validate its exact SHA as far as Actions permit, and leave an accurate handoff.

## Current repository state
- Repository: `Arlene206/padavan-4.4-2`.
- Parent for this atomic scanner fix: `7365de4893d38c078c062e0756cccc1506becc40`.
- Exact PPP run #52875194158 PASS and AI handoff docs run #52875194164 PASS on the parent SHA; this is the first passing execution of the auth-negotiation regression after the C escape correction.
- Current defect: unsafe-token scanning grants a colon exception after any token spelling `ipv6`; it does not track whether that token is a real option name or a previous option's argument. The unblocked free-form `domain` option can consume `ipv6`, then an IPCP `:peer.example` wildcard address token sets `remote_name`.
- This commit adds `domain` to the common WAN/VPN custom-text denylist, a regression for normal, equals, quoted and comment spellings, plus a workflow contract tying the deny rule to PPPD's `domain` option definition. Real IPv6CP `ipv6` syntax remains accepted.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`; do not touch.

## Active task
- Verify the domain/IPv6 wildcard priming regression and the exact-head PPP option policy + AI docs Actions.
- After PASS, review other free-form string-valued pppd/channel options that could consume an `ipv6` token. Do not modify safe link-tuning options without a demonstrated bypass.

## Verification boundary
- Parent auth test SHA `7365de4893d38c078c062e0756cccc1506becc40`: PPP option value policy run #52875194158 PASS; AI handoff documentation run #52875194164 PASS.
- New commit's exact-head Actions: pending at publication. No local compiler, target MIPS build, firmware artifact, or router hardware test is claimed.

## Exact first action for the next GPT
1. Inspect this commit's exact-head PPP and AI docs runs; if PPP fails, inspect the failing job log and fix it.
2. On PASS, search for other arbitrary string argument tokens that can prime `ipv6_argument_pending` or bypass the remote-name scanner.
3. Continue small main-only atomic commits; no force-push or backup-branch writes.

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
