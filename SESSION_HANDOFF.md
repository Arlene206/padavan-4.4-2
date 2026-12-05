# Current handoff — 2026-12-05 UTC (bridge mutator descriptor-cleanup errno)

## Current repository state

- Current main: `a27e02b3a1986dbf011ab2c016c90824fa6fd98b`. Bridge cleanup errno preservation is committed on `c194189617dd45dda94e1992ef70759da3a67193`; bridge membership retry-errno precedence and its compiled regression are committed on `5e708565afac5b994e4318e2872d1267b167051a`; the handoff/workflow integration correction is committed on current main. Frozen backup remains unchanged. Fetch live main before any future write.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`, untouched and read-only.
- Startup recovery is complete for this continuous-development session. Keep all changes main-only, atomic, and guarded by non-forced exact-SHA CAS.

## Active task

- Previous bridge errno source cut `5e708565afac5b994e4318e2872d1267b167051a` passed exact Interface IRQ workflow #47574790891, including GNU89/ASan/UBSan bridge membership/teardown policy tests and source contract.
- The handoff contract correction at `a27e02b3a1986dbf011ab2c016c90824fa6fd98b` passed AI handoff docs #47574984934, process-lifecycle #47574984892, and workflow-size guard #47574984889. The process workflow now accepts the shared bridge errno helper.
- Exact XY-C1 for source SHA `5e708565afac5b994e4318e2872d1267b167051a` is #47574790920; production-input detector passed and Build XY-C1 remained in progress at last poll, with TRX/artifact pending. This is not L3 yet.
- New caller-backed defect: `ifconfig()` returns positive errno values for ioctl failures, and `start_lan()` passes both that status and global `errno` to `rc_lan_interface_failure_status()`. The common `close(sockfd)` could overwrite `errno`, so downstream failure normalization/diagnostics could observe a descriptor-cleanup error instead of the original interface ioctl error. The new source slice preserves the existing return ABI and restores the primary errno after close; the focused host test/source contract is pending exact-head validation.

## Previous exact-head validation

- Parent `cf42a7b39e85cff01aa78ecdb7c2c9b97b77eb62` passed its exact push validations, including XY-C1 Build/TRX/artifact upload (#47573004735), interface errno regression (#47573004960), documentation contract (#47573004792) and workflow-size guard (#47573004746).
- Bridge cleanup source `c194189617dd45dda94e1992ef70759da3a67193`: focused source/host regression passed (#47574508742). Its earlier docs and process source contracts exposed real stale handoff/matcher assertions that were repaired downstream. XY-C1 #47574508596 remained in progress at last poll.
- Bridge retry source `5e708565afac5b994e4318e2872d1267b167051a`: focused source/host regression passed (#47574790891). XY-C1 #47574790920 passed its production-input detector and continued Build XY-C1 at the last poll; TRX and artifact upload are pending.
- Integration correction `a27e02b3a1986dbf011ab2c016c90824fa6fd98b`: AI handoff documentation #47574984934 **PASS**; process lifecycle/source matcher #47574984892 **PASS**; workflow size #47574984889 **PASS**.
- Physical router L4 remains NOT VERIFIED.

## Current source slice

- `ifconfig()` uses a legacy return convention: zero on success, positive errno values for ioctl failures, and -1 for socket/name failures. It also underlies required LAN bridge activation; `start_lan()` passes both its status and errno to the checked failure-normalizer.
- The common error exit previously called `close(sockfd)` and returned the positive ioctl status without restoring global errno. A close-side error could therefore replace the original SIOCGIF* / SIOCSIF* failure in callers that inspect errno.
- The new `netutils_errno_status_after_close()` policy and focused GNU89/ASan/UBSan cases preserve the positive-status ABI while restoring the corresponding errno after close; zero remains success, negative failures use the saved errno or EIO fallback.
- Exact focused workflow and production source-order contract for this slice are pending. Hardware L4 remains NOT VERIFIED.

## Exact first action for the next GPT

1. Inspect exact-head Interface IRQ errno workflow for the current `ifconfig()` status/errno fix; require both the compiled policy regression and the production source-order assertion to pass.
2. Poll XY-C1 run #47574790920 for product source SHA `5e708565afac5b994e4318e2872d1267b167051a`; require Build XY-C1, TRX verification and artifact upload all PASS on that exact SHA before claiming L3.
3. Continue with another distinct caller-backed network/wireless/router-state consistency defect while independent Actions are pending; don't repeat already closed bridge cleanup/membership or prior IRQ/MTU/MAC/VLAN fixes without new evidence.

## Verification boundary

- The previous parent is exact-head host/ACTIONS and firmware L3 verified; the new bridge changes are not validated until their matching push runs complete.
- Physical router runtime has not been performed; hardware L4 remains **NOT VERIFIED**.

# Cross-session execution mandate

This repository is one continuous development effort across GPT conversations. Work main-only and make one atomic main commit per logical engineering slice. Build every changed blob and the complete tree before creating the commit, then move `main` with a non-forced compare-and-swap update using the exact expected parent SHA. Do not create development branches or pull requests, do not force-push, and do not split multi-file changes into intermediate commits. Continue independent tasks while Actions are pending. Before context exhaustion, leave the exact source SHA, completed tests, exact-head Action state, validation boundary and next concrete action accurate in this handoff.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Before context exhaustion and before every normal session end, compare the live main ref, active engineering task, relevant exact-head Actions, validation boundary, blockers and exact first action against this file. When these facts are accurate, explicitly conclude the checkpoint with no file change and no commit; do not create a no-op documentation commit. When a material fact changes, update this file in the same atomic engineering milestone where practical.

For this bridge errno slice, the exact-head production source contract and GNU89/ASan/UBSan steps passed in Interface IRQ run #47574508742 on `c194189617dd45dda94e1992ef70759da3a67193`. The AI handoff docs workflow #47574508655 failed only because this explicit checkpoint sentence was missing from this live file; this docs-only commit repairs the contract. XY-C1 firmware validation #47574508596 was still in progress at the last poll; its Build XY-C1, TRX verification and artifact upload must all pass on one exact production SHA before claiming L3.
