# Current handoff — 2026-12-01

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`; main before the current UDPXY fd-0 compatibility slice: `805c5e7032eb3a4b4351b2700e08d862c62e51b8`.
- Frozen backup branch `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`; read-only and untouched.
- Startup protocol and handoff recovery are complete. Continue on `main` with complete-tree atomic commits; no side branches, PRs or force pushes.
- Parent exact-head Actions on `805c5e7032eb3a4b4351b2700e08d862c62e51b8`: Process lifecycle inventory #46567477045 PASS; AI handoff #46567477178 PASS; NVRAM audit #46567476960 PASS; MiniUPnP UDP datagram #46567477070, NFQUEUE SSDP #46567476944 and select bounds #46567477067 PASS; 802.1x event-loop safety #46567476927 PASS.
- Parent XY-C1 run #46567476963 remains IN_PROGRESS in Build XY-C1 (job #142369970052); TRX verification and artifact upload are pending. Do not claim L3 until all required exact-source stages pass.

## Active task — UDPXY fd 0 presence and cleanup

- Found descriptor-presence inconsistencies in the UDPXY package. The package consistently uses `-1` as its absent/unowned sentinel and its select policy already treats fd 0 as valid, but several call sites used `fd > 0`, descriptor truthiness or `fd <= 0`.
- Consequences include accepted client sockets returning descriptor 0 being blocked by debug assertions and skipped by the initial response/media-write path; a destination file opened as fd 0 is never written or closed; multicast socket fd 0 is not refreshed/closed; and source-file/pipe fd 0 is rejected by assertions or silently ignored.
- Introduced `udpxy_fd_is_present(fd)` with the package's actual invariant (`fd >= 0`; `-1` means absent). Applied it to UDPXY request/relay/status assertions and gates, destination writes, file and multicast cleanup, socket timeout/buffer helpers, packet file/socket I/O, server stats pipe reads, select/pselect accepted-socket cleanup and the `udpxrec` refresh assertion.
- Added a GNU89 descriptor policy regression for `-1`, 0, positive descriptors and upper-range integers. Extended the existing UDPXY select-fd workflow to compile it with Werror/ASan/UBSan and to include every changed product source in its exact push/PR filters. Extended the existing source contract to require policy use at all affected call sites and reject reintroduction of fd-positive/zero-truthiness gates.
- The current source commit's dedicated UDPXY select-fd, AI handoff and XY-C1 checks are pending at creation. No local full UDPXY package or MIPS firmware build is claimed.

## Verification boundary

- Exact SHA `0573eefb859135f4af9c1d2af2a3566638d4a621`: UDPXY select-fd regression #46568436797 PASS; UDPXY status-page send regression #46568436535 PASS; Process inventory #46568436741 PASS. AI handoff #46568436537 failed on the exact governance phrase and #46568619190 then exposed a second literal-contract mismatch: the first-action heading was plural. This correction restores the exact singular heading; a new exact-head AI result is pending. XY-C1 #46568436559 remains in progress; inspect Build, TRX and artifact stages on that exact production SHA.
- Parent SHA `805c5e7032eb3a4b4351b2700e08d862c62e51b8`: Process inventory #46567477045 PASS, AI handoff #46567477178 PASS, NVRAM audit #46567476960 PASS, MiniUPnP UDP #46567477070 PASS, MiniUPnP NFQUEUE #46567476944 PASS, MiniUPnP select descriptors #46567477067 PASS and 802.1x event-loop #46567476927 PASS.
- Parent XY-C1 #46567476963 is still building; Build XY-C1 active, TRX check/artifact upload pending. This production-source descendant requires a new exact-head XY-C1 Build/TRX/artifact run.
- Ancestor shared waitfor descriptor guard commit `1595ec5eca0e2253c52d58e6e766d146c4a865d2`: Process #46566913337 PASS and AI #46566912969 PASS; XY-C1 #46566913067 was still in progress at last poll. This evidence remains tied to that ancestor.
- LAN-auth bounded read-EINTR commit `805c5e7032eb3a4b4351b2700e08d862c62e51b8`: Process and AI handoff checks pass on this parent, but parent XY-C1 remains pending as above.
- No physical-router L4 validation is claimed.

## Exact first action for the next GPT

1. Refresh live `main` and inspect the exact-head `UDPXY select descriptor bounds regression` run, including the fd-0 policy executable and Python integration contract. If it fails, inspect the causal job log and fix the specific failing assertion or build.
2. Inspect exact-head AI handoff and XY-C1 Actions for the fd-0 source commit. Require Build XY-C1, TRX verification and artifact upload on the same production SHA before claiming L3; do not transfer the in-progress result from parent `805c5e7032eb3a4b4351b2700e08d862c62e51b8`.
3. While XY-C1 is pending, continue a separate evidence-backed source-level stability/security issue; do not repeat the closed fd-0 and shared `waitfor()` work absent new regression evidence.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Every session MUST inspect live repository state, source/test/build baseline, exact-head Actions, unresolved blockers, validation boundary and exact first action. A meaningful exact-head Actions state transition from PENDING to PASS/FAIL is checkpoint information. If all checkpoint facts and the next action are already accurate, explicitly conclude the check with no file change and no commit.

## Operating constraints

- For each logical change: source fix, regression, necessary validation, then one complete Git tree and one atomic commit parented to refreshed `main`; update with `force:false` and `expected_sha`.
- Multi-file changes must share that one complete tree/commit. Never publish per-file intermediate commits.
- Keep security, architecture, compatibility and required tests intact. Never infer PASS from PENDING, skipped stages or a different SHA.

# Cross-session execution mandate

Continue implementation across GPT conversations. For every logical change, prepare all blobs, one complete Git tree and one atomic main commit; update main non-forced using a compare-and-swap. Before context exhaustion, finish a safe slice, inspect exact-SHA Actions and leave a precise next action. Do not ask the user what to do next.
