# Current handoff — 2026-12-01

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`; parent for the U2EC pthread callback ABI correction: `54072d990269f3d8a6cb412d4ecdf8639c7f8c6e`.
- Frozen backup branch `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`; read-only and untouched.
- Startup protocol recovery is complete. Continue on `main` with full-tree atomic commits and expected-SHA non-forced updates; no side branches, PRs or force pushes.
- Exact SHA `54072d990269f3d8a6cb412d4ecdf8639c7f8c6e`: U2EC socket-I/O #46570493566 PASS; AI handoff #46570493593 PASS; Process inventory #46570493718 PASS. XY-C1 #46570493470 remains IN_PROGRESS; Build XY-C1 was running, TRX verification/artifact upload not yet complete at last poll.
- The earlier U2EC client-fd-0 fix is included in `54072d990269f3d8a6cb412d4ecdf8639c7f8c6e`; U2EC #46570493566 and Process #46570493718 pass for it. Its exact-source XY-C1 is the still-pending #46570493470.
- p910nd inetd result-propagation on source SHA `a4fe63c952aeec358d1e07b706663b6a963f8af5` passed p910nd/AI contracts on descendant `54072d990269f3d8a6cb412d4ecdf8639c7f8c6e`; exact source XY-C1 #46569724153 remains IN_PROGRESS at last poll.
- UDPXY source SHA `0573eefb859135f4af9c1d2af2a3566638d4a621`: select-fd #46568436797, status-send #46568436535, Process #46568436741 and exact XY-C1 #46568436559 all PASS, including Build/TRX/artifact.

## Active task — U2EC pthread discovery worker ABI

- Found a POSIX thread start-routine type violation in `trunk/user/u2ec/src/usbsock.c`: `pthread_create()` requires a `void *(*)(void *)` callback, but `add_remote_device()` was declared `void add_remote_device()` and passed through an object-pointer cast `(void *)add_remote_device`. Calling a function through the incompatible callback type is undefined behavior; the worker also returned without a pointer value on each early-exit path.
- Changed it to a private `static void *add_remote_device(void *unused)` routine, explicitly consumes the argument, and returns `NULL` from all four early-exit paths. `pthread_create()` now receives the function pointer directly with no invalid cast.
- Extended the U2EC Python source contract to verify exact POSIX callback signature, every early return, and the direct pthread_create callback expression. The existing U2EC workflow compiles/runs the GNU89/Werror/ASan/UBSan test suite and runs this checker; XY-C1 filters all U2EC source paths.
- The new exact-head U2EC, AI handoff, Process and XY-C1 runs are pending at commit creation. No physical USB-printer L4 validation is claimed.

## Verification boundary

- U2EC fd-0 fix at SHA `54072d990269f3d8a6cb412d4ecdf8639c7f8c6e`: U2EC #46570493566 PASS; AI #46570493593 PASS; Process inventory #46570493718 PASS. XY-C1 #46570493470 was still in progress (Build active; TRX/artifact pending).
- p910nd commit `a4fe63c952aeec358d1e07b706663b6a963f8af5`: real inetd scenarios passed on descendant p910nd test run #46569927247; source contract and AI handoff passed on `54072d990269f3d8a6cb412d4ecdf8639c7f8c6e`. Its exact source XY-C1 #46569724153 remains in progress at last poll.
- UDPXY source SHA `0573eefb859135f4af9c1d2af2a3566638d4a621`: UDPXY select-fd #46568436797 PASS, status-send #46568436535 PASS, Process #46568436741 PASS and exact XY-C1 #46568436559 PASS including Build, TRX verification and artifact upload.
- Shared `waitfor()` descriptor guard SHA `1595ec5eca0e2253c52d58e6e766d146c4a865d2`: Process #46566913337 and AI #46566912969 PASS; descendant XY-C1 on `805c5e7032eb3a4b4351b2700e08d862c62e51b8`, run #46567476963 PASS including Build/TRX/artifact.
- No physical router, printer-runtime or USB-hotplug L4 validation is claimed.

## Exact first action for the next GPT

1. Refresh live `main` and inspect exact-head U2EC socket-I/O, AI handoff, Process inventory and XY-C1 Actions for the pthread callback ABI commit. If U2EC or checker fails, inspect its exact job log and repair the concrete cause.
2. Require Build XY-C1, TRX verification and artifact upload on this exact U2EC source SHA before recording L3. Separately re-poll p910nd XY-C1 #46569724153 on its own source SHA.
3. Continue another independent source-level stability/security issue while queued Actions run; do not repeat the already-verified fd-0 callsite fix absent new regression evidence.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Every session MUST inspect live repository state, source/test/build baseline, exact-head Actions, unresolved blockers, validation boundary and exact first action. A meaningful exact-head Actions state transition from PENDING to PASS/FAIL is checkpoint information. If all checkpoint facts and the next action are already accurate, explicitly conclude the check with no file change and no commit.

## Operating constraints

- For each logical change: source fix, regression, necessary validation, then one complete Git tree and one atomic commit parented to refreshed `main`; update with `force:false` and `expected_sha`.
- Multi-file changes must share that one complete tree/commit; never publish per-file intermediate commits.
- Keep security, architecture, compatibility and required tests intact. Never infer PASS from PENDING or transfer evidence across SHAs.

# Cross-session execution mandate

Continue implementation across GPT conversations. For every logical change, create all blobs, one complete Git tree and one atomic main commit; update main non-forced using a compare-and-swap. Before context exhaustion, finish a safe slice, inspect exact-SHA Actions and leave the next GPT a precise first action. Do not ask the user what to do next.
