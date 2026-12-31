## Latest checkpoint — 2026-12-31

- Live `main` before this atomic test/documentation commit: `cc0a703e189ee6b7da6baaac62e79a22e2699186`. The last PPP production-source baseline is `930c9f23d2ac23f47f43501106b7e2b57e6dbf36`; the intervening `cc0a703e` commit only records the prior handoff. Frozen backup `backup/pre-plugin-overhaul-2026-11-14` remains `72f4f157a084f8184b9597ca5bf334b8080e5807`; do not modify.
- Active slice: repair the PPP reconnect-policy token regression fixture. Exact push run #52872036260 for code SHA `930c9f23d2ac23f47f43501106b7e2b57e6dbf36` failed in the GNU89/ASan/UBSan test at the retry-policy comment assertion (job #163679621057). Compilation succeeded; the callback/identity source checker was skipped.
- Root cause was test data, not the policy implementation: the C fixture encoded `\\n` as a literal backslash plus `n`, so the comment never ended; the expected output had the same invalid spelling. The test now uses a real newline in both strings and adds cases proving `persist`, `nopersist`, `maxfail`, and `holdoff` are still rejected when they occur after a comment line.
- This commit changes the regression test and these handoff/log records only; no production C behavior is changed. Exact-head PPP policy and AI handoff documentation Actions for this commit must be checked after the ref update. No local host compile, MIPS firmware build, or router hardware validation is claimed.
- Startup recovery was completed once. `main` remains the sole development branch; the frozen backup remains untouched.

### First task for the next session

1. Check push-triggered Actions for the new live `main` SHA, especially `PPP option value policy` and `AI handoff documentation contract`. Do not count run #52872036260 on the old SHA as validation of this test correction.
2. If PPP policy passes, continue the PPP authentication-negotiation audit: compare `auth`/`noauth` and PAP/CHAP/MSCHAP/EAP require/refuse flags with the RC-generated options and peer-identity rules. Block only demonstrated overrides of RC-owned policy. If the new run fails, inspect its first causal failure before moving on; if pending, continue independent audit work rather than waiting.
3. Preserve the existing main-only, complete-tree, one-commit-per-logical-slice workflow. No force-push or backup-branch writes.

# Session Handoff

# Cross-session execution mandate

This repository is one continuing development stream across GPT conversations. Resume from live Git history and this checkpoint; do not repeat completed audits or ask the user to choose the next task. Use one atomic main commit per logical source/test slice. For multi-file work, create all blobs, one complete Git tree and one commit, then move main with a non-forced expected-SHA compare-and-swap. Before context exhaustion, finish the current safe slice, validate its exact SHA as far as Actions permit, and leave an accurate handoff.

## Current repository state
- Repository: `Arlene206/padavan-4.4-2`.
- `main` parent for the current atomic test/handoff repair: `cc0a703e189ee6b7da6baaac62e79a22e2699186`.
- Last PPP production-source baseline: `930c9f23d2ac23f47f43501106b7e2b57e6dbf36`; the PPP custom-option policy, callback identity, transport channel restrictions and daemon/reconnect lifecycle guards are already in this main ancestry.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`.
- Branch recovery completed once for this session. Develop and validate on `main` only.

## Active task
- Correct the retry-policy regression fixture in `trunk/user/rc/src/tests/ppp_option_value_policy.c`: C test strings now contain a real newline so the pppd comment ends and following active options are parsed. The blocked cases cover `persist`, `nopersist`, `maxfail`, and `holdoff` after comment lines.
- Production policy code is unchanged by this correction. Keep the shared WAN/VPN custom-text denylist and existing tokenization coverage intact.

## Verification boundary
- Prior exact-source run #52872036260, head `930c9f23d2ac23f47f43501106b7e2b57e6dbf36`, failed only at the retry-policy fixture assertion during the GNU89/ASan/UBSan test; compilation passed and the subsequent callback/identity checker was skipped.
- New exact-head PPP policy and AI handoff documentation runs for this atomic commit: pending publication/verification. No local compiler execution, MIPS target build, firmware artifact, or physical-router L4 result is claimed.

## Exact first action for the next GPT
1. Read the live `main` SHA and inspect its push runs for the PPP policy test and AI handoff docs workflows. Match `head_sha` exactly.
2. On PPP PASS, audit authentication-negotiation options against the RC-generated settings and peer-identity policy. On FAIL, inspect the exact failing job log; on PENDING, continue independent work.
3. Keep the next repair bounded to one atomic commit, then verify its exact SHA.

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
