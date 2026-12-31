## Latest checkpoint — 2026-12-30

- Live `main` before this checkpoint commit: `887985b0f7b1c96095051787834ccc5e4a61c35a`. Frozen backup `backup/pre-plugin-overhaul-2026-11-14` remains `72f4f157a084f8184b9597ca5bf334b8080e5807`; do not modify.
- PPP ECP guard `7f1d08b95cdf5e3effc81904e9309b16cd282935`: exact PPP option policy #52868226858 SUCCESS; GNU89 tokenization regression and RC-owned callback/identity checker passed. ECP remains an inert stub; guard is preventive.
- DBDC #52868226672 on exact production SHA `7f1d08b95cdf5e3effc81904e9309b16cd282935` SUCCESS for both JCG-Q10Pro/MT7915_DBDC and JCG-836PRO/MT7615_DBDC.
- XY-C1 #52868419489 on descendant `dd859f1ee46d52e57d9a9bb76d33e3a6b0a6d325` SUCCESS: all source/host checks, Build XY-C1, TRX verification and artifact upload passed. Artifact #18290557337, 13,076,190 bytes. This is L3 CI evidence, not physical-router L4.
- HTTPD repair `56381d2a5cd61cfa85bec748eb0919c9d4b21e5d`: exact HTTPD #52869149470 PASS, workflow-size guard #52869149450 PASS, and all 10 queried exact-head push Actions PASS. Follow-on docs commit `0b2026591dacf23ce000905189f908a3fd813d3e` had all 8 triggered exact-head Actions PASS (AI handoff contract included).
- Storage firmware-abort integration trace in `rc.c::flash_firmware()` found no missed or double storage restore: failed/partial eject restores returned snapshot once; all post-eject aborts (IPTV stop, misc stop, persistence, wait, MTD write) restore the retained snapshot once; successful flash frees it without restore.
- Follow-up service rollback mapping audit: `stop_services_without_usb_printer(0)` stops only daemons represented in the firmware service snapshot (including optional apps and IPTV); separately stopped PPPoE relay, UPnP, USB printer group and VPN endpoints also have dedicated snapshot slots and corresponding restore handlers. `stop_misc()` partial-stop members are restored by `firmware_update_restore_misc_services()`. Snapshot completeness is enforced by the ALL_MASK policy and restore order reverses teardown. No concrete mismatch found; no production change justified.
- Commit `887985b0f7b1c96095051787834ccc5e4a61c35a` is handoff-only and its path-filtered push query returned no runs. No physical-router L4 claim.

### First task for the next session

Continue with a bounded audit of PID 1's `start_services_once()` startup rollback and fatal/non-fatal service classification. Compare every service whose start can fail against the rollback stack and verify failed starts are unwound without leaving partially exposed listeners or runtime markers. Add a focused regression only for a demonstrated mismatch. Avoid repeating the completed ECP, PPP callback/identity, HTTPD duplicate checker, DBDC/XY-C1 L3, storage eject/restore and firmware-update rollback audits. Keep `main` as sole work branch; leave backup frozen.

# Session Handoff

# Cross-session execution mandate

This repository is one continuing development stream across GPT conversations. Resume from live Git history and this checkpoint; do not repeat completed audits or ask the user to choose the next task. Use one atomic main commit per logical source/test slice. For multi-file work, create all blobs, one complete Git tree and one commit, then move main with a non-forced expected-SHA compare-and-swap. Before context exhaustion, finish the current safe slice, validate its exact SHA as far as Actions permit, and leave an accurate handoff.

## Current repository state
- Repository: `Arlene206/padavan-4.4-2`.
- `main` before this handoff commit: `826a232aee7c461f28cb6c81ddb6350f95330604`.
- Backup branch `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`.
- Writes use complete Git trees and non-force `main` ref updates with `expected_sha`; no force-push.
- Startup restoration/branch-state audit for this handoff was performed once; don't repeat it unless the branch state moves.
## Active task
- Current security slice: custom PPPD options remain constrained by `ppp_option_value_policy.h` for WAN and VPN clients.
- Existing coverage blocks credential/identity and secrets-file overrides, PPP command/plugin/device overrides, MPPE/MPPC policy changes, resolver opt-in changes, and the IPCP wildcard remote-identity path.
- Latest lifecycle correction blocks `nodetach`, `-detach`, and `updetach`: those flags prevent `pppd` from detaching promptly, while the RC launcher uses synchronous `eval()` and waits for the child. A custom option could otherwise hold the caller until the link comes up or indefinitely.
- Regression coverage includes plain, quoted, and split-quoted forms plus a comment pass-through case. The PPP workflow checks the option table, pppd detach condition, and synchronous wait implementation.
- Code snapshot for the above: `826a232aee7c461f28cb6c81ddb6350f95330604`.
## Verification boundary
- Actions observed for `826a232aee7c461f28cb6c81ddb6350f95330604`: GitHub Actions Workflow File Size Guard: success (run 52871483779); AI handoff documentation contract: success (run 52871483791); PPP option value policy: success (run 52871483805)
- The C regression binary is built and run by the PPP policy workflow; do not claim a test pass until that exact SHA's run is complete and successful.
- Hardware/router firmware builds and live WAN/VPN interoperability have not been demonstrated by this handoff; keep the roadmap items PARTIAL until those validations exist.
## Exact first action for the next GPT
1. Fetch the current `main` ref and check whether it still contains `826a232aee7c461f28cb6c81ddb6350f95330604` as an ancestor; other GPT sessions may have advanced it.
2. Check Actions for `826a232aee7c461f28cb6c81ddb6350f95330604` and for the new handoff commit. If the PPP policy job failed, inspect its failing step/log and fix the contract or test before continuing.
3. After PASS, continue the PPP options audit with authentication negotiation flags (`auth`/`noauth` and PAP/CHAP refusal/require flags); only block options that demonstrably override RC-owned policy or weaken peer validation.
4. Keep each fix atomic: source + regression test + workflow contract, complete tree/commit, expected-SHA main update, then exact-SHA Actions check.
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
