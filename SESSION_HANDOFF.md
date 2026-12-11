<!-- SESSION-UPDATE-2026-12-11-R16 -->
# 2026-12-11 Session Handoff (R30; xTun route-cache test expectation)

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
xTun route-cache cleanup regression:
- Production SHA `66a9163d871ba2f89ab8d5adbeb1fc2a5ebbbd5d` moved `ip route flush cache` outside the checked route-config guard. When NVRAM route state is unknown, route-specific list/delete/rule operations remain skipped, but independent cache invalidation is still attempted.
- Exact-head xTun lifecycle #48771291746 FAILED at the earlier route-unknown assertion, which rejected every `ip` invocation and therefore contradicted the new independent-flush contract. The failure is in the test expectation, before the new isolated status-62 injection case.
- This commit changes that assertion to require exactly one `ip` call, specifically `ip route flush cache`, so route-specific operations remain forbidden while independent invalidation is verified. The later status-62 injected regression remains in place.
- No local shell or firmware build is claimed. Exact-head checks for this correction are pending.

## Verification boundary
- Exact SHA `66a9163d871ba2f89ab8d5adbeb1fc2a5ebbbd5d`: xTun lifecycle #48771291746 FAIL (stale route-unknown assertion); Process inventory #48771292309 PASS; AI handoff #48771291794 PASS.
- Other exact-head host checks #48771291759 (NFQUEUE framing), #48771292203 (text safety), #48771291754 (SSDP header), #48771291744 (UDP framing), #48771291894 (options parser), #48771291855 (802.1x event loop/RADIUS), and #48771291915 (select descriptor bounds) PASS.
- XY-C1 #48771291928 was IN_PROGRESS but had not started Build XY-C1 at last poll; TRX verification and artifact upload were pending. No L3 firmware validation claim.
- This test correction needs exact-head xTun lifecycle, Process, AI and XY-C1 checks. No local shell, cross-compile or physical-router test claim.

## Exact first action for the next GPT
1. Inspect exact-head xTun lifecycle #<new-run-id>, Process, AI and XY-C1 results for this assertion correction; diagnose the first causal failure if any.
2. Follow XY-C1 through Build, TRX verification and artifact upload for the exact production source SHA; do not infer L3 from pending or host-only runs.
3. After the xTun gate, continue with a distinct caller-backed bridge/network defect. A first pass through `net_wifi.c` restart/rollback and its policy tests found no new confirmed defect; do not manufacture one or repeat that closed scan.
4. Use one complete Git tree and one atomic commit per logical change, then update main non-forced with expected SHA. Never force-push or modify the frozen backup; do not claim local or hardware tests.

## Whole-repository status pointer
- REFACTOR_ROADMAP.md remains the module dashboard and priority queue; preserve its complete status matrix and hard size limit.
- dev_log.md is newest-first. This checkpoint adds one record; keep the root log below its 120-entry rotation threshold and hard size limit.
