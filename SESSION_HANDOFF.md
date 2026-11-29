## Current repository state

- Repository: `Arlene206/padavan-4.4-2`; development branch `main`.
- Frozen backup: `backup/pre-plugin-overhaul-2026-11-14` at `72f4f157a084f8184b9597ca5bf334b8080e5807`; immutable and untouched.
- Startup recovery and branch inventory are complete; do not repeat the already completed audits.
- QMI bounded status-file I/O, MTD lock-directory owner validation, automount/spindown lock owner+hardlink checks all have exact-host regression PASS at their recorded SHAs. XY-C1 runs #46234532228 (source `1e935140`) and #46234068594 (source `5d915648`) completed successfully for those product-source versions.
- LPRng MD5 file-read production fix is committed as `b2c39ce930524e74c2bcf0a587e64488a36c8b98`; its standalone GNU89 ASan/UBSan read regression passed, but the source-contract failed because a substring selected the earlier `hexstr` prototype rather than the MDFile definition.
- The key-buffer termination/parser fix is `02e0adbe487e55947c522147a4edda0409340805`; its full exact-head checks were still queued/running after the follow-up. The current LPRng CI source-check anchor correction is `0a056c1b695aa933c3edebb6778a958c1bc07f44`.
- Also identified a confidentiality issue in `md5key()`: its DEBUG1 line logged the raw shared key. This commit removes that disclosure and adds a static regression assertion. Check new exact-head LPRng/AI Actions for the final state.

## Active task

- MD5 file digest reads now require real EOF, bounded EINTR retries and fail-closed caller handling.
- MD5 key parsing now reserves the terminator, rejects overflow and gives `md5_receive()` the actual 256-byte buffer capacity instead of 16.
- Raw shared key debug output has been removed; the LPRng source contract requires that diagnostic to remain absent.

## Verification boundary

- On `b2c39ce`, the GNU89 ASan/UBSan read-policy test compiled and all runtime cases passed; only the Python contract slice failed due the search anchor.
- Key-buffer changes in `02e0adbe`, the corrected source-check in `0a056c1`, and the no-secret-log assertion in this commit need exact-head CI validation.
- Previous XY-C1 successes do not contain any of these LPRng source/header changes. No current LPRng target build, printer runtime or device L4 result is claimed.
- No local clone/build was possible; exact GitHub Actions provide host verification.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional.

Before context exhaustion, inspect exact-head LPRng auth, XY-C1, AI docs and Process checks for this commit. Incorporate material PASS/FAIL/PENDING changes. If facts and first action remain accurate, do not create a no-op handoff commit.

# Cross-session execution mandate

Continue stability/security work across userland and kernel code. Prefer concrete production fixes with regression coverage. Each logical task is one atomic main commit: create all blobs, one complete Git tree, one commit, then a non-forced expected-SHA update. Never create development branches/PRs or modify the frozen backup. Pending CI does not block independent work.

## Exact first action for the next GPT

1. Inspect exact-head LPRng auth/read/key/logging and AI handoff workflow status. Debug actual failures from the first causal log; verify the key-policy test and no-secret source assertion.
2. Then continue with another independent userland/kernel stability or security bug outside the LPRng MD5 read/key slice. Do not wait for XY-C1 while independent work is possible.
3. Keep target validation tied to the exact product SHA; earlier XY-C1 success did not include the LPRng changes. Do not claim printer/router device L4 verification.

Do not fabricate commits, tests, firmware artifacts or hardware checks. Update this checkpoint only when active facts or next action materially change.
