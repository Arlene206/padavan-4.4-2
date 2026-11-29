## 2026-11-29 — Serialize concurrent networkmap lifecycle transitions

- Parent main SHA: `51e049c17a6bad36bf8619aabbf5b3654ec3ac9f`. The three public networkmap RC lifecycle APIs had no common lock, allowing concurrent ABSENT checks to start multiple detached daemons while their atomic PID-file renames raced.
- This atomic main change adds `networkmap_lifecycle_lock.h`, its process-level regression, workflow compilation and source-contract checks. Start, stop and restart each hold a shared symlink-resistant lock across the entire transition. Restart's ABSENT path uses the internal unlocked start helper, so it does not reacquire the same lock.
- Local GNU89/Werror ASan/UBSan lifecycle-lock regression PASS: verifies cross-process exclusion, bounded contention/release, stable lock inode, regular-file ownership/mode, symlink and hard-link rejection. Exact-head Networkmap and XY-C1 Actions must verify THIS COMMIT after publication.

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`; active development branch: `main`.
- Parent main SHA for this atomic commit: `51e049c17a6bad36bf8619aabbf5b3654ec3ac9f`; fetch live main to resolve the resulting commit SHA.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`; leave it untouched.
- Startup protocol, initial branch inventory and the previous-session live handoff comparison were completed. Do not repeat completed bootstrap or audits without new evidence.

## Completed implementation

- Fixed PID 1 persisted-clock result loss in product commit `63d97c75ddb6496a75a7f96f3b633eceee2538c6`: `storage_load_time()` returns normalized errors, expected first-boot ENOENT and stale pre-baseline timestamps remain benign, first error is preserved, and `init_router()` folds real restore failures into boot DEGRADED status without stopping independent service startup.
- Added GNU89 restore-policy regression cases and source-integration assertions in `scripts/check_dev_init_boot.py`.
- Corrected the checker whitespace assertion in `1c2a9f3777d3c1a7495cb543d18e5feb06b1d1a3`.
- Validated the wireless guest schedule date mask and HHMMHHMM fields before parsing. Malformed schedules preserve the historical unrestricted fallback; the shared parser is used by both iNIC recovery and the legacy radio time check. The GNU89/Werror ASan/UBSan regression covers non-binary day masks, non-digit fields and out-of-range hours/minutes (commit `51e049c17a6bad36bf8619aabbf5b3654ec3ac9f`).
- Serialized networkmap start/stop/restart with one cross-process lifecycle lock. The ABSENT/start and running/refresh paths are protected by the same lock; the internal restart helper does not recursively acquire it. Added lock-path and fork-based exclusion regressions plus workflow/checker integration (THIS COMMIT).
- Corrected the unrelated firmware-flash scope in `scripts/check_process_lifecycle_integration.py` in `172210dedcc34df28e250574547fc381d241b4d1`: use its brace/comment/string-aware `c_function_body()` helper rather than a broad slice that included later notification-dispatch code.

## Verification boundary

- Wireless guest schedule grammar commit `51e049c17a6bad36bf8619aabbf5b3654ec3ac9f`: exact-head iNIC signal/lifecycle #46273310062 PASS; AI handoff contract #46273310038 PASS; MiniUPnP descriptor bounds #46273310016 PASS; NVRAM transaction audit #46273310056 PASS; Process lifecycle inventory #46273310079 PASS.
- Parent-source XY-C1 run #46272333158 PASS on exact SHA `70c8b98d851955c0006b127a1e25252422f0a2ca`: Build XY-C1 PASS, TRX output verification PASS, artifact upload PASS. This predates the guest schedule parser commit, whose paths do not trigger the XY workflow; it is not an L3 claim for the parser.
- The new networkmap lifecycle change modifies `services.c`, which is in the XY-C1 push path filter. Its Networkmap regression and XY-C1 Build/TRX/artifact checks must be fetched on THIS COMMIT's exact SHA before claiming L3 for the new RC integration.
- Local GNU89/Werror ASan/UBSan tests PASS for guest schedule malformed-input handling and networkmap lifecycle lock behavior. L4 physical-router/hardware runtime remains NOT VERIFIED.
## Active task

Continue the P1 whole-repository stability queue in `REFACTOR_ROADMAP.md`, prioritizing confirmed security or severe runtime faults. Do not repeat completed DHCP self-pipe, WSDD2, USB hotplug, Process inventory, MiniUPnP bounds, storage-time parser, SCUT crontab, WAN first-error, factory EEPROM exact-read, shared MTD read-status, wireless guest schedule grammar, or networkmap lifecycle serialization. Pending Actions do not block independent work.

## Exact first action for the next GPT

Resolve THIS COMMIT's exact main SHA and inspect the Networkmap signal lifecycle regression and XY-C1 Actions. The Networkmap job must run the new fork-based lock regression and wrapper/source contracts. Require Build XY-C1, TRX verification and artifact upload all PASS on one exact source SHA before claiming L3. Then select the next concrete P1 stability defect outside the just-completed networkmap daemon lifecycle and guest schedule parser slices; continue implementation while any independent Action remains pending.
## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Every session MUST inspect the live repository state, active source SHA, exact-head CI transitions and first independent next action before ending. If all checkpoint facts and the first action are already accurate, explicitly conclude the check with no file change and no commit; do not create a no-op commit.

# Cross-session execution mandate

Continue the same authorized development work without asking what to do next or requesting repeated authorization. For each logical fix, inspect callers and error paths, add regression tests, run tests and publish one atomic main commit on the `main` branch. For multi-file changes, create all blobs, one complete tree based on the fetched main tree, and one commit with the fetched main SHA as its sole parent; update main using non-forced compare-and-swap against that exact parent. Never force-push, create development branches/PRs or modify the frozen backup. Pending Actions do not block independent tasks. Before context exhaustion, finish a safe slice, verify exact-SHA Actions and leave an accurate first next action. Never claim unrun tests, artifacts or hardware validation.
