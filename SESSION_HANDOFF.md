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

- LLTD lifecycle workflow #47146224877: SUCCESS on `b2c8cc0b0fa85d1ce85960068c6f3cb9c0c0a6b4`.
- PID 1 notification queue #47146224911: SUCCESS on `b2c8cc0b0fa85d1ce85960068c6f3cb9c0c0a6b4`.
- Process inventory/integration #47146224916: SUCCESS on `b2c8cc0b0fa85d1ce85960068c6f3cb9c0c0a6b4`.
- XY-C1 firmware #47150320062: SUCCESS on exact product-source SHA `b5781612fb3e19ec6b66c6ad6fbfe7a75b31bc7c`; Build XY-C1, TRX verification and artifact upload all passed. Artifact `15749192132` is 12,920,191 bytes. This verifies L3 for that product-source tree; physical L4 remains unverified.
- USB storage hotplug #47152422507 on `77a415390ccd959eacffcfee37f97b726d044a1c`: FAILURE at the final static source checker, with `mode must be checked before stopping ttyd`. All preceding compiled/source regression steps passed, including the checked RWFS mount NVRAM selector test and the SCUTClient/MentoHUST script-owned restart checks. The failure was a stale checker assumption: ttyd's C wrapper validates its mode, calls `stop_ttyd()` when disabled, and delegates enabled restart to `/usr/bin/ttyd.sh restart`; that script owns the single lifecycle lock across stop/start and returns the action status. This commit aligns the checker with that design.
- AI handoff docs #47151015100 on `ed3c38a6364c0cccf538ca6d1a6aa0786a475bef`: SUCCESS.
- 802.1x event-loop safety #47151015024 on `ed3c38a6364c0cccf538ca6d1a6aa0786a475bef`: SUCCESS.
- NVRAM transaction boundary audit #47150320494 on `b5781612fb3e19ec6b66c6ad6fbfe7a75b31bc7c`: SUCCESS.
- The RWFS mount selector fix changes product source only in commit `b5781612fb3e19ec6b66c6ad6fbfe7a75b31bc7c`; subsequent commits `ed3c38a6` and `77a41539` change workflow/checker/docs only. No physical router was available for L4 verification.

## Exact first action for the next GPT

Fetch live main and the exact-head USB storage hotplug Action caused by this checker update. Confirm the checker validates ttyd's script-owned lifecycle transaction and continue through any next failure in the same final checker; do not repeat the already-passing RWFS C test or unrelated LLTD/PID 1 suites. If storage passes, continue the P1 PID 1/RC startup-result audit through `init_main_loop()` and `init_router()`, starting with ignored `chdir("/")` / environment setup results; verify semantics and add a targeted regression before production changes. Preserve L3 as verified only for product SHA `b5781612fb3e19ec6b66c6ad6fbfe7a75b31bc7c`; physical L4 remains NOT VERIFIED.
