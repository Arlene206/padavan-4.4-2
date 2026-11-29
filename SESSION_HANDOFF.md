## 2026-11-29 exact-head LPRng checkpoint (0679c71ed31f0e4216f95361872ef66b56b46d01)

- LPD busy-session compile/run step is now in the job's steps after checkout; the source checker was updated to the explicit processReq(int sockfd, int reject_busy) signature.
- Exact-head LPRng Actions: 46251413956 LPRng SIGCHLD reaper regression: in_progress/pending.
- HTTPD default-goal XY-C1 run #46250655318 on cd4584c62d6feabaeaf282293b4b9b339166d5e2: in_progress/pending; no result from this older SHA is transferable to newer source heads.
- The next action is to inspect any exact-head LPRng failure first, then check a fresh XY-C1 run on a source-triggering SHA for Build, TRX and artifact upload separately.

## Current continuation checkpoint

- Current main parent for the HTTPD default-goal build fix: db1129911a6c1ba617c4d426bdfd429490634384.
- Root cause confirmed in XY-C1 build logs: the HTTPD source Makefile declared "httpd.o: httpd_select_fd_policy.h" before "all". GNU make therefore selected the dependency-only object target as its default goal, compiled only httpd.o, and skipped the linker recipe. ROMFS later failed because trunk/build/httpd/httpd was absent.
- This change sets ".DEFAULT_GOAL := all" at the top of trunk/user/httpd/src/Makefile and extends scripts/check_httpd_select_fd.py to lock down the intended link goal and link command. The focused HTTPD workflow watches both files; XY-C1 watches the full HTTPD source directory.
- Exact-head validation pending: HTTPD source-contract Action and XY-C1 production-input detection, Build XY-C1, TRX verification and artifact upload. Do not claim L3 until all build stages pass.

## Current repository state

- Repository: Arlene206/padavan-4.4-2; development commits only on main.
- Parent main SHA: db1129911a6c1ba617c4d426bdfd429490634384. It contains the six-backend RAETH optional-GE2 fail-closed receive guard and DMA-mapped RX length validation, plus infosvr and HTTPD select-descriptor bounds fixes.
- Frozen backup: backup/pre-plugin-overhaul-2026-11-14, last confirmed 72f4f157a084f8184b9597ca5bf334b8080e5807; immutable. Prior compare was diverged (main 5,829 ahead, backup 1 ahead; merge base f6239a74b3feb03a056f937630e3f020e0445ec6). Never update/delete it.
- Legacy PR #1 remains closed/unmerged; CA trust-store and AliDDNS HMAC work was already ported and verified. Do not repeat that audit.
- Startup and branch recovery completed once; do not repeat bootstrap.

## Exact-head CI evidence before this fix

For parent SHA db1129911a6c1ba617c4d426bdfd429490634384:
- RAETH mapped-length/GE2 target regression #46250071539: SUCCESS (both GNU89 ASan/UBSan policy tests and six-backend source contract).
- Process inventory/lifecycle #46250071574: SUCCESS.
- MiniUPnP descriptor #46250071570: SUCCESS.
- Switch CLI ioctl status #46250071548: SUCCESS.
- NVRAM transaction boundary #46250071525: SUCCESS.
- AI handoff contract #46250071589: FAILED because the handoff missed the required "Before context exhaustion" instruction; the parent now includes the correction, and its exact-head AI handoff run #46250247390: SUCCESS.
- XY-C1 Firmware Validation #46250071549 was still in progress at last poll. Earlier XY-C1 run #46249385434 on an older source head failed at HTTPD ROMFS: only httpd.o had been compiled, so the executable was missing.

## Active task

### HTTPD package default build goal
- An explicit dependency-only httpd.o rule preceded all in the source Makefile and silently made httpd.o the default goal.
- The package build invoked make without an explicit target; it compiled only httpd.o, skipped the all target's executable linker command, then failed during ROMFS installation.
- Set .DEFAULT_GOAL := all so package builds execute the full object + link + strip target.
- The HTTPD source checker now asserts the default goal and link recipe; exact-head host and firmware checks pending.

## Verification boundary
- L1: exact cross-build log identifies why the HTTPD binary was absent from ROMFS.
- L2: Makefile/source-contract correction committed; exact-head HTTPD Action pending.
- L3: exact-head XY-C1 production-input detection, Build, TRX and artifact upload pending.
- L4: NOT VERIFIED; no physical router or live HTTP service result claimed.

## Mandatory handoff checkpoint

Every session MUST inspect live main and compare it with this checkpoint before ending or handing off. Verify product-source baseline, active task, exact-head Actions, validation boundary, blockers and exact first action. A relevant exact-head Action changing from PENDING to PASS/FAIL is checkpoint information and must be reflected when it changes the active gate or next action. The checkpoint is mandatory; a document edit is conditional. If all checkpoint facts and the first action are already accurate, conclude with no file change or no-op commit.

# Cross-session execution mandate

Continue the same authorized task across GPT conversations without asking the user what to do next. Before context exhaustion, finish a safe implementation slice, commit it atomically, verify the exact SHA, and leave the first next action clear. For each logical source fix, inspect callers/error paths, add regression coverage, run tests, then publish one atomic main commit. Create the complete Git tree and one commit before updating main with non-forced compare-and-swap against the exact fetched parent SHA. Never force-push, create a development branch or alter the frozen backup. Match Actions to exact head_sha; pending jobs do not block independent work. Never claim unrun tests, firmware artifacts or hardware checks.

## Exact first action for the next GPT

1. Inspect this commit's exact-head HTTPD select-FD/build-default contract and focused Action; fix only first-causal failures.
2. Inspect its XY-C1 run for production-input detection, Build XY-C1, TRX output and artifact upload separately. If any stage fails, diagnose the first causal failure rather than the final ROMFS symptom.
3. Continue broader reliability/security work in independent userland/kernel subsystems; do not repeat the completed GE2, RX-length, infosvr, or HTTPD FD-boundary audits absent new failing evidence.
