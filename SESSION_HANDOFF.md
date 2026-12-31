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
- `main` before this handoff commit: `930c9f23d2ac23f47f43501106b7e2b57e6dbf36`.
- Backup branch `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`.
- Branch writes are complete-tree, atomic commits followed by expected-SHA non-force ref updates.
- Startup recovery and branch audit were completed once for this session; do not repeat unless refs have changed.
## Active task
- PPP custom option security is enforced centrally for WAN and VPN writers: secrets/credentials and peer identity, PPP command/plugin/channel/device controls, CCP/MPPE/MPPC, peer DNS opt-in, and the IPCP wildcard remote-identity side channel are protected.
- The current lifecycle slice rejects `nodetach`, `-detach`, and `updetach`: otherwise a custom config can suppress/delay pppd daemonization while RC's synchronous `eval()` waits for the child, blocking startup.
- Lifecycle regression coverage includes raw and quoted forms; the CI source contract binds the policy to pppd's option table, `main.c` detach condition, and the shared synchronous wait implementation.
- RC-generated reconnect controls also blocked in custom text: `persist`, `nopersist`, `maxfail`, `holdoff`. The workflow checks that the generated settings still exist and are covered.
- Code snapshot for this handoff: `930c9f23d2ac23f47f43501106b7e2b57e6dbf36`.
## Verification boundary
- Actions for exact code SHA `930c9f23d2ac23f47f43501106b7e2b57e6dbf36`: PPP option value policy: failure (run 52872036260)
- Do not claim regression PASS until the PPP policy workflow for the code SHA is completed successfully.
- No hardware/router firmware build or live WAN/VPN interoperability result is asserted here.
## Exact first action for the next GPT
1. Refresh `main` and inspect Actions for the code SHA recorded above and the latest handoff commit. Other concurrent sessions may have advanced `main`.
2. Resolve any PPP policy or workflow-size failure from its exact failing job log; do not rerun blindly or infer PASS from PENDING.
3. After PASS, audit PPP authentication negotiation options (`auth`/`noauth`, PAP/CHAP/MSCHAP/EAP require/refuse flags) against RC-generated settings. Only block options that demonstrably bypass or weaken RC-owned policy.
4. Continue with one atomic source + regression + workflow-contract commit at a time; verify each exact SHA.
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
