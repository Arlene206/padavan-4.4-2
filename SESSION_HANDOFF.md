<!-- SESSION-UPDATE-2026-12-23-R50 -->
# 2026-12-23 Session Handoff (R50; IAPP XY-C1 firmware boundary confirmed)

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
- Current exact main source commit: `207b19931c5e05a9045b03b02cb4a1e091626681` (`fix(rc): guard optional SmartDNS rollback callback`), direct child of OpenVPN CCD guard commit `fdd154d86d7a8c7ab720e89d7f6e405c3b7a9be8`.
- Frozen archive `backup/pre-plugin-overhaul-2026-11-14` remains `72f4f157a084f8184b9597ca5bf334b8080e5807`; owner-designated read-only. Never modify, delete, rename, recreate, rebase, merge or prune it.
- Legacy PR #1 is closed and unmerged. Do not resume it or create another PR.
- VPN ACL namespace guards: PPP rejects exact wildcard username `*` in `909c56b581cc2dda9f533d8295058b4bc0019031`; OpenVPN rejects reserved CCD fallback filename `DEFAULT` in `fdd154d86d7a8c7ab720e89d7f6e405c3b7a9be8`.
- Current main source commit `207b199...` guards the firmware-update rollback callback assignment for optional SmartDNS with `#if defined(APP_SMARTDNS)`. Both representative DBDC products disable SmartDNS; previously the unconditional callback reference prevented RC compilation. Added a source-contract checker for all nine optional restore callbacks and wired it into the DBDC workflow.
- Do not create development branches or PRs, force-push, or merge the archive. Every logical change must be one atomic tree/commit followed by a non-forced expected-SHA update.
- Before the next write, refresh live `main`, the current tree and each target blob SHA; the exact source commit above may have a docs-only descendant by then.

## Active task
- DBDC production cross-build coverage is the primary active validation. The CMake 4 compatibility option in `a6f655e57953a3e95a062daada36afdc46e23a82` worked: run #51327065160 on that SHA got through Mbed TLS configure and reached RC compilation. Both JCG-Q10Pro/MT7915 and JCG-836PRO/MT7615 then failed at `rc.c:3242:41` because `start_smartdns` was referenced when `APP_SMARTDNS` was disabled.
- Fixed this compile defect in source commit `207b19931c5e05a9045b03b02cb4a1e091626681`: only assign `start_smartdns` within `#if defined(APP_SMARTDNS)`; the process identity and absent-slot behavior remain unchanged when the optional app is not built. Added `scripts/check_firmware_update_optional_service_guards.py` to check TTYD, Shadowsocks tunnel, SmartDNS, ZeroTier, DNS Forwarder, iperf3, vlmcsd, MentoHUST and SCUT callback gating.
- Exact-main DBDC run #51329004986 on `207b199...`: JCG-836PRO passed board preflight and the new optional-callback checker, then entered `Cross-build firmware`; JCG-Q10Pro was still installing dependencies. Neither target had reached TRX verification or artifact upload at the last poll.
- Exact-main XY-C1 Firmware Validation #51329004730 on `207b199...` was still in progress. Numerous host regressions passed; its production `Build XY-C1`, TRX verification and artifact upload remained pending.
- Exact-main AI handoff #51329004746, Process inventory #51329005012 and workflow-size guard #51329005225 passed on `207b199...`. NVRAM transaction boundary #51329005061 remained in progress after all three named compile/policy test steps passed.
- OpenVPN reserved CCD name guard is source commit `fdd154d86d7a8c7ab720e89d7f6e405c3b7a9be8`; on that exact SHA, VPN server lifecycle #51328423102, OpenVPN client credential staging #51328423359, Process inventory #51328423377 and AI handoff #51328423130 passed. XY-C1 #51328423251 and NVRAM #51328423009 were still running at last observation.
- PPP wildcard source commit `909c56b581cc2dda9f533d8295058b4bc0019031` has exact-source VPN lifecycle, AI handoff and XY-C1 Build/TRX/artifact PASS; firmware CI L3 applies to that SHA only.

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
- Ralink IAPP: product source `46500bf82774dc6c9fe1c9bcbe30f3f0727995a0`; lifecycle #47651174791, signal-safety #47651174833, Process #47651174767, AI #47651174775 and XY-C1 #47651174784 all PASS. XY-C1 Build/TRX/artifact passed on that exact SHA; current main retains identical IAPP source/checker/workflow blobs. Firmware L3 is VERIFIED for this slice; physical roaming/L4 NOT VERIFIED.
- Do not repeat the closed IPTV, DDNSTO, xTun, Ralink IAPP or previously completed wireless reviews absent new evidence.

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
- The first failure was toolchain compatibility: DBDC run #51324741958 on `b4d6d452bfe6652262b6f9df9ab87718df5fe331` stopped in Mbed TLS 2.28.8 configuration because CMake 4 removed compatibility below 3.5. Added `-DCMAKE_POLICY_VERSION_MINIMUM=3.5` in `trunk/libs/mbedtls/Makefile` in commit `a6f655e57953a3e95a062daada36afdc46e23a82`.
- Exact run #51327065160 on `a6f655e...` confirmed the CMake repair: both matrix jobs configured Mbed TLS and progressed into firmware RC compilation. Both then failed with the same feature-guard compile error, `start_smartdns` undeclared at `rc.c:3242`, because JCG-836PRO and JCG-Q10Pro compile without `APP_SMARTDNS`. TRX verification and artifact upload were skipped.
- The product-source defect is corrected in `207b19931c5e05a9045b03b02cb4a1e091626681`: guard the SmartDNS restore callback assignment while retaining its process-name slot. The same commit adds a Python source-contract test for all nine optional restore callback guards and adds `rc.c` plus the checker to both DBDC push/PR path filters.
- New exact-main run #51329004986 is now exercising the fix. At last poll the JCG-836PRO guard step passed and its cross-build was running; JCG-Q10Pro dependency setup was still running. Require both targets to pass cross-build, RC binary/TRX verification and artifact upload on one exact source SHA before DBDC firmware L3 can be marked VERIFIED.
- Previous CMake/DBDC checks do not prove hardware behavior. No local MIPS/uClibc build or physical-router L4 test is claimed.

