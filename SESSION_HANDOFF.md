## Current continuation checkpoint

- Current main parent for the HTTPD listener descriptor-boundary fix: c0f7ee7a06a9f9a05bf0cc38e7dbadae37cf5b97. This session adds a focused atomic source/test/CI change on top of it.
- Confirmed defect: HTTPD already rejects accepted client descriptors >= FD_SETSIZE, but initialize_listen_socket() did not bound listener descriptors before the main select loop used FD_SET/FD_ISSET. A listener inherited at a high descriptor can therefore index outside fd_set.
- Added a shared select-fd policy, immediate listener validation after socket(), errno-preserving close on rejection, GNU89 ASan/UBSan regression and a focused source-contract workflow. The XY-C1 filter is broadened to trunk/user/httpd/src/**, including Makefile and policy-header changes. Local sanitizer regression PASS; exact-head Actions pending.

## Current repository state

- Repository: Arlene206/padavan-4.4-2; all development commits belong on main only.
- Product-source parent before this slice: c0f7ee7a06a9f9a05bf0cc38e7dbadae37cf5b97; it contains the infosvr select descriptor guard, the IGMPproxy pselect/socket-startup guard, and the LPRng fork-failure rollback.
- Frozen backup: backup/pre-plugin-overhaul-2026-11-14, last confirmed 72f4f157a084f8184b9597ca5bf334b8080e5807; immutable. Prior comparison was diverged (main 5,829 ahead, backup 1 ahead; merge base f6239a74b3feb03a056f937630e3f020e0445ec6). Never update or delete it.
- Legacy PR #1 remains closed/unmerged; CA trust-store and AliDDNS HMAC work was already ported and verified. Do not repeat that audit.
- Startup and branch recovery have already been completed once. Do not restart the bootstrap audit.

## Active task

### HTTPD listener select descriptor bounds

- initialize_listen_socket() now rejects a socket descriptor outside [0, FD_SETSIZE) before any fcntl/setsockopt/bind/listen operation, closes it and preserves EINVAL.
- The common accept loop already rejects high accepted descriptors before adding them to active_rfds; the new guard closes the missing listener-creation path.
- Added GNU89/Werror ASan/UBSan policy test for -1, 0, FD_SETSIZE-1, FD_SETSIZE and INT_MAX, Makefile dependency, focused workflow and source-order/error-preservation checker.
- XY-C1 now watches all trunk/user/httpd/src/** paths, so production HTTPD source, policy header and Makefile changes all require the firmware build. The host test directory remains filtered by the detector as host-only.

## Exact-head validation evidence before this slice

For parent SHA c0f7ee7a06a9f9a05bf0cc38e7dbadae37cf5b97:
- infosvr packet/select-fd regression #46248386809: SUCCESS.
- AI handoff documentation contract #46248386722: SUCCESS.
- Process inventory/lifecycle #46248386690 and dedicated inventory #46248386967: SUCCESS.
- MiniUPnP descriptor regression #46248386808: SUCCESS.
- NVRAM transaction audit #46248386697: IN_PROGRESS at the last poll.
- XY-C1 Firmware Validation #46248386694: IN_PROGRESS; the cross-build job had started, but this is not yet evidence of Build, TRX verification or artifact upload completion.

Earlier parent gates: LPRng #46247843929 and AI docs #46247843962 SUCCESS. IGMPproxy source gate #46247013403 SUCCESS on ancestor SHA 69096ce4f81619fc522a5e5eb41734717d109494; no current-head firmware L3 inferred from those older gates.

## Verification boundary

- L1: inspected HTTPD listener creation and the only listener FD_SET/FD_ISSET path.
- L2: local GNU89/Werror ASan/UBSan policy regression PASS; focused exact-head workflow pending.
- L3: new exact-head XY-C1 Build, TRX verification and artifact upload pending.
- L4: NOT VERIFIED; no MIPS/uClibc router, live HTTP(S) or physical ACL result is claimed.

## Mandatory handoff checkpoint

Every session MUST inspect live main and compare it with this checkpoint before ending or handing off. Verify product-source baseline, active task, exact-head Actions, validation boundary, blockers and exact first action. A relevant exact-head Action changing from PENDING to PASS/FAIL is checkpoint information and must be reflected when it changes the active gate or next action. The checkpoint is mandatory; a document edit is conditional. If all checkpoint facts and the first action are already accurate, explicitly conclude this check with no file change and no commit; do not create a no-op commit.

# Cross-session execution mandate

Maintain cross-conversation continuity for this same authorized development task.

Continue the same authorized development task across GPT conversations without asking the user what to do next. For each logical source fix, inspect callers/error paths, add regression coverage, run tests, then publish one atomic main commit. Create all blobs, one complete Git tree and one commit before updating main with non-forced compare-and-swap tied to the exact fetched parent SHA. Never force-push, create a development branch or alter the frozen backup. Match Actions results to exact head_sha; pending checks do not block independent work. Before context exhaustion, finish the safe slice and leave this handoff accurate. Never claim unrun tests, firmware artifacts or hardware checks.

## Exact first action for the next GPT

1. Inspect this commit's exact-head HTTPD select-fd sanitizer/source-contract workflow and the AI handoff contract; correct only first-causal failures.
2. Check the matching XY-C1 run for production-input detection, Build XY-C1, TRX output and artifact upload separately. Also poll parent SHA c0f7ee7a06a9f9a05bf0cc38e7dbadae37cf5b97's NVRAM and XY-C1 runs only if they remain relevant; do not wait on pending jobs.
3. Continue broad userland reliability/security fixes outside completed UDPXY, LPRng, p910nd, Networkmap, MiniUPnP, IGMPproxy and infosvr slices unless fresh exact-SHA evidence finds a regression.
