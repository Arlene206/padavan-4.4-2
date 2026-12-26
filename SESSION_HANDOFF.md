## 2026-12-26 — DHCPv6 startup rollback stop-error provenance

- Repository: Arlene206/padavan-4.4-2; active ref main.
- Source baseline before this slice: 414eae568f171d7d29bb4751fa0fc7238bf95e17 (WAN IPv6 cleanup success paths no longer leak callback errno).
- Frozen backup backup/pre-plugin-overhaul-2026-11-14: 72f4f157a084f8184b9597ca5bf334b8080e5807; read-only.
- Main-only atomic commits; no feature branches, PRs or force-push.

## Current completed slice

- detached_daemon_start_rollback_with_ops_and_errno() captures the first stop status and paired errno before process scans can overwrite errno. The extended grace variant preserves that first error across later retry stops and exposes it through a new output; existing status-only helper signatures remain compatibility wrappers.
- dhcp6c_start_failure_recover() uses the extended helper and logs stop_status plus stop_errno while the helper's return errno remains the original startup failure.
- Added detached-daemon regression coverage for negative stop errno across an EAGAIN procfs scan and for late-child retries; extended scripts/check_dhcp6c_start_presence.py. The WAN DHCP callback stability workflow includes all changed paths and the GNU89 sanitizer test.

## Validation boundary

- The exact 414eae main WAN IPv6 native route rollback run was 52014533618, queued when checked; this DHCP callback stability workflow must be queried for the new SHA.
- No local C/Python tests, firmware cross-build/TRX validation or physical-router test is claimed.

## Next actions

1. Query exact-head WAN DHCP callback stability and WAN IPv6 native route rollback workflows; inspect detached-daemon and SIT tests/checkers and fix failures.
2. Continue DHCPv6 callback/metadata cleanup audits for secondary stop/retry errors without replacing the primary startup failure.
3. Continue independent source-backed work while checks are pending.

## Standing invariants

- Re-fetch main before every write; construct one full Git tree/commit and update with force=false plus expected_sha.
- Never force-push, create feature branches, or modify the frozen backup.
- Do not claim host tests, target firmware L3 or hardware L4 validation until performed.