## Exact first action for the next GPT
1. Refresh main/tree and poll DBDC run #51329004986 on source SHA `207b19931c5e05a9045b03b02cb4a1e091626681`. Confirm JCG-836PRO and JCG-Q10Pro both pass the optional-callback source guard, cross-build, RC binary/TRX verification and artifact upload. On failure, inspect the exact failed job log and fix the actual source/build defect; do not call it a hardware test.
2. Check XY-C1 run #51329004730 on that same source SHA. Only mark firmware L3 if Build XY-C1, TRX verification and artifact upload all pass on the exact product-source SHA.
3. Recheck still-running NVRAM #51329005061 and relevant exact-source regressions only where their status changes the validation boundary. Continue with a distinct caller-backed P1 item in `REFACTOR_ROADMAP.md`; do not repeat the already bounded PID1, networkmap, DNSMasq, Inadyn, WDS/APCLI, WAN-stop or VPN reserved-name reviews without new evidence. Before each write, refresh main and target files, then use one complete Git tree, one atomic commit and a non-forced expected-SHA update.

## Verification boundary
- Current product-source commit: `207b19931c5e05a9045b03b02cb4a1e091626681`; its source fix and DBDC source guard were checked structurally against exact `rc.c` SHA `fd13fd491717e33d9945983a089db011b91cff15`. The Actions check confirmed all nine optional restore callback assignments are uniquely present and guarded by their matching app macro. This is a source check, not a local compile.
- On `207b199...`, exact-head AI handoff #51329004746, Process inventory #51329005012 and workflow-size guard #51329005225 passed. DBDC #51329004986 was still building: JCG-836PRO callback guard PASS / firmware cross-build IN_PROGRESS, JCG-Q10Pro dependency setup IN_PROGRESS. XY-C1 #51329004730 was IN_PROGRESS before firmware Build/TRX/artifact steps. NVRAM audit #51329005061 had passed its three named compile/policy regression steps but had not completed.
- On OpenVPN product commit `fdd154d86d7a8c7ab720e89d7f6e405c3b7a9be8`, VPN server lifecycle #51328423102, OpenVPN client credential staging #51328423359, Process inventory #51328423377 and AI handoff #51328423130 passed; XY-C1 #51328423251 and NVRAM #51328423009 were pending/in progress at last observation.
- On PPP wildcard product commit `909c56b581cc2dda9f533d8295058b4bc0019031`, VPN lifecycle, AI handoff and XY-C1 Build/TRX/artifact all passed. Firmware CI L3 verified for that SHA only.
- The earlier xTun product SHA `9ac24af49f105b30208fbeb836efb154dfd01433` has exact-source xTun lifecycle, Process inventory and XY-C1 Build/TRX/artifact PASS; L3 applies to that SHA only.
- No local checkout, independent local compile, MIPS/uClibc cross-compile or physical-router test was performed in this session. Firmware L3 for `207b199...` is NOT VERIFIED until same-SHA production Build/TRX/artifact passes. Physical-router L4 remains NOT VERIFIED.

## Project records
- `REFACTOR_ROADMAP.md` remains the dashboard and priority queue; preserve its module matrix and hard size limit.
- `dev_log.md` is newest-first. Follow its complete dated-entry and archive-index rules when appending a genuine engineering milestone.
