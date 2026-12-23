<!-- SESSION-UPDATE-2026-12-23-R59 -->
# 2026-12-23 Session Handoff (R59; interrupted nftables dump retry)

# Cross-session execution mandate
- Continue the same repository engineering effort across GPT conversations; recover once, then execute the next concrete task without repeating completed audits.
- Every multi-file logical change must land as one atomic main commit: create all blobs, one complete tree and one commit, then update main with the expected parent SHA and force disabled. Never create partial per-file commits or force-push.
- Keep implementation, regression tests and exact-head Actions ahead of repeated analysis or status narration. A pending Action does not block independent work.
- Before context exhaustion, complete a safe independently testable slice, inspect the exact commit/CI state, and leave the next GPT a precise first action and honest validation boundary.

## Mandatory handoff checkpoint
- Every session MUST inspect live repository state before ending: verify main, active source baseline, relevant exact-head Actions, validation gaps, blockers and the next concrete action.
- The checkpoint is mandatory; handoff edits are conditional. Do not create no-op commits merely to record a checkpoint.
- A relevant exact-head Action changing from PENDING to PASS/FAIL is checkpoint information when it changes validation boundaries or the next action. Record its run ID, exact head SHA and concise evidence.

## Continuous execution rules
- Main-only development. Frozen backup remains immutable. No dev branches, PRs, force-pushes, archive merges or partial per-file commits.
- Each logical change: create all blobs, one complete tree, one commit, then update main with `force:false` and the expected current SHA.
- PENDING Actions do not block independent tasks. Never claim background work or overstate exact-SHA validation.

## Current repository state
- Repository: `Arlene206/padavan-4.4-2`.
- Parent at this checkpoint: `41ef9075a2ec5d638f305c3db3bc7ab762d0056a`; interrupted-dump handling, policy tests, checker, dev log and handoff in THIS COMMIT form one atomic change.
- Frozen `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`; never modify.
- No dev branch or PR was created. No full local firmware build or physical-router test was performed.

## Active task and completed validation

### MiniUPnP nftables interrupted dump handling — source fix in THIS COMMIT
- libmnl documents that `mnl_cb_run()` returns `-1` with `errno=EINTR` when the kernel marks a netlink dump interrupted, and that callers should request a fresh dump. Before this fix, `reflesh_nft_cache()` exited miniupnpd on every negative callback/receive result instead of retrying.
- Refresh now retries EINTR up to three times, closes/reopens the netlink socket for a clean receive stream, frees the partially parsed rule list and resets rule counts before the next dump. Non-EINTR failures remain fatal.
- The refresh now requires the callback runner to report `MNL_CB_STOP` for completion. A zero-byte receive without an `NLMSG_DONE` completion can no longer be mistaken for a successful empty dump.
- Both cache pointer arrays are unpublished before the old rule nodes are freed. A GNU89 cache-policy regression now tests the bounded EINTR retry decision; the existing source checker validates refresh cleanup, socket replacement, completion and publication invariants.
- The MiniUPnP nft callback workflow had passed all existing steps on parent `9c1e055f295a1c1d929cbb58150ce08de78a6708` (run #51347774623, job #158635195359), including cache policy test and cache cleanup checker. The exact-head XY-C1 firmware run #51347774701 / job #158635195934 remained in progress at Build XY-C1; TRX verification and artifact upload were pending. Those results are for the parent, not this new commit.

### MiniUPnP nftables cache partial-publication fix — parent `9c1e055f295a1c1d929cbb58150ce08de78a6708`
- If one of peer/redirect cache allocations failed, the other successfully allocated pointer array remained globally visible even though the combined refresh was rejected. Each getter only checks its own array. Parent commit frees and NULLs both views in the incomplete-refresh branch.
- Exact parent MiniUPnP nft callback run #51347774623 passed every step, including GNU89 ASan/UBSan cache policy test, API output checker, callback ownership checker and cache cleanup checker.

### MiniUPnP UPnP range snapshot fix — commit `cebd1f4058fa5b92d0d438fcc175635d54f72ca8`
- Range enumeration validates its count pointer and refreshes the invalidated IPv4 rule cache before list traversal; regular-chain DNAT/protocol/range filtering is retained.

### MiniUPnP callback checker repair — commit `a181a40cf1dbde55f01e3da5c89c29c35f4c472f`
- Fixed a false-negative source checker comparing an expression-loop failure with an earlier unrelated `goto cleanup`. Exact callback workflow #51347007790 passed on that commit.

### PID 1 retry fallback — L3 VERIFIED for source `789091c97af1b6feeb799ccc0273ba810a849e88`
- Exact PID1 regression #51338933633 passed GNU89 ASan/UBSan and the source checker. Exact XY-C1 run #51338933670 passed Build, TRX verification and artifact upload (job #158604922529). No hardware L4 claim.

### DBDC dependency mirror — L3 VERIFIED for two tested boards
- Exact run #51337091842 passed JCG-Q10Pro/MT7915 job #158598651132 and JCG-836PRO/MT7615 job #158598651908, including TRX/artifacts. Applies only to these board builds and source `9d1ebd691300d2998371d7169b1b6c2e38af3439`.

## Exact first action for the next GPT
1. Fetch live `main`, confirm this commit or descendant, and inspect its exact-head MiniUPnP nft callback workflow. Require the cache policy EINTR regression and source checker to pass.
2. Inspect this commit's exact-head XY-C1 firmware Actions. Require Build XY-C1, TRX verification and artifact upload all PASS before claiming firmware L3. If pending, continue independent work; if failed, inspect the exact job log and fix it.
3. Next source task: review any remaining nft rule-dump failure semantics only where caller behavior is demonstrably unsafe; consider propagating refresh failure to getters rather than conflating it with an empty result. Preserve fail-closed behavior.
4. Preserve PID1 and DBDC L3 boundaries above. No hardware test was performed.

## Verification boundary
- No physical-router L4 validation was performed.
- The new nft dump retry change has no full firmware-build evidence until its exact-head XY-C1 Build/TRX/artifact run succeeds.
- Do not repeat completed nft callback/cache/range reviews or closed subsystem audits absent new evidence.
- Exact-head CI must be checked live; parent PASS does not establish this commit.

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
