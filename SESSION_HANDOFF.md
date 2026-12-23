<!-- SESSION-UPDATE-2026-12-23-R58 -->
# 2026-12-23 Session Handoff (R58; nftables cache partial-publication cleanup)

# Cross-session execution mandate
- Continue the same repository engineering effort across GPT conversations; recover once, then execute the next concrete task without repeating completed audits.
- Every multi-file logical change must land as one atomic main commit: create all blobs, one complete tree and one commit, then update main with the expected parent SHA and force disabled. Never create partial per-file commits or force-push.
- Keep implementation, regression tests and exact-head Actions ahead of repeated analysis or status narration. A pending Action does not block independent work.
- Before context exhaustion, complete and publish a safe independently testable slice, inspect the exact commit/CI state, and leave the next GPT a precise first action and honest validation boundary.

## Mandatory handoff checkpoint
- Every session MUST inspect the live repository state before ending: verify current main, active source baseline, relevant exact-head Actions, validation gaps, blockers and the next concrete action.
- The checkpoint is mandatory; a document edit is conditional. Update this handoff only when resumable facts materially change; do not create a no-op commit merely to record that the checkpoint occurred.
- A relevant exact-head Action changing from PENDING to PASS/FAIL is checkpoint information when it changes the validation boundary or next action. Record the run ID, exact head SHA and concise evidence; do not repeatedly poll unchanged jobs or block independent work.

## Continuous execution rules
- One continuous development effort: recover live state once, then resume; do not repeat closed audits.
- Main-only development. Frozen backup remains immutable. No dev branches, PRs, force-pushes, archive merges or partial per-file commits.
- Each logical change: create all blobs, one complete tree, one commit, then update main with `force:false` and the expected current head SHA.
- PENDING Actions do not block independent work. Never claim future/background work or overstate exact-head validation.

## Current repository state
- Repository: `Arlene206/padavan-4.4-2`.
- Parent at this checkpoint: `fda2d99bfa9f831e36baf13f0bdc9af1de4775ba`; nft cache source, source checker, workflow wiring, development log and handoff in THIS COMMIT form one atomic change.
- Frozen `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`; never modify.
- Legacy PR #1 remains closed/unmerged. Main-only development; no branch or PR was created.
- No local repository checkout or full firmware build was performed. One scratch GNU89 cache-policy test was compiled/run under ASan/UBSan. No physical-router test was performed.

## Active task and completed validation

### MiniUPnP nftables cache partial-publication — source fix committed in THIS COMMIT
- `reflesh_nft_cache()` already kept `rule_list_validate` invalid when either peer or redirect cache allocation failed. However, the other independently built global array could remain non-NULL, and the corresponding index getter only checked its own pointer. That allowed a consumer to read a partial snapshot while the combined refresh was rejected.
- The incomplete-refresh branch now frees and NULLs both `peer_cache` and `redirect_cache` before returning. This makes the existing "publish only after both views succeed" policy fail closed and lets the next consumer retry a complete refresh.
- `check_miniupnpd_nft_cache.py` now verifies both arrays are freed and unpublished inside the not-ready branch. The focused nft workflow now compiles/runs the existing GNU89 cache sentinel/status regression with ASan/UBSan and invokes this source checker; both push and pull_request filters include the test/checker/policy paths.
- Local scratch GNU89 `-Wall -Wextra -Werror` ASan/UBSan cache-policy regression: PASS. No full production compile or firmware build yet. Exact-head Actions for THIS COMMIT must be checked live.

### MiniUPnP nftables UPnP range snapshot — source fix in parent `cebd1f4058fa5b92d0d438fcc175635d54f72ca8`
- Range enumeration now validates the count pointer and calls `reflesh_nft_cache(NFPROTO_IPV4)` before traversing `head`; rule writes invalidate the cached snapshot. Its existing regular-chain DNAT/protocol/range filtering is preserved.
- `scripts/check_miniupnpd_nft_outputs.py` checks the output-pointer guard and refresh ordering. Parent exact-head Actions #51347377616 (MiniUPnP nft callback) and #51347377600 (XY-C1 firmware) were QUEUED when last inspected; re-fetch their state against their own head SHA rather than assuming a result.

