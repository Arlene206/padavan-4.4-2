## 2026-12-26 — SIT route-record read errno continuation

- Repository: Arlene206/padavan-4.4-2; active ref main.
- Source baseline before this slice: 7c7e5fd0a1d84912096b8c2925a240099ad633f6 (SIT tunnel-delete callback clears errno independently of its presence probe).
- Frozen backup backup/pre-plugin-overhaul-2026-11-14: 72f4f157a084f8184b9597ca5bf334b8080e5807; preserve read-only.
- Main-only atomic commits; no feature branches, PRs or force-push.

## Current completed slice

- wan6_sit_route4_cleanup() now clears errno before the persisted SIT endpoint-route identity read, restores the read's positive status or negative-operation errno/EIO on failure, and clears errno before calling policy cleanup after a successful read.
- This makes the empty-record no-op deterministic and prevents a successful read's stale errno from leaking into later delete/clear diagnostics.

## Validation boundary

- The exact 7c7e5fd Actions run for WAN IPv6 native route rollback was not yet visible at the first query; query current main's exact push runs.
- No local checker/C tests, target firmware cross-build, TRX validation or physical-router test is claimed.

## Next actions

1. Query the exact-main WAN IPv6 native route rollback Actions run; inspect sanitizer C tests and the SIT checker, fixing any real failure.
2. Continue the remaining WAN IPv6/DHCPv6 rollback audit for read callbacks that can leave stale errno after success or fail without deterministic errno.
3. Continue independent source-backed fixes while Actions are pending.

## Standing invariants

- Re-fetch main before each write; publish one complete tree/commit using force=false and expected_sha.
- No force-push, development branches or changes to the frozen backup.
- Host tests are distinct from firmware L3 and physical-router L4 validation.
