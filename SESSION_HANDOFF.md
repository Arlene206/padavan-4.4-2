## 2026-12-26 — DHCPv6 callback I/O errno isolation

- Repository: Arlene206/padavan-4.4-2; active ref main.
- Source baseline before this slice: 18be4a7c45110a5c33b977b7839996fd9d48faa8 (callback environment cleanup now exits errno-clean on success).
- Frozen backup backup/pre-plugin-overhaul-2026-11-14: 72f4f157a084f8184b9597ca5bf334b8080e5807; read-only.
- Main-only atomic commits; no feature branches, PRs or force-push.

## Current completed slice

- DHCPv6 callback read/write retry adapters now clear errno before each injected syscall, convert negative results without a callback errno to EIO, and return with errno=0 on nonnegative success. This prevents stale EINTR from causing a spurious retry and prevents success callbacks from leaking errno.
- Generation advancement clears errno before generation calculation and the write callback, preserves the real callback error or deterministic EIO across token invalidation, and resets errno on successful publication.
- Added C tests for stale errno, errno-less failure, success callbacks that set errno, and generation publication. Extended scripts/check_dhcp6c_start_presence.py.

## Validation boundary

- Exact 18be4a main Actions were queued when inspected, including WAN DHCP callback state stability run 52015311623 and DHCPv6 IA/delegated-prefix retry run 52015311627; these prior-SHA runs are superseded for this change.
- No local C/Python test execution, firmware L3 build/TRX validation or physical-router L4 test is claimed.

## Next actions

1. Query exact-main WAN DHCP callback state stability and DHCPv6 IA/delegated-prefix Actions; inspect compiler, sanitizer, and source-checker logs.
2. Continue DHCPv6 callback session state auditing, especially lock/unlock result handling and failed generation publication/token invalidation.
3. Keep progressing independent source-backed fixes while Actions remain pending.

## Standing invariants

- Re-fetch live main before every write; publish one complete Git tree/commit and update with force=false and expected_sha.
- Never force-push, create feature branches, or modify the frozen backup.
- Distinguish unrun local host tests, firmware L3 and hardware L4 validation from GitHub Actions results.
