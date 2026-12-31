## Latest session handoff — 2026-12-30

- Main HEAD at handoff: `88bd38ad8c33ec6899a3a471870412117d623ca5` (parent `6d0d844fa401aa2504aba390b5c3845b5f37155b`; commit: `test(rc): align process inventory firewall checker with VPN gate`).
- Backup branch `backup/pre-plugin-overhaul-2026-11-14` remains at `72f4f157a084f8184b9597ca5bf334b8080e5807`; do not update it.
- Latest atomic fix: `scripts/check_process_lifecycle_integration.py` now checks the VPN runtime revoke/regrant result and errno propagation in `restart_firewall_with_upnp_lifecycle_lock_status()`, replacing an obsolete firewall/UPnP-only first-error assertion. No source behavior changed in this last commit.
- Exact Actions observations for the latest main commit / adjacent miniupnpd workflow runs:
- Process inventory and lifecycle fail-closed regression #52905250336: completed / failure (head 88bd38ad8c33).
- LLTD daemon lifecycle stability regression #52905250292: completed / success (head 88bd38ad8c33).
- Service lifecycle ESRCH race regression #52905250250: completed / success (head 88bd38ad8c33).
- HTTPD Authentication and Security Regression #52905250274: completed / success (head 88bd38ad8c33).
- miniupnpd atomic configuration publication regression #52904488654: completed / success (head 7c2815e42d4e).
- AI handoff documentation contract #52904488725: completed / success (head 7c2815e42d4e).
- GitHub Actions Workflow File Size Guard #52904488722: completed / success (head 7c2815e42d4e).
- HTTPD Authentication and Security Regression #52904488675: completed / success (head 7c2815e42d4e).
- Earlier source slices in this session: VPN runtime/boot authorization publication failures now propagate through startup and firewall restart status; IPTV xupnpd/UDPXY launch paths recheck runtime authorization immediately before launch and publish the mode marker only after the final gate; PPPoE MWAN lock owner PID test captures `BASHPID` in the parent shell; udhcp lease-file reads reject symlinks and special files and bound input size; DHCPv6 zero-timeout retries are throttled and Reply/Advertise identity options are required to be unique and match the client DUID.
- First task for the next session: recheck the exact-SHA Actions entries above, beginning with Process Inventory #52905250336. If it failed, read the failing job log and fix the remaining stale assertion or source defect; do not re-run the startup audit. Then continue the next unfinished P1 item in `REFACTOR_ROADMAP.md`.
- Keep the established loop: source change → focused regression → one complete tree/commit → non-force expected-SHA update → exact-SHA Actions inspection. Treat any `in_progress` run as PENDING, not PASS.

## Current repository state

## Latest checkpoint — Verify PPPoE-MWAN live-owner lock handling

- Repository: `Arlene206/padavan-4.4-2`. Source implementation commit: `559626116380af5de2c9173479d6ecfc2f1b9546`; test-fixture correction in THIS COMMIT is parented by live main `486678f650b6d97de7428f6bab22e7d727471b9b`.
- Frozen backup: `backup/pre-plugin-overhaul-2026-11-14` = `72f4f157a084f8184b9597ca5bf334b8080e5807`; read-only. Startup recovery was already completed; do not repeat it.
- Exact-SHA PPPoE-MWAN run #52900667510 failed only at the newly added matching-live-owner case: CI reported `reconciler stole matching live-owner lock`. The original fixture used the test harness shell PID; this did not provide an independently running owner process in the CI execution context. The fixture now holds a dedicated `/bin/sleep 60` process, records its exact PID/start-time identity, verifies the lock remains byte-for-byte unchanged, checks bounded timeout behavior, and reliably reaps the helper on exit. This is a regression-fixture correction; the exact next-SHA workflow must decide whether production lock handling also needs correction.
- The dead-owner and PID-reuse recovery cases passed on #52900667510 before the live-owner fixture failed. The existing shell syntax checks also passed.
- Other exact-SHA failures found while checking #559626: WAN route operation status #52900667490 failed because `scripts/check_udpxy_startup.py` still expects `dst_conf`, while production correctly passes `msd_lite_conf`; WAN DHCP callback #52900667570 failed because `scripts/check_iptv_nvram_status.py` has a stale per-variant status-marker contract. These are independent checker follow-ups, not PPPoE failures.
- AI handoff documentation contract #52900667494 and process lifecycle inventory #52900667499 passed. XY-C1 firmware validation #52900667509 was still in progress at last check. No local test, completed firmware artifact, or router validation is claimed.
- Next: verify PPPoE exact-SHA test with the independent live owner; then fix the two exact-source checker failures separately and continue the P1 queue.


