## 2026-12-26 — SIT rollback errno continuation

- Repository: Arlene206/padavan-4.4-2; active ref main.
- Product/source baseline before this slice: 468169d91c3987ee876891796ba31cd58adfa289 (direct SIT startup errno handling). This atomic milestone extends that baseline with first-error errno preservation in LAN IPv6 compensation; see the newest dev_log.md entry and live main HEAD for its resulting commit.
- Frozen backup backup/pre-plugin-overhaul-2026-11-14: 72f4f157a084f8184b9597ca5bf334b8080e5807; preserve read-only.
- Main-only atomic commits; no feature branches, PRs or force-push.

## Current completed slice

- wan6_sit_restore_lan_addr6() clears errno before each independent kernel/NVRAM compensation callback, captures the first nonzero status with its errno (positive status wins; negative status uses operation errno or EIO), continues later compensation, and restores the paired errno before returning.
- start_sit_tunnel_with_snapshot() captures that secondary rollback errno immediately and includes status plus errno in its diagnostic. The original SIT startup failure errno remains the final errno at the shared rollback return.
- Added four regressions to trunk/user/rc/src/tests/wan6_identity_policy.c; extended scripts/check_wan6_sit_identity_rollback.py. Existing wan6-native-route-rollback.yml compiles/runs this test under GNU89 + ASan/UBSan and runs the checker.

## Validation boundary

- No local checkout was available; host tests/checkers have not been run locally.
- Exact-head WAN IPv6 native route rollback regression push Actions must validate this slice; query live runs for current main SHA. Also inspect earlier pending source-SHA Actions only where they remain relevant.
- No MIPS firmware build/TRX validation (L3) or physical-router test (L4) is claimed.

## Next actions

1. Query the exact-main push run for WAN IPv6 native route rollback regression; verify both GNU89 sanitizer test binaries and check_wan6_sit_identity_rollback.py execute, and triage any failure.
2. Continue the SIT teardown/rollback audit with the owned IPv4 endpoint route cleanup and SIT recovery-identity publication paths; check whether secondary cleanup failures preserve their own errno in logs without replacing the original startup error.
3. While exact-head workflows are pending, continue independent user-space stability work from the roadmap; do not wait idly.

## Standing invariants

- Re-fetch live main before every write; create all blobs and one complete Git tree/commit; update with force=false and expected_sha.
- On expected-SHA rejection, inspect the new main head and rebuild/retest; never force-push or touch the frozen backup.
- Keep host tests separate from target L3 and physical hardware L4; never claim validation that was not performed.
