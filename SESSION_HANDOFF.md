# Current handoff — 2026-12-01

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`; live main at the time of this checkpoint was `c9dc7b9e2082595bdd7896c15bca501218b36d31`.
- Engineering source baseline: FRP paired-config rollback preflight fix in `c9dc7b9e2082595bdd7896c15bca501218b36d31`.
- Frozen backup branch `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`; read-only.
- Startup protocol and previous handoff recovery were completed once. Do not repeat broad completed audits.
- Continue direct, atomic commits on `main`; no feature branch, PR, force-push or partial multi-file commit.

## Active task

- **FRP paired config publication regression repair:** `frp_publish_enabled_configs()` previously set rollback-active state before staged-file/target validation and private backup setup. An early preflight failure could then trigger EXIT rollback, where an absent stage was interpreted as a possibly consumed publish and the existing last-good target was removed.
- Commit `c9dc7b9e2082595bdd7896c15bca501218b36d31` moves rollback activation after both role preflights, private backup-directory allocation/mode verification and recovery-path initialization.
- Added `trunk/user/frp/tests/frp_config.sh` cases for missing client and server stages, preserving both prior live configs; `scripts/check_frp_lifecycle.py` enforces the transaction activation ordering.
- The next independent source-level stability/security candidate is bounded EINTR handling in `trunk/user/rc/src/modem_qmi_credentials_file.h` (`modem_qmi_credentials_write_all()` currently retries EINTR without a bound). Add write-call fault injection and bounded-retry regression before changing that helper.

## Verification boundary

- FRP exact-head run #46563667442 for `c9dc7b9e2082595bdd7896c15bca501218b36d31`: **PASS** (`frp-lifecycle` job).
- AI handoff docs exact-head run #46563667644 for that same SHA: **FAIL** because this handoff lacked the required mandatory end-of-session accuracy checkpoint section and used non-canonical section headings. Fixing that governance/validation defect is the current immediate documentation repair; rerun the validator on the repair SHA.
- XY-C1 workflow run #46563667996 for the same production-source SHA was **IN_PROGRESS** at the last check. Require cross-build, Build XY-C1, TRX verification and artifact upload to finish successfully before claiming L3. A skipped or pending stage is not a pass.
- FRP regression source/test/checker are in the FRP workflow's push and pull-request path filters. The production FRP script is in the XY-C1 push path filter.
- A focused isolated shell reproduction established that the old transaction ordering could delete the last-good target and that deferred activation preserves it; this was not a run of the repository's complete suite. No physical-router L4 validation is claimed.
- Prior NFS stop-race exact-head run #46561512284 and AI handoff run #46561512349 passed for `bf16aced7e16a77c4d0e74a5d4a31cad9e467333`; do not reopen NFS or MTK rollback work without new failing evidence.

## Exact first action for the next GPT

1. Fetch current main and inspect exact-head run #46563667644's successor on the handoff-repair SHA; require AI handoff docs PASS and inspect the failing log if it remains red.
2. Poll/inspect XY-C1 run #46563667996 by exact `head_sha=c9dc7b9e2082595bdd7896c15bca501218b36d31`; require Build, TRX verification and artifact upload to pass before claiming L3. If it has failed, inspect the failed job log and fix the actual cause.
3. Then implement the bounded EINTR retry in `modem_qmi_credentials_write_all()`, with deterministic transient and persistent EINTR write injection, update its USB modem workflow contract if needed, and validate the resulting exact SHA. Do not wait idly on pending Actions.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Every session MUST inspect live repository state, source/test/build baseline, exact-head Actions, unresolved blockers, validation boundary and exact first action. Relevant exact-head Actions changing from PENDING to PASS/FAIL are checkpoint facts. If all facts and the next action remain accurate, explicitly conclude the check with no file change and no commit.

## Operating constraints

- For each logical task: source change, regression, required validation, then one atomic Git tree/commit parented to refreshed `main`; update `main` with `force:false` and `expected_sha`.
- Keep all multi-file changes in one complete Git tree/commit; never publish per-file intermediate commits.
- Preserve security, architecture, compatibility and necessary test rules in the repository protocol.
- Never infer PASS from PENDING or a skipped job; record exact commit SHAs and unresolved validation boundaries.

# Cross-session execution mandate

Continue the same implementation stream across GPT conversations. For each logical change, create all blobs, one complete Git tree and one commit parented to live main; update main with a non-forced compare-and-swap. Before context exhaustion, finish a safe slice, verify exact-SHA Actions, and leave the next GPT a precise first action. Do not ask the user what to do next.
