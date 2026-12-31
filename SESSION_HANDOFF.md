## Latest session handoff — 2026-12-31

- Live development branch: `main`, parent SHA before this checkpoint: `b449a6c82704f5d6653349dce502726d2c9d003c`.
- Exact push-triggered Actions for `b449a6c82704f5d6653349dce502726d2c9d003c`: 12 run(s); all 12 completed SUCCESS. The Process inventory/lifecycle run #52917306206 also completed SUCCESS. No workflow result is inferred from a different SHA.
- Latest production/process integration correction: `b449a6c82704f5d6653349dce502726d2c9d003c` updates `scripts/check_process_lifecycle_integration.py` to match the already-correct interface-scoped DHCP RELEASE/termination path in `stop_wan_locked()`. It requires WAN and IPTV argv[2] interface scoping, the deconfig grace period, correct teardown order, and rejects obsolete name-only calls. This was checker-only; no production source changed in that commit.
- Main Actions detail:
- MiniUPnP options parser whitespace and pointer safety #52917306241: completed/success
- Service lifecycle ESRCH race regression #52917306277: completed/success
- MiniUPnP UDP datagram receive framing regression #52917306294: completed/success
- MiniUPnP SSDP M-SEARCH header bounds regression #52917306198: completed/success
- LLTD daemon lifecycle stability regression #52917306231: completed/success
- MiniUPnP select descriptor bounds regression #52917306295: completed/success
- AI handoff documentation contract #52917306209: completed/success
- MiniUPnP NFQUEUE SSDP packet framing regression #52917306244: completed/success
- 802.1x event-loop, descriptor and RADIUS safety #52917306329: completed/success
- MiniUPnP network and lease text input safety #52917306341: completed/success
- HTTPD Authentication and Security Regression #52917306228: completed/success
- Process inventory and lifecycle fail-closed regression #52917306206: completed/success
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807` (expected immutable SHA: `72f4f157a084f8184b9597ca5bf334b8080e5807`). Do not modify it. PR #1 remains closed/unmerged.
- No working local checkout or target build was available. Do not claim local compilation, firmware/TRX/artifact, or router/hardware validation.

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`; default/development branch `main`.
- Current parent before this continuity checkpoint: `b449a6c82704f5d6653349dce502726d2c9d003c`; its tree SHA was `b722842ecad679086d137e9edea59912345ddcbf`.
- Production source baseline includes the multi-WAN PPPD exact `argv[2]` identity validation and the IPv6 PPP teardown generation fence documented below. This checkpoint adds continuity records only.
- Canonical continuity files: `SESSION_HANDOFF.md`, `REFACTOR_ROADMAP.md`, root `dev_log.md`.

## Active task — Firewall / NAT / Netfilter

Continue the partial Firewall/NAT/Netfilter roadmap slice from the live production source. The current core restore path uses table snapshots, reverse-order rollback, persistent snapshot cleanup tracking, private rule-file staging, lifecycle serialization around `start_firewall_ex()`, checked rp_filter snapshot/compare-and-restore, and private hook staging.

This session reviewed the transaction state machine, snapshot file helpers, rule-file creation/flush/cleanup, hook staging/cleanup registry, lifecycle lock, rp_filter policy, and the boot default-table restore callers. No new production defect was confirmed, so no product-source change was made. Do not invent a code change merely to create a commit.

Relevant live source blobs at the reviewed parent:
- `firewall_ex.c`: `01ca66630514fa95935fd940274832d1eacfc6eb`
- `firewall_restore_transaction.h`: `b4a1476e9682713df4de086c8134cd1ae081efe8`
- `firewall_snapshot_file.h`: `b557af82139bbe414a7718e4ad9ff50f8ece7231`
- `firewall_rule_file.h`: `0e90c23e554d48fcee04848c38cf88ea870ffa8a`
- `firewall_hook_file.h`: `fc88a354a0f6308f8cef573bbf57a38e05fec0ee`
- `firewall_lifecycle_lock.h`: `64cc73555f45186a5af1cda9ab139549ff4ed849`
- rp_filter policy/test were inspected; exact production code includes guarded interface presence, a complete 0..2 parser, compare-and-restore, and fail-closed forwarding behavior.

## Exact first action for the next GPT

1. Fetch live `main` and inspect push-triggered Actions for that exact SHA; never assume it is still `b449a6c82704f5d6653349dce502726d2c9d003c`.
2. Continue the Firewall/NAT/Netfilter audit at `firewall_ex.c`: verify the boot-time standalone default restores in `rc.c` remain sequenced safely against the locked full rebuild path, using actual call paths/process execution rather than assuming an unproven race. Then continue any remaining unreviewed firewall rule/hook call paths and implement only a concrete defect with a focused regression.
3. Use the established atomic Git data transaction for any multi-file fix; update the dev log and this handoff with actual tests and exact-SHA Actions. Pending runs do not block independent work.

## Verification boundary for this session

- The exact parent Actions listed above are observed as completed SUCCESS; this includes the Process inventory/lifecycle workflow that was previously pending/stale in the prior handoff.
- This session performed remote source inspection only. It did not run C host tests, a local firmware build, XY-C1 cross-build/TRX verification, or router/hardware tests.
- No new production-source defect was confirmed in the reviewed firewall slice; there is no product-source commit from this session.
- Next session must update this checkpoint only when task, SHA, validation boundary, blocker, or first action materially changes.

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
