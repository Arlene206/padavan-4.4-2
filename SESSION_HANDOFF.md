<!-- SESSION-UPDATE-2026-12-11-R22 -->
# 2026-12-11 Session Handoff (R42; xTun DNS startup guard and DDNSTO L3 verified)

# Cross-session execution mandate
- This repository is one continuous development effort across GPT conversations. Recover once, then execute; do not repeat closed audits.
- All engineering changes and commits stay on `main`; keep the frozen backup immutable. Do not create development branches or pull requests, force-push, or merge the archive.
- Every multi-file logical slice uses Git data APIs to create all blobs, one complete tree, and one atomic main commit, followed by a non-forced expected-SHA compare-and-swap of `main`.
- Before context exhaustion, finish a safe slice, record its exact commit/tests/CI, and leave one concrete next action. Do not ask the user what to do next.

## Mandatory handoff checkpoint
- Every session MUST inspect the live repository state, this handoff, the roadmap and relevant exact-head Actions before ending.
- A relevant exact-head Action changing from PENDING to PASS/FAIL is checkpoint information and must be reflected when it changes the next action or validation boundary.
- The checkpoint is mandatory; a document edit is conditional.
- If all checkpoint facts and the first action are already accurate, explicitly conclude the check with no file change and no commit; do not create a no-op commit.

## Current repository state
- Repository: `Arlene206/padavan-4.4-2`; active development branch: `main`.
- Main before this checkpoint: `378994b853edcff3849180670ea6f80ef6eb3d31`.
- Frozen archive `backup/pre-plugin-overhaul-2026-11-14` remains `72f4f157a084f8184b9597ca5bf334b8080e5807`; owner-designated read-only. Never modify, delete, rename, recreate, rebase, merge or prune it.
- Startup recovery and branch comparison were completed earlier in this continuous effort. Do not repeat broad startup audits.
- Legacy PR #1 is closed and unmerged. Do not resume it or create another PR.
- No local checkout, local compile, independent cross-compile or physical router test was performed in this environment.

## Active task
### xTun optional DNS route startup guard
- Production/test commit `378994b853edcff3849180670ea6f80ef6eb3d31` wraps DNS-specific route lookup/addition in a non-empty DNS guard. An explicitly empty optional DNS value now avoids an invalid empty route destination and keeps the mandatory tunnel default route.
- Regression updates the fixture default expression to preserve explicitly empty `XTUN_DNS`; it asserts that `net_start` succeeds, does not query routes or add an empty DNS route, and still adds `default dev tun0 table 200`.
- Exact xTun lifecycle #48783642699 PASS and Process inventory #48783642455 PASS on this exact commit.
- Exact XY-C1 #48783642659 on the same source SHA is still IN_PROGRESS at last poll. All 50 pre-build validation steps succeeded; `Build XY-C1` was running, with TRX verification and artifact upload pending. Do not record L3 until all three complete successfully on this exact SHA.

### DDNSTO executable identity revalidation
- Production source `60d7d13e31eedf2a1fa4c4a308bf2f72b749b340` re-reads `/proc/PID/exe` after UID revalidation because `execve()` can replace an executable without changing PID starttime.
- Fixture follow-up `10d3833abde74925734764f267f21cff34cbe71d` updates the expected executable lookup count and adds a stable PID/starttime/UID executable-inode switch regression; it requires fail-closed/no signal.
- Exact DDNSTO lifecycle #48260177231 PASS and Process inventory #48260177245 PASS on test descendant `10d3833...`. Exact production-source XY-C1 #48259889154 passed Build, TRX verification and artifact upload on `60d7d13...`; non-expired artifact #16263476267 is 12,979,123 bytes. Firmware CI L3 VERIFIED for that source SHA only; BusyBox live runtime and physical-router L4 NOT VERIFIED.

### Previously closed IPTV bridge-readiness slice
- Production source `1a9f74aec0aadae4cc0e21a6fa53d44b99f79515` gates bridge-bound IPTV listeners on bridge configuration success and live br0 readiness across AP boot, restart and standalone WAN starts.
- Exact Process lifecycle #48780261130 PASS (150/150 steps); AI handoff #48780442104 PASS (7/7 steps).
- XY-C1 #48778365064 passed Build/TRX/artifact on exact source `1a9f74a...`; artifact #16520136547 (13,001,553 bytes). Firmware L3 verified for that source only; router L4 unverified.

## Verification boundary
- xTun: #48783642699 and #48783642455 PASS on `378994b853edcff3849180670ea6f80ef6eb3d31`; XY-C1 #48783642659 IN_PROGRESS (Build active, TRX/artifact pending). No L3 claim yet.
- DDNSTO: lifecycle #48260177231 and Process #48260177245 PASS on `10d3833...`; production XY-C1 #48259889154 Build/TRX/artifact PASS on `60d7d13...`, artifact #16263476267.
- IPTV: Process #48780261130 and AI #48780442104 PASS; XY-C1 #48778365064 Build/TRX/artifact PASS on `1a9f74a...`, artifact #16520136547.
- No local target build or physical-router L4 test is claimed for the current xTun commit.

## Exact first action for the next GPT
1. Poll exact XY-C1 run #48783642659 for source SHA `378994b853edcff3849180670ea6f80ef6eb3d31`. Require Build XY-C1, TRX verification and artifact upload to PASS before updating xTun to firmware L3. If it fails, inspect the first failing build step/log and fix the actual cause; do not infer a failure from a slow runner.
2. After the firmware gate is closed, select the next distinct caller-backed P1 service/network item from `REFACTOR_ROADMAP.md`; inspect its exact source and test path and implement a reproducible defect, rather than repeating completed IPTV, DDNSTO or wireless reviews.
3. Preserve atomic full-tree commits, expected-SHA non-forced main updates and the frozen backup. Do not claim hardware L4 without a physical test.

## Whole-repository module status
- `REFACTOR_ROADMAP.md` is the dashboard and priority queue; preserve its complete module matrix and hard size limit.
- `dev_log.md` is newest-first. Keep the root log between 20 and 119 complete dated entries and preserve archive-index/immutable-batch rules.
