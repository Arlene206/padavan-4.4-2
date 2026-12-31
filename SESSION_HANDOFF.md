## Latest session handoff — 2026-12-31

- Current `main` before this checkpoint: `f996e9a5e2066eddd1e0316485644c75fa3afa02`. The parent is the PPP-options workflow checker whitespace-normalization commit; it did not modify production source.
- Latest production fix remains `a951698b505e12631c1d6dcb718919fc4d2f697b`: single-WAN PPPD readiness and rollback are bound to the exact options file via argv[2].
- Exact-head WAN DHCP callback run `#52914124912` for `1e2c3b53159cb10fb2e1403b099afde901011695` failed at the stale name-only WAN DHCP teardown assertion in `scripts/check_lan_dhcp_deconfig.py:892`, after the prior C policy regressions passed. This commit replaces that old contract with the actual argv[2]-scoped WAN and IPTV RELEASE/stop calls and grace-wait ordering. Its exact-head Actions are not yet known.
- Exact-head PPP options file stability run `#52914198597` for parent `f996e9a5e2066eddd1e0316485644c75fa3afa02` passed. The other 10 runs returned for that commit also completed success. Those results do not validate this WAN DHCP checker change.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14` remains at `72f4f157a084f8184b9597ca5bf334b8080e5807`; do not modify it. PR #1 remains closed and unmerged.
- No local repository checkout or local compilation is available in this session. Do not claim a full firmware build, artifact or router test.

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`; work is on `main` only.
- Production baseline relevant to active work: `a951698b505e12631c1d6dcb718919fc4d2f697b` (`net_ppp.c` single-WAN per-options-file PPPD readiness/rollback).
- Latest parent main: `f996e9a5e2066eddd1e0316485644c75fa3afa02`; this checker repair is a separate logical slice and must be committed with a complete Git tree.
- Canonical continuity files: `SESSION_HANDOFF.md`, `REFACTOR_ROADMAP.md`, root `dev_log.md`.

## Active task

1. Validate the corrected WAN DHCP teardown checker on this commit's exact-head Actions. If it fails again, read the failing step/log and fix the specific assertion or source defect; do not infer PASS from earlier parent runs.
2. After that independent blocker is resolved, address the remaining Multi-WAN PPP readiness gap: every `/var/run/ppp-wanN.pid` must be paired with its corresponding private `/tmp/ppp/options.wanN` argv[2], not merely aggregated by process name.
3. Keep Multi-WAN rollback behavior unchanged: its broad PPPD stop runs only after the callback-generation fence as transaction cleanup.

## Exact first action for the next GPT

Fetch current `main` and inspect the push-triggered WAN DHCP callback run for THIS COMMIT by exact `head_sha`; retrieve job logs if it is not PASS. The corrected checker must verify both WAN and IPTV argv[2]-scoped RELEASE and termination calls, the 300 ms grace wait between them, the separate ordinary-daemon stop, and the equivalent `stop_udhcpc_pidfile(path, expected_ifname)` helper. Once that run passes, implement and test per-link Multi-WAN PPPD PID/options argv[2] pairing.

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
