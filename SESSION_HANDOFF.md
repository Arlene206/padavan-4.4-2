## 2026-12-26 — Partial SIT tunnel rollback errno continuation

- Repository: Arlene206/padavan-4.4-2; active ref main.
- Source baseline before this slice: fe0eac33e0e1c5dd7b742d8a62fe0b2c96b27401 (SIT route ownership and recovery-identity errno capture, with the checker main() lookup corrected).
- Frozen backup backup/pre-plugin-overhaul-2026-11-14: 72f4f157a084f8184b9597ca5bf334b8080e5807; preserve read-only.
- Main-only atomic commits; no feature branches, PRs or force-push.

## Current completed slice

- Partial SIT tunnel rollback now clears errno before link-down, route deletion and address deletion; each independent failure is captured and logged with status plus errno before proceeding to the next cleanup.
- The shared failure exit still restores the original startup errno. The existing SIT identity checker now asserts all three cleanup orderings and this final restore.

## Validation boundary

- Exact fe0eac33 Actions included WAN IPv6 native route rollback run 52014051450, queued when inspected; it is superseded by this new main SHA's push checks.
- No local checker/C test, firmware cross-build, TRX validation or physical-router test is claimed.

## Next actions

1. Query the exact-main WAN IPv6 native route rollback run for the current head; verify the identity C regression and SIT checker execute and inspect logs.
2. Continue checking the remaining startup rollback paths for cleanup errors that need explicit errno capture, including DHCP/runtime metadata reconciliation, without replacing the original failure status.
3. While checks are pending, continue independent repository work in small atomic source/test commits.

## Standing invariants

- Re-fetch live main before each write; create one complete tree and commit, then update with force=false and expected_sha.
- Never force-push, create feature work branches, or modify the frozen backup.
- Host tests, firmware L3 and physical-router L4 remain separate validation levels.
