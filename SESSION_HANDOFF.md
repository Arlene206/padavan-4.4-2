<!-- SESSION-UPDATE-2026-12-23-R44 -->
# 2026-12-23 Session Handoff (R48; OpenVPN DEFAULT CCD fallback blocked)

## Cross-session execution mandate
- This repository is one continuous development effort across GPT conversations. Recover once, then execute; do not repeat closed audits.
- All engineering changes and commits stay on `main`; keep the frozen backup immutable. Do not create development branches or pull requests, force-push, or merge the archive.
- Each logical change is one atomic main commit: create every changed blob and one complete Git tree first, create one commit, then perform a non-forced expected-SHA compare-and-swap of `main`. Never publish per-file intermediate states.
- Before context exhaustion, finish a safe slice, record its exact commit/tests/CI, and leave one concrete next action. Do not ask the user what to do next.

## Mandatory handoff checkpoint
- Inspect the live repository state, this handoff, the roadmap and relevant exact-head Actions before ending.
- A relevant exact-head Action changing from PENDING to PASS/FAIL must be reflected when it changes the next action or validation boundary.
- The checkpoint is mandatory; a document edit is conditional. Do not create no-op commits.

## Current repository state
- Repository: `Arlene206/padavan-4.4-2`; active development branch: `main`.
- Source baseline on entry: `9ac24af49f105b30208fbeb836efb154dfd01433` (`fix(xTun): snapshot blacklist without shell memory growth`).
- Its parent is `d464bc79f4d2d02b7914d180d3eda52bb360e4dc`. The main ref was re-read immediately before this checkpoint write and matched the source baseline above.
- Frozen archive `backup/pre-plugin-overhaul-2026-11-14` remains `72f4f157a084f8184b9597ca5bf334b8080e5807`; owner-designated read-only. Never modify, delete, rename, recreate, rebase, merge or prune it.
- Legacy PR #1 is closed and unmerged. Do not resume it or create another PR.
- Implemented two VPN ACL namespace guards: PPP rejects exact username `*` (source/test commit `909c56b581cc2dda9f533d8295058b4bc0019031`); the current change rejects OpenVPN's reserved CCD name `DEFAULT`, as the direct successor of entry main `a6f655e57953a3e95a062daada36afdc46e23a82`. Refresh live main for the exact new commit SHA; no local target build or physical-router L4 test is claimed.
- The first handoff commit `9d5f13be411fb9fdfc2336a56cf0d2f51dfc5953` was rejected by its exact-head AI documentation contract because it omitted the required literal `one atomic main commit`; the validator log identified only that missing handoff phrase. This follow-up records the correction and is a new documentation-validation event.
- Before any subsequent write, the next GPT must refresh live `main` and its tree; the source baseline SHA above is not the current docs commit.

## Active task
- The PPP all-peer CHAP wildcard `*` is rejected by source/test commit `909c56b581cc2dda9f533d8295058b4bc0019031`; exact-head VPN lifecycle #51326389381 and AI handoff #51326389460 passed on that SHA. XY-C1 Firmware Validation #51326389341 also completed SUCCESS on that same SHA, including Build, TRX verification and artifact upload.
- OpenVPN's reserved CCD filename `DEFAULT` is rejected by the new dedicated policy in this main successor of `a6f655e57953a3e95a062daada36afdc46e23a82`. Its exact commit SHA will be the live main tip after this atomic push; the VPN lifecycle source-contract and host-test jobs are now wired to exercise it.
- DBDC matrix failure on exact SHA b4d6d452bfe6652262b6f9df9ab87718df5fe331: JCG-Q10Pro's firmware build stopped in Mbed TLS 2.28.8 configuration because CMake 4 removed compatibility with cmake_minimum_required versions below 3.5. The DBDC production RC compile was not reached. Added CMAKE_POLICY_VERSION_MINIMUM=3.5 to the Mbed TLS package options. The MT7615 leg of that run was still in progress at last inspection.
- The earlier handoff validator failures on `9d5f13b` and `206e2b3` were repaired; AI handoff #51326389460 passes on `909c56b581cc2dda9f533d8295058b4bc0019031`.

