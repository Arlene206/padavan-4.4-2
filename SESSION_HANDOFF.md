## Current continuation checkpoint

- The active main parent for this LPD fix is `69096ce4f81619fc522a5e5eb41734717d109494`; the next live main SHA is the new atomic commit.
- Newly discovered LPD failure: the empty `fork() < 0` block allowed parent-side busy publication despite no child being created. This slice adds a tested rollback policy and clears printer/NVRAM state plus the client socket on fork failure.
- Exact-head IGMPproxy host regression #46247013403 and AI handoff docs #46247014235 passed on `69096ce4f81619fc522a5e5eb41734717d109494`. NVRAM audit #46247013446 and process lifecycle #46247013393 also passed. XY-C1 #46247013425 was still in `Build XY-C1`; TRX and artifact upload had not started at last inspection.

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`; development commits belong on `main` only.
- Product-source baseline before IGMPproxy: `182b9c5fa8fa34d4ad07b56fc0228866bfd57cb1` (`fix(udpxy): make statistics pipe writer nonblocking`). Docs/checker SHA `54071d7b15dbc3dc6b61d3d0255b433625096e53` had UDPXY, MiniUPnP and AI docs exact-head checks PASS. Fetch live `main` on takeover.
- Frozen backup: `backup/pre-plugin-overhaul-2026-11-14`, last confirmed `72f4f157a084f8184b9597ca5bf334b8080e5807`; immutable. Earlier compare showed main 5,823 ahead and backup one commit ahead only for its preservation notice. Do not modify/delete it.
- Legacy PR #1 remains closed/unmerged; CA trust-store and AliDDNS HMAC work was already ported and verified. Do not repeat that audit.
- Startup/branch recovery completed once; do not restart it.

## Active task
### Immediate independent fix: LPD worker fork failure

The freshly inspected `lpd.c` fork-error branch was empty. A failed fork fell into parent handling, publishing a negative worker PID and a busy printer even though no worker exists to emit SIGCHLD. The current commit rolls back the printer status and NVRAM reservation and closes the accepted client descriptor. Its exact-head LPRng sanitizer/source-contract Action is the next gate.


IGMPproxy descriptor bounds and raw-socket startup failure propagation.

- Package pins upstream 0.3 SHA256 `d1fc244cb2fbbf99f720bda3e841fe59ece9b6919073790b4b892739b1b844eb`. Package rules copy local `src/` and apply `patches/*.patch`.
- Upstream `igmpproxy.c` uses `FD_SET(MRouterFD)` / `FD_ISSET(MRouterFD)` in its pselect loop without `FD_SETSIZE` validation. `enableMRouter()` logs failed `socket()` but continues to `setsockopt(-1, MRT_INIT)`; `igmpProxyInit()` ignored MRT_INIT failure and continued, so the event loop could reach `FD_SET(-1)`. High descriptors were unsafe and failed MRT_INIT leaked the socket.
- This slice adds a shared fd policy header, production patch to exact upstream 0.3 sources, GNU89 boundary regression, source checker, checksum/patch workflow and XY-C1 package path/detector test.
- Patch behavior: validate before MRT_INIT and pselect; close/reset on range and MRT_INIT failure; stop VIF/event-loop startup after initialization failure; make shutdown safe for unowned/negative fd; propagate config/init/fork/run failure to process status.

## Exact-head CI evidence before this commit

For product SHA `182b9c5fa8fa34d4ad07b56fc0228866bfd57cb1`:
- UDPXY #46246178094: PASS, including context lifecycle and nonblocking pipe regressions.
- AI docs #46246178086: PASS.
- MiniUPnP #46246178038: PASS.
- NVRAM audit #46246178046: IN_PROGRESS.
- Process inventory #46246178034: IN_PROGRESS.
- XY-C1 #46246178029: IN_PROGRESS; Build XY-C1 had not started at its last job snapshot; TRX and artifact upload pending.

For docs/checker SHA `54071d7b15dbc3dc6b61d3d0255b433625096e53`:
- UDPXY #46245732051, MiniUPnP #46245732046 and AI docs #46245732018: PASS.
- No XY-C1 run was expected for that docs-only commit.

The IGMPproxy path change should trigger XY-C1; Build, TRX and artifact upload are separate gates and must be checked against the new exact main SHA.

## Verification boundary

- L1: upstream 0.3 raw socket owner, pselect fd_set caller, and package overlay/patch sequence inspected.
- L2: exact-head patch application, GNU89 ASan/UBSan boundary test and source contract pending.
- L3: exact-head XY-C1 Build, TRX verification and artifact upload pending.
- L4: NOT VERIFIED; no physical multicast/IPTV router test is claimed.

## Mandatory handoff checkpoint

Every session MUST inspect live `main` and compare it with this checkpoint before ending or handing off. Verify product-source baseline, active task, exact-head Actions, validation boundary, blockers and exact first action. A relevant exact-head Action changing from PENDING to PASS/FAIL is checkpoint information and must be reflected when it changes the active gate or next action. The checkpoint is mandatory; a document edit is conditional. If all checkpoint facts and the first action are already accurate, explicitly conclude this check with no file change and no commit; do not create a no-op commit.

# Cross-session execution mandate

Maintain cross-conversation continuity for this same authorized development task.

Continue the same authorized development task across GPT conversations without asking the user what to do next. For each logical source fix, inspect callers/error paths, add regression coverage, run tests, then publish one atomic main commit. Create all blobs, one complete Git tree and one commit before updating `main` with non-forced compare-and-swap tied to the exact fetched parent SHA. Never force-push, create a development branch or alter the frozen backup. Match Actions results to exact `head_sha`; pending checks do not block independent work. Before context exhaustion, finish the safe slice and leave this handoff accurate. Never claim unrun tests, firmware artifacts or hardware checks.

## Exact first action for the next GPT
1. Inspect the exact-current-SHA LPRng SIGCHLD/fork-failure workflow and AI handoff contract; resolve failures from the first causal log.
2. Recheck XY-C1 run #46247013425 and any new run for the live SHA; verify Build, TRX and artifact upload independently.
3. Continue other independent userland stability work while builds are pending; do not repeat already completed slices absent new failure evidence.


1. Fetch live `main`; inspect exact-head IGMPproxy patch-application, GNU89 sanitizer/source-contract and AI docs checks. Confirm patch applies to the checksum-pinned upstream 0.3.
2. Inspect that same SHA's XY-C1 Build XY-C1, Verify TRX output and artifact-upload steps independently. Diagnose failures from the first causal job log; do not transfer ancestor SHA results.
3. Once IGMPproxy is green, continue broad userland stability work without repeating completed UDPXY, LPRng, p910nd, Networkmap or MiniUPnP tasks absent fresh failure evidence.

