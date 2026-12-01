# Current handoff — 2026-12-01

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`; parent for the current Ralink IAPP fd-0 cleanup fix: `3487b42116fe65e0f84940c436ca5d22c2431ea0`.
- Frozen backup branch `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`; read-only and untouched.
- Startup protocol recovery is complete. Continue on `main` with complete-tree atomic commits and expected-SHA, non-forced ref updates; no side branches, PRs or force pushes.
- Exact parent `3487b42116fe65e0f84940c436ca5d22c2431ea0`: U2EC socket-I/O #46570767915 PASS; AI handoff #46570767837 PASS; Process inventory #46570767791 PASS. XY-C1 #46570767823 is IN_PROGRESS in Build XY-C1 job #142381068196; TRX verification and artifact upload are pending.
- U2EC fd-0 source SHA `54072d990269f3d8a6cb412d4ecdf8639c7f8c6e`: U2EC #46570493566, AI #46570493593 and Process #46570493718 PASS; XY-C1 #46570493470 remained in progress at last poll.
- U2EC pthread callback ABI source SHA `3487b42116fe65e0f84940c436ca5d22c2431ea0`: U2EC #46570767915, AI #46570767837 and Process #46570767791 PASS; the same exact-source XY-C1 run is still pending as above.
- p910nd inetd propagation source SHA `a4fe63c952aeec358d1e07b706663b6a963f8af5`: p910nd + source contract #46570059611 and AI #46570059588 PASS on descendant main `3eae6290c822413cdd42ef277e134cf160bd63b0`; exact-source XY-C1 #46569724153 now PASS.
- UDPXY source SHA `0573eefb859135f4af9c1d2af2a3566638d4a621`: select-fd #46568436797, status-send #46568436535, Process #46568436741 and exact XY-C1 #46568436559 PASS, including Build/TRX/artifact.

## Active task — Ralink IAPP TCP socket fd-0 cleanup

- Found three concrete POSIX descriptor leaks in `trunk/user/ralinkiappd/src/rtmpiapp.c`: `FT_KDP_SecurityBlockSend()`, `FT_KDP_SecurityBlockAck()` and `FT_KDP_InformationResponseSend()` each create a TCP socket and correctly treat only `socket() < 0` as failure, but their cleanup used `if (SocketPeer > 0)`. When standard input is closed, `socket()` can validly return descriptor 0; on connect, allocation or send failure the cleanup skipped `close(0)`.
- The send-with-UDP-fallback routine also initialized `SocketPeer` to 0. Simply changing its close predicate to `>= 0` would incorrectly close stdin on the UDP fallback path where no TCP socket was created. The fix therefore uses `-1` consistently as the unallocated sentinel in all three routines, removes the redundant assignment to 0, and closes when `SocketPeer >= 0`.
- Extended `scripts/check_iappd_select_fd.py` with exact function-level regression checks: each routine initializes to -1, validates socket creation with <0, closes on >=0, and no positive-only SocketPeer cleanup remains. Existing IAPP lifecycle workflow runs this checker and watches both files in push/PR filters; XY-C1 also compiles the IAPP package path.

## Verification boundary

- Parent `3487b42116fe65e0f84940c436ca5d22c2431ea0`: U2EC #46570767915 PASS; AI handoff #46570767837 PASS; Process inventory #46570767791 PASS. Parent XY-C1 #46570767823 is still building (Build job #142381068196); TRX/artifact have not run yet.
- The new Ralink IAPP cleanup source/test/docs commit is pending exact-head IAPP lifecycle, AI handoff and XY-C1 Actions at creation. No local toolchain build or physical Wi-Fi roaming/driver L4 validation is claimed.
- p910nd exact production XY-C1 #46569724153 on `a4fe63c952aeec358d1e07b706663b6a963f8af5`: PASS. The p910nd inetd runtime scenarios passed on descendant test run #46569927247: lock-symlink refusal, `/dev/null` success and `/dev/full` failure.
- UDPXY exact production XY-C1 #46568436559 on `0573eefb859135f4af9c1d2af2a3566638d4a621`: PASS including Build, TRX verification and artifact upload.
- Shared `waitfor()` descriptor guard SHA `1595ec5eca0e2253c52d58e6e766d146c4a865d2`: Process #46566913337 and AI #46566912969 PASS; descendant XY-C1 #46567476963 on `805c5e7032eb3a4b4351b2700e08d862c62e51b8` PASS including Build/TRX/artifact.
- No physical-router, printer-runtime or Wi-Fi roaming L4 validation is claimed.

## Exact first action for the next GPT

1. Refresh live `main` and inspect exact-head Ralink IAPP lifecycle, AI handoff and XY-C1 Actions for the SocketPeer fd-0 cleanup commit. On failure, inspect its exact job log and fix the concrete cause.
2. Require XY-C1 Build, TRX verification and artifact upload on the exact IAPP production SHA before recording L3. Separately re-poll the still-running U2EC parent XY-C1 #46570767823 on its own SHA `3487b42116fe65e0f84940c436ca5d22c2431ea0`.
3. While either firmware run is pending, continue another independent source-level stability/security fix; do not repeat the completed IAPP fd-0 cleanup checks without new evidence.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Every session MUST inspect live repository state, source/test/build baseline, exact-head Actions, unresolved blockers, validation boundary and exact first action. A meaningful exact-head Actions state transition from PENDING to PASS/FAIL is checkpoint information. If all checkpoint facts and the next action are already accurate, explicitly conclude the check with no file change and no commit.

## Operating constraints

- For each logical change: source fix, regression, required validation, then one complete Git tree and one atomic commit parented to refreshed `main`; update with `force:false` and `expected_sha`.
- Multi-file changes must share that one complete tree/commit; never publish per-file intermediate commits.
- Preserve security, architecture, compatibility and necessary tests. Never infer PASS from PENDING or transfer evidence across SHAs.

# Cross-session execution mandate

Continue implementation across GPT conversations. For every logical change, create all blobs, one complete Git tree and one atomic main commit; update main non-forced using a compare-and-swap. Before context exhaustion, finish a safe slice, inspect exact-SHA Actions and leave a precise first action. Do not ask the user what to do next.
