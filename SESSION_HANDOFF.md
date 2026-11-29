## Current continuation checkpoint

- Current main parent for the ASUS infosvr descriptor-boundary fix: ba68db0435111093fba1d6dd61a21f22ec23af09. The resulting change is published as one atomic commit on main.
- Confirmed defect in trunk/user/infosvr/src/infosvr.c: open_socket4() accepted a descriptor >= FD_SETSIZE, and the main loop used it in FD_SET and FD_ISSET. This slice adds immediate and event-loop-boundary guards, closes invalid descriptors while preserving errno, and adds a GNU89 ASan/UBSan boundary regression.
- Local policy compile/run: PASS (GNU89, -Wall -Wextra -Werror, AddressSanitizer and UndefinedBehaviorSanitizer). Exact-head Actions for the focused infosvr workflow, AI handoff, and XY-C1 Build/TRX/artifact are pending until the new SHA is checked.

## Current repository state

- Repository: Arlene206/padavan-4.4-2; all development commits belong on main only.
- Product-source parent before this slice: ba68db0435111093fba1d6dd61a21f22ec23af09, containing the IGMPproxy pselect/socket-startup guard and LPRng fork-failure rollback.
- Frozen backup: backup/pre-plugin-overhaul-2026-11-14, last confirmed 72f4f157a084f8184b9597ca5bf334b8080e5807; compare status was diverged (main 5,829 ahead, backup 1 ahead; merge base f6239a74b3feb03a056f937630e3f020e0445ec6). Immutable. Never update or delete it.
- Legacy PR #1 remains closed/unmerged; CA trust-store and AliDDNS HMAC work was already ported and verified. Do not repeat that audit.
- Startup and branch recovery have already been completed once. Do not restart the bootstrap audit.

## Active task

### ASUS infosvr select descriptor bounds

- The UDP socket descriptor is eventually registered in a single fd_set; Linux FD_SET and FD_ISSET are undefined for negative descriptors or descriptors >= FD_SETSIZE.
- open_socket4() now validates immediately after socket creation, before socket options or bind. Its shared error path preserves the primary errno across close.
- main() verifies the socket invariant again before constructing the fd set. The policy and GNU89 sanitizer test cover -1, 0, the last valid descriptor, FD_SETSIZE and INT_MAX.
- The focused infosvr workflow compiles/runs the new test and checks source ordering/cleanup. XY-C1 path filtering now includes all trunk/user/infosvr/** firmware sources, with a regression assertion in the build-input detector test.

## Exact-head CI evidence before this commit

For parent SHA ba68db0435111093fba1d6dd61a21f22ec23af09:
- LPRng SIGCHLD/fork-failure regression #46247843929: PASS, including the new GNU89 ASan/UBSan fork rollback test and source contract.
- AI handoff contract #46247843962: PASS.
- Process lifecycle regression #46247843944 and NVRAM transaction audit #46247843981: IN_PROGRESS at last inspection.
- XY-C1 Firmware Validation #46247843924: IN_PROGRESS; atomic musl sys/queue.h staging was still running, so production-input detection, firmware build, TRX verification and artifact upload had not started.
- IGMPproxy descriptor/startup regression #46247013403: PASS on ancestor source SHA 69096ce4f81619fc522a5e5eb41734717d109494; this is L2 evidence only. No current-head firmware L3 is claimed.

The new infosvr source path is now explicitly included in the XY-C1 workflow filter. Verify the new exact SHA's Build, TRX and artifact steps separately; no earlier SHA result can be transferred to it.

## Verification boundary

- L1: inspected the socket owner and the sole select/fd_set registration path.
- L2: local GNU89 ASan/UBSan policy test PASS; exact-head focused source/workflow Actions pending.
- L3: exact-head XY-C1 Build, TRX verification and artifact upload pending.
- L4: NOT VERIFIED; no physical ASUS discovery/broadcast test is claimed.

## Mandatory handoff checkpoint

Every session MUST inspect live main and compare it with this checkpoint before ending or handing off. Verify product-source baseline, active task, exact-head Actions, validation boundary, blockers and exact first action. A relevant exact-head Action changing from PENDING to PASS/FAIL is checkpoint information and must be reflected when it changes the active gate or next action. The checkpoint is mandatory; a document edit is conditional. If all checkpoint facts and the first action are already accurate, explicitly conclude this check with no file change and no commit; do not create a no-op commit.

# Cross-session execution mandate

Maintain cross-conversation continuity for this same authorized development task.

Continue the same authorized development task across GPT conversations without asking the user what to do next. For each logical source fix, inspect callers/error paths, add regression coverage, run tests, then publish one atomic main commit. Create all blobs, one complete Git tree and one commit before updating main with non-forced compare-and-swap tied to the exact fetched parent SHA. Never force-push, create a development branch or alter the frozen backup. Match Actions results to exact head_sha; pending checks do not block independent work. Before context exhaustion, finish the safe slice and leave this handoff accurate. Never claim unrun tests, firmware artifacts or hardware checks.

## Exact first action for the next GPT

1. Inspect this commit's exact-head_sha infosvr packet/select-fd sanitizer and source-contract workflow plus the AI handoff contract; fix only first-causal failures.
2. Inspect the matching XY-C1 run: verify production-input detection, Build XY-C1, TRX output and artifact upload separately. Do not wait for pending jobs; continue independent work.
3. Continue broad userland reliability/security work outside completed UDPXY, LPRng, p910nd, Networkmap, MiniUPnP and IGMPproxy slices unless new exact-SHA evidence exposes a regression.
