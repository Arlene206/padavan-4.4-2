## 2026-12-26 — DHCPv6 first-token publication errno neutrality

- Repository: Arlene206/padavan-4.4-2; active ref main.
- Source baseline before this slice: d5b395351622b43b1970ebef7134673758cf6bea (session read error is preserved across failed-lock release cleanup).
- Frozen backup backup/pre-plugin-overhaul-2026-11-14: 72f4f157a084f8184b9597ca5bf334b8080e5807; read-only.
- Main-only atomic commits; no feature branches, PRs or force-push.

## Current completed slice

- dhcp6c_callback_session_write_with() now clears errno after successful atomic rename. This matters for the expected first-generation case where lstat() returns ENOENT but rename() succeeds; the prior code returned success while leaking ENOENT.
- Added a missing-state first-publication regression using the production write callback and an exact source-checker contract.

## Validation boundary

- Exact d5b395 Actions had WAN DHCP callback stability and DHCPv6 IA/delegated-prefix regression runs queued when checked (52016008515 and 52016008851); both are superseded by this SHA.
- No local C/Python execution, firmware L3 build/TRX validation or physical-router L4 test is claimed.

## Next actions

1. Query current exact-head WAN DHCP callback and DHCPv6 IA/delegated-prefix Actions; inspect tests and checker logs.
2. Continue auditing expected-error success branches and atomic session file cleanup/publication paths for errno leakage and preserved primary failures.
3. Continue independent source-backed atomic fixes while CI is queued.

## Standing invariants

- Re-fetch main before every write; build one complete Git tree/commit and update with force=false and expected_sha.
- Never force-push, use feature branches, or alter the frozen backup.
- Do not claim unrun local tests, target firmware L3 or hardware L4 validation.
