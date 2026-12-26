## 2026-12-26 — Preserve DHCPv6 callback errors across unlock cleanup

- Repository: Arlene206/padavan-4.4-2; active ref main only.
- Previous source baseline: f815cfa934534af8a2a3321bcab32cf31364c85d (invalid DHCPv6 address-operation command now reports EINVAL before socket creation).
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14`: 72f4f157a084f8184b9597ca5bf334b8080e5807; read-only.

## Completed source slice

- In `dhcp6c_main()`, a failed coherent-settings snapshot could be hidden by a subsequent callback-session unlock error; the same masking occurred when LAN-address/DNS publication failed and unlock then failed.
- The callback now normalizes and captures secondary unlock errno, logs it independently, and preserves the primary snapshot/lease error with `dhcp6c_callback_primary_errno()`. An unlock failure after successful callback work remains fatal and is returned/logged as the error.
- Extended `scripts/check_dhcp6c_start_presence.py` with ordering assertions for both callback failure paths. The existing C regression `test_primary_operation_errno_survives_cleanup_failure()` covers primary-vs-cleanup error precedence.
- The source, checker, dev log and this handoff were committed as one atomic tree/commit.

## Validation boundary

- On previous exact source SHA `f815cfa934534af8a2a3321bcab32cf31364c85d`, WAN DHCP callback run `52017135789`, DHCPv6 IA run `52017135709`, and XY-C1 firmware run `52017135749` were queued at inspection. Those results do NOT validate this follow-up.
- Query the new commit's exact-head push runs for WAN DHCP callback, DHCPv6 IA/delegated-prefix, and XY-C1; inspect any completed logs.
- No local checker/C execution, target MIPS/uClibc build, TRX/artifact verification, or physical-router test is claimed.

## Next actions

1. Inspect exact-head Actions for this commit; repair actual failures only.
2. Continue the IA prefix/address cleanup and retry ownership audit from `dhcp6c_ia.c` (`update_ia`, `remove_iaprefix`, `pref_cleanup`, `iapref_timo`), adding tests for any concrete defect.
3. Return to remaining callback-session lifecycle cases: stale-generation and non-DHCPv6 early-return unlock diagnostics, and repeated retained-lock recovery behavior.

## Standing invariants

- Re-fetch main before each write; create all blobs, one complete tree/commit, then update main with `force=false` and the exact `expected_sha`.
- Never force-push, create feature branches/PRs, or modify the frozen backup.
- Do not claim tests, firmware or hardware validation that were not performed.
