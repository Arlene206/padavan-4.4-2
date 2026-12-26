## 2026-12-26 — SIT endpoint-route rollback errno continuation

- Repository: Arlene206/padavan-4.4-2; active ref main.
- Source baseline before this slice: 7daa6c4c13a3a640d53b2d7c7ff8e55a2ee79152 (SIT LAN-address compensation now preserves its first errno). This atomic milestone extends that baseline with error provenance for owned IPv4 endpoint-route cleanup and SIT recovery-identity publication; fetch live main for the resulting SHA.
- Frozen backup backup/pre-plugin-overhaul-2026-11-14: 72f4f157a084f8184b9597ca5bf334b8080e5807; preserve read-only.
- Main-only atomic commits; no feature branches, PRs or force-push.

## Current completed slice

- wan6_sit_route4_cleanup_record() now clears stale errno before delete and metadata-clear callbacks and restores deterministic errno when either callback fails; route ownership records remain available on delete failure.
- SIT startup rollback snapshots the owned route delete/record cleanup errno, separately snapshots recovery-record publication errors, and logs status plus errno for both. SIT tunnel cleanup snapshots its error before publishing a recovery interface identity; recovery identity publication and post-cleanup identity-clear failures also log errno.
- Added three cleanup regressions to wan6_identity_policy.c and source-order assertions to check_wan6_sit_identity_rollback.py. Existing wan6-native-route-rollback.yml exercises the C identity test and checker.

## Validation boundary

- No local checkout was available; host C/Python tests have not been run locally.
- Query exact-head WAN IPv6 native route rollback regression Actions for current main SHA; the previous slice's run 52013769155 was still queued when inspected and is superseded by the new SHA's push validation.
- No MIPS firmware build/TRX validation (L3) or physical-router test (L4) is claimed.

## Next actions

1. Query the exact-main WAN IPv6 native route rollback run; inspect compile, identity regression and SIT checker steps/logs and fix any failure.
2. Continue auditing the remaining SIT rollback operations (partial tunnel link/route/address cleanup and metadata clear) for error provenance and retryable recovery state.
3. Keep independent source-backed tasks moving while checks are pending.

## Standing invariants

- Re-fetch live main before every write; create every changed blob and one complete Git tree/commit; update main with force=false and expected_sha.
- On expected-SHA rejection, inspect the new main head and rebuild; never force-push or touch the frozen backup.
- Keep host tests separate from target L3 and physical hardware L4; never claim validation that was not performed.
