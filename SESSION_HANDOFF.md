# SESSION HANDOFF

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`.
- Current source/validation tree SHA: `95b0e01dcd3b998134de303c83b947547e37002a` (the latest non-documentation commit; the newer handoff checkpoint is documentation-only and leaves this tested source tree unchanged).
- Latest production-source change under validation: `99e0576f3c0ab29d5ab9d00a08d4072d807d57df` — `Bound individual files during MTD boot archive extraction`. The `95b0...` follow-up only corrected the host-side source checker and updated the development log; it did not alter firmware production inputs.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`; re-checked unchanged and must remain read-only.
- No local firmware checkout/compiler or physical router is available. No local C/shell compile or router L4 result is claimed.
- Legacy PR #1 is closed/unmerged. Do not port its superseded CA/HMAC work.

## Active task

### MTD boot archive extraction bound and exact-SHA validation

- Production change `99e0576f3c0ab29d5ab9d00a08d4072d807d57df` runs both `bzcat` and `tar xf` under `ulimit -f 16384` (8 MiB, in 512-byte blocks). Previously MTD boot extraction bounded the decompressed tar stream but not individual regular-file output; a small archive could still request a huge extracted member in RAM-backed staging.
- Regression `trunk/user/scripts/tests/mtd_storage_load_transaction.sh` injects an 8 MiB + 1 byte member and verifies the tar process inherits the file-size limit and the old live tree/hash/save lock remain intact. `scripts/check_mtd_storage_save.py` checks the production and runtime contract.
- Exact production-SHA MTD workflow #47757528905 on `99e0576...`: **PASS** (job #146424180870).
- Exact-parent USB storage workflow #47757528884 on `99e0576...`: initially **FAIL** only in `scripts/check_storage_safe_remove.py:2066`; its source assertion still expected the former unbounded tar command. The MTD load/fill runtime regression passed before that stale checker assertion failed.
- Corrected the checker atomically on `main` in commit `95b0e01dcd3b998134de303c83b947547e37002a` (parent `99e0576...`): require the bounded `ulimit -f "$load_max_blocks" && tar xf ...` extraction and preserve its ordering before startup validation/publication. Updated `dev_log.md` in the same tree/commit.
- Exact checker-fix-SHA USB storage workflow #47758041721 on `95b0e01...`: **PASS**; all 59 storage regression/check steps completed successfully, including the MTD shell/runtime and static contract checks.
- Exact checker-fix-SHA XY-C1 workflow #47758041745: overall **success**, but firmware-input detector classified this checker/docs-only commit as non-production. Build XY-C1, TRX verification and artifact upload were **skipped**. This is not a firmware L3 result.
- Exact production-SHA XY-C1 workflow #47757528877 on `99e0576...`: **PENDING** at last poll. Job #146424181292 passed firmware-input detection (step 43); Build XY-C1 (step 44) was in progress; TRX verification (45) and artifact upload (46) were pending. Re-poll this exact run before making any L3 statement.
- Other #95b0 exact-head push checks passed: 802.1x event-loop #47758041674, MiniUPnP select bounds #47758041669, MiniUPnP UDP framing #47758041602, AI handoff docs #47758041791, MiniUPnP NFQUEUE #47758041647, and HTTPD security #47758041623.
- A bounded review of current WAN teardown and ZeroTier lifecycle did not confirm another actionable defect. Do not repeat those broad audits; next source change must be based on a distinct, concrete caller path.

## Historical completed source slices

- Storage home-link restoration: `restore_home_dir()` changed from following `stat()` semantics to one `lstat()` classification, preserving real directories/exact managed symlinks while rejecting unrelated symlinks/files and avoiding unlink-after-absence races. Production commit `9a81d396c6064012fb1089a4febb540eda8580e4`; exact USB storage #47754224840 passed. Its earlier XY-C1 #47754224875 passed Build/TRX/artifact on that exact SHA only.
- Process lifecycle notification errno: `service_lifecycle_notify()` preserves the original errno across snapshot release. Production commit `e46099e19e6e7b6cda5fab332450f2c5998343cd`; Process inventory/lifecycle, AI handoff, NVRAM audit and XY-C1 #47755906086 passed on that exact SHA. Do not transfer these results to later source commits.
- These historical details and earlier work remain in `dev_log.md` / Git history; do not repeat completed implementation.

## Verification boundary

- L2 host/Actions for the MTD bound: **PASS** on exact production SHA `99e0576...` for MTD workflow #47757528905, and on exact checker-fix SHA `95b0e01...` for USB storage workflow #47758041721.
- Firmware L3 for current production SHA `99e0576...`: **PENDING** until exact run #47757528877 completes Build XY-C1, TRX verification and artifact upload successfully on that same SHA. If that run fails, inspect its job log and classify source/build failure versus infrastructure.
- XY-C1 #47758041745 on `95b0...` is host-only for this checker/docs-only descendant: Build/TRX/artifact skipped by design; do not record it as L3.
- Earlier source SHA `e46099e...` has its own successful XY-C1 Build/TRX/artifact evidence; it does not establish L3 for `99e0576...`.
- Physical-router L4 remains **NOT VERIFIED**. No local build/test is claimed.
- Frozen backup `72f4f157a084f8184b9597ca5bf334b8080e5807` remains unchanged.

# Cross-session execution mandate

Recover once, then execute. Use one atomic main commit per logical multi-file slice: create all blobs, one complete Git tree and one parented commit, then update main with `force:false` and `expected_sha` equal to the fetched parent. Never force-push or modify the frozen backup. On PASS continue; on FAIL inspect the job log and repair; on PENDING continue independent work. Do not ask what to do next.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Every session MUST inspect live main, frozen backup, relevant exact-head Actions and the active task. Record material changes only; if this handoff remains accurate, do not rewrite it. Before context exhaustion, finish the current safe slice and leave exact source SHA/test/CI status. Never create a docs-only follow-up commit merely to chase completed CI.

## Exact first action for the next GPT

1. Re-poll XY-C1 Firmware Validation run #47757528877 for production source SHA `99e0576f3c0ab29d5ab9d00a08d4072d807d57df`. Require Build XY-C1, TRX verification and artifact upload all to pass on this exact SHA before recording L3.
2. If #47757528877 fails, inspect job #146424181292 logs and determine whether the cause is source/build or infrastructure; repair production only for a demonstrated defect.
3. While that run is pending, continue with a distinct caller-backed P1/P2 RC, WAN, storage or configuration-boundary defect. The MTD static checker correction is complete; WAN teardown and ZeroTier lifecycle have already been reviewed in this session without a confirmed new defect.
4. Use full Git trees and non-forced expected-SHA updates only. Keep `72f4f157a084f8184b9597ca5bf334b8080e5807` read-only.
