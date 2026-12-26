## 2026-12-26 — DHCPv6 address command validation errno

- Repository: Arlene206/padavan-4.4-2; active ref main.
- Source baseline before this slice: 486acb0b21f46573c818db7f7ebba68ee2d738e6 (IA integration checker quote escape fixed after the ifaddrconf success-path errno normalization).
- Frozen backup backup/pre-plugin-overhaul-2026-11-14: 72f4f157a084f8184b9597ca5bf334b8080e5807; read-only.
- Main-only atomic commits; no feature branches, PRs or force-push.

## Current completed slice

- ifaddrconf() now sets errno=EINVAL when its command enum is neither IFADDRCONF_ADD nor IFADDRCONF_REMOVE; the invalid-command failure is deterministic and occurs before socket creation.
- Extended scripts/check_dhcp6c_ia_publication.py to enforce the switch default's EINVAL contract.

## Validation boundary

- Exact-head DHCPv6 IA run 52017037701 for 486acb was queued when last checked; this follow-up requires a new exact-head Actions result.
- No local C/Python test execution, firmware L3 build/TRX validation or physical-router L4 test is claimed.

## Next actions

1. Query exact-head DHCPv6 IA publication/delegated-prefix Actions and inspect test/checker logs.
2. Continue auditing IA lease update and removal paths for first-error preservation and correct retryable ownership state.
3. Continue independent DHCPv6 callback work while checks remain pending.

## Standing invariants

- Re-fetch main before every write; create one complete Git tree/commit and update with force=false and expected_sha.
- Never force-push, use feature branches, or touch the frozen backup.
- Do not claim local host, target firmware L3 or hardware L4 validation unless performed.