## Prior production fix — PPP IPv6 teardown

`ipv6down_main()` first validates the PPP callback's generation token while holding the PPP session-state lock. It then used to check the current global `ip6_wan_if` selector and return without teardown if the current config no longer selected PPP. The selector is mutable and may already describe the next WAN config, while the authenticated callback still belongs to the old PPP generation. That early return could strand the old IPv6 runtime state.

Removed only the down-callback selector gate. After a valid callback-session admission, `ipv6down_main()` now always calls `wan6_down(ppp_ifname, unit)`; that teardown selects the persisted `ifname6` owner and probes interface presence before cleanup. The IPv6-up callback deliberately retains its checked selector read and fails closed when interface ownership is unknown; this change does not authorize stale callbacks because generation validation remains first.

The source-contract checker now requires the down callback order:
`ppp_wan_callback_session_enter()` → `wan6_down()` → resolver refresh,
and rejects any `is_wan_ipv6_if_ppp` gate in `ipv6down_main()`. It continues to require the checked selector gate for `ipv6up_main()`.

## Verification boundary — source SHA `7dca3a6df241cad5e7d86f29c060399325771268`

Completed successfully:
- IPv6 service-type checked-read #52893983153; job `ipv6-service-type` completed PASS. It includes the PPP WAN IPv6CP checked-read regression, IPv6 teardown optional-name regression, transactional IPv6 startup and DHCPv6 snapshots, IPv6 cleanup wait-status, and the integration source checker.
- WAN route operation status #52893983131; job `wan-route-status` completed PASS. All listed steps passed, including PPPoE relay checked-interface, DHCP route input/ownership, static-route teardown, WAN teardown selection, WAN/interface cache route flush, conntrack cleanup, WAN IPv6 identity/teardown, and result propagation.
- WAN DHCP callback #52893983266; job `wan-dhcp-callback` completed PASS. Includes DHCPv6 callback generation/stop fencing, PPP callback state-file locking/atomic publication, PPP IPv4 publication, WAN IPv6 identity/teardown and callback-order regressions.
- Process lifecycle inventory #52893983189, Process inventory/lifecycle fail-closed #52893983441, NVRAM transaction audit #52893983093, VPN server lifecycle #52893983235, PPP options file #52893983473, PPP option value policy #52893983167, HTTPD security #52893983141, AP/router checked-consumer #52893983245 also completed PASS on the exact same SHA.
- The latest run query returned 13 runs for this SHA: 11 completed success, 2 still running.

Still pending when last polled:
- XY-C1 Firmware Validation #52893983151; job `Cross-build XY-C1 firmware` was in progress. TRX verification and artifact upload had not completed.
- Wireless DBDC cross-build #52893983182; both JCG-Q10Pro / BOARD_MT7915_DBDC and JCG-836PRO / BOARD_MT7615_DBDC firmware builds were in progress. TRX verification and artifact upload had not completed.
- Pending is not PASS or FAIL. Poll those exact runs; inspect logs if either fails. No local host compilation was run directly in this session. No firmware/TRX/artifact success or physical-router L4 is claimed.

## Active task

