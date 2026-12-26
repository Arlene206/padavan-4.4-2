## 2026-12-26 — DHCPv6 generation-zero read errno neutrality

- Repository: Arlene206/padavan-4.4-2; active ref main.
- Source baseline before this slice: 2c072c28a9f1f1d149d66ffdab380231b6d808a1 (DHCPv6 session unlock clears errno independently across fcntl/close and on success).
- Frozen backup backup/pre-plugin-overhaul-2026-11-14: 72f4f157a084f8184b9597ca5bf334b8080e5807; read-only.
- Main-only atomic commits; no feature branches, PRs or force-push.

## Current completed slice

- dhcp6c_callback_session_read_with() now treats ENOENT under allow_missing as errno-clean success with generation zero, and ensures successful read/close ends with errno=0. Failed close without a usable errno maps to EIO.
- The stop-fencing regression verifies that the first lock acquisition with no generation file succeeds with errno=0; the checker enforces the source contract.

## Validation boundary

- Exact 2c072c Actions included WAN DHCP callback stability run 52015651137 and DHCPv6 IA/delegated-prefix regression run 52015651172, queued when inspected; both are superseded by this SHA.
- No local C/Python execution, firmware L3 build/TRX validation or physical-router L4 test is claimed.

## Next actions

1. Query exact-head WAN DHCP callback, DHCPv6 IA/delegated-prefix and firmware validation workflows; inspect the relevant sanitizer/source-checker output.
2. Continue auditing process-state/session lock acquisition and cleanup for success-path errno leaks or stale callback authority.
3. Continue independent source-backed atomic tasks while checks remain pending.

## Standing invariants

- Re-fetch main before each write; create one complete Git tree/commit and update with force=false and expected_sha.
- Never force-push, create feature branches, or modify the frozen backup.
- Separate unrun local tests, target firmware L3 and physical-router L4 from actual GitHub Actions results.