## Closed exact-source xTun slice
- `378994b853edcff3849180670ea6f80ef6eb3d31` guards optional DNS route lookup/addition when `XTUN_DNS` is empty; the mandatory tunnel default route remains.
- `d464bc79f4d2d02b7914d180d3eda52bb360e4dc` detects full/partial blacklist read failures before applying any ACL entries.
- `9ac24af49f105b30208fbeb836efb154dfd01433` replaces the in-memory shell snapshot with a private PID-scoped temporary file, preserving bounded memory and cleaning the file on read/cleanup paths.
- Exact `push` Actions for source SHA `9ac24af49f105b30208fbeb836efb154dfd01433`:
  - xTun lifecycle and rollback #48786906217: SUCCESS; shell syntax and startup/rollback regression steps passed.
  - Process lifecycle inventory #48786906239: SUCCESS; exact-main inventory guard and artifact publication passed. This is an inventory workflow, not a claim that it ran the full process lifecycle regression suite.
  - XY-C1 Firmware Validation #48786906196: SUCCESS; the job's host regression steps, `Build XY-C1`, `Verify TRX output` and artifact upload all passed on this exact SHA.
- Firmware CI L3 is VERIFIED for source SHA `9ac24af...`. Physical-router L4 remains NOT VERIFIED. Do not rerun or re-audit this closed xTun slice absent new evidence.

## Previously closed slices
- DDNSTO executable identity: production `60d7d13e31eedf2a1fa4c4a308bf2f72b749b340`, test descendant `10d3833abde74925734764f267f21cff34cbe71d`; lifecycle #48260177231 and Process inventory #48260177245 passed on the test descendant; XY-C1 #48259889154 passed Build/TRX/artifact on the production SHA. L3 applies only to that production SHA; router L4 not verified.
- IPTV bridge readiness: production `1a9f74aec0aadae4cc0e21a6fa53d44b99f79515`; Process #48780261130 and AI handoff #48780442104 passed; XY-C1 #48778365064 passed Build/TRX/artifact on that production SHA. L3 applies only to that SHA; router L4 not verified.
- Do not repeat the closed IPTV, DDNSTO, xTun or previously completed wireless reviews absent new evidence.

## Bounded review completed in this session
- Traced `rc.c:init_router()` startup status aggregation: required early gates remain fatal; optional module/service and later boot-step results are accumulated with `rc_first_service_start_status()`; firewall/WAN gates block unsafe WAN startup. No new reproducible caller-backed defect was established in this bounded path.
- Checked the networkmap start/stop/restart call path in `services.c`: tri-state process inventory, bounded detached-child readiness probes, identity-bound refresh, and the networkmap lifecycle lock are present. No reproducible defect was established; do not repeat this review.
- Checked the DNSMasq consumers encountered in `net_wan.c` resolver refresh and `net_lan.c` LAN restart: both use `dnsmasq_process_status()` and distinguish UNKNOWN from ABSENT before destructive/reload follow-up.
- `services_ex.c:is_dns_dhcpd_run()` remains a legacy Boolean adapter over `pids("dnsmasq")`. Its underlying `pids_presence_legacy_boolean()` returns false only for confirmed ABSENT and true for UNKNOWN, so procfs/allocation failures cannot masquerade as a stopped daemon. No fail-open defect was established; no API change was made. GitHub code search is incomplete and is not used to claim that the helper has no callers.
- Traced Inadyn/DDNS start, rollback, regular update and manual-update flows in `services_ex.c` with `inadyn_daemon_policy.h` and its regression tests. UNKNOWN inventory aborts, signals are sent only to validated captured identities, config publication is snapshotted and rollback preserves the first error. No reproducible defect was established in this bounded path.
- Reviewed WDS/APCLI cleanup, APCLI WAN transition reconciliation and DBDC peer restore branches in net_wifi.c, plus wireless_restart_policy.h, its tests and the wireless CI workflows. No runtime defect was established in the bounded source review; added a separate DBDC production compile matrix because the earlier workflows did not compile those gated paths.
- VPN server follow-up found two concrete special-name collisions:
  - A literal `*` in `vpns_user_xN` was accepted by the uniqueness validator, but PPPD 2.4.7 treats the exact CHAP client field `*` as a wildcard for every peer. Rejected and regression-tested in `909c56b...`.
  - A literal `DEFAULT` could be used as an OpenVPN CCD filename. OpenVPN 2.5.10 loads that reserved file for authenticated clients without a matching per-client CCD. The new `openvpn_ccd_name_policy.h` rejects it before route parsing/publication; its host regression is wired into VPN server stability CI.