### MiniUPnP callback source checker — false failure corrected and verified
- Parent workflow #51346593468 on `7975e2d1f365e96eaa2ee1e6a22e0fb133e1027d` failed only because the checker compared the expression-loop error branch with an earlier unrelated `goto cleanup`.
- Commit `a181a40cf1dbde55f01e3da5c89c29c35f4c472f` scopes the assertion to the expression-loop branch and verifies the live iterator is destroyed by shared cleanup. Exact callback workflow #51347007790 on `a181a40...` completed SUCCESS, along with the other triggered checks. Production callback source did not need a runtime fix.

### PID 1 retry-alarm failure fallback — L3 VERIFIED
- Source commit `789091c97af1b6feeb799ccc0273ba810a849e88` preserves the earliest deferred mdev/hotplug retry deadline when `getitimer()`/`setitimer()` fails, then uses bounded interruptible idle waits and the normal `alarm_pending` path.
- Exact PID1 regression #51338933633 passed GNU89 `-Werror` ASan/UBSan compilation/execution and the source-order/fallback checker. Exact XY-C1 firmware run #51338933670 on that same SHA completed SUCCESS; job #158604922529 shows Build XY-C1, TRX verification and artifact upload all SUCCESS. L3 applies to source `789091c...`; no physical-router L4 claim.

### DBDC dependency mirror repair — L3 VERIFIED for two tested boards
- Product source `9d1ebd691300d2998371d7169b1b6c2e38af3439` uses Debian's `udns_0.6.orig.tar.gz` mirrors, preserving SHA-256 `696a2d0d518da985d975a65e11d166f3f57cdbd1d42376a0b85307f49601c6e8`.
- Exact DBDC run #51337091842 passed for JCG-Q10Pro / MT7915 job #158598651132 and JCG-836PRO / MT7615 job #158598651908, including preflight, cross-build, RC/TRX verification and artifact upload. L3 applies only to those two variants and the exact source SHA.

### USB modeswitch CI trigger contract — L2 HOST/ACTIONS VERIFIED
- Commit `cdf4d8dea1f0f860f840c762ca2460b49638a563` added the message-allocation policy header to the source checker's required workflow path set.
- Exact USB modeswitch workflow #51339826747 passed production syntax, GNU89 ASan/UBSan argument-boundary regression, udev wrapper syntax and source/trigger contract. HTTPD security #51339826663 also passed.

## Exact first action for the next GPT
1. Fetch live `main`, then inspect the exact-head MiniUPnP nft callback run for THIS COMMIT. Require the cache sentinel/status GNU89 test, the cache cleanup checker, existing callback tests and API source checks to pass.
2. Inspect the exact-head XY-C1 firmware run. Require Build, TRX verification and artifact upload to pass before claiming L3 for this MiniUPnP cache change. If PENDING, continue another independent task; if FAIL, inspect its exact job log.
3. Next source review: inspect `reflesh_nft_cache()` error paths around netlink dump/callback completion and the publication/validity contract after refresh. Only change a path where the code and consumer behavior demonstrate a defect; retain tests for exact failure transitions.
4. Preserve the verified PID1 and DBDC L3 evidence. Do not repeat completed callback, range-refresh or closed subsystem audits without new evidence.

## Verification boundary

