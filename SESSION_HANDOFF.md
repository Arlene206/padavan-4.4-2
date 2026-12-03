# Current session handoff — 2026-12-03

# Cross-session execution mandate

Continue the same main-only engineering job. Use one atomic main commit per logical source/test slice: create the complete Git tree and commit first, then update main through an expected-SHA, non-forced ref update. Never publish multi-file work as intermediate per-file commits. Inspect Actions for the exact pushed SHA and keep executing independent safe work before context exhaustion. Do not ask the user what to do next or repeat completed audits.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional.
Before context exhaustion, inspect live main, exact-head Actions, active source/test baseline, validation limits, blockers and the precise first next action. Update this file only when those facts materially change; never create a no-op commit merely to refresh a SHA or timestamp.

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`; development writes target `main`.
- Parent main for the PPP route-lease startup preflight: `9fc5353fbba56174d1d3bae0de82585ad3c6a55f`.
- Frozen archive: `backup/pre-plugin-overhaul-2026-11-14` at `72f4f157a084f8184b9597ca5bf334b8080e5807`; unchanged and not a development target.
- VPN client route lease implementation, secure file handling and source-contract migrations are complete. WAN route-status migration is complete at `e82c8f046512ec0abc3bb12607442fd85f2af311`; parent-directory security hardening is complete at `53724370c4dbf541099731cd85fc992162150b9f`. Do not repeat those slices.
- AI handoff checker contract was repaired at `9fc5353fbba56174d1d3bae0de82585ad3c6a55f`; exact AI validation #47108049829 PASS.

## Active task

The VPN PPP startup path had a stale-route gap: PPTP checked its detached pppd identity, but L2TP had no VPNC session gate, and neither PPP path replayed a previous exact-route lease before clearing runtime DNS/state and starting a new session. Relying on ip-up replay meant PPP could already be connected before stale-route cleanup failed.

This commit adds a fail-closed gate. PPTP uses the link-name pidfile; L2TP uses the checked VPN-client endpoint/ownership snapshot so an unrelated shared WAN xl2tpd is not treated as an active VPNC endpoint. Only an absent session can replay the saved route tuple. A running session remains untouched and retains its lease; unknown identity or failed route deletion refuses startup before runtime-state mutation. The ip-up replay stays as defense-in-depth.

A deterministic C regression verifies that ABSENT replays once, RUNNING does not replay, UNKNOWN/invalid states fail closed, and route-cleanup errors propagate. The Python source checker binds preflight order before runtime DNS/state clearing and PPP options publication.

The firmware rollback path was traced: stop-owned teardown retains client markers when route replay fails; lock-owned rollback invokes restart, which repeats teardown and returns before starting if cleanup remains incomplete. The direct-start gate now closes the remaining path that could reach a new PPP session without a successful previous lease replay.

## Verification boundary

- Parent `9fc5353fbba56174d1d3bae0de82585ad3c6a55f`: VPN lifecycle #47107545760 PASS (includes the private route-lease parent-directory regression); AP/router mode #47107545809 PASS; Process lifecycle inventory #47107545759 PASS; NVRAM transaction boundary #47107545916 PASS; MiniUPnP UDP #47107545815 PASS; MiniUPnP NFQUEUE #47107545644 PASS; MiniUPnP select #47107545844 PASS; 802.1x #47107545676 PASS.
- Parent `9fc5353fbba56174d1d3bae0de82585ad3c6a55f` AI handoff #47107546035 failed on missing literal handoff wording. Exact AI run #47108049829 on `9fc5353fbba56174d1d3bae0de82585ad3c6a55f` is PASS after the docs-only correction `9fc5353fbba56174d1d3bae0de82585ad3c6a55f`.
- Exact-head Actions for this production/test commit are pending until fetched. XY-C1 build is expected to run because `vpn_client.c` changes; no outcome is claimed yet.
- No local host compile/test is available in this connector-only session. L3 firmware artifact and L4 router flash/boot/runtime remain NOT VERIFIED absent actual build artifacts and hardware evidence.

## Exact first action for the next GPT

Fetch live main and every push-triggered run for that exact SHA. Confirm the VPN lifecycle GNU89/ASan/UBSan regression and source checker, AI handoff contract, and XY-C1 Build/TRX/artifact outcome. Fix the first causal failure. Then continue the remaining restart/firmware rollback review and test route-lease recovery across abrupt process restart/reboot. Keep the frozen backup untouched.
