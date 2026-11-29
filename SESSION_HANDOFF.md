## Current repository state

- Repository: `Arlene206/padavan-4.4-2`; development branch `main`.
- Frozen backup: `backup/pre-plugin-overhaul-2026-11-14` at `72f4f157a084f8184b9597ca5bf334b8080e5807`; immutable and untouched.
- Startup recovery/branch inventory were completed once; do not repeat completed audits.
- QMI, MTD and automount/spindown hardening have passed their documented exact-host checks. XY-C1 runs #46234532228 (product source `1e935140`) and #46234068594 (product source `5d915648`) both completed successfully, so the earlier lock-hardening product slices have L3 build/TRX/artifact evidence at those exact SHAs only.
- LPRng MD5 read fix commit `b2c39ce930524e74c2bcf0a587e64488a36c8b98`: the dedicated GNU89 ASan/UBSan regression compilation and injected read tests passed, but workflow #46235094123 failed only because its Python source-contract slice matched the earlier `hexstr` prototype before MDFile's definition.
- LPRng SIGCHLD #46235094061, AI handoff #46235094116, Process inventory #46235094049, NVRAM audit #46235094034 and Process lifecycle #46235094031 passed on `b2c39ce`.
- Commit `02e0adbe487e55947c522147a4edda0409340805` separately fixes MD5 key-buffer NUL termination and parsing capacity, and corrects the XY filter duplicate. These have not yet received exact-head LPRng or target results.

## Active task

- LPRng `MDFile()` now requires real EOF, retries at most eight consecutive EINTRs (reset after positive progress), and fails closed on EIO/exhaustion. Both MD5 authentication paths abort and clean up when digest input cannot be read completely.
- `md5key()` now reserves a terminating NUL and rejects overlong keys instead of leaving a full buffer unterminated; `md5_receive()` passes the real `sizeof(keybuffer)`.
- The Python contract failure is a test-harness boundary issue, not a production/read-policy regression. This commit anchors the checker at the MDFile definition. The standalone test covers file-read and key-copy policies under GNU89 ASan/UBSan.

## Verification boundary

- On exact SHA `b2c39ce`, host compilation and execution of all MD5 file-read sanitizer tests passed; only the source-check step failed due its incorrect start/end search anchors. Other exact-head LPRng SIGCHLD, AI/Process/NVRAM checks passed.
- The key-buffer correction in `02e0adbe` has not yet been validated on exact-head CI; after this checker correction, the dedicated LPRng workflow must run on the newest SHA.
- XY-C1 successes for `1e935140` and `5d915648` do not include the LPRng MD5 headers/source. No target build or firmware artifact for the LPRng changes is claimed.
- No local clone/build and no physical device/L4 test is claimed.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional.

Before context exhaustion, inspect exact-head LPRng auth, XY-C1, AI-docs and Process Actions. Incorporate material PASS/FAIL/PENDING transitions. If the facts and next task remain accurate, do not create a no-op handoff commit.

# Cross-session execution mandate

Continue stability/security work across userland and kernel code. Prefer bounded production fixes with regression coverage. Each logical task is one atomic main commit: create all blobs, one complete Git tree, one commit, then a non-forced expected-SHA update. Do not create branches/PRs or modify the frozen backup. Pending CI does not block independent work.

## Exact first action for the next GPT

1. Verify the latest exact-head LPRng MD5 read/key workflow and XY-C1 target run after this source-contract correction. Debug actual failures from the first causal log.
2. If host tests/source contract pass, continue with another concrete stability/security defect outside the LPRng MD5 digest/key parsing slice rather than waiting on target firmware.
3. Keep prior target successes tied to their exact product SHAs; do not claim LPRng firmware or device L4 verification until an exact-source build/device check exists.

Do not fabricate commits, tests, firmware artifacts or hardware checks. Update this checkpoint only when facts/next action materially change.
