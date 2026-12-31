## Latest session handoff — 2026-12-31

- Live `main` parent for this checkpoint: `e7a1024c3aafe39299ca8b1bf7432f1421df4aa5`. The immediately preceding commit `e7a1024c3aafe39299ca8b1bf7432f1421df4aa5` only repaired the PPP options workflow checker and updated the log; the latest product-source change remains `a951698b505e12631c1d6dcb718919fc4d2f697b`.
- The WAN PPP single-link child check now binds readiness and rollback to the exact private options path. The next product-source gap is the Multi-WAN identity-set path, which still checks PID files only by process name and therefore does not bind each link to its own `options.wanN`.
- Backup `backup/pre-plugin-overhaul-2026-11-14` remains frozen at `72f4f157a084f8184b9597ca5bf334b8080e5807`; do not modify it.
- Exact-head validation evidence: WAN DHCP callback run #52913630733 on `a951698b505e12631c1d6dcb718919fc4d2f697b` failed only at the stale whitespace-sensitive assertion in `scripts/check_lan_dhcp_deconfig.py:466`; the relevant preceding compile and policy checks passed. This commit corrects that assertion. Its new exact-head Actions are not yet available. On `e7a1024c3aafe39299ca8b1bf7432f1421df4aa5`, PPP options file stability #52913788256 was IN_PROGRESS, AI handoff documentation #52913788350 passed, and Workflow File Size Guard #52913788253 was IN_PROGRESS. These results are historical to their stated SHA.
- No local repository checkout or local compile was available in this session. No full firmware build, downloadable firmware artifact or hardware/router test is claimed.

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`; development remains on `main` only.
- Latest product-source baseline: `a951698b505e12631c1d6dcb718919fc4d2f697b` (`trunk/user/rc/src/net_ppp.c` single-WAN PPPD argv[2] readiness/rollback scope).
- Current live main before this atomic checker repair: `e7a1024c3aafe39299ca8b1bf7432f1421df4aa5`; no source change was made by the intervening PPP checker commit.
- PR #1 remains closed and unmerged. The named backup branch is immutable and is not a development workspace.
- The canonical continuity files remain `SESSION_HANDOFF.md`, `REFACTOR_ROADMAP.md` and root `dev_log.md`.

## Active task

1. Repair the exact-head WAN DHCP checker mismatch caused by its whitespace-compaction convention. The source call is already correctly interface-scoped; do not alter production DHCP behavior for this failure.
2. Continue the next source-backed PPP defect: Multi-WAN detached-child readiness must pair every PID file with its corresponding private options file and verify `pppd` argv[2] for that link. The current `process_pidfile_read_identity_set()` checks name/PID identities without per-link argv[2] binding.
3. Keep Multi-WAN rollback behavior unchanged unless the implementation review demonstrates a separate defect; its broad stop is transaction cleanup after a callback-generation fence.

## Exact first action for the next GPT

Fetch live `main`, then inspect the push-triggered WAN DHCP callback workflow run for THIS COMMIT by exact `head_sha`. Read the failing job log if it is not PASS; the expected checker assertion now includes the space after the opening parenthesis produced by `compact()`. Once that exact-head check passes, implement the Multi-WAN PID/options pair validation in `net_ppp.c`, add a regression/source contract to the PPP options workflow, and commit it as one complete tree/commit before updating `main` with non-forced `expected_sha`.

## Prior production fix — PPP IPv6 teardown

`ipv6down_main()` first validates the PPP callback's generation token while holding the PPP session-state lock. It then used to check the current global `ip6_wan_if` selector and return without teardown if the current config no longer selected PPP. The selector is mutable and may already describe the next WAN config, while the authenticated callback still belongs to the old PPP generation. That early return could strand the old IPv6 runtime state.

Removed only the down-callback selector gate. After a valid callback-session admission, `ipv6down_main()` now always calls `wan6_down(ppp_ifname, unit)`; that teardown selects the persisted `ifname6` owner and probes interface presence before cleanup. The IPv6-up callback deliberately retains its checked selector read and fails closed when interface ownership is unknown; this change does not authorize stale callbacks because generation validation remains first.

The source-contract checker now requires the down callback order:
`ppp_wan_callback_session_enter()` → `wan6_down()` → resolver refresh,
and rejects any `is_wan_ipv6_if_ppp` gate in `ipv6down_main()`. It continues to require the checked selector gate for `ipv6up_main()`.

## Verification boundary — historical source SHA `7dca3a6df241cad5e7d86f29c060399325771268` (not current)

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
