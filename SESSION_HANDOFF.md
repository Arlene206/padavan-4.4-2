## 2026-11-29 — Add networkmap lifecycle lock paths to pull-request CI

- Parent main SHA: `4f920f5e81acd1246209bb817965e357e099640a`. Exact-head Networkmap regression #46274481114 passed all GNU89/Werror ASan/UBSan tests and production/source contracts, then failed because the new lock policy and C test were absent from the `pull_request.paths` filter. They were already present in `push.paths`.
- This atomic workflow correction adds the two lock paths to the PR filter. No production source or regression behavior changes.
- The exact-head Networkmap source-contract rerun must confirm the push and pull-request path counts on this commit. XY-C1 for the networkmap product-source commit remains separately tied to SHA `37d98c20ea145b1898eb2f0a19b913d1fde56fb4`.

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`; active development branch: `main`.
- Parent main SHA for this workflow correction: `4f920f5e81acd1246209bb817965e357e099640a`; fetch live main for the resulting commit.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`; leave it untouched.
- Startup protocol and branch inventory are already restored; do not repeat completed bootstrap work.

## Completed implementation

- Fixed PID 1 persisted-clock result loss in product commit `63d97c75ddb6496a75a7f96f3b633eceee2538c6`: `storage_load_time()` returns normalized errors, expected first-boot ENOENT and stale pre-baseline timestamps remain benign, first error is preserved, and `init_router()` folds real restore failures into boot DEGRADED status without stopping independent service startup.
- Added GNU89 restore-policy regression cases and source-integration assertions in `scripts/check_dev_init_boot.py`.
- Corrected the checker whitespace assertion in `1c2a9f3777d3c1a7495cb543d18e5feb06b1d1a3`.
- Validated the wireless guest schedule date mask and HHMMHHMM fields before parsing. Malformed schedules preserve the historical unrestricted fallback; the shared parser is used by both iNIC recovery and the legacy radio time check. The GNU89/Werror ASan/UBSan regression covers non-binary day masks, non-digit fields and out-of-range hours/minutes (commit `51e049c17a6bad36bf8619aabbf5b3654ec3ac9f`).
- Serialized networkmap start/stop/restart with one cross-process lifecycle lock in product commit `37d98c20ea145b1898eb2f0a19b913d1fde56fb4`. The ABSENT/start and running/refresh paths are protected by the same lock; the internal restart helper does not recursively acquire it. Added lock-path and fork-based exclusion regressions plus workflow/checker integration.
- Corrected two source-checker-only contract defects in commits `4685661015ddf8379c4385f9ac8b82beb7d0ad15` and THIS COMMIT: wrapper signature lookups now match split return-type lines, and the lifecycle-lock path constant is checked in the header rather than the C test.
- Corrected the unrelated firmware-flash scope in `scripts/check_process_lifecycle_integration.py` in `172210dedcc34df28e250574547fc381d241b4d1`: use its brace/comment/string-aware `c_function_body()` helper rather than a broad slice that included later notification-dispatch code.

## Verification boundary

- Wireless guest schedule grammar commit `51e049c17a6bad36bf8619aabbf5b3654ec3ac9f`: exact-head iNIC signal/lifecycle #46273310062 PASS; AI handoff contract #46273310038 PASS; MiniUPnP descriptor bounds #46273310016 PASS; NVRAM boundary #46273310056 PASS; Process lifecycle inventory #46273310079 PASS.
- Parent-source XY-C1 run #46272333158 PASS on exact SHA `70c8b98d851955c0006b127a1e25252422f0a2ca`: Build XY-C1 PASS, TRX output verification PASS and artifact upload PASS. It predates the schedule parser commit and is not transferable to later product source.
- Networkmap product commit `37d98c20ea145b1898eb2f0a19b913d1fde56fb4`: all GNU89/Werror ASan/UBSan C regressions PASS in exact-head runs #46274151326, #46274331292 and #46274481114, including the new fork-based lock regression. Final checker attempts exposed three sequential contract defects: wrapper signature formatting, constant ownership (header vs test), and the new files missing from the PR path filter. Those checker/workflow-only corrections are recorded in separate atomic commits; the production source has not failed its C regression or source semantics checks. Exact-head rerun after THIS COMMIT is pending.
- AI handoff contract #46274331285 PASS on exact SHA `4685661015ddf8379c4385f9ac8b82beb7d0ad15`; AI exact-head status after later docs-only descendants is to be checked on the current head.
- XY-C1 run #46274151194 was still IN_PROGRESS at last inspection on exact product-source SHA `37d98c20ea145b1898eb2f0a19b913d1fde56fb4`. Require Build XY-C1, TRX verification and artifact upload all PASS before claiming L3.
- Local GNU89/Werror ASan/UBSan tests PASS for guest schedule malformed-input handling and networkmap lifecycle-lock behavior. L4 physical-router/hardware runtime remains NOT VERIFIED.
## Active task

Continue the P1 whole-repository stability queue in `REFACTOR_ROADMAP.md`, prioritizing confirmed security or severe runtime faults. Do not repeat completed DHCP self-pipe, WSDD2, USB hotplug, Process inventory, MiniUPnP bounds, storage-time parser, SCUT crontab, WAN first-error, factory EEPROM exact-read, shared MTD read-status, wireless guest schedule grammar, or networkmap lifecycle serialization. Pending Actions do not block independent work.

## Exact first action for the next GPT

Fetch the exact-head Networkmap signal lifecycle and AI handoff Actions for THIS workflow-filter correction. Check XY-C1 #46274151194 on the production-source SHA `37d98c20ea145b1898eb2f0a19b913d1fde56fb4` for Build, TRX verification and artifact upload. Then continue the next concrete P1 stability task outside the completed wireless guest schedule and networkmap lifecycle slices.
## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Every session MUST inspect the live repository state, active source SHA, exact-head CI transitions and first independent next action before ending. If all checkpoint facts and the first action are already accurate, explicitly conclude the check with no file change and no commit; do not create a no-op commit.

# Cross-session execution mandate

Continue the same authorized development work without asking what to do next or requesting repeated authorization. For each logical fix, inspect callers and error paths, add regression tests, run tests and publish one atomic main commit on the `main` branch. For multi-file changes, create all blobs, one complete tree based on the fetched main tree, and one commit with the fetched main SHA as its sole parent; update main using non-forced compare-and-swap against that exact parent. Never force-push, create development branches/PRs or modify the frozen backup. Pending Actions do not block independent tasks. Before context exhaustion, finish a safe slice, verify exact-SHA Actions and leave an accurate first next action. Never claim unrun tests, artifacts or hardware validation.
