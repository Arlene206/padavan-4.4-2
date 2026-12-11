<!-- SESSION-UPDATE-2026-12-11-R16 -->
# 2026-12-11 Session Handoff (R23; xTun CLI test environment isolation)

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
- 32f763ec17a6d340ef4338267408d7ebbabba949 fixed NVRAM-first teardown status and CLI exit propagation. The 32f xTun run failed first on an incorrectly assembled test block; 51b9847a400b176f8bf770ba3dfcf8f7d642d904 rebuilt that block cleanly.
- The 51b xTun run #48767299844 then passed syntax, NVRAM/teardown status-precedence and failed-CLI-status 49 assertions, but failed the successful-stop subprocess check: the parent fixture still exported XTUN_NVRAM_FAIL_KEY=xTun_iface and status 48, so the child correctly returned 48. This test-only follow-up explicitly clears those variables for the success case.
- a92a03a55559a25e9a799f0d7b2d969dc7d62ad7 fixed a real net_start() bug: substring matching of lookup xTun could delete unrelated xTun_backup/xTun2 rules. Exact token matching and the three-table regression are in that SHA. Its exact xTun run #48767523820 was in progress at last poll.
- XY-C1 path filter now includes trunk/user/xTun/**. Exact production source 32f run #48766982691 is still building; TRX/artifact remain pending. The new route-table matcher source commit will trigger its own full XY-C1 build.
- No local shell execution or hardware test is claimed.

## Verification boundary
- Source 432cbe44b477e8185cb856996dc7d6269f574cef xTun lifecycle, Process inventory, AI handoff and seven MiniUPnP/802.1x regressions PASS.
- Path-filter commit 515dae3dfaa13f1d59e4b381ff3ba6ea06d0d392: AI and Process PASS; XY-C1 run #48766538487 reached Build; TRX/artifact pending at last poll.
- Source 32f763ec17a6d340ef4338267408d7ebbabba949: xTun run #48766982692 failed in malformed test fixture (grep interpreted words as file names); AI #48766982756 PASS and Process #48766982721 PASS. XY-C1 #48766982691 reached Build XY-C1; TRX/artifact pending.
- Test-only commit 51b9847a400b176f8bf770ba3dfcf8f7d642d904: xTun #48767299844 failed at successful-stop CLI assertion because the parent test process left XTUN_NVRAM_FAIL_KEY/status 48 exported; POSIX shell syntax passed, as did first-error test and CLI failed-status 49 test. Process #48767299777 PASS and AI #48767299894 PASS.
- Source commit a92a03a55559a25e9a799f0d7b2d969dc7d62ad7 adds exact route-table token matching and tests xTun/xTun_backup/xTun2. Its xTun run #48767523820 was in progress at last poll; Process #48767523829 and AI #48767523797 queued; XY-C1 #48767523825 in progress.
- New test-only environment-isolation change requires fresh exact-head xTun/Process/AI checks. XY-C1 must be recorded by exact source SHA and Build/TRX/artifact stage; firmware L3 and physical-router L4 remain NOT VERIFIED.
- No local shell test or local build is claimed.

## Exact first action for the next GPT
1. Inspect current exact-head xTun lifecycle, Process inventory and AI handoff runs after clearing XTUN_NVRAM_FAIL_KEY for the successful CLI subprocess case; confirm the policy table exact-match regression also passes.
2. Poll XY-C1 #48766982691 for source SHA 32f through Build, TRX verification and artifact upload. Also inspect the new XY-C1 run for source SHA a92a03a55559a25e9a799f0d7b2d969dc7d62ad7.
3. Continue distinct caller-backed P1 issues. Use one full Git tree/one atomic commit and non-forced expected-SHA updates. No force-push, no frozen backup changes.
4. Keep firmware L3 and physical L4 unverified until their exact gates have passed; do not claim local tests.

## Whole-repository status pointer
- REFACTOR_ROADMAP.md remains the module dashboard and priority queue; preserve its complete status matrix and hard size limit.
- dev_log.md is newest-first. This checkpoint adds one record; keep the root log below its 120-entry rotation threshold and hard size limit.
