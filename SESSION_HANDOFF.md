<!-- SESSION-UPDATE-2026-12-11-R16 -->
# 2026-12-11 Session Handoff (R19; exact-SHA xTun checks and firmware-path coverage)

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
xTun lifecycle hardening and target-build coverage:
- c6cae773a2967074d3485ec7b82d2c4003b63bba through 54a1b2e02602fcca949395d7e58b618152bfed2d cover daemon start/rollback, safe sourcing, checked network configuration, ACL first-error handling, checked NVRAM snapshots, and the first lifecycle fixture corrections.
- 0f88a7fbc5baacc796a5931103b918c9ebd4a060 added checked firewall/route teardown. 432cbe44b477e8185cb856996dc7d6269f574cef guarded chain flushing when parent jump detach fails and fixed the per-table lifecycle fixture.
- Exact head 432cbe44: xTun lifecycle #48766147149 PASS; Process inventory #48766147093 PASS; AI handoff #48766147111 PASS. The seven triggered MiniUPnP/802.1x regressions also PASS. This SHA did not trigger XY-C1 because its path filter omitted xTun.
- Confirmed firmware coverage gap: trunk/user/xTun/Makefile installs xTun.sh as /usr/bin/xTun.sh in romfs, but XY-C1 watched many other packages and not this package. This commit adds trunk/user/xTun/** to the XY-C1 push path filter. The workflow supports manual dispatch but this connector cannot dispatch it. A later genuine xTun source commit will now trigger exact-source Build/TRX/artifact checks.
- New caller-backed defect found during this review: xTun's top-level command dispatcher invokes the lifecycle function but does not propagate its nonzero return. The next slice adds a CLI-level regression and fixes status propagation, with XY-C1 now watching the package. No local shell or firmware build is claimed.

## Verification boundary
- Exact source SHA 432cbe44b477e8185cb856996dc7d6269f574cef: xTun lifecycle #48766147149 PASS; Process lifecycle inventory #48766147093 PASS; AI handoff #48766147111 PASS. The seven triggered MiniUPnP and 802.1x checks on the same SHA also PASS.
- Earlier xTun attempts were corrected from actual job logs: #48765434777 initially failed because its fixture did not recognize the filter-table query; #48765434761 failed because roadmap exceeded the 131072-byte limit. The table-aware test and compact roadmap are in 432c, and its exact-head tests above passed.
- XY-C1 did not run for 432c because its push path filter omitted trunk/user/xTun/**. xTun/Makefile confirms romfs installs xTun.sh into firmware. This commit closes the filter gap; its own workflow trigger is a host-only docs/config run because changed paths are under .github and checker docs classifications. A following xTun source SHA should get the full firmware build.
- No local checkout, shell test or compile was available here. Firmware L3 and physical-router L4 remain NOT VERIFIED until exact-source Build, TRX verification, artifact upload and router test respectively.

## Exact first action for the next GPT
1. Inspect the exact-head XY-C1 workflow and AI handoff checks triggered by the path-filter correction; the former should skip the firmware build for this workflow-only commit while still running host validation.
2. Implement the identified xTun CLI exit-status defect: add a subprocess regression that forces checked NVRAM status 48 through `sh xTun.sh stop`, then quote dispatch arguments and explicitly exit with the lifecycle function's status. That source commit should now trigger XY-C1 Build/TRX/artifact verification.
3. On each source slice, create one complete Git tree and one atomic commit; update main non-forced with expected SHA. Diagnose exact-head workflow failure from job logs. Do not claim firmware L3 unless Build, TRX verification and artifact upload all pass on the exact source SHA.
4. Continue distinct caller-backed P1 items from REFACTOR_ROADMAP.md; do not repeat completed audits. Frozen backup remains untouched. Physical-router L4 remains NOT VERIFIED.

## Whole-repository status pointer
- REFACTOR_ROADMAP.md remains the module dashboard and priority queue; preserve its complete status matrix and hard size limit.
- dev_log.md is newest-first. This checkpoint adds one record; keep the root log below its 120-entry rotation threshold and hard size limit.
