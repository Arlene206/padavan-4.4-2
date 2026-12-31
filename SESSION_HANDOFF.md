## Latest checkpoint — 2026-12-31

- Main before this atomic auth-policy slice: `da8e510083f7a22cacecbb0ff0fcd14b009e21f7`. Its exact PPP option policy run #52874587983 and AI handoff documentation run #52874588080 both completed PASS for head `da8e510083f7a22cacecbb0ff0fcd14b009e21f7`; the corrected retry-policy fixture compiled and ran successfully.
- The follow-up PPP authentication audit found that RC's WAN/VPN option writers emit `noauth` and an auth-method-specific `refuse-*` set before custom text. PPPD's `auth_options[]` exposes `auth/noauth`, `require-*` aliases and `refuse-*` aliases; later custom options can alter peer-auth direction/LCP requests or add contradictory refusal controls. This slice reserves the full option family in the common WAN/VPN custom-text policy.
- This commit changes the PPP policy header, token regression, focused workflow contract, and handoff/log only. No PPPD auth engine or RC option writer is changed. Exact-head Actions for the new commit must pass before the slice is host-verified.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14` remains `72f4f157a084f8184b9597ca5bf334b8080e5807`; do not modify. Continue main-only with atomic complete-tree commits.

### First task for the next session

1. Inspect push-triggered Actions for the new main SHA, especially PPP option value policy and AI handoff documentation contract; match `head_sha` exactly. If PPP fails, inspect the first causal step.
2. On PASS, audit remaining server-side authentication controls (`login`, `papcrypt`, `allow-ip`, `enable-session`) under RC's generated `noauth` mode. Add restrictions only for demonstrated custom-text overrides or unsafe effects.
3. Keep firmware L3 and router L4 status distinct; neither is established by the PPP host workflow.

# Session Handoff

# Cross-session execution mandate

This repository is one continuing development stream across GPT conversations. Resume from live Git history and this checkpoint; do not repeat completed audits or ask the user to choose the next task. Use one atomic main commit per logical source/test slice. For multi-file work, create all blobs, one complete Git tree and one commit, then move main with a non-forced expected-SHA compare-and-swap. Before context exhaustion, finish the current safe slice, validate its exact SHA as far as Actions permit, and leave an accurate handoff.

## Current repository state
- Repository: `Arlene206/padavan-4.4-2`.
- Main parent for this atomic authentication-policy slice: `da8e510083f7a22cacecbb0ff0fcd14b009e21f7`.
- Previous PPP fixture correction: `da8e510083f7a22cacecbb0ff0fcd14b009e21f7`. Exact PPP policy run #52874587983 PASS; AI handoff documentation run #52874588080 PASS.
- Last PPP production-source baseline: `930c9f23d2ac23f47f43501106b7e2b57e6dbf36`; previous custom-option, callback identity, transport channel, credential and reconnect lifecycle protections remain in this ancestry.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`. Startup branch recovery completed once; do not repeat unless refs move.

## Active task
- Reserve the PPPD auth-negotiation option family from untrusted WAN/VPN custom PPP text: `auth`, `noauth`, `require-pap/+pap`, `require-chap/+chap`, MS-CHAP/v2 require aliases, `require-eap`, and PAP/CHAP/MS-CHAP/EAP refusal aliases.
- Rationale: `net_ppp.c` and `vpn_client.c` emit `noauth` and UI-selected `refuse-*` settings before custom options. PPPD gives later same-file options equal priority; `auth`/ `require-*` controls alter peer-auth direction/LCP requests, while added refusals can contradict the UI-selected outbound method. Keep this control-plane policy authoritative.
- Regression includes plain tokens, split-quoted names, and inert comments. Workflow asserts every blocked name is a live boolean in `auth_options[]` and both RC writers emit their auth baseline.

## Verification boundary
- The preceding fixture correction is host-verified by exact PPP run #52874587983 at `da8e510083f7a22cacecbb0ff0fcd14b009e21f7` (PASS); AI handoff docs #52874588080 at the same SHA PASS.
- New exact-head PPP and AI docs runs are pending publication/verification. No local host compiler, MIPS target build, firmware artifact or router hardware L4 result is claimed for this commit.

## Exact first action for the next GPT
1. Fetch live `main`; inspect push runs for the new SHA, especially PPP policy and AI docs.
2. On PASS, audit `login`, `papcrypt`, `allow-ip` and `enable-session` effects with RC's `noauth` active. On FAIL, inspect the exact job log.
3. Continue one atomic source/test/workflow slice at a time; no branches, force-pushes or backup writes.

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