### Do-not-repeat list
- No physical-router L4 validation was performed; hardware runtime remains NOT VERIFIED.
- Current MiniUPnP cache/range changes have no full firmware-build evidence until their exact-head XY-C1 Build/TRX/artifact run passes. PID1 L3 applies only to `789091c...`; DBDC L3 applies only to the two listed board artifacts.
- Do not repeat closed bounded reviews absent new evidence: PID1 child lifecycle, networkmap, DNSMasq presence/consumers, Inadyn/DDNS, WDS/APCLI, WAN-stop, VPN reserved names, xTun, IPTV, DDNSTO and Ralink IAPP.
- Exact-head CI must be re-queried live; older PASS results do not establish the current source SHA. Historical sections below retain prior evidence.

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

## Aria2 BusyBox applet mismatch
- Production file `trunk/user/aria2/aria.sh` previously captured NUL-delimited argv via `od -A n -v -t x1`. The shipped BusyBox config disables OD and enables HEXDUMP, so a live managed process returned UNKNOWN rather than a validated identity on target firmware.
- This session changes only the cmdline byte dumper to `hexdump -v -e '1/1 "%02x"'`; the parser and fail-closed status mapping are otherwise unchanged.
- `trunk/user/aria2/tests/aria2_process_identity.sh` now injects a hexdump test double which validates `-v -e '1/1 "%02x"'` and confirms it receives procfs cmdline paths. Host od is confined to the test double. `scripts/check_aria2_process_identity.py` asserts CONFIG_HEXDUMP=y, CONFIG_OD disabled, source uses hexdump and workflow filters include the board config.
- Exact-head Aria2 Actions are pending until the new push completes. Host regression is not a target firmware runtime test.

## DBDC production compile coverage added
- Board configuration inspection confirmed `JCG-836PRO/board.mk` selects `BOARD_MT7615_DBDC` and `JCG-Q10Pro/board.mk` selects `BOARD_MT7915_DBDC`; both have matching firmware templates and board headers.
- The existing full firmware build path only built `XY-C1`, whose board configuration does not enable either DBDC define. Existing wireless restart CI compiles host-side policy tests and checks source structure, but does not compile the DBDC-gated production `net_wifi.c` translation unit.
- Added `.github/workflows/wireless-dbdc-build.yml`: a push/PR/manual matrix performs full cross-firmware builds for one representative target per chipset family (`JCG-836PRO`, `JCG-Q10Pro`) using the repository's `mipsel-linux-musl` toolchain, validates that each selected board config actually contains its expected define, checks the produced RC binary/TRX, and publishes the TRX artifacts.
- This is a CI coverage improvement, not a firmware-source fix. No DBDC target build has been claimed until the new exact-SHA Actions jobs complete.
- The final R44 handoff validator run #51323765104 passed on `62f98ceb6ab3266be1849f7c995abd8608bffa2f`; this resolved both earlier documentation-contract failures.



## DBDC storage-disabled RC link fix
- DBDC JCG-Q10Pro build #51329004986 failed at RC link with `undefined reference to stop_ftpsamba`. Its product had no `USE_STORAGE`, so `services_stor.o` was not part of the link, but the CLI dispatch still referenced the storage-only function.
- This commit wraps that one `rc.c` dispatch in `#if defined (USE_STORAGE)` and extends the DBDC source checker to protect the preprocessor boundary. Exact new DBDC build required to verify RC link and downstream TRX/artifact steps.

## DBDC cross-build failure and build-system repair
- The first failure was toolchain compatibility: DBDC run #51324741958 on `b4d6d452bfe6652262b6f9df9ab87718df5fe331` stopped in Mbed TLS 2.28.8 configuration because CMake 4 removed compatibility below 3.5. Added `-DCMAKE_POLICY_VERSION_MINIMUM=3.5` in `trunk/libs/mbedtls/Makefile` in commit `a6f655e57953a3e95a062daada36afdc46e23a82`.
- Exact run #51327065160 on `a6f655e...` confirmed that repair, then both DBDC targets exposed the optional SmartDNS callback compile defect fixed in `207b19931c5e05a9045b03b02cb4a1e091626681`.
- Latest exact-source run #51329004986 on `207b199...`: both matrix legs passed the optional callback source check and remained in cross-build. At the last poll neither had reached RC/TRX verification or artifact upload. Continue to check both jobs and their logs until terminal.
- XY-C1 run #51329004730 on `207b199...` subsequently completed Build, TRX verification and artifact publication successfully.
- None of these checks proves physical hardware behavior. No local MIPS/uClibc build or physical-router L4 test is claimed.

