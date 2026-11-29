# Current continuation checkpoint — 2026-11-29

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`; authorized branch: `main`.
- Parent main SHA for this LPD listener select hardening: `76f7f36bdd7ad4fa74e86929b96d61d3543c8866`; this source/test/CI/handoff update is THIS COMMIT.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`. Preserve; do not modify.
- One-time startup/protocol recovery is complete. Continue directly from live main.

# Cross-session execution mandate

Continue one implementation stream across GPT conversations. Prefer source fixes and focused regression tests over planning. Use one complete Git tree and one atomic main commit per logical task; update main with `force:false` and `expected_sha`. Never force-push, create working branches or open PRs. Check each landed SHA's Actions. PASS continues, FAIL is diagnosed and repaired, PENDING permits independent work. Before context exhaustion, leave a precise first action and verification boundary.

## Active task

### Stop LPRng lpd from spinning on persistent listener select errors

- The LPD accept loop previously continued on every negative `select()` result, regardless of errno. `EINTR` is transient, but a persistent `EBADF`/other failure caused a tight CPU loop with no ability to accept clients.
- Added `lpd_select_error_should_retry()`: only a negative result with `errno == EINTR` retries. Other failures restore the captured errno, log the underlying cause, and exit nonzero. Do not unlink the PID file during teardown: its PID/start-time record is deliberately used by `process_pidfile_read_identity()` to distinguish stale instances, and startup atomically replaces stale records with `rename()`.
- Extended the existing GNU89/Werror LPD fixture for EINTR, EBADF, EIO, zero errno, timeout and ready results. The process lifecycle checker asserts the production select → retry-only-EINTR → fatal-log/exit ordering; workflow push/PR filters include the new policy header. Exact-head tests are pending for THIS COMMIT.
- Previous p910nd read-interest commit `76f7f36bdd7ad4fa74e86929b96d61d3543c8866`: p910nd regression #46317457799 PASS; process lifecycle #46317456627 PASS; NVRAM #46317456652 PASS; handoff docs #46317456738 PASS; MiniUPnP bounds #46317456600 PASS. The XY-C1 workflow #46317456664 was still building: Build XY-C1 in progress, TRX check and artifact upload pending.
- RAETH NAPI source/checker correction `f872b3a25911b9ee86dcc4af44f5fbeb01a64fe6`: exact RAETH regression #46317370262 PASS. Frozen backup `backup/pre-plugin-overhaul-2026-11-14` remains `72f4f157a084f8184b9597ca5bf334b8080e5807`; do not touch it.

## Verification boundary

- LPD select policy unit fixture and process-lifecycle source contract: pending exact-head Actions after THIS COMMIT. No local checkout/compile is available.
- XY-C1 Build, TRX verification and artifact upload: still unverified for the previous production source SHA `76f7f36` at last inspection, and newly triggered for THIS LPD source SHA. The #46317456664 run had not completed Build XY-C1; do not infer TRX/artifact success.
- The f872 RAETH host fixtures and source contract passed exact-head; MIPS GE2 DMA behavior and physical router L4 remain NOT VERIFIED.

## Exact first action for the next GPT

1. Inspect the exact-head process-lifecycle run for THIS COMMIT; repair any genuine LPD fixture/source-contract failure.
2. Inspect the matching XY-C1 workflow for THIS COMMIT and record Build XY-C1, Verify TRX output and artifact upload separately.
3. Continue another independent stability/security fix while unrelated Actions are pending. Preserve the frozen backup and the one-tree/one-commit expected-SHA workflow.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional.

Every session MUST compare live repository state with this checkpoint before ending: source/test/build baseline, active task, relevant exact-head Actions, validation boundary, blockers and exact first action. A relevant exact-head Action changing from PENDING to PASS/FAIL is checkpoint information. Update the handoff when those facts materially change; if still accurate, state that explicitly and do not create a no-op commit. This is a required accuracy check, not a requirement to edit documentation every session.

