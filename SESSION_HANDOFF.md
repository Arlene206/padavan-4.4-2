# Current session handoff — 2026-12-03

# Cross-session execution mandate

Continue the same main-only engineering job. For each logical source/test slice, use Git data APIs to create all blobs, one tree and one commit, then advance main with a non-forced compare-and-swap using expected_sha. Each logical slice is one atomic main commit. Never force-push, create PRs or modify the frozen backup. Inspect Actions by exact head SHA and continue independent work while checks are pending. Do not ask the user what to do next.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional.
Before context exhaustion, every session MUST inspect the live repository state, exact-head Actions, current active task, validation limits, blockers and the precise first action for the next session.
A relevant exact-head Action changing from PENDING to PASS/FAIL is checkpoint information.
If all checkpoint facts and the first action are already accurate, explicitly conclude the check with no file change and no commit.

## Current repository state

- Repository: Arlene206/padavan-4.4-2; active branch main.
- Parent main for this checker/documentation slice: 65f645d09e18980469c5010c5980e71e1ecbbf58. The current commit is a direct descendant; fetch live main before every subsequent write.
- Frozen backup/pre-plugin-overhaul-2026-11-14: 72f4f157a084f8184b9597ca5bf334b8080e5807; unchanged and immutable.
- Legacy PR #1 remains closed and unmerged.
- Product-source baseline for the recent LLTD transaction-lock work: 373cd143ac63dda17e187abb1d7cbb81b23ca7ea. Descendants through 65f645d09e18980469c5010c5980e71e1ecbbf58 changed workflows, checkers and documentation only; no firmware product source changed after this baseline.

## Active task

### Close the storage checker and handoff-documentation regressions

- LLTD RC start/stop/restart use the RC-wide `/tmp/.lltd.lifecycle.lock`, distinct from lld2d's per-interface PID-publication flock. Public operations serialize; restart holds one transaction lock over the unlocked stop/start internals.
- The SCUTClient and MentoHUST lifecycle scripts own stop/start/restart transactions. Their C service wrappers delegate to the scripts; the shell stop helpers use identity-bound `pl_stop_named`, preserve status, and hold the per-daemon lifecycle lock.
- `scripts/check_storage_safe_remove.py` had been updated to inspect those shell-owned contracts, but passed `func_stop(){` to the brace-aware `body()` helper. The helper expects `func_stop()` and locates the opening brace itself. This commit corrects that checker call; production shell/C code is unchanged.
- Root `dev_log.md` reached 120 records. This commit archives the oldest 100 into `docs/dev-log/2026/12/part-054.md`, retains the newest 20, adds the current entry, and updates `docs/dev-log/INDEX.md` in the same atomic tree.
- The P1 RC/PID 1 startup-result propagation review found and fixes a confirmed RWFS boot-selector defect: `nvram_get_int("mtd_rwfs_mount")` calls the legacy getter, whose implementation maps both a missing key and a failed checked NVRAM backend read to `0`. `mount_rwfs_partition()` therefore silently skipped RWFS mounting when the NVRAM device/lock/read failed. This commit switches to `nvram_get_checked()`, preserves absent/empty as the legacy disabled default, validates strict 0/1 values, and returns the actual backend errno (or EIO fallback). The policy helper has missing/error/valid/malformed regression coverage. Next, validate the storage workflow and exact-source XY-C1 build, then continue the adjacent boot path for any separate confirmed failure.

## Verification boundary

- LLTD lifecycle workflow #47146224877: SUCCESS on b2c8cc0b0fa85d1ce85960068c6f3cb9c0c0a6b4.
- PID 1 notification queue #47146224911: SUCCESS on b2c8cc0b0fa85d1ce85960068c6f3cb9c0c0a6b4.
- Process inventory/integration #47146224916: SUCCESS on b2c8cc0b0fa85d1ce85960068c6f3cb9c0c0a6b4.
- XY-C1 firmware #47145547085: SUCCESS on product-source SHA 373cd143ac63dda17e187abb1d7cbb81b23ca7ea. Build XY-C1, Verify TRX output and artifact upload all completed successfully; artifact 15748221674 is 12,919,559 bytes. This verifies L3 for that product-source tree. Later descendants through 65f645d09e18980469c5010c5980e71e1ecbbf58 contain no firmware product-input changes.
- XY-C1 #47147136954 on 92662b0: host checks SUCCESS, but Build, TRX and artifact steps were SKIPPED by the production-input detector; this is not a separate L3 result.
- USB storage hotplug #47147136869 on 92662b0: FAILURE at the stale checker function signature `func_stop(){`; corrected in this commit, exact-head rerun pending.
- AI handoff docs #47147398161 on 65f645d09e18980469c5010c5980e71e1ecbbf58: FAILURE because `dev_log.md` contained 120 records; this commit performs the required 100-record rotation and restores a 21-record root log, exact-head rerun pending.
- Storage workflow run #47150314864 on product-source SHA `b5781612fb3e19ec6b66c6ad6fbfe7a75b31bc7c`: FAILURE before job creation (zero jobs); the workflow file at that SHA was missing its top-level `name` and `on` declarations due an editing error. This follow-up restores the original workflow prefix and reinstates both path filters plus the checked RWFS selector compile/run step.
- AI handoff docs #47150320577 and workflow-size guard #47150319967 on `b5781612fb3e19ec6b66c6ad6fbfe7a75b31bc7c`: SUCCESS.
- XY-C1 run #47150320062 on `b5781612fb3e19ec6b66c6ad6fbfe7a75b31bc7c`: all host regressions, including the expanded RWFS policy test, passed; Build XY-C1 was IN_PROGRESS and TRX/artifact upload PENDING at last poll. Do not claim L3 until all three firmware steps succeed.
- No local full checkout/build or physical-router test was available. Product-source L3 is verified as above; physical-router L4 remains NOT VERIFIED.

## Exact first action for the next GPT

Fetch live main and check the exact-head storage-hotplug run after this workflow repair. Confirm the checked RWFS selector regression executes under GNU89 with `-Wall -Wextra -Werror`; inspect XY-C1 run #47150320062 on the product-source SHA through Build, TRX and artifact upload. AI docs and workflow-size guard passed on the product-source parent. Correct the first causal failure; keep L3 pending until all firmware steps pass. Do not re-audit the already-passing LLTD/PID 1 suites. Once these checks pass, continue P1 RC/PID 1 startup-result propagation through `trunk/user/rc/src/init.c`, `rc.c` and the service-start call graph: inspect `init_router()`, `start_services_once()` and adjacent boot/service callers for a distinct ignored return or cleanup error, preserving chronological first-error semantics and safe independent initialization. Add a targeted regression before changing production code. Keep firmware L4 explicitly unverified.
