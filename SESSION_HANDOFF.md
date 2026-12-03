# Current session handoff — 2026-12-03

# Cross-session execution mandate

Continue the same main-only engineering job. Use one atomic main commit per logical source/test slice: create the full Git tree and commit, then update main with an expected-SHA, non-forced ref update. Never publish multi-file work as intermediate per-file commits. Inspect Actions for the exact pushed SHA and keep executing independent safe work before context exhaustion. Do not ask the user what to do next or repeat completed audits.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional.
Before context exhaustion, inspect live main, exact-head Actions, source/test baseline, validation limits, blockers and the precise first next action. Update this file only when those facts materially change; never create a no-op commit merely to refresh a SHA or timestamp.

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`; development writes target `main`.
- Startup route-lease preflight source/test commit: `d9592822d682e686ee722eebfd972516b9f378ac`.
- Frozen archive `backup/pre-plugin-overhaul-2026-11-14` remains at `72f4f157a084f8184b9597ca5bf334b8080e5807`; unchanged and not a development target.
- Previous route-lease implementation, secure file handling, parent-directory hardening and WAN route-status contract are complete; do not repeat.
- AI handoff contract is green on `d9592822d682e686ee722eebfd972516b9f378ac` (#47108555043 PASS).

## Active task

PPP startup now uses process identity to guard saved-route replay. PPTP uses its pppd link pidfile; L2TP uses checked VPNC ownership markers and process inventory. Only an absent session invokes exact route-lease replay, before runtime DNS/state clearing. A running connection keeps its lease; unknown process identity or failed route deletion blocks new PPP startup. The injected route preflight policy tests passed in C under the exact-head VPN lifecycle run.

The first VPN lifecycle failure on this SHA is in the older `scripts/check_vpn_client_pppd_start.py` source contract: it still expects the old in-function `process_presence_start_action_for_state(pppd_state)` switch. The process policy was intentionally factored into `vpn_client_pppd_start_policy_prepare_route_lease()`, so update this checker to assert the new ordered gate rather than undoing the production policy. The later client NVRAM/DNS checker did not execute because the job stopped at this first failure.

## Verification boundary

- Parent source/test commit `d9592822d682e686ee722eebfd972516b9f378ac`: PPPD policy C regression, including ABSENT/RUNNING/UNKNOWN/invalid and replay-error cases, PASS; route lease policy/file and other earlier VPN C tests PASS.
- VPN lifecycle #47108554522: FAIL at `scripts/check_vpn_client_pppd_start.py` line 51 due the obsolete assertion described above. The C test step immediately before it passed.
- AI handoff #47108555043: PASS. WAN route status #47108554765, PPP options file #47108554698, DNSMasq #47108554585, firewall startup #47108554720 and HTTPD security #47108555450 also PASS on the exact same SHA.
- XY-C1 firmware validation #47108554465 is still running; its firmware build/TRX/artifact result is pending. NVRAM transaction audit #47108554760 and process inventory #47108554738 were in progress at last poll.
- No local compile/test or physical-router test is claimed. L3 requires a completed production firmware build plus a valid TRX artifact; L4 remains NOT VERIFIED without hardware.

## Exact first action for the next GPT

Fetch exact-head Actions after this checker repair. Confirm the VPN lifecycle run reaches and passes both `check_vpn_client_pppd_start.py` and `check_vpn_client_nvram_state.py`, then inspect XY-C1 build/TRX/artifact output. Fix the first causal failure. Continue with route-lease crash/reboot recovery only after the PPP startup and restart gates are green; keep the frozen backup untouched.
