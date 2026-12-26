## 2026-12-26 — DHCPv6 session-unlock errno handoff

- Repository: Arlene206/padavan-4.4-2; active ref main.
- Source baseline before this slice: 25545db6a5591051e85a760fe4ff075a5035e989 (callback read/write retry and generation publication errno isolation).
- Frozen backup backup/pre-plugin-overhaul-2026-11-14: 72f4f157a084f8184b9597ca5bf334b8080e5807; read-only.
- Main-only atomic commits; no feature branches, PRs or force-push.

## Current completed slice

- dhcp6c_callback_session_unlock() clears errno before each independent fcntl/close step, preserves the first failure with an EIO fallback, and clears errno on success.
- Added a descriptor-backed success regression and extended check_dhcp6c_start_presence.py. The checker PASS banner is now emitted only after all assertions.

## Validation boundary

- Exact-head 25545db Actions were pending/queued, including WAN DHCP callback state stability run 52015511525 and DHCPv6 IA/delegated-prefix retry run 52015511529; this new commit supersedes them.
- No local tests/checkers, firmware L3 build/TRX validation or physical-router L4 test is claimed.

## Next actions

1. Query exact-head WAN DHCP callback and DHCPv6 IA/delegated-prefix Actions; inspect compile, sanitizer tests and static checker logs.
2. Continue auditing DHCPv6 session lock acquisition/unlock, callback generation publication and cleanup error ordering.
3. Continue independent source-backed atomic fixes while CI is pending.

## Standing invariants

- Re-fetch main before every write; create one complete Git tree/commit and update with force=false and expected_sha.
- Never force-push, use feature branches, or modify the frozen backup.
- Report host tests, firmware L3 and physical-router L4 separately and only when actually run.
