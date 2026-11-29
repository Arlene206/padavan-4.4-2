## Current repository state

- Repository Arlene206/padavan-4.4-2; development branch main.
- Frozen backup backup/pre-plugin-overhaul-2026-11-14 at 72f4f157a084f8184b9597ca5bf334b8080e5807, untouched.
- Startup recovery and branch inventory were completed once; do not repeat.
- QMI, MTD, automount and spindown hardening have exact-host regression coverage. Storage hotplug/AI docs/Process passed on b87958d; XY-C1 runs #46234532228 (source 1e935140) and #46234068594 (source 5d915648) completed PASS for those exact product-source SHAs.
- LPRng MD5 file-read fix commit b2c39ce added bounded MDFile reads and fail-closed callers; 02e0adbe fixed key buffer termination/capacity and XY path filter; 0a056c1 attempted to fix the MDFile source-contract anchor; 8bf442276442d8fe7eeeb0f49bd6e447d0f14329 removed raw shared-key DEBUG1 logging and added the confidentiality assertion.
- Exact-head LPRng workflow #46235407525 on 8bf442276 compiled and passed the GNU89 ASan/UBSan read regression; the source-contract failed because its escaped-newline string anchor was wrong. This commit changes only that anchor.
- AI docs #46235407477, Process inventory #46235407536, and LPRng SIGCHLD #46235407564 passed on 8bf442276; NVRAM #46235407492 and XY-C1 #46235407510 were in progress at last inspection.

## Active task

- MD5 file digests require real EOF; I/O errors/exhausted EINTR are propagated, and both authentication callers abort on an incomplete digest.
- MD5 key parsing reserves a NUL byte, rejects truncation, and md5_receive supplies the actual buffer length.
- The md5key raw shared-secret diagnostic was removed.
- The current change repairs the source-contract search anchor; it does not change production behavior.

## Verification boundary

- On SHA 8bf442276, the LPRng test compiled under GNU89 ASan/UBSan and all runtime tests passed; only the Python source contract failed because its Python search literal used the wrong newline escaping.
- Key-buffer and secret-log assertions have not passed on any exact final SHA yet; the current correction must re-run them.
- XY-C1 #46235407510 was still in progress for product-source SHA 8bf442276. Previous XY successes for 1e935140 and 5d915648 do not validate LPRng changes. No newer L3/L4 claim is made.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional.

Before context exhaustion, inspect latest exact-head LPRng auth, XY-C1, AI-docs and Process runs. Record actual PASS/FAIL/PENDING status. If the same next action remains valid, do not create a no-op handoff commit.

# Cross-session execution mandate

Continue security/stability work across userland and kernel. Prefer concrete source fixes with regression coverage. Each logical task uses one atomic main commit: create all blobs, one complete Git tree, one commit, then non-forced expected-SHA ref update. No new branches/PRs; do not touch frozen backup. Pending CI does not block independent work.

## Exact first action for the next GPT

1. Verify the corrected LPRng MDFile source contract and key-policy/no-secret assertions on the exact new SHA; inspect the XY-C1 job for this SHA.
2. Debug actual failures from the first causal log, then proceed to another independent userland/kernel stability/security bug rather than waiting on target build.
3. Do not claim LPRng firmware/device testing until an exact-source XY-C1 run completes Build, TRX and artifact stages; no printer/router L4 test is recorded.

Do not fabricate commits, tests, firmware artifacts or hardware checks. Update this checkpoint only when the next action materially changes.
