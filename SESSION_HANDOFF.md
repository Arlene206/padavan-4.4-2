## Latest checkpoint — 2026-12-31

- Current main: 4730c5d861dde85fdda707b28fd7e7b9b3ff7eaf. Exact-head PPP option policy run #52875911373 PASS (head SHA matches): GNU89/ASan/UBSan tokenization regression and RC-owned PPP callback/identity checker both succeeded. Exact-head AI handoff documentation run #52875911407 PASS.
- Production fix in 8044de1c blocks the domain option because its free-form value could prime the custom-text scanner's IPv6 colon exception, causing the following :peer.example token to be parsed by IPCP's wildcard IP-address handler and set remote_name. Its initial PPP run #52875828952 failed only because the new C regression had malformed generated quote/NUL/newline escapes. Commit 4730c5d corrected those test literals; the exact-head PPP run above now passes.
- Option-argument audit covered compiled pppd core, enabled protocol tables, and selected PPTP/PPPoE/PPPoL2TP plugin option declarations. No other active free-form argument that can prime ipv6_argument_pending was found. PPPoATM is not included in plugin SUBDIRS; IPXCP/multilink are disabled in the shipped pppd Makefile. Keep the domain deny rule and valid ipv6 <local>,<remote> syntax; do not block benign link tuning without a concrete parser path.
- All 17 push workflows returned for this commit have completed success, including process-inventory/fail-closed, NVRAM transaction, WAN route, VPN lifecycle, HTTPD, MiniUPnP, 802.1X and XY-C1 validation. The XY-C1 job was host-only: Build XY-C1, TRX verification and artifact-upload steps were skipped. This is not a firmware-image or hardware result.
- Frozen backup backup/pre-plugin-overhaul-2026-11-14 remains 72f4f157a084f8184b9597ca5bf334b8080e5807; do not modify. Startup branch recovery was completed once. Continue main-only with complete-tree atomic commits and expected-SHA non-force updates.

### First task for the next session

1. Audit the remaining PPPoL2TP and xl2tpd userspace-fallback option path for transport/channel identity changes caused by custom text, focusing on the socket-FD option, LNS mode, tunnel/session metadata, and interface naming. Confirm option-priority ordering in pppd before adding a deny rule; add a regression only for a demonstrated override.
2. If that audit finds no override, move to the next actionable source defect on the existing roadmap rather than expanding deny lists speculatively. Re-check exact-head Actions for every new SHA.
3. Keep host workflow results separate from cross-build/image and physical-router L4 validation.

# Session Handoff

# Cross-session execution mandate

This repository is one continuing development stream across GPT conversations. Resume from live Git history and this checkpoint; do not repeat completed audits or ask the user to choose the next task. Use one atomic main commit per logical source/test slice. For multi-file work, create all blobs, one complete Git tree and one commit, then move main with a non-forced expected-SHA compare-and-swap. Before context exhaustion, finish the current safe slice, validate its exact SHA as far as Actions permit, and leave an accurate handoff.

## Current repository state
- Repository: Arlene206/padavan-4.4-2.
- Main at this checkpoint: 4730c5d861dde85fdda707b28fd7e7b9b3ff7eaf.
- Frozen backup backup/pre-plugin-overhaul-2026-11-14: 72f4f157a084f8184b9597ca5bf334b8080e5807; no backup writes.
- The domain-value/IPv6-scanner production correction is in ancestor 8044de1c5d1aad6d60e136be1ce009518efc76a6; current main includes test fixture correction 4730c5d861dde85fdda707b28fd7e7b9b3ff7eaf.
- PPP exact-head run #52875911373 PASS; AI handoff docs #52875911407 PASS; process inventory #52875911354 PASS; XY-C1 validation #52875911385 PASS. The parent PPP run #52875828952 failed during C test compilation due malformed test literal escaping, not a production-source failure; the corrected test is covered by the passing exact-head run.
- All 17 push workflows for this SHA completed success. XY-C1 validation was host-only; target firmware build, TRX verification and artifact upload were skipped. No firmware image or hardware L4 result is claimed.
- Startup recovery completed once; do not repeat branch audits without evidence of ref movement.

## Completed PPP custom-option audit
- Reserved authentication negotiation options auth/noauth, PAP/CHAP/MS-CHAP/EAP require/refuse names and aliases; regression and workflow source contract pass.
- Reserved domain, whose free-form argument could set the scanner's ipv6_argument_pending state and allow a subsequent colon token into IPCP's wildcard address parser, changing CHAP remote-name lookup.
- Confirmed show-password, secret-file/identity, plugin/callback, logging redirection, tty-channel command, PPTP/PPPoE endpoint and PPPoL2TP interface-name/LNS-mode controls are already reserved. Existing tests cover quote splitting, equals syntax, comments and real IPv6CP address pairs.
- Audited active pppd general/protocol tables and selected PPTP, PPPoE and PPPoL2TP plugins. No further active free-form argument capable of priming the IPv6 colon exception was found. PPPoATM is excluded from plugin SUBDIRS; IPXCP and multilink are disabled in the shipped pppd Makefile. Do not add speculative deny rules.
- login, papcrypt, enable-session and allow-ip were reviewed under the RC-generated noauth baseline; no demonstrated ability to weaken peer validation was found. Leave them available.

## Verification boundary
- Exact main SHA 4730c5d861dde85fdda707b28fd7e7b9b3ff7eaf: PPP option value policy #52875911373 PASS; AI handoff documentation #52875911407 PASS; 17 of 17 push workflows completed success.
- XY-C1 validation #52875911385 PASS, but firmware build, TRX verification and artifact upload were skipped. No local MIPS build, firmware image or physical-router hardware validation is claimed.

## Exact first action for the next GPT
1. Inspect xl2tpd's kernel PPPoL2TP launch and userspace PTY fallback against pppd option priorities; identify whether custom PPP text can alter the selected channel or callback identity.
2. Only block a transport option when the option parser/priority path demonstrates that it can override an RC-owned value; add a regression and workflow contract.
3. Keep the next source/test/workflow change atomic, update this handoff and verify Actions for that exact SHA.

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
