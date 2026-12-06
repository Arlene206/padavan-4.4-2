# SESSION HANDOFF

## Cross-session execution mandate

Recover once, then execute. One logical slice uses one atomic main commit: create all changed blobs, one complete tree and one commit; update main only with force:false and expected_sha equal to the parent head. Never force-push. Before context exhaustion, close the active safe slice and leave an accurate first action. Do not ask the user what to do next.

## Current repository state

- Repository: Arlene206/padavan-4.4-2; parent before this slice: c95d66f23ad5e66f27d29a8958fb456160ba4558.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`; read-only.
- Startup protocol and branch recovery were completed once; do not repeat broad audit.
- Root `dev_log.md` has 41 records before this commit and 42 after it, below the 120-record rotation threshold.

## Active task

1. P1 — Fix shared `compare_text_files()` conflating read errors with clean EOF. Before this slice, two `fgets()` calls returning NULL led to 0 (“equal”) whenever both were NULL, without checking `ferror()`; simultaneous errors could therefore be reported as identical content.
2. Added `text_file_compare_streams()`: return 0 only at simultaneous clean EOF, 1 for content mismatch, and -1 with the underlying errno (or EIO) on read error. The wrapper now propagates open/read/close errors and rejects null paths. GNU89 ASan/UBSan regression uses readable directory streams to deterministically inject EISDIR while preserving equal/different and argument-boundary coverage.
3. Previous timezone early-boot status propagation commit `c95d66f23ad5e66f27d29a8958fb456160ba4558`: exact timezone workflow #47705677151 PASS (both checked-timezone and shared mapping GNU89 ASan/UBSan tests plus Python source contract); AI handoff docs #47705677022 PASS. XY-C1 run #47705676886 was IN_PROGRESS in dependency setup at last poll; Build/TRX/artifact remain unconfirmed. NVRAM boundary audit #47705677152 was still running its final raw-ioctl/kernel-caller audit. These results are for the parent only.
4. This slice modifies shared firmware source, a new production policy header, host regression, shared-stdio source checker/workflow and XY-C1 production input path filter. Exact-head shared-stdio host workflow and XY-C1 Build, TRX verification and artifact upload are required.
5. Physical router L4 remains NOT VERIFIED.

## Verification boundary

- The standalone comparison-policy regression was locally compiled and run with GNU89, `-Wall -Wextra -Werror`, ASan and UBSan; result PASS. This was an isolated policy/test compilation, not a full router firmware build.
- No local checkout is available; full firmware compilation and the Python repository source checker were NOT RUN locally.
- Exact-head Actions must verify the shared-stdio C regression and checker; firmware L3 requires exact-source XY-C1 Build, TRX verification and artifact upload. Parent SHA results do not transfer.
- Host Actions L2, firmware artifact L3 and physical router L4 are separate evidence levels.

## Exact first action for the next GPT

Fetch live main and exact-push Actions for this slice. First inspect shared-stdio regression: both sanitizer test executables and `check_shutils_io_retry.py` must pass. Repair the first causal failure if any. Confirm exact-head XY-C1 Build, TRX verification and artifact upload all SUCCESS before marking L3. Continue another source-backed task while unrelated runs remain pending.

## Verification discipline

Report exact SHA/run evidence only. Do not infer firmware L3 from host tests or hardware L4 from CI.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Before ending, inspect live main, exact-SHA Actions, root dev-log record count and frozen-backup SHA. Update this handoff/log only when facts or the first action materially change. Do not create no-op commits.
