# Current handoff — 2026-12-01

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`; current parent for the U2EC client-fd-0 correction: `3eae6290c822413cdd42ef277e134cf160bd63b0`.
- Frozen backup branch `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`; read-only and untouched.
- Startup protocol recovery is complete. Continue on `main` using full-tree atomic commits and expected-SHA, non-forced ref updates. No side branches, PRs or force pushes.
- On exact SHA `3eae6290c822413cdd42ef277e134cf160bd63b0`: p910nd regression #46570059611 PASS; AI handoff contract #46570059588 PASS; 802.1x #46570059665 PASS; MiniUPnP UDP #46570059598 PASS; MiniUPnP NFQUEUE #46570059813 PASS; MiniUPnP select-fd #46570059628 PASS.
- p910nd source commit `a4fe63c952aeec358d1e07b706663b6a963f8af5`: XY-C1 #46569724153 still IN_PROGRESS at last poll; Build XY-C1 was running and TRX/artifact were pending. Do not claim firmware L3 until those stages pass on that exact source SHA.
- UDPXY source commit `0573eefb859135f4af9c1d2af2a3566638d4a621`: UDPXY select-fd #46568436797 PASS, status-send #46568436535 PASS, Process #46568436741 PASS; XY-C1 #46568436559 PASS including Build, TRX verification and artifact upload.

## Active task — U2EC accepted socket descriptor zero

- Found a direct POSIX descriptor bug in `trunk/user/u2ec/src/usbsock.c::usb_connection()`: the listener/accept path explicitly accepts descriptor 0, validates it with `u2ec_fd_is_usable()`, stores it in `fd_in_use[0]`, and puts it in the select set. But the first guard in `usb_connection()` used `sockfd <= 0`, rejecting descriptor 0 as though it were absent. With stdin closed when U2EC creates/accepts sockets, the client is silently treated as closed and the USB connection request never gets processed.
- Changed that lower bound to `sockfd < 0`; the existing `u2ec_fd_is_usable()` then checks both `FD_SETSIZE` and tracked-array capacity before `fd_in_use[sockfd]` indexing.
- Added source-contract regression assertions proving the accepted-socket check rejects only negative descriptors, checks descriptor bounds before indexing, and retains the existing unit-test evidence that descriptor 0 is usable. Existing U2EC socket-I/O workflow runs the GNU89/Werror/ASan/UBSan policy test and source contract. XY-C1 already path-filters all `trunk/user/u2ec/**`.
- New exact-head U2EC workflow, AI handoff and XY-C1 results are pending at commit creation. No USB-printer hardware L4 test is claimed.

## Verification boundary

- Parent `3eae6290c822413cdd42ef277e134cf160bd63b0`: p910nd #46570059611 PASS; AI handoff #46570059588 PASS; 802.1x #46570059665, MiniUPnP UDP #46570059598, NFQUEUE #46570059813 and select bounds #46570059628 PASS.
- Parent p910nd source commit `a4fe63c952aeec358d1e07b706663b6a963f8af5`: its inetd integration scenarios passed on descendant test SHA `d50ddcd860fd4d28aa009d3a7e75c676f9d55abc` (lock symlink refusal, `/dev/null` success and `/dev/full` failure); source contract later passed with p910nd #46570059611 on `3eae6290c822413cdd42ef277e134cf160bd63b0`. The p910nd production SHA's XY-C1 #46569724153 remains pending as noted above.
- UDPXY SHA `0573eefb859135f4af9c1d2af2a3566638d4a621`: exact XY-C1 #46568436559 PASS, including Build XY-C1, TRX verification and artifact upload; this is separate from the still-pending p910nd firmware result.
- Shared `waitfor()` descriptor guard #1595ec5eca0e2253c52d58e6e766d146c4a865d2: Process #46566913337 and AI #46566912969 PASS; descendant firmware validation #46567476963 on `805c5e7032eb3a4b4351b2700e08d862c62e51b8` PASS including Build/TRX/artifact.
- No physical-router, USB-printer hardware or firmware-runtime L4 validation is claimed.

## Exact first action for the next GPT

1. Refresh `main` and inspect the exact-head U2EC bounded TCP/socket regression #run-for-this-commit, AI handoff and XY-C1 Actions. If the U2EC job fails, inspect that exact job log and fix the concrete failure.
2. Require Build XY-C1, TRX verification and artifact upload on the exact U2EC production SHA before recording L3; separately re-poll p910nd XY-C1 #46569724153 on its own source SHA.
3. Continue with another independent source-level stability/security defect while any Actions are pending; do not repeat completed U2EC fd-0 or UDPXY/waitfor work absent new evidence.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Every session MUST inspect live repository state, source/test/build baseline, exact-head Actions, unresolved blockers, validation boundary and exact first action. A meaningful exact-head Actions state transition from PENDING to PASS/FAIL is checkpoint information. If all checkpoint facts and the next action are already accurate, explicitly conclude the check with no file change and no commit.

## Operating constraints

- For each logical change: source fix, regression, necessary validation, then one complete Git tree and one atomic commit parented to refreshed `main`; update with `force:false` and `expected_sha`.
- Multi-file changes must share that one complete tree/commit; never publish per-file intermediate commits.
- Keep security, architecture, compatibility and required tests intact. Never infer PASS from PENDING, skipped stages or a different SHA.

# Cross-session execution mandate

Continue implementation across GPT conversations. For every logical change, create all blobs, one complete Git tree and one atomic main commit; update main non-forced using a compare-and-swap. Before context exhaustion, finish a safe slice, inspect exact-SHA Actions and leave the next GPT a precise first action. Do not ask the user what to do next.
