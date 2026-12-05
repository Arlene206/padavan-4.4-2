# Current handoff — 2026-12-05 UTC (bridge mutator descriptor-cleanup errno)

## Current repository state

- Current main: `31d9dcff3b70b864d1535c9f65b69c5f9e0f2d24` (ifconfig status/errno preservation). Frozen backup `72f4f157a084f8184b9597ca5bf334b8080e5807` remains unchanged and read-only. The bridge errno and handoff integration slices are in ancestors `c1941896`, `5e708565`, and `a27e02b3`. Fetch live main before every future write.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`, untouched and read-only.
- Startup recovery is complete for this continuous-development session. Keep all changes main-only, atomic, and guarded by non-forced exact-SHA CAS.

## Active task

- Current product source `31d9dcff3b70b864d1535c9f65b69c5f9e0f2d24` preserves the positive errno status ABI of `ifconfig()` and restores the ioctl errno after descriptor close. The compiled GNU89/ASan/UBSan helper regression passed in Interface IRQ run #47575400907; the production source-contract step failed because the workflow attempted to locate the error label using a literal backslash-n sequence.
- The CI failure is in the new Python source matcher only, not in C compilation or policy runtime. This commit changes the matcher to find the unique `err:` label directly; exact rerun is pending.
- Exact XY-C1 for product SHA `31d9dcff3b70b864d1535c9f65b69c5f9e0f2d24` is #47575400914. Production-input detector passed; Build XY-C1 is still running; TRX verification and artifact upload are pending. No L3 claim until all three downstream gates pass on this SHA.
- AI handoff docs #47575400822, workflow-size guard #47575400815, and process inventory #47575400773 all passed on this SHA.

## Previous exact-head validation

- Parent `cf42a7b39e85cff01aa78ecdb7c2c9b97b77eb62` passed its exact push validations, including XY-C1 Build/TRX/artifact upload (#47573004735), interface errno regression (#47573004960), documentation contract (#47573004792) and workflow-size guard (#47573004746).
- Bridge cleanup source `c194189617dd45dda94e1992ef70759da3a67193`: focused source/host regression passed (#47574508742). Bridge membership retry source `5e708565afac5b994e4318e2872d1267b167051a`: focused source/host regression passed (#47574790891).
- Integration correction `a27e02b3a1986dbf011ab2c016c90824fa6fd98b`: AI handoff docs #47574984934 **PASS**; process-lifecycle matcher #47574984892 **PASS**; workflow-size guard #47574984889 **PASS**.
- Ifconfig status/errno source `31d9dcff3b70b864d1535c9f65b69c5f9e0f2d24`: GNU89/ASan/UBSan policy executable passed; focused source-order step in #47575400907 failed at an escaped-newline matcher. This correction makes that matcher label-based. Exact XY-C1 #47575400914 had detector PASS, Build in progress, TRX/upload pending.
- On current `31d9...`, handoff docs #47575400822, process inventory #47575400773 and workflow-size guard #47575400815 completed **PASS**. Physical-router L4 remains NOT VERIFIED.

## Current source slice

- `ifconfig()` uses a legacy return convention: zero on success, positive errno values for ioctl failures, and -1 for socket/name failures. It also underlies required LAN bridge activation; `start_lan()` passes both its status and errno to the checked failure-normalizer.
- The common error exit previously called `close(sockfd)` and returned the positive ioctl status without restoring global errno. A close-side error could therefore replace the original SIOCGIF* / SIOCSIF* failure in callers that inspect errno.
- The new `netutils_errno_status_after_close()` policy and focused GNU89/ASan/UBSan cases preserve the positive-status ABI while restoring the corresponding errno after close; zero remains success, negative failures use the saved errno or EIO fallback.
- Exact focused workflow and production source-order contract for this slice are pending. Hardware L4 remains NOT VERIFIED.

## Exact first action for the next GPT

1. Re-run or poll the Interface IRQ errno source-contract workflow after the literal `err:` label matcher correction. Require the compiled helper regression and production ordering checks to pass.
2. Poll XY-C1 #47575400914 for source SHA `31d9dcff3b70b864d1535c9f65b69c5f9e0f2d24`; require Build XY-C1, TRX verification, and artifact upload all PASS on this exact SHA before claiming L3.
3. Continue with the caller-backed iNIC interface-probe/isolation-state consistency defect: `switch_config_vlan()` currently uses boolean `is_interface_up()`, which turns EACCES/EIO into “down” and can silently skip a required checked MLME read before switch isolation is cleared. Add a tri-state probe gate and regression test.

## Verification boundary

- The previous parent is exact-head host/ACTIONS and firmware L3 verified; the new bridge changes are not validated until their matching push runs complete.
- Physical router runtime has not been performed; hardware L4 remains **NOT VERIFIED**.

# Cross-session execution mandate

This repository is one continuous development effort across GPT conversations. Work main-only and make one atomic main commit per logical engineering slice. Build every changed blob and the complete tree before creating the commit, then move `main` with a non-forced compare-and-swap update using the exact expected parent SHA. Do not create development branches or pull requests, do not force-push, and do not split multi-file changes into intermediate commits. Continue independent tasks while Actions are pending. Before context exhaustion, leave the exact source SHA, completed tests, exact-head Action state, validation boundary and next concrete action accurate in this handoff.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Before context exhaustion and before every normal session end, compare the live main ref, active engineering task, relevant exact-head Actions, validation boundary, blockers and exact first action against this file. When these facts are accurate, explicitly conclude the checkpoint with no file change and no commit; do not create a no-op documentation commit. When a material fact changes, update this file in the same atomic engineering milestone where practical.

For this bridge errno slice, the exact-head production source contract and GNU89/ASan/UBSan steps passed in Interface IRQ run #47574508742 on `c194189617dd45dda94e1992ef70759da3a67193`. The AI handoff docs workflow #47574508655 failed only because this explicit checkpoint sentence was missing from this live file; this docs-only commit repairs the contract. XY-C1 firmware validation #47574508596 was still in progress at the last poll; its Build XY-C1, TRX verification and artifact upload must all pass on one exact production SHA before claiming L3.