## DBDC production compile coverage added
- Board configuration inspection confirmed `JCG-836PRO/board.mk` selects `BOARD_MT7615_DBDC` and `JCG-Q10Pro/board.mk` selects `BOARD_MT7915_DBDC`; both have matching firmware templates and board headers.
- The existing full firmware build path only built `XY-C1`, whose board configuration does not enable either DBDC define. Existing wireless restart CI compiles host-side policy tests and checks source structure, but does not compile the DBDC-gated production `net_wifi.c` translation unit.
- Added `.github/workflows/wireless-dbdc-build.yml`: a push/PR/manual matrix performs full cross-firmware builds for one representative target per chipset family (`JCG-836PRO`, `JCG-Q10Pro`) using the repository's `mipsel-linux-musl` toolchain, validates that each selected board config actually contains its expected define, checks the produced RC binary/TRX, and publishes the TRX artifacts.
- This is a CI coverage improvement, not a firmware-source fix. No DBDC target build has been claimed until the new exact-SHA Actions jobs complete.
- The final R44 handoff validator run #51323765104 passed on `62f98ceb6ab3266be1849f7c995abd8608bffa2f`; this resolved both earlier documentation-contract failures.



## DBDC cross-build failure and build-system repair
- DBDC run #51324741958 on source SHA `b4d6d452bfe6652262b6f9df9ab87718df5fe331`: JCG-Q10Pro failed in the Mbed TLS 2.28.8 configure step. CMake 4 removed compatibility with projects whose `cmake_minimum_required()` is below 3.5; its diagnostic explicitly recommended `-DCMAKE_POLICY_VERSION_MINIMUM=3.5`. This happened before `net_wifi.c` DBDC compile.
- The same run's JCG-836PRO/MT7615 leg was still in progress at last poll. A second matrix run #51326389363 on source SHA `909c56b581cc2dda9f533d8295058b4bc0019031` started because the DBDC workflow's previous broad `trunk/user/rc/src/*.h` path filter matched the unrelated VPN policy header change.
- The current repair adds `-DCMAKE_POLICY_VERSION_MINIMUM=3.5` to `trunk/libs/mbedtls/Makefile` and narrows the DBDC push/PR path filters to the actual `net_wifi.c` local-header dependencies plus explicit board/build inputs. The preflight checks the Mbed TLS compatibility setting.
- Before this repair: VPN lifecycle #51326389381 and AI handoff #51326389460 passed on `909c56b...`; XY-C1 #51326389341 was in progress at last poll.


## Exact first action for the next GPT
1. Check the exact-head VPN server lifecycle Action for the `DEFAULT` CCD policy and regression on the new main SHA. The step `Compile and run OpenVPN server lease identity regression` must pass, and the source-contract checker must verify the ACL reader calls the reserved-name policy before publishing CCD entries. On failure, retrieve the job log and fix the actual issue.
2. Continue polling DBDC run #51327065160 on source SHA `a6f655e57953a3e95a062daada36afdc46e23a82`: JCG-836PRO/BOARD_MT7615_DBDC and JCG-Q10Pro/BOARD_MT7915_DBDC have passed board preflight and are still in `Cross-build firmware` at the last poll. Require RC binary/TRX verification and artifact upload for each exact target. A workflow build artifact is not a physical-router test.
3. Verify the PPP wildcard source commit `909c56b581cc2dda9f533d8295058b4bc0019031` firmware boundary: VPN lifecycle #51326389381, AI handoff #51326389460, and XY-C1 Firmware Validation #51326389341 have completed SUCCESS on that exact SHA. Then continue the next distinct P1 caller-backed item; do not repeat bounded PID1, networkmap, DNSMasq, Inadyn, WDS/APCLI or WAN-stop reviews absent new evidence. Before every write, refresh live `main` and use one complete tree + one atomic main commit + non-forced expected-SHA update.

## Verification boundary
- Firmware-source history: xTun baseline `9ac24af49f105b30208fbeb836efb154dfd01433`; PPP wildcard ACL fix `909c56b581cc2dda9f533d8295058b4bc0019031`; DBDC CMake repair `a6f655e57953a3e95a062daada36afdc46e23a82`; OpenVPN CCD DEFAULT guard is the new direct successor to a6f655e. Read live main for its exact SHA.
- Exact-head xTun lifecycle #48786906217, Process inventory #48786906239 and XY-C1 #48786906196 all completed SUCCESS on `main` with event `push` and that same head SHA.
- XY-C1 Build, TRX verification and artifact-upload steps were SUCCESS; firmware L3 verified for this SHA. Physical-router L4 NOT VERIFIED.
- No local checkout, independent local compile, MIPS/uClibc cross-compile or physical-router test was performed in this session. The OpenVPN CCD test is pending on the new main SHA and must be checked in Actions; the CMake repair still requires both representative DBDC production builds to pass. Physical-router L4 remains unverified.

## Project records
- `REFACTOR_ROADMAP.md` remains the dashboard and priority queue; preserve its module matrix and hard size limit.
- `dev_log.md` is newest-first. Follow its complete dated-entry and archive-index rules when appending a genuine engineering milestone.
