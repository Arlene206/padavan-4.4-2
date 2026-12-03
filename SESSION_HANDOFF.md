# Current session handoff — 2026-12-03

# Cross-session execution mandate

Continue the same main-only engineering job. Finish each safe source/test slice in an atomic commit, inspect Actions for the exact pushed SHA, and perform the mandatory end-of-session accuracy checkpoint. Do not ask the user what to do next, repeat completed work, or claim validation without evidence. Preserve the frozen backup branch permanently.

## Mandatory handoff checkpoint

Before ending, inspect live main, exact-head Actions, active source/test baseline, validation limits, blockers and the precise first next action. Update this file only when those facts materially change; never create a no-op commit merely to refresh a SHA or timestamp.

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`; development and validation belong on `main` only.
- Immediately before this WAN checker repair, main was `0e3629f0b980268d8e83f689f84598594b2070c2`. The product-source baseline for the route-lease work remains `3f71ff3c7d3b503a4c5add9ff98a4a2b294e315d`; this follow-up changes a workflow source contract and canonical records only.
- Frozen archive: `backup/pre-plugin-overhaul-2026-11-14` at `72f4f157a084f8184b9597ca5bf334b8080e5807`; immutable and untouched.
- VPN client route-lease source integration is complete. Do not repeat it. Recent checker-only commits `7c3e97c896a7095855f81bb20bfd1caa4ac758a7` and `0e3629f0b980268d8e83f689f84598594b2070c2` brought the VPN lifecycle contract into alignment with route-lease cleanup ordering.

## Active task

Migrate the remaining WAN route-status source contract away from the deleted `vpnc_route_dgw` and `vpnc_route_to_remote_lan` functions. The production path now uses `vpn_client_route_lease_build_record`, secure lease publication, `vpn_client_route_lease_apply_record`, and exact down-callback lease replay. The focused WAN source contract now asserts those current behaviors while preserving its existing route-status tests and symmetric push/pull_request filters.

The route-lease implementation snapshots checked NVRAM and authenticated PPP callback identity, publishes the exact interface/gateway/split-default/remote-network tuple before route additions, and retains the lease when a route deletion fails. The PPP stop owner retries this cleanup after teardown and only clears session ownership markers when route replay succeeds.

## Exact-SHA validation state

- VPN lifecycle #47106125288, push event, exact head `0e3629f0b980268d8e83f689f84598594b2070c2`: PASS. Its GNU89/ASan/UBSan policy and secure-file regressions, client NVRAM/DNS checks and VPN lifecycle source contract completed successfully.
- AI handoff #47106125124, 802.1x #47106125053, MiniUPnP UDP #47106125043, select descriptor #47106125074 and NFQUEUE #47106125014 also PASS on the same exact main SHA.
- WAN route-status #47105232646 on older SHA `3f71ff3c7d3b503a4c5add9ff98a4a2b294e315d`: compiled steps passed; its inline source contract failed because it still expected removed pre-lease helper functions. The workflow checker is corrected in this follow-up and should trigger because its own path remains listed in both push and pull_request filters.
- Actions for this workflow-only follow-up are pending until fetched for the exact new SHA. No local host test/build is claimed. The route-lease production source has no exact-source XY-C1 Build/TRX/artifact result: L3 NOT VERIFIED. Physical router flash/boot/runtime L4 NOT VERIFIED.

## Exact first action for the next GPT

Fetch live main and inspect the WAN route-status push run attached to that exact SHA. Fix the first causal failure, if any. Once WAN route-status and VPN lifecycle are both green on the current source baseline, review VPN restart and firmware-update rollback interactions with saved route-lease retention and PPP teardown. Add a focused regression before changing production behavior; do not touch the frozen backup.
