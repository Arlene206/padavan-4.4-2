## 2026-12-26 — WAN IPv6 cleanup success errno-neutrality

- Repository: Arlene206/padavan-4.4-2; active ref main.
- Source baseline before this slice: 8924c3f11c43bd92bc20f69df6990b3ea1e93add (SIT route-record NVRAM read errno normalized before cleanup).
- Frozen backup backup/pre-plugin-overhaul-2026-11-14: 72f4f157a084f8184b9597ca5bf334b8080e5807; preserve read-only.
- Main-only atomic commits; no feature branches, PRs or force-push.

## Current completed slice

- wan6_clear_runtime_metadata() returns errno=0 after complete success, even if successful callbacks left errno nonzero; first-failure errno remains preserved on error.
- wan6_sit_route4_cleanup_record() now treats empty ownership records as errno-clean no-ops, normalizes malformed-record status, and resets errno after successful delete+record-clear callbacks.
- Added three success-path regressions and extended check_wan6_sit_identity_rollback.py. The existing native-route rollback workflow covers the identity C test and static integration checker.

## Validation boundary

- Exact 8924c3 main push run was WAN IPv6 native route rollback regression 52014354359, queued when queried. This run is superseded by the new SHA and cannot validate this change.
- No local C/Python test, firmware build, TRX or physical-router test is claimed.

## Next actions

1. Query the exact-main WAN IPv6 native route rollback Action and inspect C compile/runtime and SIT checker logs; repair any failure.
2. Continue source-backed audit for success callbacks leaking stale errno into subsequent independent cleanup operations; especially remaining DHCPv6 startup/stop and runtime metadata readers.
3. Continue independent work while checks are pending.

## Standing invariants

- Re-fetch live main before each write; create all blobs and one complete tree/commit, then update with force=false and expected_sha.
- Never force-push, use feature branches, or modify the frozen backup.
- Keep host tests separate from firmware L3 and physical-router L4 evidence.
