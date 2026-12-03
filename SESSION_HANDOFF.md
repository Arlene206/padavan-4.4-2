# Current session handoff — 2026-12-03

# Cross-session execution mandate

Continue the same main-only engineering job. For each logical source/test slice, create one atomic commit from complete blobs and one Git tree, then advance main with force=false and expected_sha. Never use feature branches or PRs and never change the frozen backup. Inspect Actions by exact head SHA and continue independent tasks while checks are pending.

## Repository state

- Repository: Arlene206/padavan-4.4-2; active branch main.
- Parent main for current checker-fix slice: 373cd143ac63dda17e187abb1d7cbb81b23ca7ea. Fetch live main before each commit and ref update.
- Frozen backup/pre-plugin-overhaul-2026-11-14: 72f4f157a084f8184b9597ca5bf334b8080e5807; unchanged.
- Legacy PR #1 remains closed/unmerged.

## LLTD RC lifecycle work

- Commit 373cd143ac63dda17e187abb1d7cbb81b23ca7ea introduced the RC-wide `/tmp/.lltd.lifecycle.lock`, separate from lld2d's per-interface PID sidecar flock. Public start/stop/restart are locked; restart holds one lock while calling unlocked stop/start internals and aborts on stop failure.
- Added hardened fcntl lock header, process serialization/inode/symlink/hardlink C test, checker, dedicated GNU89 ASan/UBSan workflow, and Process/XY-C1 path filters.
- Process and PID1 static contracts must inspect restart_lltd_unlocked() for the stop/start internal sequence while keeping rc.c notifications on public restart_lltd().

## CI failures diagnosed and fixes staged in this slice

- LLTD run #47145546897 on 373cd: the C lock regression itself PASSED; the checker then incorrectly searched for LLTD_LIFECYCLE_LOCK_FILE in the C test, although the constant correctly lives in the header and was already checked there. Remove only that misplaced marker assertion.
- PID1 run #47145546984 on 373cd: inline checker still fetched public restart_lltd() and expected stop_status inside it. After introducing wrappers, that logic is in restart_lltd_unlocked(); new branch directs the static check to that internal helper. Notification dispatch still uses public restart_lltd().
- Exact Process inventory run #47145547045 was QUEUED at last query; broad Process regression #47145546653 was IN_PROGRESS.
- XY-C1 firmware #47145547085: QUEUED at last query. New production C/header requires Build, TRX verification and artifact upload before L3 is claimed.
- AI handoff docs #47145546808: QUEUED. Workflow-file-size guard #47145546806: SUCCESS.
- Lock test passed under GNU89/ASan/UBSan on 373cd; checker failure was a source-contract marker only.

## Verification boundary

- LLTD #47145546897: FAILURE on 373cd, checker-only misplaced assertion; correction in current slice.
- PID1 #47145546984: FAILURE on 373cd, stale restart_lltd wrapper expectation; correction in current slice.
- Prior Process #47143714343 on a3ce failed at ttyd dispatch whole-case ordering. The 373cd integration checker patch scoped ttyd ordering to its restart arm; latest broad Process run is pending.
- Prior XY-C1 #47139794929 passed only on pre-LLTD product source 240a; it does not validate 373cd's new production code.
- L3: pending fresh XY-C1 Build/TRX/artifact for the LLTD source. L4: NOT VERIFIED, no router flash/boot/runtime evidence.

## Exact first action for next GPT

Fetch live main and exact-head runs caused by this correction. Verify LLTD lock C test and checker, PID1 inline checker, Process integration, XY-C1 Build/TRX/artifact and AI docs. On failure inspect the first assertion/log and change only the stale contract or actual defect. Once these checks pass, continue next unfinished stability item from REFACTOR_ROADMAP.md. Keep RC transaction locking distinct from per-interface PID publication locking.
