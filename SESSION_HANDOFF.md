## 2026-12-26 — DHCPv6 rollback checker correction

- Repository: Arlene206/padavan-4.4-2; active ref main.
- Source baseline: 4224cbbec827b9e1970d6e713e3db0e400670e4d (DHCPv6 detached-daemon rollback retains and reports the first stop status/errno separately from the primary startup error).
- Frozen backup backup/pre-plugin-overhaul-2026-11-14: 72f4f157a084f8184b9597ca5bf334b8080e5807; read-only.
- Main-only atomic commits; no feature branches, PRs or force-push.

## Current completed slice

- Corrected the Python checker function-boundary literals to match real newline-delimited C declarations and moved the PASS output to the very end, after all DHCPv6 stop-errno assertions.
- The detached-daemon regression and DHCPv6 caller source were not changed in this checker-only follow-up.

## Validation boundary

- Previous exact-head checks on 4224cbb were queued: WAN IPv6 native route rollback run 52015039524 and WAN DHCP callback state stability run 52015039589. They are superseded for this checker correction; query fresh exact-head runs.
- No local C/Python execution, firmware L3 build/TRX validation or physical-router L4 test is claimed.

## Next actions

1. Query exact-head WAN DHCP callback state stability and WAN IPv6 native route rollback Actions; inspect compile, C regression and Python checker steps/logs.
2. Continue DHCPv6 startup/stop callback error-provenance audit, especially environment cleanup, process scans and callback generation invalidation; preserve secondary errors without replacing the primary.
3. Keep progressing independent source-backed atomic fixes while workflows are pending.

## Standing invariants

- Re-fetch live main before every write; construct one complete Git tree/commit and update with force=false and expected_sha.
- Never force-push, create feature branches, or modify the frozen backup.
- Do not claim local host tests, target firmware L3 or physical-router L4 validation unless actually run.