The PPPoE-MWAN stale-lock source implementation is at `559626116380af5de2c9173479d6ecfc2f1b9546`. The next commit corrects the live-owner regression fixture to use a dedicated background process and confirms the lock identity is not changed while that process remains alive. Check its exact-SHA Actions result first. Then repair the two independently failing source contracts: `check_udpxy_startup.py` expects the old `dst_conf` symbol instead of current `msd_lite_conf`; `check_iptv_nvram_status.py` expects an obsolete status-marker shape. Do not re-audit already closed lifecycle work.

## Exact first action for the next GPT

1. Resolve THIS COMMIT and inspect its push-triggered `PPPoE multi-WAN lifecycle regression` run; the dedicated live-owner process must remain protected while detector waits to timeout.
2. Fix `scripts/check_udpxy_startup.py` to assert the actual `msd_lite_conf` launch argument, using current source as authority.
3. Fix the IPTV per-variant NVRAM status source contract based on `trunk/user/rc/src/net.c` and its test; then continue the current P1 queue.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. This is a cross-conversation engineering handoff and every session MUST inspect the live repository state before ending, then reconcile the exact current source SHA and relevant Actions state.

Before context exhaustion, preserve the first actionable task, source SHA, test evidence and unresolved CI boundary. Use one atomic main commit for each logical source/test or justified documentation repair. Do not create a no-op commit. If the checkpoint facts and first action are already accurate, leave the file untouched. A relevant exact-head Action moving from PENDING to PASS/FAIL is checkpoint information and must be reconciled before handoff.

# Cross-session execution mandate

This repository is one continuous development stream across GPT conversations. Continue implementation rather than stopping at analysis or documentation. A pending Actions run is not a stop condition.

- One logical source/test task per atomic commit. For multi-file work, create every blob, create one complete Git tree, create one commit with the current main parent, and then update main using `force:false` and `expected_sha`.
- Never force-push, alter the frozen backup, or expose a multi-file half-commit. If expected-SHA update fails, inspect live main and rebuild against it; do not force.
- For each source or documentation commit, add a newest-first `dev_log.md` record with Beijing time, parent/result SHA (or THIS COMMIT), changed paths, defect/fix, tests actually run, exact Actions head SHA/status, remaining risks and next action.
- Keep `SESSION_HANDOFF.md` exact and actionable. Update in place only when task, SHA, validation boundary, blocker or first action materially changes. Do not chase documentation-only SHAs with repeated handoff commits. The checkpoint edit in this session is itself logged as THIS COMMIT; resolve its SHA during the next recovery.
- Preserve historical log records. Archive only when the development protocol's batch thresholds are reached; current `dev_log.md` is far below its 384 KiB early trigger and 512 KiB hard limit.
- Do not claim tests, local compilation, firmware artifacts, or hardware results that were not observed.

## Completed work to avoid repeating

- WAN PPP custom-option and TTY command-option hardening is closed; validation blocks unsafe TTY command hooks/transport overrides while allowing normal LCP tuning. See historical `dev_log.md` entries.
- PPPoE-MWAN private route/rule ownership cleanup is closed with exact XY-C1 firmware L3 evidence for its own source SHA; do not conflate that historical evidence with this checkpoint's code SHA.
- WAN DHCP remote-listener readiness, WAN route result/ownership checks, IPv6 SIT endpoint-route ownership and startup/teardown status policies have dedicated prior regression suites. The current session inspected their relevant call paths without confirming another defect.
- Process lifecycle ESRCH rescan, networkmap partial-ESRCH refresh, PID 1 startup errno propagation and the other work recorded in `dev_log.md` remain historical completed slices; do not reimplement them absent new failing evidence.

## Historical PPP custom-option checkpoint

WAN custom options reject TTY channel execution hooks (`init`, `connect`, `disconnect`, `welcome`, `pty`) and transport overrides (`notty`, `socket`). The scope is the WAN custom-options writer; serial/USB modem option files do not use that validator. Regressions include bare and key-value spellings, quoted fragments reassembled by PPPD `getword()`, and allowed ordinary LCP tuning. This task is closed; detailed source/Actions history remains in `dev_log.md`.
