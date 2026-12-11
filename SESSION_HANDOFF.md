<!-- SESSION-UPDATE-2026-12-11-R16 -->
# 2026-12-11 Session Handoff (R17; xTun network teardown first-error propagation)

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
xTun startup, network setup, ACL and teardown lifecycle hardening:
- c6cae773a2967074d3485ec7b82d2c4003b63bba made daemon launch, network setup and ACL setup failures trigger rollback while preserving the originating error; stop/shutdown now attempt independent teardown actions and retain the first error.
- cf7dc743ef3903acf230fe93590cd60c19848169 allows safe sourcing with no command argument so lifecycle functions can be tested without executing a command.
- dd26c71e30db2347fd2d45bbc80d0e833b303248 checks sysctl, procfs rp_filter, iptables/ipset, route and policy-rule setup before proceeding. Its host regression injects NAT rule failure status 53.
- 891fe9cd200a892f1d75488f290952dc7e49a28a closes ACL add/delete status masking by attempting every blacklist entry and preserving the first ipset error. 10c81f8ccdf8cc588ce84ed7e77f6ae9f45a0172 repairs the regression fixture's newline encoding.
- This slice closes the remaining net_stop() gap: previously iptables, route and policy-rule deletion errors were ignored and the final route-cache flush could mask them. Teardown now checks live rules/routes before removal, treats already-absent resources as successful idempotent cleanup, removes duplicate hooks with a bound, attempts independent cleanup stages, and returns the first real error. The regression injects NAT hook removal status 63, verifies filter/mangle and route-cache cleanup still run, and verifies a repeated stop with no resources succeeds.
- Parent main SHA: 10c81f8ccdf8cc588ce84ed7e77f6ae9f45a0172. New xTun and Process inventory Actions are pending after this commit. No local checkout, shell execution or firmware build is claimed.

## Verification boundary
- On parent SHA 10c81f8ccdf8cc588ce84ed7e77f6ae9f45a0172, exact xTun lifecycle run #48764989380, Process lifecycle inventory #48764989307, AI handoff #48764989316, 802.1x #48764989315 and the triggered MiniUPnP checks were IN_PROGRESS at the last poll. Parent predecessor dd26c71 had xTun lifecycle #48764213281, Process inventory #48764213373 and AI handoff #48764213356 PASS.
- The xTun ACL fixture correction on 10c81f8 follows a known failed xTun run #48764694516 on 891fe9c; that failure was in the fixture, not the production ACL loop. The corrected fixture emits real newline-separated list entries. Its exact-head xTun rerun is #48764989380 and must be inspected.
- This commit adds the real production net_stop() regression. The exact-head xTun lifecycle and Process inventory runs after this commit are mandatory. No local checkout or shell test was executed in this environment.
- .github/workflows/xy-c1-firmware-validation.yml does not include trunk/user/xTun/** in its push path filter; no XY-C1 build/TRX/artifact run validates xTun here. Do not claim firmware L3. Physical-router L4 remains NOT VERIFIED.
- Earlier SQM SHA 0320b7dcfe07aace971d0c1801f2f98e27dd0f71 had XY-C1 #48760112027 PASS, but this does not validate subsequent xTun source changes.
- PENDING workflows do not block independent safe work. A later documentation-only green run does not substitute for source validation on the exact production SHA.

## Exact first action for the next GPT
1. Fetch live main and inspect the exact-head xTun lifecycle and Process inventory runs triggered by this net_stop() change. Diagnose any failed first causal step from its job log and fix it with a focused regression.
2. Once those checks pass, continue with a distinct caller-backed P1 issue from REFACTOR_ROADMAP.md; do not repeat completed SQM, BCrelay, storage nested-mount/canonical-path, RC LAN restart, WDS/APCLI/DBDC, WAN6, PID1 setsid or start_services_once()/init_router() audits without new evidence.
3. For each source repair, create all changed blobs and one complete Git tree, then one atomic main commit, followed by a non-forced expected-SHA compare-and-swap. Never force-push or modify the frozen backup.
4. The XY-C1 workflow currently omits trunk/user/xTun/** from its push filter. Do not assign xTun firmware L3 until that gap is addressed and Build, TRX verification and artifact upload pass on one exact production SHA. Physical-router L4 remains NOT VERIFIED.
5. Perform the mandatory handoff checkpoint at session end; update this file only when facts or the next concrete action materially change.

## Whole-repository status pointer
- REFACTOR_ROADMAP.md remains the module dashboard and priority queue; preserve its complete status matrix and hard size limit.
- dev_log.md is newest-first. This checkpoint adds one record; keep the root log below its 120-entry rotation threshold and hard size limit.
