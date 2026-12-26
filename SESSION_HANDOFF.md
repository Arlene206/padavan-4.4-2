## 2026-12-26 — DHCPv6 environment-cleanup errno neutrality

- Repository: Arlene206/padavan-4.4-2; active ref main.
- Source baseline before this slice: 8b1471e1ed3858b7a6fb7191a3caeeec9009600b (DHCPv6 rollback checker boundary escapes corrected and PASS banner moved after assertions).
- Frozen backup backup/pre-plugin-overhaul-2026-11-14: 72f4f157a084f8184b9597ca5bf334b8080e5807; read-only.
- Main-only atomic commits; no feature branches, PRs or force-push.

## Current completed slice

- dhcp6c_callback_environment_clear() now sets errno=0 when both independent unset callbacks succeed, preventing a success-path callback errno from being mistaken for later cleanup/launch failure. The first failure still wins and is preserved after both callbacks are attempted.
- Added an injected success-with-errno C regression and source checker assertions. The WAN DHCP callback stability workflow includes these paths.

## Validation boundary

- Exact 8b1471e main push run WAN DHCP callback state stability regression: 52015209052, queued when queried; this follow-up supersedes it for the new source SHA.
- No local C/Python execution, firmware L3 build/TRX validation or physical-router L4 test is claimed.

## Next actions

1. Query the exact-main WAN DHCP callback state stability and DHCPv6 IA/delegated-prefix workflows; inspect sanitizer compile/run and static checker steps/logs.
2. Continue the DHCPv6 callback session cleanup audit for success-path errno leakage and failed generation invalidation/lock retention interactions.
3. Continue separate source-backed fixes while workflows are pending.

## Standing invariants

- Re-fetch main before each write; create one full Git tree/commit and update with force=false plus expected_sha.
- Never force-push, create feature branches, or modify the frozen backup.
- Do not claim local host tests, firmware L3 or physical-router L4 validation unless performed.
