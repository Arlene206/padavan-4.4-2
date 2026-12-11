<!-- SESSION-UPDATE-2026-12-11-R16 -->
# 2026-12-11 Session Handoff (R22; xTun route-table identity cleanup)

# Cross-session execution mandate
- This repository is one continuous development effort across GPT conversations. Recover once, then execute; do not repeat closed audits.
- All engineering changes and commits stay on main. No development branches, pull requests, force-push or changes to the frozen backup.
- Each multi-file logical change uses Git data APIs to create all blobs, one tree, one atomic main commit, followed by a non-forced expected-SHA compare-and-swap of main.
- Before context exhaustion, finish the current safe slice, record exact commit and CI state, and leave the next concrete task. Do not ask the user what to do next.

## Mandatory handoff checkpoint
- Every session must inspect live main, this handoff, the roadmap and relevant exact-head Actions before ending.
- The checkpoint is mandatory; a document edit is conditional.
- If the facts and first action remain accurate, leave the files untouched; do not create no-op commits.

## Current repository state
- Repository: Arlene206/padavan-4.4-2; active development branch: main.
- This checkpoint is the current main commit; fetch live main to obtain its exact SHA before continuing.
- Frozen archival branch backup/pre-plugin-overhaul-2026-11-14 remains at 72f4f157a084f8184b9597ca5bf334b8080e5807. Owner-designated read-only: never modify, delete, rename, recreate, rebase, merge or prune it.
- Startup recovery and the main/backup comparison were already completed in the preceding takeover. Do not repeat the broad startup audit; inspect this handoff, live main and relevant exact-SHA Actions.
- Legacy PR #1 is closed and unmerged. Do not resume it or create another PR.
- No local checkout/compiler test was performed in this environment. Do not claim local compilation or runtime validation.

## Active task
xTun lifecycle correctness, policy-rule ownership and firmware validation:
- 32f763ec17a6d340ef4338267408d7ebbabba949 fixes two production defects: keep the initial NVRAM failure ahead of a later net_stop error, and preserve the status/argument vector through the shell entry-point. Run #48766982692 then failed only after shell syntax and earlier network/ACL/teardown checks, because the inserted test grep line was malformed. Commit 51b9847a400b176f8bf770ba3dfcf8f7d642d904 rebuilds that block from the clean parent fixture.
- New code audit found net_start() used index($0, "lookup " table) to identify route rules. That substring matcher could delete unrelated rules for tables such as xTun_backup or xTun2 when cleaning stale xTun entries. This slice matches the complete lookup token, rejects malformed priorities, and tests three similarly named tables.
- Exact-head xTun/Process/AI checks for 51b are pending. XY-C1 exact source run #48766982691 for 32f has reached Build XY-C1; TRX verification/artifact remain pending. The new rule-matcher source change will trigger a fresh XY-C1 build on its own SHA.
- No local shell execution or router validation is claimed.

## Verification boundary
- Exact xTun/Process/AI checks on source 432cbe44b477e8185cb856996dc7d6269f574cef all PASS. Path-filter commit 515dae3dfaa13f1d59e4b381ff3ba6ea06d0d392 AI and Process checks PASS; XY-C1 #48766538487 reached Build, TRX/artifact steps pending.
- Source 32f763ec17a6d340ef4338267408d7ebbabba949: xTun #48766982692 FAIL. POSIX syntax and earlier net_start, ACL, net_stop error/idempotence tests passed; the log shows the new test block was malformed and grep treated tail words as file names. AI handoff #48766982756 PASS; Process inventory #48766982721 PASS. XY-C1 #48766982691 has passed firmware-input detection and is currently building XY-C1; TRX and artifact steps were pending at last poll.
- Corrected lifecycle fixture on 51b and the exact-table route-rule regression in this commit require exact-head xTun, Process and AI checks. The 51b workflow run is still pending at last poll.
- Firmware L3 is not yet established: wait for exact 32f Build, TRX verification and artifact upload all PASS; later xTun source commits also need their own exact-source build. Physical-router L4 NOT VERIFIED.
- No local shell test or local compile is claimed.

## Exact first action for the next GPT
1. Inspect exact-head xTun, Process inventory and AI handoff runs for this route-table identity slice; fix any first-causal regression from the job log.
2. Continue polling XY-C1 #48766982691 for exact source SHA 32f763ec17a6d340ef4338267408d7ebbabba949. Record Build, TRX verification and artifact upload separately; do not infer success from Build alone.
3. Verify the path-filter change triggers XY-C1 for this new xTun source commit. Continue with distinct caller-backed P1 issues, using one full Git tree/one commit and expected-SHA non-force updates.
4. No local test or physical-router validation is claimed. Never modify the frozen backup.

## Whole-repository status pointer
- REFACTOR_ROADMAP.md remains the module dashboard and priority queue; preserve its complete status matrix and hard size limit.
- dev_log.md is newest-first. This checkpoint adds one record; keep the root log below its 120-entry rotation threshold and hard size limit.
