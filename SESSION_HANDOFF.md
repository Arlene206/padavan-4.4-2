## 2026-12-26 — Preserve DHCPv6 read error during lock release

- Repository: Arlene206/padavan-4.4-2; active ref main.
- Source baseline before this slice: 5acdebc78f5ec5d6590ee95edab98a2f926ae454 (owner-lock success paths now normalize errno).
- Frozen backup backup/pre-plugin-overhaul-2026-11-14: 72f4f157a084f8184b9597ca5bf334b8080e5807; read-only.
- Main-only atomic commits; no feature branches, PRs or force-push.

## Current completed slice

- dhcp6c_callback_session_lock_with() captures a failed state-read errno before best-effort unlock, clears errno around the unlock cleanup, and restores the original read error before closing the lock descriptor.
- Added an injected read-failure regression plus checker source-order assertions.

## Validation boundary

- Exact 5acdebc Actions had only the process-lifecycle inventory run queued in the last exact-head listing; previous 8abcb5 runs for DHCP callback and IA/delegated-prefix regression were queued and superseded. Query current SHA-specific runs.
- No local C/Python execution, firmware L3 build/TRX validation or physical-router L4 test is claimed.

## Next actions

1. Query exact-head WAN DHCP callback and DHCPv6 IA/delegated-prefix Actions, plus the process inventory workflow; inspect logs and repair any failures.
2. Continue reviewing lock acquisition, callback state reads, publication and failed cleanup for primary-error preservation and fail-closed lock retention.
3. Continue independent source-backed atomic development while checks are pending.

## Standing invariants

- Re-fetch main before every write; build one complete Git tree/commit and update with force=false and expected_sha.
- Never force-push, create feature branches, or modify the frozen backup.
- Keep local tests, target firmware L3 and physical-router L4 distinct from CI results.
