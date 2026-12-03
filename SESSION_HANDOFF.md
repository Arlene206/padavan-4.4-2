# Current session handoff — 2026-12-03

# Cross-session execution mandate

Continue the same main-only engineering job. Use one atomic main commit per logical source/test slice: create the full Git tree and commit first, then update main with an expected-SHA, non-forced ref update. Never publish multi-file work as intermediate per-file commits. Inspect Actions for the exact pushed SHA and continue independent safe work before context exhaustion. Do not ask the user what to do next or repeat completed audits.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional.
Before context exhaustion, inspect live main, exact-head Actions, active source/test baseline, validation limits, blockers and the precise first next action. Update this file only when those facts materially change; never create a no-op commit merely to refresh a SHA or timestamp.

## Current repository state

- Repository: Arlene206/padavan-4.4-2; development writes target main.
- Saved PPP route-lease startup gate: d9592822d682e686ee722eebfd972516b9f378ac. Checker follow-ups: c232def3789a9f3a5f30f8b7fae1e234dd783e11 and 983d134014fe66555bdb91b9ef60d11e542d1c5b.
- Frozen backup backup/pre-plugin-overhaul-2026-11-14 remains 72f4f157a084f8184b9597ca5bf334b8080e5807; untouched.
- Do not repeat route-lease file security or WAN route-status checker work.

## Active task

Exact head 983d134014fe66555bdb91b9ef60d11e542d1c5b passed VPN lifecycle #47109284951 and AI handoff #47109285011. MiniUPnP UDP #47109285041, NFQUEUE #47109285158, select #47109284954 and 802.1x #47109284934 also passed. VPN lifecycle covered the new PPP preflight policy, source contracts, NVRAM/DNS integration, control FIFO, xl2tpd start gate and lifecycle serialization.

A further review found that start_vpn_client_locked() returned directly to start_openvpn_client() before the new PPP route-lease preflight. A direct start notification after switching a profile from PPTP/L2TP to OpenVPN could therefore start OpenVPN and clear DNS/runtime state while the old PPP session still owned the saved route lease. The previous gate also returned early when the VPN client was disabled, leaving stale-lease cleanup to another stop path.

This commit moves the gate ahead of both early returns. It independently probes the PPTP link-name pidfile and L2TP endpoint ownership. A combined tri-state policy allows replay only when both probes say ABSENT; RUNNING means an existing PPP owner must remain untouched; every other combination is UNKNOWN/fail-closed. The C matrix covers ABSENT/ABSENT, RUNNING on either probe, RUNNING plus UNKNOWN, UNKNOWN plus ABSENT, UNKNOWN/UNKNOWN and invalid enum states. Cleanup failure continues to block OpenVPN and PPP before runtime-state mutation.

The route lease is volatile under /tmp/vpnc/route.lease. A full reboot discards both /tmp state and the kernel route table; a process-only rc restart preserves them and needs replay before launching another protocol.

## Verification boundary

- Exact head 983d134014fe66555bdb91b9ef60d11e542d1c5b: VPN lifecycle #47109284951 PASS; AI handoff #47109285011 PASS; MiniUPnP UDP #47109285041 PASS; NFQUEUE #47109285158 PASS; select #47109284954 PASS; 802.1x #47109284934 PASS.
- NVRAM transaction audit #47108554760 and process inventory #47108554738 on d9592822d682e686ee722eebfd972516b9f378ac: PASS.
- XY-C1 production run #47108554465 remains IN_PROGRESS on d9592822d682e686ee722eebfd972516b9f378ac. Its production-input detector passed and Build XY-C1 is IN_PROGRESS; TRX verification and artifact upload are pending.
- XY-C1 run #47108995722 on checker-only c232def3789a9f3a5f30f8b7fae1e234dd783e11 completed SUCCESS, but Build XY-C1, TRX verification and artifact upload were skipped because no production input changed.
- No local host build/test or hardware result is claimed. L3 awaits the d959 build/TRX/artifact; L4 router flash/boot/runtime is NOT VERIFIED.

## Exact first action for the next GPT

Fetch live main and exact-head VPN lifecycle and AI runs for the new cross-protocol gate. Confirm the compiled tri-state matrix, NVRAM checker, PPPD checker and OpenVPN-before-start order. Inspect the pending d959 XY-C1 build/TRX/artifact run. Then review direct-start and disabled-service teardown paths for remaining stale lease recovery gaps; keep the frozen backup untouched.
