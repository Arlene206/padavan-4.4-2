# Current session handoff — 2026-12-03

# Cross-session execution mandate

Continue the same main-only engineering job. Use one atomic main commit per logical source/test slice: create the full Git tree and commit first, then update main with an expected-SHA, non-forced ref update. Never publish multi-file work as intermediate per-file commits. Inspect Actions for the exact pushed SHA and continue independent safe work before context exhaustion. Do not ask the user what to do next or repeat completed audits.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional.
Before context exhaustion, inspect live main, exact-head Actions, active source/test baseline, validation limits, blockers and the precise first next action. Update this file only when those facts materially change; never create a no-op commit merely to refresh a SHA or timestamp.

## Current repository state

- Repository: Arlene206/padavan-4.4-2; development writes target main.
- Cross-protocol saved-route gate: 720839b61270a1cba1c9473da355ddd9e07f999f.
- Frozen backup backup/pre-plugin-overhaul-2026-11-14 remains 72f4f157a084f8184b9597ca5bf334b8080e5807; untouched.
- Do not repeat route-lease file security or WAN route-status checker work.

## Active task

The start path now probes both the PPTP pppd link-name identity and the L2TP endpoint ownership snapshot before protocol selection. A live PPP owner preserves its route lease; only ABSENT/ABSENT permits exact saved-route replay. UNKNOWN or incomplete replay blocks startup. This gate runs before the disabled-client return and the OpenVPN branch, so direct protocol switches cannot bypass it.

The compiled PPPD policy regression on 720839b61270a1cba1c9473da355ddd9e07f999f passed, as did the PPPD source-order contract. VPN lifecycle then stopped at scripts/check_vpn_client_nvram_state.py line 122 because one assertion still expected the old variable name &scan_error instead of the new &l2tp_scan_error. This follow-up changes that stale checker expectation only; production logic and the C policy matrix are unchanged.

## Verification boundary

- Parent 983d134014fe66555bdb91b9ef60d11e542d1c5b: VPN lifecycle #47109284951 PASS; AI handoff #47109285011 PASS; MiniUPnP UDP #47109285041, NFQUEUE #47109285158, select #47109284954 and 802.1x #47109284934 PASS.
- Exact 720839b61270a1cba1c9473da355ddd9e07f999f: AI handoff #47110608466 PASS; PPP options #47110608507 PASS; MiniUPnP UDP #47110608548 PASS; NFQUEUE #47110608363 PASS; 802.1x #47110608476 PASS; AP/router #47110608413 PASS; firewall #47110608463 PASS; WAN route #47110608493 PASS; DNSMasq #47110608709 PASS.
- VPN lifecycle #47110608414 failed only at the stale Python source assertion described above. Before that line, all C regressions (including the new combined PPP-owner matrix), PPPD source integration and previous VPN regressions passed.
- Process inventory #47110608353 was still in progress at last poll. XY-C1 #47110608369 was still in progress before its detector/build phase.
- Separate production XY-C1 run #47108554465 on d9592822d682e686ee722eebfd972516b9f378ac: production-input detector passed, Build XY-C1 in progress, TRX verification and artifact upload pending. Checker-only XY run #47108995722 skipped build/TRX/artifact and is not firmware evidence.
- No local host build/test or hardware result is claimed. L3 awaits a successful production cross-build, TRX verification and uploaded artifact; L4 router flash/boot/runtime remains NOT VERIFIED.

## Exact first action for the next GPT

Fetch live main and exact-head VPN lifecycle, AI handoff, process inventory and XY-C1 Actions for the checker follow-up. Confirm the updated NVRAM source contract and cross-protocol gate pass. Check whether the d959 production build completed, verify TRX and artifact if present. Continue crash/reboot route-lease and direct-start cleanup review; keep the frozen backup untouched.
