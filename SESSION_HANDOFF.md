# Current session handoff — 2026-12-03

# Cross-session execution mandate

Continue the same main-only engineering job. Use one atomic main commit per logical source/test slice: create the full Git tree and commit first, then update main with an expected-SHA, non-forced ref update. Never publish multi-file work as intermediate per-file commits. Inspect Actions for the exact pushed SHA and continue independent safe tasks before context exhaustion. Do not ask the user what to do next or repeat completed audits.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional.
Before context exhaustion, inspect live main, exact-head Actions, active source/test baseline, validation limits, blockers and the precise first next action. Update this file only when those facts materially change; never create a no-op commit merely to refresh a SHA or timestamp.

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`; development writes target `main`.
- Saved-route startup preflight source/test commit: `d9592822d682e686ee722eebfd972516b9f378ac`.
- Its first follow-up checker fix: `c232def3789a9f3a5f30f8b7fae1e234dd783e11`.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14` remains `72f4f157a084f8184b9597ca5bf334b8080e5807`; immutable and untouched.
- AI handoff exact run #47108996385 on `c232def3789a9f3a5f30f8b7fae1e234dd783e11`: PASS.

## Active task

Production startup now proves the PPP session absent before replaying a saved route lease. PPTP uses link-name pidfile identity; L2TP uses the checked VPNC endpoint ownership snapshot. A running session remains untouched, unknown presence fails closed, and any exact-route deletion error blocks new PPP startup before runtime NVRAM/DNS cleanup. The injectable PPPD policy C regression passed.

The first source contract `scripts/check_vpn_client_pppd_start.py` was updated and passed on the c232 exact-head run. The next checker, `scripts/check_vpn_client_nvram_state.py`, failed at line 118 because the two new PPPD route-preflight assertions were mistakenly checked against local variables named `ppp_policy` and `ppp_test`, which in that script refer to the PPP option escaping policy/test. This commit loads the actual `vpn_client_pppd_start_policy.h` and its C test under distinct names and binds the assertions to those files. No production code is changed in this checker-only repair.

## Verification boundary

- Exact head `d9592822d682e686ee722eebfd972516b9f378ac`: VPN lifecycle #47108554522 FAIL first at the obsolete PPPD source checker; its route-policy/file, PPPD C regression and prior C tests passed. It was rerun on c232.
- Exact head `c232def3789a9f3a5f30f8b7fae1e234dd783e11`: VPN lifecycle #47108995709 FAIL only at the NVRAM checker variable mismatch described above. Before that failure, all C regression steps, `check_vpn_client_pppd_start.py`, FIFO integration and xl2tpd start-gate regression passed.
- AI handoff #47108996385 PASS. XY-C1 firmware validation #47108995722 was IN_PROGRESS at last poll. MiniUPnP UDP #47108995753, NFQUEUE #47108995545, select #47108996218 and 802.1x #47108995979 were also IN_PROGRESS.
- Prior NVRAM transaction audit #47108554760 on `d9592822d682e686ee722eebfd972516b9f378ac`: PASS. Process inventory #47108554738: PASS.
- No local compile/test or physical-router test is claimed. L3 requires an executed firmware build and valid TRX; L4 requires hardware evidence.

## Exact first action for the next GPT

Fetch exact-head VPN lifecycle and XY-C1 Actions after this NVRAM checker repair. Confirm `check_vpn_client_nvram_state.py` passes and determine whether Build XY-C1, TRX verification and artifact upload each completed. Fix the first causal failure. Then inspect route-lease behavior across a full rc process restart and normal reboot; keep the frozen backup untouched.
