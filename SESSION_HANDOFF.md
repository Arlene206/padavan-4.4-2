## 2026-12-26 — SIT teardown callback errno handoff

- Repository: Arlene206/padavan-4.4-2; active ref main.
- Source baseline before this slice: de7cee0c9ccb7b7a4c925bd4a446b787c84aa87b (partial SIT tunnel cleanup operations now capture their own errno and preserve the primary startup errno).
- Frozen backup backup/pre-plugin-overhaul-2026-11-14: 72f4f157a084f8184b9597ca5bf334b8080e5807; preserve read-only.
- Main-only atomic commits; no feature branches, PRs or force-push.

## Current completed slice

- stop_sit_tunnel() now clears errno independently before the tunnel-delete eval(), not only before the preceding presence probe. This prevents a successful-but-errno-setting probe from contaminating a later failed delete's reported error.
- The SIT identity checker asserts the clear is immediately before the delete and after the interface-absent fast path.

## Validation boundary

- Exact de7cee0 Actions WAN IPv6 native route rollback run 52014163746 was queued when inspected; it is superseded by the current head's push run.
- No local checker/C tests, firmware cross-build, TRX validation or physical-router test is claimed.

## Next actions

1. Query the exact-main WAN IPv6 native route rollback run and inspect the GNU89 sanitizer builds, identity policy regression and SIT integration checker; triage failures at the first causal step.
2. Continue inspecting runtime metadata and DHCPv6 cleanup paths for stale errno across successful probes and independent callbacks.
3. Continue with separate source-backed atomic fixes while Actions remain pending.

## Standing invariants

- Re-fetch main before every write; create a complete atomic Git tree/commit and update with force=false and expected_sha.
- Never force-push, use feature branches for development, or touch the frozen backup.
- Report host tests separately from target firmware L3 and physical-router L4.
