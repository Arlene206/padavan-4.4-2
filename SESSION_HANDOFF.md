## Latest session handoff — 2026-12-31

- Live `main` parent for this checkpoint: `b78114860762d295647b4db873fb4e0563d6a992`; this atomic commit updates the process-lifecycle source contract and these continuity records.
- Last production implementation relevant to this check: `c9dc1ae391e2bc2b6236457285385da7577e9b0e` (VPN gate status/errno propagation in firewall restart); production implementation file `trunk/user/rc/src/services_ex.c` is blob `2ec8b431e7fe8c76f2550b1703c43bdb1a25b5d1`. The remaining changes through `b78114860762d295647b4db873fb4e0563d6a992` are test/checker or documentation follow-ups, not new production behavior for this finding.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14` remains at `72f4f157a084f8184b9597ca5bf334b8080e5807`; do not modify it.
- Exact push Actions on live `b78114860762d295647b4db873fb4e0563d6a992`: AI handoff documentation contract #52906043347 PASS; MiniUPnP network/lease text safety #52906043443 PASS; NFQUEUE SSDP framing #52906043567 PASS; UDP receive framing #52906043391 PASS; SSDP M-SEARCH bounds #52906043420 PASS; options parser #52906043372 PASS; select descriptor bounds #52906043386 PASS; 802.1x/RADIUS safety #52906043418 PASS.
- Active failure being corrected: Process inventory and lifecycle fail-closed run #52905250336 on exact SHA `88bd38ad8c33ec6899a3a471870412117d623ca5`, job `163789431894`, failed at `scripts/check_process_lifecycle_integration.py:6365`. The run's preceding inventory, GNU89/ASan/UBSan policy and service lifecycle tests passed; the final integration assertion selected the wrong status aggregate.
- Root cause: `.index("status = rc_first_service_start_status("` found the earlier AP/unknown-mode containment aggregate, which intentionally appears before the normal router-mode `update_upnp_locked(1)` branch. The required assertion is about the normal router path, so the checker now searches for that aggregate starting at the `refresh` offset. This is a checker-only correction; no production C changed.
- Focused source-relative ordering regression was executed against the fetched production function and confirms both the earlier AP-mode aggregate and the later router aggregate, with lock → inventory → preflight → restore → UPnP refresh → aggregate → unlock order. The complete Python workflow script was not run locally because this session has no repository checkout.
- Latest exact-head push result for this fix is pending until GitHub Actions starts/completes. No MIPS build, firmware artifact, or physical-router result is claimed.

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`; only `main` is used for development.
- Backup preservation is unchanged; legacy `work/*` refs remain read-only and are not development targets.
- PR #1 (`fix/aliddns-ca-bundle-bootstrap`) is closed and unmerged. Its original head is `ba48e22609e0c81ad757b06756fe91d05f39cbf6`; its 17-commit delta touched AliDDNS CA bootstrap/HMAC, checker, workflow, Makefiles and related records. Complete path-by-path comparison against current main remains an explicit recovery follow-up; do not use the PR branch or reopen it for development.
- Validation boundary: the process integration contract fix is L1 source-relative tested; exact-head L2 Actions is the next gate. Current production MIPS L3 and physical-router L4 are NOT VERIFIED by this checker-only commit.

## Active task

Close the exact-SHA Process inventory/lifecycle regression failure by correcting the checker’s first-match locator without weakening its required production ordering. The production firewall restart code intentionally has multiple status aggregation paths (AP/unknown containment and normal router operation); only the normal router aggregate must be ordered after the successful firewall refresh and UPnP forward refresh.

## Exact first action for the next GPT

1. Fetch push-triggered Actions for the new `main` SHA and inspect `Process inventory and lifecycle fail-closed regression`. If it fails, read the failing job log and repair the first causal failure; do not repeat the completed bootstrap or closed lifecycle audits.
2. If that job passes, reconcile the exact SHA’s remaining relevant push runs and proceed to the next caller-backed P1 item in `REFACTOR_ROADMAP.md`.
3. Finish the pending PR #1 inventory by comparing every changed path’s current-main content with the closed PR head; port only content demonstrably absent and still valid, directly to `main` with a separate atomic commit. Do not use a non-main branch.

## Prior production fix — PPP IPv6 teardown

`ipv6down_main()` first validates the PPP callback's generation token while holding the PPP session-state lock. It then used to check the current global `ip6_wan_if` selector and return without teardown if the current config no longer selected PPP. The selector is mutable and may already describe the next WAN config, while the authenticated callback still belongs to the old PPP generation. That early return could strand the old IPv6 runtime state.

Removed only the down-callback selector gate. After a valid callback-session admission, `ipv6down_main()` now always calls `wan6_down(ppp_ifname, unit)`; that teardown selects the persisted `ifname6` owner and probes interface presence before cleanup. The IPv6-up callback deliberately retains its checked selector read and fails closed when interface ownership is unknown; this change does not authorize stale callbacks because generation validation remains first.

The source-contract checker now requires the down callback order:
`ppp_wan_callback_session_enter()` → `wan6_down()` → resolver refresh,
and rejects any `is_wan_ipv6_if_ppp` gate in `ipv6down_main()`. It continues to require the checked selector gate for `ipv6up_main()`.

## Historical verification boundary — source SHA `7dca3a6df241cad5e7d86f29c060399325771268` (not current)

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