## Exact first action for the next GPT
1. Poll the new exact-main Aria2 executable-identity workflow after checker-scope correction. Require shell syntax, `check_aria2_process_identity.py` and the complete Aria2 lifecycle/PID-reuse regression to pass. If it fails, inspect the failing step/log and repair the implementation or assertion; do not treat the host hexdump double as a target BusyBox runtime test.
2. Check the new exact-main DBDC run triggered by the `rc.c`/checker change. Require JCG-Q10Pro to link RC successfully past the former `stop_ftpsamba` error, and check JCG-836PRO's terminal result; investigate the legacy Automake diagnostic only if it is a terminal failure.
3. XY-C1 #51329004730 on `207b199...` is already Build/TRX/artifact PASS. Exact new-source run #51331320191 on `0ea3e091...` is in progress at Build XY-C1; require its same-SHA Build/TRX/artifact to pass before claiming firmware L3 for the Aria2 change. Physical-router L4 remains NOT VERIFIED.
4. Continue with a distinct caller-backed P1 defect after these checks. Do not repeat the bounded PID1, networkmap, DNSMasq, Inadyn, WDS/APCLI, WAN-stop, VPN reserved-name, xTun, IPTV, DDNSTO or IAPP reviews without new evidence. Before each write, refresh main/tree and target blobs, then use one complete Git tree, one atomic commit and a non-forced expected-SHA update.

## Verification boundary
- Current Aria2 source change replaces unavailable `od` with firmware-configured `hexdump` in the cmdline identity path. The host regression now checks exact option/format argv through a test double and the source checker verifies target BusyBox configuration. Exact-head Actions have not yet run; target runtime remains NOT VERIFIED.
- Product commit `207b19931c5e05a9045b03b02cb4a1e091626681`: XY-C1 #51329004730 PASS includes Build XY-C1, TRX verification and artifact upload. Process lifecycle #51329004756 and NVRAM #51329005061 PASS; AI handoff #51329004746 and workflow-size guard #51329005225 PASS.
- DBDC run #51329004986 on `207b199...`: both JCG-Q10Pro/MT7915 and JCG-836PRO/MT7615 passed the optional callback source guard, but both cross-build steps were still IN_PROGRESS; TRX verification and artifact upload were PENDING. DBDC L3 is NOT VERIFIED.
- Ralink IAPP L3 is VERIFIED only for product SHA `46500bf82774dc6c9fe1c9bcbe30f3f0727995a0`; its lifecycle, signal safety, process, AI and XY-C1 Build/TRX/artifact checks passed.
- OpenVPN reserved CCD product source `fdd154d86d7a8c7ab720e89d7f6e405c3b7a9be8` passed VPN server lifecycle, OpenVPN client staging, process inventory and AI handoff; XY-C1 and NVRAM were pending at the last observation.
- PPP wildcard product source `909c56b581cc2dda9f533d8295058b4bc0019031` passed VPN lifecycle, AI handoff and XY-C1 Build/TRX/artifact. Firmware L3 applies to that SHA only.
- No local checkout, independent local compile, MIPS/uClibc cross-compile or physical-router test was performed in this session. Firmware L3 for the new Aria2 code is NOT VERIFIED until exact-source production Build/TRX/artifact passes. Physical-router L4 remains NOT VERIFIED.

## Project records
- `REFACTOR_ROADMAP.md` remains the dashboard and priority queue; preserve its module matrix and hard size limit.
- `dev_log.md` is newest-first. Follow its complete dated-entry and archive-index rules when appending a genuine engineering milestone.
