## 2026-12-26 — SIT route cleanup checker correction

- Repository: Arlene206/padavan-4.4-2; active ref main.
- Source baseline: ac345356159f8e75c487dc42f2d53c467aeb5767 (SIT endpoint-route cleanup and recovery-identity errno diagnostics). This follow-up corrects a double-escaped newline in the Python checker's test-main lookup; no C source or C regression behavior changed.
- Frozen backup backup/pre-plugin-overhaul-2026-11-14: 72f4f157a084f8184b9597ca5bf334b8080e5807; preserve read-only.
- Main-only atomic commits; no feature branches, PRs or force-push.

## Current validation state

- Exact ac345356 Actions run 52013975514 (WAN IPv6 native route rollback regression) was queued when checked; that run does not include this checker-only correction. Query the fresh exact-main run after this commit.
- No local checker/C tests, firmware cross-build, TRX validation or hardware test is claimed.

## Next actions

1. Query the exact-main WAN IPv6 native route rollback Actions run and inspect the compile, identity test, native route test and SIT checker results/logs.
2. Continue auditing remaining SIT rollback steps for partial tunnel link/route/address cleanup and runtime metadata clearing; preserve each secondary error and keep recovery identity retryable.
3. Continue independent source-backed work while checks remain pending.

## Standing invariants

- Re-fetch main before each write; create a complete atomic Git tree/commit, then update with force=false and expected_sha.
- Never force-push, develop on a feature branch, or alter the frozen backup.
- Distinguish host test validation from target firmware L3 and physical-router L4.
