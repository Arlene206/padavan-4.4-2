## 2026-12-26 — DHCPv6 owner-lock success errno neutrality

- Repository: Arlene206/padavan-4.4-2; active ref main.
- Source baseline before this slice: 8abcb5f42519cc28e8a8bf7937f11a09d5b28480 (generation-zero missing-state read now returns errno-clean success).
- Frozen backup backup/pre-plugin-overhaul-2026-11-14: 72f4f157a084f8184b9597ca5bf334b8080e5807; read-only.
- Main-only atomic commits; no feature branches, PRs or force-push.

## Current completed slice

- dhcp6c_callback_session_owner_lock_with() now clears errno on retained-descriptor reuse and on successful acquisition through its injected lock operation; explicit validation and poisoned-state errors remain unchanged.
- Added C assertions using a fake lock operation that sets errno on success and a stale errno before descriptor reuse; source checker verifies both success paths.

## Validation boundary

- Exact 8abcb5 Actions included WAN DHCP callback stability 52015805622 and DHCPv6 IA/delegated-prefix retry 52015805608, queued when inspected; they are superseded by this commit.
- No local C/Python execution, firmware L3 build/TRX validation or physical-router L4 test is claimed.

## Next actions

1. Query exact-head WAN DHCP callback and DHCPv6 IA/delegated-prefix Actions; inspect compile, sanitizer and checker logs.
2. Continue auditing DHCPv6 session lock acquisition/read/write/invalidation for incorrect error classification or authority retention.
3. Continue independent source-backed atomic fixes while checks are pending.

## Standing invariants

- Re-fetch main before every write; create one complete Git tree/commit and update with force=false and expected_sha.
- Never force-push, use feature branches, or modify the frozen backup.
- Do not claim local tests, target firmware L3 or physical-router L4 unless performed.
