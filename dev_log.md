## 2026-12-03 — Repair IPv6 source-checker test-file load order

- Corrected the LLTD regression source-checker edit so `wan6_teardown_test` is loaded before its new assertions. The initial insertion had joined the test-file assignment to the last assertion; this is a checker-only repair, with no additional firmware source changes.
- The follow-up exact-head IPv6 Actions run must validate the corrected Python checker and GNU89 policy test; the preceding `4b79fc6` run is not considered a PASS.

## 2026-12-03 — Snapshot LLTD restore intent before IPv6 teardown

- `full_restart_ipv6()` stopped LLTD during IPv6 mode changes, then used legacy `nvram_match("lltd_enable", "1")` after other teardown/reconfiguration. A checked NVRAM read failure collapses to false, so a previously enabled LLTD daemon could remain stopped without an error.
- The restart path now reads `lltd_enable` with `nvram_get_checked()` before acquiring the DNSMasq lock or stopping services. Read failure aborts before teardown; a missing key keeps the legacy disabled default. The captured restore intent, not a later lossy read, controls LLTD restart after a confirmed successful stop.
- Added policy regressions for checked configuration errors/invalid states and for stop-success gating. The existing IPv6 service-type workflow already compiles `wan6_teardown_policy.c` with GNU89, ASan and UBSan and checks `net6.c` integration.
- No local firmware or physical-router test is claimed; exact-head Actions status must be inspected after commit.

## 2026-12-03 — Preserve checked iNIC radio state during VLAN restart

- `switch_config_vlan(0)` previously used `get_mlme_radio_rt()` after programming the runtime VLAN table. That legacy getter maps NVRAM backend errors to zero, so an unreadable radio state was treated as radio-off and the iNIC switch isolation reset was silently skipped.
- Runtime VLAN restart now checks `mlme_radio_rt` only when the iNIC main interface is up. A read error propagates out of `switch_config_vlan()`; `restart_switch_config_vlan()` already keeps WAN PHY quiesced on any topology/reconciliation error. Interface-down remains a no-op without an unnecessary NVRAM read.
- Added a fail-closed bridge policy and GNU89 regression coverage for down/up, radio-on/off, read errors and invalid inputs. The existing LAN bridge workflow compiles the policy test with ASan/UBSan and runs a source contract.
- No local firmware or physical-router test is claimed; exact-head Actions status must be inspected after commit.

## 2026-12-03 — Fail closed on obsolete NVRAM cleanup errors

- `nvram_cleanup_obsolete_legacy_key()` previously logged checked-read and `nvram_unset()` failures but returned no status. `nvram_convert_old_params()` therefore reported success and allowed router startup to continue with an incomplete legacy-key migration.
- The cleanup path now distinguishes absent, present, and read-error results; it never unsets after an uncertain read, propagates unset failures, attempts all independent obsolete-key cleanups, and returns the first failure to the existing fatal migration gate before NVRAM defaults are restored.
- Added injectable cleanup callbacks and regressions for absent/present keys, lookup failure, unset failure, invalid presence results, and invalid arguments. The Process workflow already compiles this test with GNU89, ASan and UBSan and runs the PID 1/RC source contract.
- Local GNU89 ASan/UBSan policy smoke test passed. Exact-head Actions are pending; no MIPS firmware/TRX or physical-router result is claimed.

## 2026-12-03 — Fail RAETH probe when MTK ESW control registration fails

- `rather_probe()` previously ignored `esw_ioctl_init()` after publishing the netdevice. A fixed-major `register_chrdev()` failure therefore left Ethernet registered but the switch ioctl device and link-status hook unavailable, with no probe error.
- Switch-control initialization now runs after the driver's resources/debug interface are ready but before `register_netdev()`. Its error is logged and propagated through the existing probe cleanup. If netdevice registration subsequently fails, the successful switch-control registration is unwound before the netdevice is freed.
- `esw_ioctl_init()` now clears the idempotent B-WAN initializer flag when `register_chrdev()` fails, allowing a later probe retry to initialize the common mapping again.
- The Switch CLI source contract checks the init-before-publication order, checked error path, unwind ordering, and failed-`register_chrdev` state reset.

## 2026-12-03 — Serialize the canonical B-WAN table initializer

- Follow-up source tracing corrected the earlier missing-initializer diagnosis: `ioctl_mt762x.c` includes `ioctl.c`, and the included common `fill_bridge_members()` already populates all seven B-WAN modes and seeds U-Boot VID 1/2 pool bits. The earlier commits added a second copy of that table rather than discovering a missing mapping.
- The real ordering hazard is that `raether_probe()` publishes the netdevice with `register_netdev()` before it calls `esw_ioctl_init()`. An early `ei_open()` can therefore reach `esw_ioctl_init_post()` before the probe's common initializer. The MTK ESW init-post path now calls the canonical helper as a fallback.
- The common helper is now idempotent under the existing `esw_access_mutex`: the first caller fills the matrix and pool markers; concurrent or subsequent calls do not rewrite state that the switch callbacks/ioctls may already be reading. Teardown resets the initialized flag for a later probe.
- The Switch CLI source contract checks all eleven canonical port/rule entries, U-Boot VID markers, serialized one-time initialization, both call paths, and the register-netdevice-before-ESW-init order. The duplicate table and duplicate source contract were removed.

## 2026-12-03 — Propagate MTK ESW startup configuration failures

- `ei_open()` previously discarded the return value of `esw_ioctl_init_post()` and continued with `forward_config()`, queue startup and interrupt enable. It now stores the status and enters its existing `fail_open` cleanup before forwarding setup on any switch initialization error. The Switch CLI source contract pins that error gate before `forward_config()`.

## 2026-12-03 — Propagate MTK ESW startup configuration failures

- `ei_open()` called `esw_ioctl_init_post()` but discarded its return value, then continued with `forward_config()`, started the Ethernet queue and enabled interrupts. The MTK ESW initializer already returns checked MDIO/register failures from bridge-mask, MAC-enable, VLAN and IGMP configuration; ignoring them could bring up the interface with a partially programmed switch after the open path had explicitly detected an error.
- `ei_open()` now stores the result in `err` and enters its existing `fail_open` cleanup path before forwarding configuration whenever ESW initialization fails. The Switch CLI source-contract checks the error branch is ordered before `forward_config()` and targets the existing cleanup label.

## 2026-12-03 — Make B-WAN source-contract extraction newline-safe

- The production initializer follows the surrounding kernel style with `static void` and the function name on separate lines. The source-contract used a same-line signature literal, which would fail before checking the mapping. Changed the extractor to anchor on the unique `esw_fill_bridge_members(void)` declarator instead.
- The mapping assertions still cover all eleven entries across seven bridge modes and the U-Boot VID 1/2 pool markers.

## 2026-12-03 — Cover every MTK ESW B-WAN bridge combination

- Expanded the Switch CLI source contract from four single-LAN cases to all seven supported bridge modes, including LAN3+LAN4, LAN1+LAN2, and LAN1+LAN2+LAN3. The expected table checks both each membership flag and its corresponding WAN-LAN VLAN rule, and asserts the initializer contains exactly the eleven expected assignments.
- This prevents a future edit from silently omitting one physical port or assigning a combined mode to the wrong VLAN rule.

## 2026-12-03 — Preserve U-Boot VLAN rows in the MTK ESW software pool

- Follow-up review of the legacy MTK ESW initialization showed that the bridge-membership initializer also seeded VID 1 and VID 2 in `g_vlan_pool`. The current driver resets tracked VLAN rows starting at VID 2; without marking the U-Boot-preloaded VID 2, a bridge transition that moves untagged WAN traffic to another VID could leave the old VID 2 row active with stale membership.
- Restored the `CONFIG_MT7530_GSW`-guarded VID 1/2 bookkeeping in `esw_fill_bridge_members()`. The source contract now asserts both initial pool markers remain present before the VLAN membership map is cleared and initialized.

## 2026-12-03 — Restore MTK ESW B-WAN membership initialization

- `g_bwan_member` was a static zero-initialized matrix used by LAN/WAN forwarding masks and VLAN-rule selection, but this driver had no write or initialization path for it. As a result, supported B-WAN bridge modes behaved as though no LAN ports belonged to WAN, omitting those ports from the bridge masks and VLAN programming.
- Added explicit LAN1, LAN2, LAN3, LAN4, LAN3+LAN4, LAN1+LAN2, and LAN1+LAN2+LAN3 membership rows, with each physical port bound to its corresponding WAN-LAN VLAN rule. The disable and disable-WAN modes remain empty. The full matrix is populated at the start of `esw_ioctl_init_post()`, before the first mask or VLAN operation.
- The Switch CLI source-contract suite now checks every port/rule binding and ensures initialization precedes the first bridge-mask application.

## 2026-12-03 — Roll back partial MTK ESW VLAN-create operations
- Exact-head Switch CLI #47237882090 exposed a real regression-test failure: the transaction normalized primary snapshot/apply errors but forwarded positive return values from rollback callbacks unchanged. Normalize only nonzero port/VLAN restore statuses before invoking the diagnostic callback; zero remains success. Added coverage for positive statuses in both VLAN-only and port-stage rollback branches, while preserving original operation errors.

- Fixed a rollback-bookkeeping edge case: when the VLAN row had been restored successfully but a port-register restore failed, the callback still set the VLAN pool bit. The later bulk reset interprets that bit as a row to delete, so it could erase the just-restored pre-existing VLAN. The cleanup marker is now retained only when VLAN-table restoration itself fails; a port-only rollback failure preserves the pool state restored by `esw_vlan_create_restore_vlan()`. Added a host-policy regression for success, negative error and positive error statuses.
- Extended the transaction regression with null/incomplete operation-table rejection, positive callback status normalization at snapshot/VLAN/port stages, and a failed VLAN-only rollback callback; all checks also assert that recovery preserves the original operation error.
- Scoped the rollback-order source contract to the `apply_ports()` failure branch: the earlier global text search matched the legitimate `restore_vlan()` call in the separate VLAN-write failure branch and would otherwise report a false ordering failure.
- Reworked the policy source contract to extract `mtk_esw_vlan_create_transaction()` by balanced braces instead of stopping at the first C comment; the in-function recovery comment had hidden the rollback callbacks from the old substring parser. The subsequent 9ab run reached this second checker after all C policy tests passed.
- Corrected the workflow extractor's VLAN-accept function boundary: the newly inserted transaction callbacks had moved ahead of `vlan_create_entry()`, so the old substring boundary included callback bodies and falsely tripped the unrelated `return status` contract. The first exact-SHA run passed the compiled policy regression; its source-contract failure is now isolated and fixed.
- Kept the callback declarations aligned with the workflow's exact source-contract anchors, so CI can extract each transaction stage without relying on whitespace.

- `vlan_create_entry()` published the VLAN table row, then changed each member port's PVID/PVC attributes. A later MDIO failure returned immediately, leaving already-updated ports and the new VLAN row active even though the ioctl reported failure.
- Added a checked VTCR RD_VID snapshot (including the hardware INVALID flag), plus pre-mutation snapshots of each affected port's PVID/PVC registers and the previous VLAN-pool bit. The create path now runs as snapshot → VLAN commit → port configuration.
- Any port-stage failure restores affected ports in reverse order and then restores the previous VLAN row (or clears a previously absent row). Rollback continues after individual repair failures and preserves the original operation error. A failed VLAN-row restore retains the VID in the software pool for follow-up cleanup (reserved VID 1 is excluded from the bulk reset loop); a port-only restore failure preserves the previous pool bookkeeping.
- Added host tests for valid/absent VLAN readback, timeout and every MDIO failure stage, successful transaction ordering, VLAN-write failure recovery, partial port failure recovery, rollback failure reporting, and snapshot failure with no mutation. Exact-head Switch CLI Actions will validate the kernel policy test and source integration; hardware/firmware L3 and physical L4 are not inferred.

## 2026-12-03 — Bound RTL8367 storm-rate selectors before ioctl

- The RTL8367 kernel driver defines an inclusive storm-control input range of 0..1024 Mbps and rejects values above 1024. Its four control handlers otherwise receive the unsigned user value unchanged; the RC API had no matching pre-ioctl validation.
- Added a shared multi-valued rate predicate and apply it to unknown-unicast, unknown-multicast, multicast and broadcast wrappers. Zero remains valid to preserve the existing kernel behavior; values above 1024 now fail with `-EINVAL` before device access.
- Extended the GNU89 control-policy regression for 0, 1, 1024, 1025, 65535 and `UINT_MAX`. The Switch CLI workflow source contract checks all four guards precede ioctl while preserving rate selectors as multi-valued (not boolean).
- Parent `e3d07fe66dbb06a8f419582dad4abd1edf15db1d`: VLAN rule ID policy/source/test committed; exact-head Actions still require a fresh poll before their final status can be recorded. This storm-rate slice requires new exact-head validation. Firmware L3 and physical-router L4 remain unverified.

## 2026-12-03 — Reject RTL8367 VLAN rule IDs outside the UAPI table

- The RTL8367 UAPI defines exactly six VLAN rules (WAN_INET, WAN_IPTV and WAN_LAN1..LAN4). The upstream kernel handler rejects IDs above rule 5 before indexing its six-element rule arrays, but `phy_vlan_rule_set()` did not validate `rule_id` and unnecessarily issued an ioctl for arbitrary selectors.
- Added an explicit six-entry rule-ID policy and reject `6`, larger values and `UINT_MAX` with `-EINVAL` before field packing/device access. VID, priority and tagged checks remain unchanged.
- Extended the GNU89 VLAN policy test with rule IDs 0, 5, 6, 255 and `UINT_MAX`; the exact-head Switch CLI source contract now requires the rule-ID guard to precede both packing and ioctl.
- Parent `fb7ebbec313a6a6b01ed88a5ff27687f777edb56`: Switch CLI #47233870951 PASS (new port-selector ASan/UBSan and source-contract checks reached); workflow-size #47233871246 PASS; HTTPD #47233870990, AP/router #47233871022, 802.1x #47233870930, MiniUPnP UDP #47233871033, select #47233871093, NFQUEUE #47233871250, AI docs #47233871042 and process inventory #47233871563 PASS. NVRAM #47233871027, Process #47233870892 and XY-C1 #47233871018 were still running at checkpoint. This new VLAN rule-ID source/test slice requires fresh exact-head Actions; firmware L3 and physical-router L4 are not inferred.

## 2026-12-03 — Reject invalid RTL8367 port selectors before ioctl

- The RTL8367 status/speed/byte counters and link-mode APIs accepted any integer selector and passed it to the device ioctl. The CLI status/speed/MIB commands likewise performed the ioctl before discovering that an unknown selector had no display name.
- Replaced the duplicated port-name switch with one table-driven UAPI selector map. Public APIs now reject IDs absent from that map with `-EINVAL` before opening the device; CLI display paths validate before ioctl while preserving the WAN/LAN aggregate link commands.
- Added GNU89 boundary coverage for known selectors, gaps, out-of-range/UINT_MAX values and empty maps. The switch workflow now compiles/runs the test under ASan/UBSan and source-checks all four public API guards plus the three CLI pre-ioctl guards.
- Parent `beb66d44715d2a1b75d37da8e110a488e12cc355`: exact-head Switch CLI #47230763753, AI handoff #47230763997, workflow-size #47230763883, MiniUPnP UDP #47230763764, NFQUEUE #47230763866, select #47230764028 and 802.1x #47230763909 all PASS. The port-selector source/test/workflow slice requires fresh exact-head Actions; no firmware L3 or physical-router L4 result is implied.

## 2026-12-03 — Correct signed RTL8367 power guard source contract

- Exact-head Switch CLI on 34c1bf5dedbb152c031930f5e3e277b82f23ea4f ran the new control-policy host binary successfully, then failed the Python source contract at phy_ports_power(int power_on). The production wrapper intentionally casts signed power_on to unsigned before checking 0/1, ensuring negative values are rejected; the contract expected the bare identifier and did not match the correct cast.
- Updated only the workflow's expected guard argument to (unsigned int)power_on. Production code and behavior are unchanged. This allows subsequent LED and bridge source checks to execute.
- Parent 34c: workflow-size #47230546467, AP/router #47230546422, 802.1x #47230546431, MiniUPnP select #47230546856 and NFQUEUE #47230546492 PASS. AI docs, XY-C1, NVRAM, process inventory, HTTPD and UDP were in progress.
- No firmware or physical-router validation is implied.

## 2026-12-03 — Validate RTL8367 LED and bridge enumerations

- CLI command documentation specifies LED action modes 0..11 and WAN bridge mode/isolation values 0..8 and 0..3. Their low-level wrappers previously forwarded arbitrary values directly to ioctl.
- Added explicit range predicates and reject invalid values with `-EINVAL` before ioctl for both LED groups and the bridge-mode wrapper. Boolean on/off controls remain 0/1-only; storm-rate controls remain multi-valued and are not passed through the boolean validator.
- Extended the GNU89 + ASan/UBSan host test and Switch CLI source contract for valid boundaries and invalid adjacent/out-of-range values.
- Parent `d89e2c5684e9f47a450fff9c7cf775753a61129e`: the previous binary-selector change and exact-head Actions still require live verification; this commit's exact-head results are pending.
- No firmware or physical-router validation is implied.

## 2026-12-03 — Preserve multi-valued RTL8367 storm and LED controls

- Review of the new binary-selector guard found it had also been applied to four storm-rate wrappers and two LED mode wrappers. Those APIs are multi-valued (CLI documents storm rates 1..1024 and LED modes 0..11), so the bool predicate would incorrectly reject valid values.
- Removed the boolean guard from all six multi-valued wrappers while retaining 0/1 guards only for port power, iNIC isolation/disable, jumbo frames, Green Ethernet, EEE and IGMP snooping.
- Extended the source contract to assert the boolean helper is absent from the storm and LED wrappers.
- Parent `fa54e3279679b58a37273cfeafa014c75c06556e`: boolean control test and exact-head Actions still require verification; this correction itself is pending.
- No firmware or physical-router validation is implied.

## 2026-12-03 — Reject non-boolean RTL8367 on/off selectors

- RTL8367 CLI commands for port power, iNIC isolation/disable, jumbo-frame acceptance, Green Ethernet, EEE and IGMP/MLD snooping document binary values, but the corresponding low-level wrappers forwarded any integer/unsigned selector to ioctl.
- Added `switch_rtl8367_boolean_selector_is_valid()` and reject values outside 0/1 with `-EINVAL` before ioctl for whole-port, WAN, LAN, iNIC, jumbo, green, EEE and IGMP controls.
- Added GNU89 + ASan/UBSan host coverage for 0, 1, 2, 255 and UINT_MAX, plus source-contract coverage across all nine wrappers.
- Parent `e04aeb87ee47ba16edd587758c8aee17e9f2e106`: RTL8367 VLAN regression passed locally with GNU89 + ASan/UBSan. Switch CLI #47230014040, AI docs #47230013974, workflow-size #47230014447, NVRAM #47230014166, XY-C1 #47230014025, process inventory #47230014171/#47230014114, 802.1x #47230014547, select #47230014303, UDP #47230014681, NFQUEUE #47230014089, AP/router #47230014219 and HTTPD #47230014851 were pending/in progress at last poll.
- No firmware or physical-router validation is implied.

## 2026-12-03 — Validate RTL8367 VLAN accept-frame mode before ioctl

- `phy_vlan_accept_port_mode()` previously forwarded the selector and port mask without validating them. The CLI documents mode values 0..2, corresponding to the SDK's ALL, TAG_ONLY and UNTAG_ONLY accept-frame enum values; the legacy RTL8367 API uses a 14-bit port domain (0..13).
- Added a shared policy predicate requiring mode 0..2 and rejecting port-mask bits outside `0x3FFF`. The public wrapper returns `-EINVAL` before issuing the ioctl on invalid input.
- Added host cases for all valid modes, negative/oversized selectors, bit 14 and all-high-bits masks, and extended the source contract to verify validation occurs before the ioctl.
- Parent `0ab13d2ec198809176b3162f5ec7a22f60776068`: local 14-bit VLAN mask regression passed GNU89 + ASan/UBSan. Exact-head Switch CLI #47229744884, AI docs #47229745035, workflow-size #47229744776, NVRAM #47229744988, process inventory #47229744976, 802.1x #47229744929, select #47229744828, UDP #47229744945, NFQUEUE #47229744897 and AP/router consumer #47229744821 were in progress/pending at last poll.
- No firmware or physical-router validation is implied.

## 2026-12-03 — Preserve the RTL8367 legacy API's 14-port VLAN mask

- Review caught a compatibility mismatch in the first VLAN validation draft: the bundled RTL8367C SDK reports an eight-port mask, but `switch_rtl8367.c` is the legacy `/dev/rtl8367` userland backend. Its existing IGMP static-port wrapper explicitly validates port indexes through 13, so using an 8-bit VLAN membership mask would reject valid logical ports 8..13.
- Corrected the RTL8367 userland VLAN policy to accept `0x0000..0x3FFF`, retaining 14 logical port bits while rejecting bit 14 and above. VID/FID/priority/tag ranges and validate-before-pack behavior are unchanged.
- Updated host cases to accept bit 13 and reject bit 14; updated the workflow's exact source-contract expected mask. The previous 8-bit draft passed local GNU89 + ASan/UBSan, but the 14-bit correction requires a fresh run.
- Parent `bc2dc7e7fbbc4562a27ee7b7f89785b0921640f5`: workflow-size #47229459672 PASS; AI docs #47229459466 PASS; Switch CLI #47229459606 had all new VLAN steps PASS and was still running later MDIO checks; XY-C1 #47229461411, NVRAM #47229459522 and process inventory #47229459551 were in progress.
- No firmware or physical-router validation is implied.

## 2026-12-03 — Reject RTL8367 VLAN arguments before lossy ioctl packing

- The in-tree RTL8367C SDK defines eight logical ports (`RTK_MAX_NUM_OF_PORT=8`, `RTK_MAX_PORT_MASK=0xFF`) and a 4-bit FID (`RTK_FID_MAX=0xF`). The userland RTL8367 VLAN wrappers previously applied masks to VID, FID, priority, tag selector and member/untag masks before packing, so oversized/negative inputs could silently alias a different valid configuration.
- Added `switch_rtl8367_vlan_policy.h` to validate VID 0..4094, FID 0..15, priority 0..7, tagged 0/1, port mask 0..0xFF and untag subset of member. The public port-VID, VLAN-entry and rule APIs return `-EINVAL` before packing when invalid; valid fields are then shifted without truncating masks.
- Added GNU89 + ASan/UBSan boundary regression and exact source-contract coverage. Local results will be recorded after execution; GitHub Actions must confirm the exact commit.
- Parent `78595f3b7bc6b37aa160227cf5e25c6487d85a24`: bridge retry exact-head Switch CLI #47228689360, AI docs #47228689494, workflow-size #47228689156, 802.1x #47228689138, select #47228689100, UDP #47228689775 and NFQUEUE #47228689444 passed. NVRAM #47228689607 was cancelled during the raw ioctl/kernel API audit. XY-C1 #47228689446 remained in progress during SmartDNS checks.
- Parent `e2f4194`: Switch CLI #47228806361, AI docs #47228806334, workflow-size #47228806327, AP/router #47228806333, process lifecycle #47228806353 and HTTPD security #47228806352 passed; NVRAM #47228806423, process inventory #47228806466, XY-C1 #47228806418 were pending/in progress.
- No firmware or physical-router validation is implied.

## 2026-12-03 — Route bridge-mode IGMP programming through the retryable transaction

- Review of the new IGMP dirty-state logic found that esw_vlan_bridge_isolate() was a second register-programming path. It directly called esw_igmp_ports_config() and conditionally esw_igmp_mld_snooping(); partial MDIO failure returned without setting g_igmp_config_dirty. A later same-selector request could then short-circuit and leave partially configured hardware.
- Replaced the split writes with the shared full-state esw_igmp_apply_configuration(NULL) callback. Failure marks the hardware state dirty; success clears it only after port, flood-to-CPU and MLD/IGMP configuration all complete. Existing bridge rollback runs this same callback after restoring the previous bridge globals.
- Updated the Switch CLI source-contract to verify full callback use and the dirty-bit failure/success ordering. The helper's GNU89/ASan/UBSan regression already covers partial update failure, rollback, failed rollback and same-value retry.
- Parent abb9c42634a5b2417ccc88e038d7d9072ca9dae6: Switch CLI #47228394205 PASS; AI docs #47228394247 PASS; workflow-size #47228394320 PASS; 802.1x #47228394192 PASS; MiniUPnP select #47228394168 PASS, UDP #47228394286 PASS, NFQUEUE #47228394345 PASS. XY-C1 #47228021471 was still building on 9cc and requires live re-check.
- No physical-router validation is implied.

## 2026-12-03 — Update IGMP source contract for transactional rollback

- The Switch CLI exact-head workflow on `9cc5266bace5fc4d8d958fa41cc08dc53c335037` failed in the final source-contract script because three assertions still described the older implementation: direct rollback assignments from `previous_ports`/`previous_enabled` and boolean normalization after strict validation. The newly added IGMP/MLD transaction regression itself had already passed in that run.
- Replaced the stale assertions with checks that both selectors go through `mtk_esw_igmp_apply_transaction()`, pass the correct global selector and dirty-state pointers, and keep strict boolean validation before the hardware-feature transaction block.
- This is a test-contract-only correction; no production code changed. Exact-head reruns are required for this commit.
- Parent `9cc5266bace5fc4d8d958fa41cc08dc53c335037`: IGMP transaction regression GNU89 and ASan/UBSan PASS; AI docs #47228021420 PASS; workflow-size #47228021534 PASS; 802.1x #47228021423 PASS. Switch CLI #47228021466 failed on the stale assertions. XY-C1 #47228021471 and NVRAM #47228021483 remained in progress.
- No firmware L3 or physical-router validation is implied.

## 2026-12-03 — Reapply previous IGMP/MLD hardware state after partial update failures

- The IGMP static-port and snooping controls write several switch registers. On a later MDIO failure they restored only the cached software selector, so earlier successful writes could leave the hardware partially configured while a repeated request for the old selector short-circuited as unchanged.
- Added a shared transactional apply helper: publish requested selector, apply the complete IGMP/MLD register configuration, and on failure restore the previous selector and reapply it. If recovery also fails, retain a dirty bit so even an identical subsequent request retries the complete hardware configuration.
- Integrated the transaction in both static router-port and snooping controls, retained cache-only behavior for static-port changes while snooping is disabled and hardware is clean, and mark initial IGMP setup dirty when it fails.
- Added GNU89 host regression for successful update, rollback after partial write, rollback failure, dirty same-value retry, no-op and invalid callbacks. Local GNU89 and ASan+UBSan runs: PASS.
- Parent `51d98728d2f26d5694507bd6736111c6343972e7`: Switch CLI #47227325814, AI docs #47227325909, workflow size #47227325834, NVRAM audit #47227326005, 802.1x #47227325831, MiniUPnP NFQUEUE #47227325870, select #47227325926 and UDP #47227325943 all PASS. XY-C1 #47227325841 remains at Build XY-C1; this commit's exact-head checks are pending.
- No physical-router validation is implied.

## 2026-12-03 — Use an unsigned conversion for the MTK ESW storm-rate diagnostic

- `control_rate_mbps` is a `u32`, but the success log passed it to `snprintf("%d")`. That variadic signed/unsigned format mismatch is undefined behavior even though the documented rate is small and non-negative.
- Changed the format to `%u` and extended the storm-rate source contract to pin the unsigned type/conversion pairing. No runtime policy or hardware behavior changed.
- The parent storm-rate policy regression passed locally without sanitizers and with UBSan; the ASan+UBSan local runtime could not start test code due loader order. Exact-head Actions for the source-format follow-up remain pending.
- Parent: `99d2250bc017fdbec019a00ea3b4de8c8880e8c3`. Physical firmware and router validation are not implied.

## 2026-12-03 — Reject out-of-range MTK ESW broadcast storm rates

- CLI help specifies 0–1000 Mbps, but the ioctl handler coerced >=1024 to zero (disabling broadcast storm control) and allowed 1001–1023 to reach a clamping helper. Invalid UAPI values could alter hardware state instead of failing.
- Added a shared MTK ESW storm-rate predicate and reject values >1000 with `-EINVAL` before cache comparison or hardware writes. Added GNU89 boundary coverage and an exact source-contract test; registered both new files in push and pull-request path filters.
- Local plain GNU89 regression: PASS. Local UBSan-only regression: PASS. ASan+UBSan compile succeeded but local execution stopped before test code due ASan loader-order error; GitHub Actions must establish sanitizer status.
- Parent `45e4491a56ab0c00fe89685cd0564ff7fc7dd609`: Switch CLI/RAETH and AI handoff checks were queued; workflow-size status is not inferred. Exact-head Actions must be checked for THIS COMMIT. No firmware or physical-router validation is implied.
- Source/test/workflow/handoff/log result: THIS COMMIT.

## 2026-12-03 — Reject invalid MTK ESW status-port UAPI selectors

- `get_port_from_uapi()` maps an unknown selector to `ESW_PORT_ID_MAX + 1` (7), while valid CPU pseudo-ports are within the documented maximum (6) but may exceed `ESW_EPHY_ID_MAX`. Both `esw_status_speed_port_uapi()` and `esw_status_link_port_uapi()` checked only the PHY maximum, so the invalid sentinel was treated like a valid CPU pseudo-port and returned success with a zero link/speed value.
- Added a shared range predicate and check `port_id <= ESW_PORT_ID_MAX` before the intentional no-PHY CPU-port shortcut. Invalid selectors now return `-EINVAL`; valid CPU pseudo-ports retain the existing zero/no-PHY behavior.
- Added GNU89 boundary tests for physical ports, valid CPU ports, the mapped invalid sentinel and the maximum unsigned value. Extended the switch/RAETH source contract to ensure both endpoints validate before the PHY shortcut.
- Parent `d65e5f047aabfc55c86d3019993982d3148149a2`: exact switch/RAETH #47222065909 PASS; AI handoff docs #47222065831 PASS; workflow-size guard #47222065746 PASS; 802.1x #47222065832 PASS; MiniUPnP UDP #47222065794 PASS; NFQUEUE #47222066263 PASS; MiniUPnP select #47222065851 PASS. The new port-selector change requires fresh exact-head Actions; no firmware or physical-router validation is implied.

## 2026-12-03 — Update the legacy MTK link-event source assertion

- Exact-head switch/RAETH run #47221780785 on 3ab7f3b7c2965af9aacb4ff398127e52f934d4eb failed at the existing source-contract assertion that still expected atomic_set(&g_port_link_changed, 1). The implementation intentionally replaces that one-bit callback with atomic_inc(&g_port_link_change_sequence); the new event-policy C suite had already completed successfully earlier in the same job.
- Updated the legacy callback assertion to expect the sequence increment. The additional contract checks for generation snapshot, captured-generation ack, and put_user-before-ack remain in place. This is a stale test expectation, not a kernel compile or policy-test failure.
- Re-run exact-head switch/RAETH and AI handoff Actions after this checker repair. Parent 3ab's other workflows and firmware state are not transferred to the repair SHA.

## 2026-12-03 — Acknowledge MTK ESW link events after user publication

- The MTK ESW link-change ioctl previously cleared its pending bit before put_user. An invalid userspace pointer could return -EFAULT after consuming an unpublished notification. The current detect_link consumer mitigates this by forcing a WAN/LAN refresh on notification ioctl errors; this change hardens the kernel acknowledgement contract rather than claiming an existing stale-state failure in that caller.
- Replaced the one-bit destructive read with an atomic event generation and acknowledged generation. The ioctl snapshots a generation, copies the pending boolean to userspace, and acknowledges only that captured generation after successful put_user. A copy failure does not advance acknowledgement; a link event racing the copy remains pending.
- Added GNU89 policy coverage for no-event, failed-publication, racing-event and successful-ack cases. The switch/RAETH source contract enforces callback increment, generation snapshot, and copy-before-ack ordering.
- Parent baa2fd5ad6840642112361f9ca60f0c519674893: AI handoff documentation #47220351155 PASS. The new kernel/policy/test slice requires fresh exact-head Actions. Physical MIPS/router L4 remains NOT VERIFIED.

## 2026-12-03 — Fix switch format-checker newline escaping

- Exact-head switch CLI run #47219685662 on commit 4f9a508d71d4ad52c01b66a7a4488949979e2a4c failed at the new link-state source assertion (Python heredoc line 84). The production strings contain the two literal characters backslash+n, but the checker used a normal Python string literal, which interpreted that sequence as a newline. This was a checker bug; the C format-string corrections themselves were present.
- Changed link-state and RTL8367 PHY source assertions to raw Python strings (including raw f-strings) so they compare the literal C escape sequence.
- On parent 42ca34f56adbdbc1d4f8eac8cdc5815de105789f, BusyBox TAR #47219814424, AI handoff docs #47219814373, process inventory #47219814791, 802.1x #47219814374, MiniUPnP UDP #47219814509, select #47219814641 and NFQUEUE #47219814771 passed. USB storage #47219814427, NVRAM audit #47219814639 and XY-C1 #47219814437 were in progress; XY-C1 was at Build when last checked.
- This commit is a source-contract/handoff repair, not a new firmware code change. Its own switch CLI and documentation Actions must pass before the assertions are trusted.

## 2026-12-03 — Correct unsigned switch link and PHY diagnostics

- Continued the switch diagnostic format audit after fixing WAN PVID output. Both MTK ESW and RTL8367 \`show_status_link()\` pass an \`unsigned int link_value\` to \`printf\` but used \`%d\`; RTL8367 PHY register diagnostics also pass the unsigned PHY address expression \`(reg >> 8) & 0x1f\` to \`%d\`. Changed these four conversions to \`%u\`; speed values remain signed \`int\` and correctly retain \`%d\`.
- Added exact source-contract checks for the unsigned link-state and PHY-address format pairs in \`.github/workflows/switch-cli-stability.yml\`.
- Diagnosed HTTPD run #47218985785 on parent \`7c87ec40d5fe4c3cccf8fa5a616c89e5bf78064c\`: its cross-component source contract failed with \`ValueError: substring not found\` because it still searched for old PVID \`printf("%d\\n", arg)\` after production code correctly changed to \`%u\`. Independent commit \`ad2f8da3b1405075267ab1e28f49f53a6d1686ba\` corrected that stale assertion, and its exact-head HTTPD run #47219379763 passed.
- Parent \`ad2f8da3b1405075267ab1e28f49f53a6d1686ba\`: AI handoff docs #47219379771, workflow size guard #47219379770, HTTPD security #47219379763, MiniUPnP UDP #47219379773, NFQUEUE #47219379934, select #47219379806 and 802.1x #47219379783 passed. New source changes require fresh exact-head switch CLI and XY-C1 checks; no hardware validation is implied.

## 2026-12-03 — Match WAN PVID CLI formatting to unsigned output

- The MTK ESW and RTL8367 diagnostic PVID readers store the ioctl result in `unsigned int arg` but printed it with `%d`. Passing an unsigned argument to a signed `printf` conversion is a variadic format mismatch and undefined behavior, even though valid VLAN IDs are normally small.
- Changed both CLI paths to `%u` and extended the existing switch Actions source contract to pin the unsigned local type, expected backend ioctl and matching conversion.
- Parent `5c1938ec1a8db554b3fff33ee198144e898ba0d7` exact-head BusyBox TAR #47218699356 was IN_PROGRESS; XY-C1 #47218699407, process inventory #47218699445, USB hotplug #47218699378 and NVRAM audit #47218699349 were IN_PROGRESS. AI handoff documentation #47218699409 failed because the previous checkpoint had renamed a required heading; this follow-up restores the required exact heading. New code needs exact-head Actions.

## 2026-12-03 — Reject invalid static IGMP router-port configuration

- Both MTK ESW and RTL8367 converted the configured static IGMP router-port index into a bit mask, but silently left the mask at zero when the index was out of that backend's supported range. They still issued the hardware ioctl and returned success, hiding invalid NVRAM instead of preserving the configured multicast-router port.
- Added one checked mask builder: `-1` remains the explicit "disable static port" sentinel; MTK ESW accepts ports 0–5 and RTL8367 accepts 0–13; other negative values fail with `EINVAL`, and out-of-range positive values fail with `ERANGE`. Failure leaves the caller's output unchanged and prevents the ioctl.
- Added GNU89/ASan/UBSan policy regression for both backend limits, the sentinel, invalid values, invalid maximum bounds, null output and no-partial-publication. Extended the switch Actions source contract to require validation before either backend ioctl.
- Parent `4a8ba8657340d8c7ea5f4b56539af339ee9b2ac3`: TAR #47217237886, USB hotplug #47217237573 and NVRAM boundary #47217237794 passed on that exact SHA; XY-C1 #47217237525 was still building. This switch slice and its matching XY-C1 firmware require exact-new-SHA validation. Physical-router L4 remains unverified.

## 2026-12-03 — Strict TAR numeric-field parsing

- Replaced permissive libc octal conversion with a fixed-width parser that validates every byte and checks ULL overflow; signs, non-octal digits, embedded junk and digits after padding are rejected.
- Added C unit coverage for valid padding, ULLONG_MAX, overflow, signs, invalid digits and embedded content. Added archive-level rejection coverage for an octal size field containing `1 7`.
- Removed the historical write to `str[len]`; numeric parsing no longer modifies the byte following the field.
- GNU base-256 sign extension now uses a defined arithmetic mapping rather than shifting a negative signed value. The existing signed and unsigned checked accumulators remain in place.
- Source-checker failure trail: raw-string correction for the negative mtime fixture, followed by a missing-conjunction syntax fix. Verify current-head Actions before claiming the latest numeric changes PASS.

---

## 2026-12-03 — PAX global size semantics and GNU base-256 overflow hardening

- Completed persistent POSIX PAX `g size=` support with staged updates; local `x size=` overrides global state. A valid empty/null local size record removes the earlier global value, and the deletion only commits after the whole local header is valid. Global empty values remove the persistent value; malformed global updates do not partially commit.
- Corrected the earlier assumption that an empty local value suppresses global size for one member. POSIX null-value semantics delete the prior extended/global value. Added regressions for local/global precedence, global update/deletion, malformed global/local transactional behavior, and duplicate local records where the last record wins. See `7ba45c6`, `93f7473`, and `c9572cb`.
- Fixed a second numeric parsing defect in `getOctal()`: 12-byte GNU base-256 values were accumulated by unchecked 64-bit shifts, so values outside 64-bit range could wrap into small values. Added checked unsigned accumulation (preserving the full ULL range for uid/gid) and checked signed accumulation (preserving negative timestamps while rejecting underflow). Regressions cover positive `2^64+1 -> 1` and negative `-2^64 -> 0` wraparound, plus exact signed/unsigned accumulator boundaries. Source commit: `98d8b96b147899f275d853a330b4ea1ededf4c12`.
- Added an archive-level negative base-256 mtime compatibility test and pinned its literal in the source-contract checker: `b091dca9d938cfd2affa98b293383b8eb0113c47`.
- Known exact-head passes from the preceding PAX source slice: `93f7473` BusyBox tar #47210131023, NVRAM audit #47210131035, process inventory #47210131029 and USB storage hotplug #47210131146. The earlier `7ba45c6` host failure was a regression expectation inconsistent with POSIX null-value deletion; fixed and retested on `93f7473`.
- At handoff, exact-head Actions for `98d8b96` and `b091dca` have not yet been verified. Do not report either PASS until the corresponding host regression and other relevant workflows complete. XY-C1 build #47210131001 for the older source was pending at its last confirmed poll; inspect any newer firmware run separately.

---

## 2026-12-03 — Implement bounded per-file PAX size overrides

- POSIX per-file PAX `size=` was previously ignored by BusyBox tar, so the reader could extract too few or too many bytes according to the ustar header and lose following-member framing.
- Source commit `d977f7ab655ebde9539f672a24cf19fe278c6482` adds a strict length-delimited decimal parser (rejecting signs, suffixes, embedded NUL and values beyond `OFF_T_MAX`), last-record-wins/empty-value deletion, and one-shot application to regular data members. Global PAX size and nonzero PAX sizes on non-regular members fail closed.
- The same source change validates padded PAX-header and member extents before reads/skips/extraction, preventing signed archive-offset overflow.
- Unit regressions cover decimal parsing/overflow and padded-member boundaries. Integration regressions cover size larger/smaller than the ustar field, repeated values, empty deletion, zero-size payload, malformed/oversized header state clearing, global/non-regular rejection and following-member framing.
- First exact-head run #47205809170 failed at source-contract step only: the checker expected a one-line function call, while production code wrapped the arguments. No source compile or archive integration step failed. Checker correction `e99d82faf9575b40534c4a66011699e3925e39b2` and added zero/reset coverage plus tighter checker matching in `f03db72d1bbc20d5bf431d270251bb3c2cc61a95` resolved this.
- Exact-head BusyBox runs: e99 #47205981588 PASS; f03 #47206236405 PASS across GNU89/ASan/UBSan policy unit, parser/source-contract validation, safe-extract unit, host BusyBox build and the full malformed/oversized PAX/GNU archive suite.
- XY-C1 source build #47205809221 for d977 was still IN_PROGRESS at handoff: Build step running; TRX verification and artifact upload pending. Physical router/MIPS runtime remains unverified.

---

## 2026-12-03 — Avoid testing a freed SELinux PAX context pointer

- data_extract_all() retained a local pointer to the per-file PAX SELinux context, freed the allocation after setfscreatecon(), then tested the old pointer value at the function's reset label.
- Added an integer sctx_set flag. It becomes true only after successful context application and controls the reset call, so no post-free pointer value is evaluated.
- Parent 2c4938629e5af855a0c5960be42ad5645316659b: BusyBox tar #47203686353 PASSed source-contract checks and the complete host archive integration. SELinux remains compile-disabled in the host job; this lifetime fix requires exact-head source-contract validation.

---

## 2026-12-03 — Fail closed on SELinux creation-context set/reset errors

- The archive extractor ignored the return values from setfscreatecon(context) and setfscreatecon(NULL). A rejected context could silently label an extracted object incorrectly; a failed reset could leave the previous member's context active while later members continued.
- Both operations now call bb_perror_msg_and_die() on failure. A failed set aborts before creating the current entry; a failed reset aborts before the next member can be extracted under stale context.
- Parent a86aa460c8a2d01884be3a3cda2d50f4f4ad076e: BusyBox tar #47203102181 PASSed the full GNU89/ASan/UBSan, source-contract, safe-path, host-build and malformed-archive workflow. SELinux support is disabled in that host configuration, so the new runtime branches are source-contract checked only.

---

## 2026-12-03 — Reject embedded NUL in PAX SELinux context values

- The optional `RHT.security.selinux` PAX key also copies a length-delimited value with `xstrdup()`, then passes the resulting C string to `setfscreatecon()`. An embedded NUL silently changes the requested context.
- Added an exact-span `memchr()` guard before the SELinux context allocation. The source-contract checker now verifies NUL rejection precedes `xstrdup()` for path, linkpath and SELinux context fields.
- Parent `dbf002c04c5ff3527ec3189fa685d74891965af4`: BusyBox tar #47202666223 PASSed full host build and archive integration, including the two per-file path/linkpath NUL tests. The minimal host build does not enable SELinux, so runtime SELinux-label behavior remains untested; this slice is checked by source contract only.

---

## 2026-12-03 — Reject embedded NUL bytes in per-file PAX path fields

- PAX records are length-delimited, but the parser copies `path=` and `linkpath=` values with `xstrdup()`. An embedded NUL silently truncates the effective path or link target while leaving the rest of the PAX value ignored.
- Both per-file path branches now scan the exact value span (excluding the parser-added terminator) with `memchr()` and fail before `xstrdup()` if a NUL byte is present.
- Regression covers a truncated PAX member name and a truncated hardlink source. Both must return failure; the truncated member/alias must not be created, and the preceding hardlink source contents must remain intact.
- Parent `d9f4393d80424623e3169527e3cec0a00c287545`: exact-head BusyBox tar #47202071355 PASS (GNU89/ASan/UBSan policy, source contract, safe-extract unit, host tar build and archive integration). This source/test commit requires exact-head validation.

---

## 2026-12-04 — Repair PAX empty-value source-contract assertion

- Exact-head BusyBox tar run #47201777087 on `62d1b39ffc98d572bd182f94e9afcc13321df767` passed the GNU89/ASan/UBSan policy unit but failed at `Verify production parser and archive regression integration`. The checker still required unconditional `archive_handle->tar__linkname = xstrdup(value);`, which was intentionally changed by that commit to a conditional NULL assignment for zero-length PAX values.
- Updated the source contract to require the new conditional assignment. No production source or runtime behavior changed in this repair.
- Since the workflow stops at the checker, the host BusyBox build and archive integration steps were SKIPPED on 62d1b39. The repair requires a fresh exact-head run before the PAX empty-value implementation can be called validated.

---

## 2026-12-04 — Honor PAX empty-value deletion and extension precedence

- POSIX specifies that a zero-length extended-header value deletes the matching ustar field and any previously entered extended-header value; within an x header the last conflicting record wins.
- Before this change, `path=` and `linkpath=` were stored as allocated empty strings, blocking fallback to raw ustar name/linkname and potentially leaving an empty effective path/target. They now free the prior GNU/PAX override and leave the pending slot NULL for an empty value.
- Regression covers PAX records following GNU L/K, duplicate path/linkpath keys in a single x header (last value wins), and empty path/linkpath clearing prior GNU metadata with successful ustar fallback and hardlink inode identity.
- Parent `d993738c00fdd91016ccd1787a8ad7edc8c2299a`: exact-head BusyBox tar #47201395240 PASS. This commit needs exact-head validation.

---

## 2026-12-04 — Reject unsupported global PAX member-identity overrides

- BusyBox does not keep persistent global PAX `path` or `linkpath` state. Silently ignoring those keys leaves the archive interpreted differently from POSIX; partially applying them without state and type-scoped handling could redirect later members or leak link targets across entry types.
- The parser now fails closed on global `path=` and `linkpath=` before processing any following member. Other global keys remain unaffected; a `comment=` regression verifies the whole `g` header is not rejected.
- Integration checks global-path and global-linkpath archives stop before creating any following regular, symlink or other member, while the preceding exact-head per-file linkpath tests pass on parent `c83a2bb` (#47200805953).
- POSIX does define global headers as persistent and applies `path/linkpath` to subsequent headers; explicit rejection is this firmware reader's unsupported-feature policy, not a claim that the attributes are invalid POSIX.

---

## 2026-12-04 — Honor per-file PAX linkpath overrides

- `process_pax_hdr()` previously ignored POSIX per-file `linkpath=`; long symlink and hardlink targets therefore fell back to the raw ustar/GNU link target instead of the effective PAX value.
- The parser now replaces the pending `tar__linkname` slot for per-file `linkpath=`, sharing the same final-header validation path as GNU K. Global headers remain unchanged.
- Integration coverage verifies an extended symlink target, a valid hardlink source longer than 100 bytes, and rejection of an unsafe effective hardlink source without creating an alias or modifying an outside sentinel. The source contract pins the parser-to-extractor handoff.
- Parent SHA `b9c1be27a9db356cd6e6e1029a1285a9a7907abd`: BusyBox tar #47200046221, Process inventory #47200046344, USB storage #47200046222, HTTPD security #47200046225 and NVRAM audit #47200046414 PASS; XY-C1 #47200046219 was IN_PROGRESS at Build. These ancestor results are not substitutes for the new SHA's exact-head tests.

---

## 2026-12-03 — Clear pending GNU metadata when skipping oversized PAX headers

- Parent main SHA: `840f3e7e76ff8bb232058603f050c3a4daf66f47`.
- Found a cross-extension stale-state bug in `get_header_tar()`: GNU L/K headers store pending name/link strings, but an oversized PAX x/g header skipped its payload without clearing those pending strings. The following unrelated member could inherit an earlier GNU name or hard-link target.
- Oversized PAX headers now free and null both pending GNU metadata slots before skipping, under the same GNU-extension feature guard as their declarations. Valid member paths and link targets are unchanged.
- Extended the host tar archive regression to place oversized PAX headers between GNU L/K metadata and their consumers. It verifies the next regular member keeps its own name and a later hard link uses its raw header target; the source checker enforces both cleanup operations.
- Exact-head BusyBox tar validation is pending. Previous host attempts passed the GNU89/ASan/UBSan policy unit and parser source check but stopped at the full BusyBox host build; the latest workflow now uses a minimal tar-only configuration and requires exact-head verification.

---

## 2026-12-04 — Point UPnP lifecycle check at its defining translation unit

- Parent main SHA: `3e146398400c7ee0b8f6bc98b5c1443361918f18`.
- Process lifecycle #47190554128 reached the new lock-order assertion and failed because the checker searched `services.c`, while the public `start_upnp()` wrapper is defined in `services_ex.c` (already loaded as `lifecycle_services_ex`). The production boot caller still routes through the lock-owning wrapper.
- Updated the source contract to inspect the actual defining translation unit. The earlier comment false-positive has already been narrowed to the forbidden `if (!is_upnp_run())` branch.
- The exact-head process-lifecycle regression must validate this checker correction; no runtime router claim is made.

---

## 2026-12-04 — Narrow UPnP boot checker to forbidden call expression

- Parent main SHA: `59a08069743a1c6597178d8aff3ea89612d00ee6`.
- Process lifecycle run #47188262268 showed the UPnP contract failed because the search string appeared in the C rationale comment; it did not indicate a remaining unlocked function call. Changed the assertion to reject the concrete `if (!is_upnp_run())` gate, leaving the lock-order and idempotence assertions intact.
- This checker-only correction requires its own exact-head process-lifecycle regression.

---

## 2026-12-04 — Serialize the boot-time UPnP start decision

- Parent main SHA: `aff969c4d623210299bbb5d105d92a14d120d876`.
- Found a boot race in `start_services_once()`: it called unlocked `is_upnp_run()` and skipped `start_upnp()` whenever the daemon appeared present. A concurrent `stop_upnp()` could acquire the lifecycle lock after that observation, stop the daemon, then release the lock; boot would still skip its start and leave UPnP down despite the verified boot-start policy.
- Removed the pre-lock presence gate. When boot policy permits UPnP, PID 1 now always calls `start_upnp()`; that public entry point acquires the existing cross-process lock, and `start_upnp_locked()` makes the decision from a fresh process inventory (already-running remains an idempotent success; UNKNOWN still fails closed).
- Extended `check_process_lifecycle_integration.py` to require the serialized boot call and confirm the locked start path retains its running-daemon no-op. Exact-head process-lifecycle and XY-C1 Actions are pending; no local checkout or router runtime test is available.

---

## 2026-12-04 — BusyBox archive audit checkpoint

- Main parent: `8feef4a33f8b8ba83ae59c4ee72d088eeebfacd8`; frozen backup: `72f4f157a084f8184b9597ca5bf334b8080e5807` (unchanged).
- Exact-head completed push workflows: MiniUPnP select descriptor bounds regression #47187537552 PASS; 802.1x event-loop signal and descriptor safety #47187537406 PASS; AI handoff documentation contract #47187537396 PASS; MiniUPnP UDP datagram receive framing regression #47187537326 PASS; MiniUPnP NFQUEUE SSDP packet framing regression #47187537517 PASS.
- XY-C1 #47185476702 status: PASS; jobs=[{"name":"Cross-build XY-C1 firmware","status":"completed","conclusion":"success"}]; selected steps=[{"name":"Detect firmware production input changes","status":"completed","conclusion":"success"},{"name":"Build XY-C1","status":"completed","conclusion":"success"},{"name":"Verify TRX output","status":"completed","conclusion":"success"},{"name":"Run actions/upload-artifact@cf430e030ddbb5b0abf93d22962f4752f3646cd9","status":"completed","conclusion":"success"},{"name":"Report host-only validation","status":"completed","conclusion":"skipped"}]. Do not claim L3 unless Build, TRX verification and artifact upload all pass.
- BusyBox archive extraction audit found existing absolute/parent path, symlink-parent, hardlink-source and overwrite checks. PAX/GNU long-name effective-path override tracing remains the next investigation; no source defect is claimed at this checkpoint.

---
## 2026-12-04 — Refresh handoff after VPN/Redsocks and verify product build

- Main parent SHA: `52238b68e2884cc0a3f99715f374c80f08c3363b`; frozen backup: `72f4f157a084f8184b9597ca5bf334b8080e5807` (unchanged).
- Exact current-head push runs SUCCESS: MiniUPnP select descriptor bounds regression #47187316631 PASS; AI handoff documentation contract #47187316650 PASS; 802.1x event-loop signal and descriptor safety #47187316811 PASS; MiniUPnP NFQUEUE SSDP packet framing regression #47187316797 PASS; MiniUPnP UDP datagram receive framing regression #47187316726 PASS.
- XY-C1 #47185476702 for the product-source tree is PASS; jobs=[{"name":"Cross-build XY-C1 firmware","status":"completed","conclusion":"success"}]; build steps=[{"name":"Detect firmware production input changes","status":"completed","conclusion":"success"},{"name":"Build XY-C1","status":"completed","conclusion":"success"},{"name":"Verify TRX output","status":"completed","conclusion":"success"},{"name":"Run actions/upload-artifact@cf430e030ddbb5b0abf93d22962f4752f3646cd9","status":"completed","conclusion":"success"},{"name":"Report host-only validation","status":"completed","conclusion":"skipped"}]. No L3 claim without Build, TRX verification and artifact upload PASS.
- VPN lifecycle #47185295480 on `781db47` passed, including client route-lease policy/file/callback and VPN server peer-identity host tests.
- BusyBox tar path safety audit found existing absolute/parent/symlink-parent checks but did not yet prove a PAX/long-link bypass; next step is tracing effective header names and link targets through the final write path.

---
## 2026-12-04 — Refresh handoff and validation boundary at 6ec648b

- Main parent SHA: `6ec648b69cb351c293ad7b65ba7c58286cd15578`; frozen backup branch remains `72f4f157a084f8184b9597ca5bf334b8080e5807`.
- Exact 6ec Actions passed: Redsocks lifecycle #47185576458, workflow-size #47185576448, MiniUPnP NFQUEUE #47185576533, UDP #47185576457, select #47185576473, 802.1x #47185576464, and AI handoff docs #47185576444.
- VPN lifecycle #47185295480 on `781db47` passed, covering the route-lease policy/file/callback tests and the server peer-identity policy/source contracts.
- XY-C1 #47185476702 current source validation: PENDING; jobs=[{"name":"Cross-build XY-C1 firmware","status":"in_progress","conclusion":null}]; steps=[{"name":"Detect firmware production input changes","status":"completed","conclusion":"success"},{"name":"Build XY-C1","status":"in_progress","conclusion":null},{"name":"Verify TRX output","status":"pending","conclusion":null},{"name":"Run actions/upload-artifact@cf430e030ddbb5b0abf93d22962f4752f3646cd9","status":"pending","conclusion":null}]. No L3 claim unless Build, TRX verification and artifact upload all pass.
- BusyBox tar extraction safety was reviewed without a source change: existing checks reject absolute/parent paths and symlink/non-directory parents; symlink targets and hardlink paths are checked. No header/PAX bypass was confirmed in this pass, so the next task is to trace parser overrides to final extraction and prove a bypass before editing.

---
## 2026-12-04 — Keep Redsocks ipset probe errors fail-closed

- Parent main SHA: `516bf0563f0f6fd7f45906dad92af48d7d31f5a1`.
- Extended the stale-marker recovery regression to inject a failed `ipset list china` while the existing set and marker are both present. The rebuild path must then fail when the staging rename collides with the existing set, clean the private stage, and leave the active ipset, marker and firewall rules unchanged.
- Added a source-contract assertion for the injected probe error. The production stale-marker repair and its missing-set regression passed exact-head Redsocks lifecycle #47185476785 on SHA `516bf0563f0f6fd7f45906dad92af48d7d31f5a1`; this test-only follow-up requires its own exact-head run.

---

## 2026-12-04 — Recover Redsocks ipset when its marker outlives the kernel set

- Parent main SHA: `781db47e7ba1c8302d03e3d4540f1b076648126e`.
- Follow-up review found that the mode-0600 marker is a persistent hint, not proof that the kernel `china` set still exists. After an external ipset/netfilter reset, a surviving marker made `func_iptables()` skip set reconstruction and fail later while adding the `-m set --match-set china` rule.
- Added a live `ipset list china` verification before accepting the marker. A missing/unverifiable set is rebuilt from the already validated cache through the private staging helper; if the set actually exists but the probe cannot complete, the rename collides and fails before firewall cleanup.
- Added a regression that retains the marker, removes only the mock kernel set, and verifies that the set is recreated from the cache while the marker remains. The prior exact-head Redsocks shell regression and source checker both passed on SHA `53bb22e82d3be072347936cae5297197abc65fec` (run #47184861717); exact validation of this follow-up is pending.

---

## 2026-12-04 — Reject non-contiguous VPN client route netmasks

- Parent main SHA: `53bb22e82d3be072347936cae5297197abc65fec`.
- Auditing the `add7ef` selector validation exposed a real gap: `inet_pton(AF_INET)` accepted a syntactically valid but non-contiguous netmask such as `255.0.255.0`. The existing test passed a NULL output pointer for that case, so it did not exercise the mask validator.
- Added `vpn_client_route_lease_ipv4_netmask_valid()` using the contiguous-prefix bit invariant; accepts `/0` and `/32`, rejects non-contiguous masks. Applied it to live `vpnc_rmsk` configuration and persisted VCL1 record validation so malformed journal data is not replayed.
- Corrected the regression to pass a valid `configured` pointer and assert `EINVAL` with output reset; added a serialized VCL1 record containing the same invalid mask. Extended the Python source contract and updated roadmap/handoff.
- Exact `2c6ae` VPN server lifecycle #47183188759, AI docs #47183188710, Process lifecycle #47183188773, Process inventory #47183188991 and NVRAM #47183188915 PASS. Exact `2c6ae` XY-C1 #47183188742 was still building; TRX/artifact pending.
- Exact `add7ef` XY-C1 #47181921265 later passed Build, TRX verification and artifact upload. Exact `53bb22` Redsocks lifecycle #47184861717 PASS after its fixture correction. Physical router L4 remains unverified.

---
## 2026-12-04 — Fix Redsocks ipset fixture argv handling after exact-head failure

- Parent main SHA: `568ef2f591868e24a1f9ecd37b36c2bb7349246e`.
- Exact-head Redsocks workflow #47184472300 failed in the host fixture after all earlier process/config/marker checks passed. The failure occurred when the newly exercised two-argument `ipset list SET_NAME` command reached the test double under `set -u`; its unconditional `$3` read aborted the script before the new staged-import assertions.
- Defaulted optional test-double arguments safely and added a source-checker assertion for the fixture contract. This is a test-only correction; the Redsocks production shell syntax check passed, but no product or lifecycle PASS is claimed until the exact-head rerun completes.

---

## 2026-12-04 — Preserve the active Redsocks firewall during ipset replacement

- Parent main SHA: `2c6ae28d803e9c8cf1e638903392532f92f2d047`.
- Confirmed a service-lifecycle failure path in `func_iptables()`: it removed the active PREROUTING/OUTPUT jumps and REDSOCKS chain before recreating/importing the referenced `china` ipset. A kernel allocation, malformed-entry, or ipset-add failure therefore returned an error after dismantling the working redirect policy.
- Added private `hash:net` staging-set construction. Every country-zone row is imported before the active set is touched; an existing referenced set is atomically swapped, while first boot renames the staged set. Marker-publication failure attempts to restore the previous set. Failed imports clean their stage and leave the prior set and firewall intact.
- A recovered country-zone cache now forces a live ipset refresh even when the marker file survived. Cache persistence is checked before firewall cleanup.
- Added shell regressions for injected mid-import failure with live-set/rule preservation, retry and atomic swap, cache-missing/marker-present refresh, and first-time rename; extended the semantic source checker. Exact-head GitHub Actions validation is pending at commit creation. No local checkout, MIPS build, physical-router test, or L4 claim is available.

---

## 2026-12-04 — Validate VPN server callback peer identity before down cleanup

- Beijing date: 2026-12-04 (UTC+8). Parent main SHA: `add7ef178280b8345a700e9f0d88f6f63230fd1d`.
- Found an asymmetric callback contract: up rejects missing `PEERNAME`, but down passed `safe_getenv("PEERNAME")` unvalidated to `%s`, remote-LAN ACL lookup and optional hook argv. NULL `%s` is undefined behavior; a NULL hook argument also prematurely terminates argv.
- Added `vpn_server_lease_peer_name_valid()` for nonempty, bounded and control-byte-free peer identities while preserving spaces supported by the lease format. Up/down callbacks share the validator. Invalid down identity now reports failure, skips peer-specific route deletion and custom hook dispatch, still attempts safe firewall permission removal, and retains the lease row for authenticated stop-owner replay using the persisted peer.
- Added GNU89 regression coverage for NULL, empty, spaced, maximum-length, overlong and control-byte names. Extended `check_vpn_server_lifecycle.py` with the callback/source contract and updated roadmap state.
- On exact `add7ef`, VPN server/client lifecycle #47181921397 PASS; AI docs #47181921429 PASS; workflow-size #47181921411 PASS; WAN route #47181922359 PASS; Process inventory #47181921671 PASS; HTTPD #47181921407 PASS; MiniUPnP UDP/NFQUEUE/select, 802.1x, firewall, DNSMasq, AP/router and PPP options PASS. XY-C1 #47181921265, NVRAM #47181921541 and Process umbrella #47181921883 remained pending at last poll.
- No local build or physical router test available. L4 remains NOT VERIFIED.

---
## 2026-12-04 — Reject incomplete VPN client remote-route selectors

- Beijing date: 2026-12-04 (UTC+8). Parent main SHA: `e1350aa8d6345d59637942506cfd025a3f25c2dc`.
- Confirmed the VPN client route journal and callback/stop/start-owner wiring already exist; corrected the roadmap and handoff to prevent repeating completed work.
- Found a fail-open input path in `vpn_client_route_lease_build_record()`: any invalid `vpnc_rnet` or `vpnc_rmsk` returned success and silently disabled the remote-subnet route. Missing optional selectors are now valid only when both strings are empty; otherwise both must be valid IPv4 literals. Partial/malformed pairs return `EINVAL` before route side effects.
- Added a GNU89 policy regression for empty pair, valid pair, either half missing, malformed address and invalid output pointer. Added an exact production-source/workflow contract script and wired it into VPN lifecycle regression.
- On `e1350`, WAN DHCP callback #47180380251, WAN route #47180381542, AI handoff #47180381438, workflow-size #47180381698 and Process lifecycle #47180380737 passed. XY-C1 #47180380185 remained in Build XY-C1 with TRX/artifact pending; no L3 claim for the two-argument DHCPv6 API yet.
- No local checkout/build or physical router was available; L4 remains unverified.

---
## 2026-12-04 — Fix DHCPv6 startup prototype and guard it in CI

- Beijing date: 2026-12-04 (UTC+8). Parent main SHA: `abeba1efc1925f2304656c9e0eb1703e469f3ed0`.
- XY-C1 run #47177676785 on product-source SHA `6047034` failed in `net_wan6.c` compilation: call/definition had `start_dhcp6c(char *, int *)`, but `rc.h:421` retained the old `int start_dhcp6c(char *)` declaration. Updated `rc.h` to the ownership-output prototype.
- Extended `scripts/check_dhcp6c_start_presence.py` and the WAN DHCP callback inline source contract to assert the new declaration and reject the obsolete one-argument prototype. The exact `abeba1` workflow fixes passed: WAN callback #47179838640, WAN route #47179838637, AI handoff #47179838633, workflow size #47179838523, MiniUPnP UDP #47179838683, NFQUEUE #47179838529, select #47179838443 and 802.1x #47179838433.
- XY-C1 #47179838596 for `abeba1` completed SUCCESS with Build/TRX/artifact steps SKIPPED because it contained no product-source changes. It does not validate the DHCPv6 source. New source commit requires full XY-C1 Build, TRX and artifact PASS.
- No local checkout/build or physical device was available.

---
## 2026-12-04 — Repair remaining DHCPv6 ownership source contracts

- Beijing date: 2026-12-04 (UTC+8). Parent main SHA: `702943f58b78eb9c68410c40bed2676807b22c38`.
- WAN callback #47178957107 on `098b298` failed late in the inline Python contract at `body(wan6_source, "start_dhcp6c(char *wan_ifname)")`; earlier policy tests and the standalone start-presence checker passed. Updated both `body()` signatures, all native-start call assertions and all tuple markers to the two-argument API. Added checks that ownership is initialized false and native rollback calls stop only under `if (dhcp6_client_started)`.
- WAN route status #47179179033 had all C regressions PASS but failed at Python line 1092 because an index from `native_dhcp6` was compared directly with one from `wan6_up`. Rebased the readiness/start ordering comparison to the same function-body origin.
- On exact `702943`, AI handoff #47179179022, workflow-size #47179179081, UDP #47179178921, NFQUEUE #47179179008, select #47179179140 and 802.1x #47179178982 PASS. Route #47179179033 failed as above. Source XY-C1 #47177676785 for `6047034` was still in progress; no new L3 claim.
- This slice modifies only workflow source-check contracts and handoff/log records; firmware production source is unchanged.

---
## 2026-12-04 — Update WAN route contract for DHCPv6 startup ownership

- Beijing date: 2026-12-04 (UTC+8). Parent main SHA: `098b2980d2418a5e09bb71460ae7cb69d1aeace2`.
- WAN route status #47177676910 on production source SHA `6047034` failed because the inline Python contract still indexed `dhcp6_start_attempted = 1;` and `start_dhcp6c(wan_ifname)`, both removed by the ownership-output API. Updated it to assert `dhcp6_client_started` initialization, the two-argument call, and rollback guarded by confirmed ownership.
- WAN callback follow-up #47178957107 after the multiline assertion fix in `098b298` was IN_PROGRESS at the last poll. DHCPv6 IA #47178237145 and AI handoff #47178237090 passed on `ad6ef5`.
- XY-C1 #47177676785 for source `6047034` remained at Build XY-C1; TRX and artifact upload had not yet completed. No new L3 claim.
- This commit changes a workflow contract plus handoff/log records only; no firmware source changed.

---
## 2026-12-04 — Align DHCPv6 startup source-checkers with rollback ownership API

- Beijing date: 2026-12-04 (UTC+8). Parent main SHA: `6047034b45ab26f858923ec6cff7b289922b9e9f`.
- Exact DHCPv6 IA run #47177676834 compiled and executed all GNU89/Werror/ASan/UBSan policy tests successfully, then failed because `scripts/check_dhcp6c_ia_publication.py` still searched for the removed one-argument `start_dhcp6c(char *wan_ifname)` signature. Updated the checker to the current two-argument production API.
- The WAN DHCP callback workflow uses `scripts/check_dhcp6c_start_presence.py`, whose source-order checker referenced `generation` before assignment. Reordered the preflight → generation → launch extraction and added explicit checks for this-attempt-only rollback ownership. No firmware source changed.
- At the last exact-head poll, WAN DHCP callback #47177676836 and Process inventory #47177676897 were IN_PROGRESS; XY-C1 #47177676785 was IN_PROGRESS. Other completed DHCPv6 IA host tests had printed PASS before the stale source contract failed. Corrected workflows and AI handoff validation must be checked on the resulting exact SHA.

---
## 2026-12-03 — Reconcile current handoff and exact-head CI state

- Parent main SHA: `489865e722c6d11bfa6d55b25ae636dff2200f45`.
- Current-head Actions all completed successfully: MDEV #47172767060; XY-C1 workflow #47172767071 (build/TRX/artifact steps skipped because no product source changed); MiniUPnP NFQUEUE #47172767337, UDP #47172767026, select #47172767097; 802.1x #47172767034; AI handoff #47172767044; workflow size guard #47172767105.
- Product-source SHA `67218c29a15e98cf6a9b81f1e4a1f4410486fbc6` has separate full XY-C1 run #47170529315 SUCCESS, including build, TRX verification and artifact upload. L3 remains valid for that unchanged product tree; L4 is NOT VERIFIED.
- Process #47172447214 and HTTPD #47172447386 completed SUCCESS on `07d9dee`; NVRAM boundary #47171875870 completed SUCCESS on `c4755ea`.
- Reviewed `init_router`, `init_bridge`, service startup aggregation, IPv6 boot setup and DNSMasq restart guards; no additional source defect confirmed. Next focused review is whether `is_upnp_run()` collapses process-probe errors before `start_upnp()`.
- Updated `SESSION_HANDOFF.md` to remove stale pending/failure instructions and record the exact next task. No firmware source changed.

---

## 2026-12-03 — Update remaining MDEV deferred-retry source contract

- Parent main SHA: 07d9deeae90ae67974797b52ecbabd2b2e69adc4.
- Exact MDEV #47172447118 passed the policy tests and `scripts/check_dev_init_boot.py`, then failed in the separate hotplug-publication source contract. That inlined copy still asserted the removed `init_signals();` call before alarm scheduling.
- Updated the final MDEV duplicate to require SIGUSR1 blocking before `init_signals(&usr1_handler_status)`, followed by the deferred-mdev alarm. No firmware source changed.
- HTTPD #47172447386, MiniUPnP regression runs, 802.1x and AI handoff passed on 07d9. Process #47172447214 was still in progress at last poll.
- XY-C1 #47170529315 completed SUCCESS on product-source SHA `67218c29a15e98cf6a9b81f1e4a1f4410486fbc6`: Build XY-C1, TRX verification and artifact upload all PASS. L3 verified for that source tree; physical L4 remains NOT VERIFIED.

---

## 2026-12-03 — Correct normalized whitespace in SIGUSR1 retry-order checks

- Parent main SHA: 008dcb9822bd55cfe519055dab6b4098e89e9652.
- MDEV #47172087274 failed at line 707 because `loop_compact` is produced with `" ".join(loop.split())`, but the new retry-order contract searched for whitespace-free tokens.
- Updated all four duplicated copies to use the actual single-space-normalized tokens while preserving the intended ordering: SIGUSR1 block → handler installation → deferred-mdev alarm scheduling.
- HTTPD #47172087229 passed on 008dcb. Process #47172087210 was still in progress. NVRAM boundary #47171875870 was still in progress on c4755ea. XY-C1 #47170529315 remains pending for source SHA `67218c29a15e98cf6a9b81f1e4a1f4410486fbc6`. L4 remains NOT VERIFIED.

---

## 2026-12-03 — Correct all duplicated SIGUSR1 retry-order contracts

- Parent main SHA: c4755ea7f163010edfc1b4e56902b0df797aeedb.
- Exact-head MDEV #47170926603 and Process #47170926618 passed the earlier SIGUSR1 whitespace assertion but then failed at `check_dev_init_boot.py:707`: an older duplicated contract still required `init_signals();` before retry-alarm scheduling.
- Updated all four duplicated copies to require the new sequence: block SIGUSR1, initialize handlers while blocked, then schedule the deferred mdev retry alarm. The existing retry-count assertion is retained.
- The new checker-only commit should retrigger MDEV and Process. Downstream NVRAM/HTTPD checker integration is at `c4755ea7`; its Actions had not yet been observed on that head. XY-C1 #47170529315 remains the exact product-source validation for source SHA `67218c29a15e98cf6a9b81f1e4a1f4410486fbc6`. L4 remains NOT VERIFIED.

---

## 2026-12-03 — Update NVRAM and HTTPD contracts for guarded SIGUSR1 setup

- Parent main SHA: 674960819ea0332a78d47e7498f8a35cd7dfc4b1.
- Exact Process run #47170529411 failed the NVRAM transaction audit because it still required the obsolete `signal_status=init_signals();` call, although PID 1 now blocks SIGUSR1 before handler installation and merges the per-signal result from `init_signals(&usr1_handler_status)`.
- Exact HTTPD run #47170529325 had the same stale `init_signals(void)` extraction signature and event-install assertion in two inlined source-contract blocks.
- Updated `scripts/check_nvram_transaction_boundary.py` and both HTTPD contracts to require block-before-install, capture the SIGUSR1 handler status, and allow unblock only when both statuses succeed. Existing deferred-mdev and router-ready gates remain checked.
- The 67218 product-source XY-C1 run #47170529315 was still in progress at last poll. The exact MDEV policy compile/test passed before its earlier static checker failure. No local checkout/build was available. L4 remains NOT VERIFIED.

---

## 2026-12-03 — Fix whitespace-sensitive SIGUSR1 checker assertions

- Parent main SHA: 67218c29a15e98cf6a9b81f1e4a1f4410486fbc6.
- Exact MDEV run #47170530464 passed the new GNU89/ASan/UBSan `pid1_signal_policy.c` compilation and execution, then failed in `scripts/check_dev_init_boot.py:465` because its raw extracted loop text contains a line break between the two `pid1_signal_usr1_unblock_allowed()` arguments. The source itself was correctly formatted and compiled.
- Updated all three duplicated boot-checker contracts to check the normalized `loop_compact` representation for helper presence and ordering. No firmware source or policy test changed.
- Exact Process run #47170529411 and XY-C1 #47170529315 on source SHA `67218c29a15e98cf6a9b81f1e4a1f4410486fbc6` were still in progress at this update. Rerun MDEV/Process after this checker-only fix; the XY run remains the required same-source Build/TRX/artifact validation. L4 remains NOT VERIFIED.

---

## 2026-12-03 — Keep PID 1 SIGUSR1 blocked until its handler is installed

- Parent main SHA: af19fc9394d48ebdfa439a9a5b4f7ad93f8c8500.
- `init_main_loop()` previously unblocked SIGUSR1 unconditionally after `init_signals()`. If event-mask setup or the SIGUSR1 `sigaction()` failed, the default terminating disposition could remain active; releasing SIGUSR1 could terminate PID 1 even though router startup was gated. The block also happened after handler setup, leaving a pre-install delivery window.
- Move the SIGUSR1 block before handler installation, preserve its individual status, and have `init_signals()` report the SIGUSR1 handler result separately from failures installing unrelated signals. PID 1 now releases SIGUSR1 only when both the block and matching handler setup succeeded; otherwise the release is skipped and router notifications stay disabled.
- Added a GNU89 `pid1_signal_usr1_unblock_allowed()` policy regression for success, handler failure, block failure and both failures. Updated all three duplicated `check_dev_init_boot.py` contracts and the MDEV workflow's inlined source contract.
- Exact-head MDEV/Process/XY-C1 Actions are pending at commit creation. No local checkout or compile was available. Previous L3 is confirmed only for product tree `348d8b7d9f778d9247b85f9dd0c77a1802f3bca0` / XY-C1 #47166028245; the new source tree needs its own Build/TRX/artifact pass. Physical L4 remains NOT VERIFIED.

---

## 2026-12-03 — L3 confirmed for the PID 1 header-trigger product tree

- Exact product-source tree: `348d8b7d9f778d9247b85f9dd0c77a1802f3bca0`.
- XY-C1 run #47166028245 completed SUCCESS on that exact product-source SHA. Job #144466237476: Build XY-C1 (step 43) PASS; Verify TRX output (step 44) PASS; artifact upload (step 45) PASS. L3 is confirmed for this tree.
- MDEV #47166027997 and Process #47166028127 passed the direct-include trigger contract. The later main commits changed only `SESSION_HANDOFF.md` and `dev_log.md`; they did not change firmware build inputs.
- Frozen backup remains `72f4f157a084f8184b9597ca5bf334b8080e5807`. Physical-router L4 remains NOT VERIFIED.

---

## 2026-12-03 — Checkpoint: exact-head checker runs passed; XY-C1 cross-build still running

- The latest code-bearing/product-source commit is `348d8b7d9f778d9247b85f9dd0c77a1802f3bca0`. Documentation checkpoint commits after it modify only `SESSION_HANDOFF.md` and `dev_log.md`; the firmware input tree is unchanged. Fetch the live main ref for the current head SHA.
- XY-C1 run #47166028245 targets product-source SHA `348d8b7d9f778d9247b85f9dd0c77a1802f3bca0`. Pre-build checks passed; Build XY-C1 is IN_PROGRESS; TRX verification and artifact upload remain PENDING.
- On 348d8, MDEV #47166027997 and Process #47166028127 passed the direct-include trigger contract. HTTPD #47166028113, USB #47166028132, AliyunDrive #47166028053, UDP #47166028103, NFQUEUE #47166028072, select #47166028209, 802.1x #47166028302, workflow-size guard #47166028121 and AI handoff #47166028204 passed.
- fbc8 documentation-only head Actions AI handoff #47167846282, NFQUEUE #47167846109, UDP #47167846212, select #47167846085 and 802.1x #47167846186 also passed.
- Frozen backup remains `72f4f157a084f8184b9597ca5bf334b8080e5807`. Do not claim L3 until matching product-tree Build/TRX/artifact all pass; L4 NOT VERIFIED.

---

## 2026-12-03 — Checkpoint: PID 1 firmware trigger contract passed; XY-C1 build pending

- Exact main/product SHA: 348d8b7d9f778d9247b85f9dd0c77a1802f3bca0.
- XY-C1 run #47166028245 targets this exact SHA. Firmware-input detector and production-input checks passed; Build XY-C1 remains IN_PROGRESS. TRX verification and artifact upload remain PENDING.
- MDEV #47166027997 and Process #47166028127 passed, exercising the new checker that verifies every direct `init.c` header is present in the XY-C1 push filter.
- HTTPD #47166028113, USB storage #47166028132, AliyunDrive #47166028053, UDP #47166028103, NFQUEUE #47166028072, select bounds #47166028209, 802.1x #47166028302, workflow-size guard #47166028121 and AI handoff #47166028204 also passed.
- Backup remains `72f4f157a084f8184b9597ca5bf334b8080e5807`; L3 is pending the exact run above; physical-router L4 remains NOT VERIFIED.

---

## 2026-12-03 — Close the XY-C1 path-filter gap for PID 1 headers

- Parent main SHA: c6d63cf08b254efe57a04d02eb499218385f60a7.
- Audited all quoted local headers directly included by `trunk/user/rc/src/init.c` against `.github/workflows/xy-c1-firmware-validation.yml` push paths. Six were missing: `gpio_pins.h`, `pid1_signal_policy.h`, `pid1_console_policy.h`, `init_mdev_config_file.h`, `nvram_device_node_policy.h` and `boot_device_node_policy.h`.
- Added those six paths so changing any direct PID 1 header triggers the cross-build. Added a source-checker contract that validates every direct include against the workflow path list; MDEV and Process invoke this checker and watch the checker file.
- c6 MDEV, Process, USB, AliyunDrive, NVRAM, HTTPD and related security/lifecycle Actions passed. XY-C1 #47162808551 passed Build/TRX/artifact for 13dff, but that SHA predates c6's child-reaper header change; no exact-c6 L3 claim is made. The workflow-file edit in this commit is expected to trigger a matching-head XY-C1 run.
- Physical router L4 remains NOT VERIFIED.

---

## 2026-12-03 — Retry PID 1 child reaping after unexpected waitpid failures

- Parent main SHA: 18e9eaba078eb9a159e15f4b77bbf32b15dee48c.
- Fix `pid1_signal_reap_available_children()`: negative `waitpid(WNOHANG)` results other than ECHILD now set `reap_pending`, instead of silently ending the drain. Existing main-context retry waits one second between retries, while ECHILD still means the drain is complete. This prevents an unexpected waitpid failure from losing the only wakeup and leaving already-exited children unreaped.
- Added regression for EIO -> pending -> successful exact-child reap -> ECHILD, and for failure without errno. Existing bounded EINTR and child-storm regressions remain.
- On checker-only parent 18e9, MDEV #47163185665, Process #47163185582, AliyunDrive #47163185701 and USB storage #47163185632 passed. Product-source XY-C1 #47162808551 remained in progress, so L3 is not yet confirmed. L4 NOT VERIFIED.

---
## 2026-12-03 — Fix compacted PID 1 environment gate assertion

- Parent main SHA: 13dff7ee72854509a0851cfdbeef9fbfec2c1776.
- Exact 13dff MDEV #47162808425 reached the environment assertions but failed because `loop.split()` never contains the combined token `if (!router_ready)`. Changed the check to slice normalized `loop_compact` and added a static check that errno is reset and captured immediately around each `putenv()` call.
- Exact 13dff HTTPD #47162808584, AI handoff, process lifecycle inventory, firewall, notification queue, timezone, DNS forwarder, MiniUPnP, 802.1x, emergency shutdown, AP/router mode, DNSMasq and workflow-size guard passed. Process fail-closed, AliyunDrive, USB storage, NVRAM, watchdog and XY-C1 remained in progress at last poll.
- Retest on this commit; exact product-source XY-C1 Build/TRX/artifact still required for L3. Physical L4 remains NOT VERIFIED.

---
## 2026-12-03 — Keep PATH fatal and optional PID 1 environment failures degraded

- Parent main SHA: cab3bc25abc851ae57ba55248c2faa966518e32e.
- Refined uClibc-ng `putenv()` handling so PATH is the single required environment entry. SHELL/USER/HOME failures are accumulated separately, logged and merged as DEGRADED without suppressing router startup. All entries continue to be attempted; the recovery shell retains its independent explicit envp.
- Added the required-environment count to the router result policy and regression coverage for optional-environment failure producing DEGRADED while preserving ready state.
- Exact cab3 MDEV #47160988887 failed at a duplicate readiness assertion in `check_dev_init_boot.py:401`; HTTPD #47160988852 failed at stale inline startup/ready assertions. Updated duplicate checkers and added source checks for required PATH versus optional environment semantics.
- Exact cab3 NVRAM boundary #47160989043 succeeded; several unrelated workflows passed. Exact-source XY-C1 #47160989028 was still building at last poll; no new L3 claim. L4 NOT VERIFIED.

---
## 2026-12-03 — Fail closed when PID 1 cannot publish its base environment

- Parent main SHA: 9e6153082e8024c7f93a9b1f68a6ad1634d4fa6c.
- `init_main_loop()` ignored all `putenv()` results while setting the base PATH/SHELL/USER/HOME environment used by subsequently started services. A failed assignment could leave service command execution with an incomplete global environment while router initialization continued.
- Added `init_router_result_from_putenv()` to preserve the first failure, capture errno immediately for each assignment, use ENOMEM when a failing implementation leaves errno unset, and continue attempting independent environment entries. PID 1 logs the failure and gates both `init_router()` and `router_ready` on success of all entries.
- Extended `init_router_result_policy.c` with success, ENOMEM, errno-less failure and first-error-retention cases. Updated `check_dev_init_boot.py` and `check_nvram_transaction_boundary.py` to assert per-entry capture and the new environment gate. Firmware source changed; exact-head CI and exact-source XY-C1 build are pending. Physical L4 remains NOT VERIFIED.

---

## 2026-12-03 — Synchronize PID 1 cwd startup-gate assertions

- Parent main SHA: 4450b7e1d1947473676c7f44895a4e324f8c5f03.
- Updated 0 stale boot-checker assertion(s) and 2 stale NVRAM-boundary assertion(s) to require `directory_status == 0`, matching the production PID 1 gate added earlier. No firmware source changed.
- Exact parent Actions #47158607673 (PID 1 mdev), #47158607847 (Process inventory) and #47158607898 (AliyunDrive WebDAV) failed. The Process clock initialization policy test is a separate failure and remains to be diagnosed from its own step log.
- XY-C1 L3 must remain tied to exact product-source SHA `d90e0fb2d3d1df73984d947b0aebe74aa9925f0c`; physical-router L4 remains NOT VERIFIED.

---

## 2026-12-03 — Reconcile duplicate PID 1 router-init gate assertions and handoff wording

- Parent main SHA: 6afe558796fad6c01a78390e618f33cdbdf3b806.
- Exact 6afe PID1 mdev #47159454232 failed in `check_dev_init_boot.py:893`: another duplicated legacy assertion still expected the router-init gate without `directory_status == 0`. The same stale expectation appeared twice (around lines 893 and 1614); both copies now match the actual fatal chdir prerequisite.
- Exact 6afe AI handoff docs #47159454231 failed because its checker requires the literal rule `one atomic main commit`; strengthened the cross-session execution rule to state that explicitly.
- On 6afe, HTTPD #47159454294, MiniUPnP NFQUEUE #47159454284, MiniUPnP select #47159454387, MiniUPnP UDP #47159454242 and 802.1x #47159454338 passed. Process #47159454461, AliyunDrive #47159454308 and USB storage #47159454376 were in progress at last poll.
- L3 remains verified only for product SHA d90e0fb2d3d1df73984d947b0aebe74aa9925f0c. No physical L4 validation.

---

## 2026-12-03 — Reconcile duplicate PID 1 router_ready checker assertions

- Parent main SHA: ac2ce36acf22d85ee3001ac4cf5b6033a3bb5397.
- Exact ac2 PID1 mdev #47158607673 (job 144439451378), Process integration #47158607847 (job 144439459065) and AliyunDrive WebDAV #47158607898 (job 144439453014) all reached the PID 1 boot-gating checker but failed on a duplicate stale source expectation at check_dev_init_boot.py:856. The valid source already gates router readiness on `directory_status == 0`; the checker still expected the pre-chdir expression.
- Found two stale duplicate assertions in check_dev_init_boot.py (around lines 856 and 1577). Updated both to include `directory_status == 0`, matching the earlier correct assertion. No production firmware behavior changes.
- Exact ac2 AI docs #47158607978, 802.1x #47158607887, MiniUPnP select #47158607710, UDP #47158607728, NFQUEUE #47158607753, USB storage #47158608051 and HTTPD #47158607888 passed.
- d90 XY-C1 #47154784815 passed Build, TRX and artifact upload: L3 is verified only for exact product-source SHA d90e0fb2d3d1df73984d947b0aebe74aa9925f0c. Physical L4 remains NOT VERIFIED.

---

## 2026-12-03 — Make the PID 1 chdir assertion a valid single-line Python statement

- Parent main SHA: 244019e7956a1e059972d82631f2a953f5aa0c70.
- Exact 244 PID1 mdev #47157813029 and Process integration #47157813004 both failed at check_dev_init_boot.py:457: the line-exact assertion had its optional message split onto the next physical line after a comma, causing SyntaxError: invalid syntax. Joined the condition and message on one line; the old orphaned regex fragment is already absent.
- Exact 244 MiniUPnP NFQUEUE #47157813012, 802.1x #47157812988, MiniUPnP select #47157812955, MiniUPnP UDP #47157812957, AI handoff docs #47157813271, USB storage #47157812964 and HTTPD #47157812879 passed. AliyunDrive WebDAV #47157813123 was still running at last poll.
- d90 XY-C1 #47154784815 completed SUCCESS including Build XY-C1, TRX verification and artifact upload; L3 is confirmed for product-source SHA d90e0fb2d3d1df73984d947b0aebe74aa9925f0c. Physical L4 remains NOT VERIFIED.

---

## 2026-12-03 — Remove residual PID 1 checker fragment after exact-head parse failures

- Parent main SHA: 8c6bf0dd3deec4d1be3830acbbd6849701f63efb.
- Exact-head 8c Process/mdev/AliyunDrive runs (#47157176644, #47157176485, #47157176868) failed at `check_dev_init_boot.py:1180` with `SyntaxError: unmatched ')'`. The valid line-exact assertion had already replaced the regex, but the old call's trailing `, loop),` and its message remained as two orphan lines. Removed only that fragment; the actual assertion is retained.
- Exact-head 8c USB storage #47157177129 and AI handoff docs #47157176714 passed after the previous fixes. HTTPD #47157176395, MiniUPnP NFQUEUE #47157176627, UDP #47157176545, select #47157176841 and 802.1x #47157176277 also passed.
- 8c XY-C1 #47157176527 passed host-only with Build/TRX/artifact skipped. d90 XY-C1 #47154784815 last observed `completed`; L3 for the d90 firmware source change is not yet asserted. L4 remains NOT VERIFIED.

---

## 2026-12-03 — Fix PID 1 checker syntax, storage checker indentation and mandatory handoff gate

- Parent main SHA: ba2e1662b14ff045725341f979c701357cd6d4e3.
- ba2e Process integration #47156122771, PID 1 mdev #47156122859 and AliyunDrive WebDAV #47156122805 all failed because `check_dev_init_boot.py:457` contained an unterminated regex string after an escaping mistake. Replaced it with an exact per-line predicate that rejects only a standalone unchecked `chdir("/");` call while allowing the valid result-capturing assignment.
- ba2e storage hotplug #47156122813 failed at `check_storage_safe_remove.py:1273`: the SmartDNS comment lost its initial comment marker, producing an indented plain-text line. Restored the comment; no production source changed.
- ba2e AI handoff docs #47156122741 failed because the handoff omitted the exact mandatory-checkpoint heading and wording required by `check_ai_handoff_docs.py`. Restored that section and the standard Active task heading.
- ba2e HTTPD #47156122863, MiniUPnP select #47156122709, NFQUEUE #47156122782, UDP #47156122819, 802.1x #47156122781, workflow-size guard #47156122803 passed. ba2e XY-C1 #47156122679 passed host-only and skipped firmware build/TRX/artifact; it is not new L3 evidence for d90 product source.
- d90 XY-C1 #47154784815 remained IN_PROGRESS at last poll. L3 for the PID 1 chdir production change is not yet confirmed. Physical L4 remains NOT VERIFIED.

---

## 2026-12-03 — Repair storage checker syntax and PID 1 chdir CI expectations

- Parent main SHA: d90e0fb2d3d1df73984d947b0aebe74aa9925f0c.
- USB storage #47154784860 failed parsing `check_storage_safe_remove.py:1172` because an FRP assertion had joined the daemon loop and an orphan assertion remained. Repaired the statement boundary, removed the orphan, strengthened TTYD startup-readiness/rollback and stop-status assertions, added `ttyd.sh` to push/PR path filters, and made the checker enforce that dependency.
- Process integration #47154785128 and PID 1 mdev #47154784952 failed in `check_dev_init_boot.py:457`: a substring-based negative check misidentified the valid `chdir_result = chdir("/");` assignment as a bare unchecked call. Replaced it with a line-anchored regex that rejects only a standalone statement.
- HTTPD auth/security #47154784867 failed at the embedded PID 1 router gate assertion; the matching `router_ready` expression was stale too. Both now include `directory_status == 0`.
- The preceding GNU89+ASan/UBSan PID1 policy tests and storage caller-graph tests passed on d90; the failures were stale checkers/static expectations. Exact-head reruns after this commit are pending.
- d90 XY-C1 #47154784815 was IN_PROGRESS at last poll. L3 remains verified only on prior product SHA `b5781612fb3e19ec6b66c6adfbfe7a75b31bc7c`; this repair changes no firmware source. Physical L4 remains NOT VERIFIED.

---

## 2026-12-03 — Gate router startup on PID 1 working-directory setup

- Parent main SHA: 72fd5af5026a0b7180cae7eefca4696ca372e7f7.
- Confirmed a boot-prerequisite result was ignored: `init_main_loop()` called `chdir("/")` and proceeded to `init_router()` regardless of failure. Running service initialization from an unexpected working directory can break relative-path assumptions and makes the deliberate root-directory transition ineffective.
- Added `init_router_result_from_chdir()` to normalize the syscall result, preserving errno and using EIO if a failure is reported without errno. PID 1 now captures errno immediately, logs a failed root-directory transition, and gates both `init_router()` and `router_ready` on successful `chdir("/")`. The independent PID 1 event loop and console recovery path remain available; `setsid()` was left unchanged because EPERM can be expected for an already-session-leading PID 1.
- Extended `init_router_result_policy.c` with success, ENOENT, EACCES and missing-errno fallback cases; expanded `check_dev_init_boot.py` to require error capture, logging and fatal router gate. Existing Process inventory workflow already compiles this test under GNU89 + ASan/UBSan and watches the changed source/header/test paths.
- USB storage exact-head run #47154055397 on parent `72fd5af5026a0b7180cae7eefca4696ca372e7f7` was IN_PROGRESS at last poll. No local checkout/build or hardware test available; exact new-head CI pending. Physical L4 remains NOT VERIFIED.

---

## 2026-12-03 — Align ttyd restart checks with its script-owned lifecycle transaction

- Parent main SHA: 77a415390ccd959eacffcfee37f97b726d044a1c.
- USB storage hotplug run #47152422507 reached the final source checker after the compiled RWFS mount selector regression and SCUTClient/MentoHUST restart assertions passed. It failed at the next stale C-wrapper assumption: `ttyd` validates `ttyd_enable`, stops in C only when disabled, and calls `/usr/bin/ttyd.sh restart` when enabled. The ttyd script holds one `pl_lifecycle_lock_acquire ttyd` lock around the stop→start dispatcher, preserves either stop or start status in `action_status`, releases the lock and exits with that status.
- Added `ttyd_script` to `scripts/check_storage_safe_remove.py` and a dedicated assertion for its mode gate, C dispatch and shell lock/stop/start status contract. Production C/shell code is unchanged.
- Repaired `SESSION_HANDOFF.md`: corrected three truncated LLTD/PID1/Process baseline SHAs, replaced the duplicated/garbled first-action tail with one exact next task, and recorded the current ttyd checker failure.
- XY-C1 #47150320062 on product-source SHA `b5781612fb3e19ec6b66c6ad6fbfe7a75b31bc7c`: SUCCESS; Build, TRX verification and artifact upload passed (artifact 15749192132, 12,920,191 bytes), so L3 is verified for that product-source tree. AI docs #47151015100, 802.1x #47151015024 and NVRAM audit #47150320494 also passed. Physical-router L4 remains NOT VERIFIED.

---

## 2026-12-03 — Align SCUTClient/MentoHUST restart checker with script-owned locking

- Parent main SHA: ed3c38a6364c0cccf538ca6d1a6aa0786a475bef.
- USB storage hotplug #47151015034 reached its final static checker after all preceding compiled and shell regressions passed, including the checked RWFS mount NVRAM selector test. It failed at the generic C restart-wrapper assertion for SCUTClient. The actual C wrapper correctly validates `scutclient_enable` and delegates exactly one `restart` or `stop` action to `scutclient.sh`; MentoHUST uses the same design. Each script holds one lifecycle lock across its stop→start dispatcher and exits with the original action status. The checker incorrectly expected C to split stop/start, contradicting script-owned lock ownership.
- Updated `scripts/check_storage_safe_remove.py` to verify configuration failure before side effects, the single delegated script action, script stop→start status propagation, and lock coverage across the transaction. No production C/shell code changed.
- AI docs #47151015100, 802.1x #47151015024 and NVRAM transaction audit #47150320494: SUCCESS. XY-C1 #47150320062 on product-source SHA b5781612fb3e19ec6b66c6ad6fbfe7a75b31bc7c: all host tests PASS (including RWFS selector); Build XY-C1 still IN_PROGRESS, TRX/artifact pending at last poll. Exact-source L3 is not yet verified; L4 NOT VERIFIED.

---

## 2026-12-03 — Restore the storage workflow event header for RWFS selector CI

- Parent main SHA: b5781612fb3e19ec6b66c6ad6fbfe7a75b31bc7c.
- Storage workflow run #47150314864 on this SHA failed before job creation (GitHub reported zero jobs). Cause: the workflow file lost its top-level `name:` and `on:` declarations when the path-filter sections were reassembled. Restored the full workflow from the valid parent version, then added the RWFS header/test path to both push and pull_request filters plus the checked selector test step.
- The new C regression is a one-line GNU89 compile command with `-Wall -Wextra -Werror`, followed by execution. This follow-up changes workflow and documentation only.
- AI handoff docs #47150320577 and workflow-size guard #47150319967 passed on the parent. XY-C1 #47150320062 completed all host tests including the expanded RWFS policy regression; Build XY-C1 remained IN_PROGRESS and TRX/artifact PENDING at last poll. Exact-source L3 remains pending.
- Physical-router L4 remains NOT VERIFIED.

---

## 2026-12-03 — Fail closed when the RWFS mount selector NVRAM read fails

- Parent main SHA: 5181343c6d31d7d151fa2fb120eda2a61fa39f8c.
- Confirmed source defect: `nvram_get_int()` is implemented through `nvram_get_()`, which returns NULL for both an absent key and any checked-get backend/read/close failure; `nvram_get_int()` maps both to 0. `mount_rwfs_partition()` treated 0 as “mount disabled”, silently leaving configured RWFS unavailable when the NVRAM backend or transaction lock failed.
- Changed RWFS startup to use `nvram_get_checked()` and a tested selector policy. Missing and empty values preserve the old disabled default; valid 0/1 are accepted; malformed values fail with EINVAL; negative backend results propagate the captured errno, falling back to EIO. Mount remains skipped only for a conclusively disabled setting.
- Extended `storage_rwfs_mount_policy.c` with missing, backend EIO, valid 0/1, whitespace, malformed and invalid-API cases; added a GNU89 `-Wall -Wextra -Werror` workflow step, push/PR path filters and source-contract assertions. Product source changes in `common_ex.c`; exact-head storage regression and XY-C1 build are pending. No local build or physical-router validation available.
- The preceding checker-only commit `5181343c6d31d7d151fa2fb120eda2a61fa39f8c` fixed quoted `pl_stop_named "$scutclient_exec"` / `"$mentohust_exec"` contract matching after USB run #47148700132. Its next exact-head run must also be reconciled.
- L4 remains NOT VERIFIED.

---

## 2026-12-03 — Match storage stop contract against quoted shell executable

- Parent main SHA: 768464c2952abb5c4df302fb9779c555f645b4d6.
- Exact USB storage hotplug run #47148700132 failed after the prior function-parser correction. The source correctly invokes `pl_stop_named "$scutclient_exec" 3 2` and `pl_stop_named "$mentohust_exec" 3 2`; the checker incorrectly searched for the variable without its shell quotes. Updated the source assertion to require the quoted expansion, retaining checks for stop-status preservation and lifecycle-lock coverage. No product source changed.
- AI handoff docs #47148700277 passed on 768464c2952abb5c4df302fb9779c555f645b4d6, including 100-record part-054 archive/index validation and 21 root records. MiniUPnP NFQUEUE #47148700687, MiniUPnP select #47148700303, MiniUPnP UDP #47148700173 and 802.1x safety #47148700267 also passed. XY-C1 #47148700372 workflow succeeded but correctly skipped Build/TRX/artifact because this SHA had no firmware inputs; L3 remains tied to product SHA 373cd143ac63dda17e187abb1d7cbb81b23ca7ea / run #47145547085.
- Exact-head USB storage and AI handoff Actions for this checker/doc follow-up are THIS COMMIT. No local checkout/build or hardware test was available; L4 remains NOT VERIFIED.

---

## 2026-12-03 — Repair storage checker extraction and rotate the root development log

- Parent main SHA: 65f645d09e18980469c5010c5980e71e1ecbbf58.
- USB storage hotplug run #47147136869 on 92662b0 failed in the source checker with `missing function definition: func_stop(){`. The shared `body()` extractor expects the function signature before the opening brace; this commit changes the SCUTClient/MentoHUST shell-function lookup to `func_stop()`, so the extractor owns brace discovery. Existing assertions continue to verify the RC wrapper, identity-bound `pl_stop_named`, stop-status propagation and lifecycle-lock coverage.
- The root log had 120 complete records. This commit moves the oldest 100 complete records into `docs/dev-log/2026/12/part-054.md` in chronological order, retains the newest 20 records, and prepends this entry. The index records the new shard's exact size and Git blob SHA.
- XY-C1 firmware run #47145547085 on exact product-source SHA 373cd143ac63dda17e187abb1d7cbb81b23ca7ea completed SUCCESS: Build XY-C1, TRX verification and artifact upload all passed (artifact 15748221674, 12,919,559 bytes). Main descendants through 65f645d09e18980469c5010c5980e71e1ecbbf58 changed only workflow/checker/documentation files, not firmware product inputs; L3 is verified for that product-source tree. Physical-router L4 remains NOT VERIFIED.
- Exact-head AI documentation and USB storage reruns are THIS COMMIT; no local full checkout/build was available. The prior AI documentation run #47147398161 failed because the root log reached 120 records; the rotation brings the root back within the 20–119 record policy. The prior USB failure is the checker signature issue fixed above.

---

## 2026-12-03 — Make the handoff checkpoint's context boundary explicit

- Parent main SHA: 92662b0dd139ac7bff79f753f574096cd08c1707.
- AI handoff docs #47147136873 failed at the exact-case requirement for the phrase `Before context exhaustion`. The checkpoint rule was present semantically but used lowercase wording; adjusted it to the exact required phrase without changing the rule.
- USB storage #47147136869 was still running through Transmission/Aria syntax checks; the new SCUT/MentoHUST shell-owned stop assertion had not yet been reached at the last poll. XY-C1 #47147136954 was building the current source tree.
- This is a continuity wording correction only. Exact-head AI/docs and storage Actions remain pending; L3 remains pending until XY-C1 Build/TRX/artifact completes; L4 is unverified.

---

## 2026-12-03 — Align handoff checkpoint and storage stop contracts with shell ownership

- Parent main SHA: b2c8cc0b0fa85d1ce85960068c6f3cb9c0c0a6b4.
- Exact LLTD workflow #47146224877 on b2c8: SUCCESS; GNU89/ASan/UBSan cross-process lock regression and source checker passed.
- Exact PID 1 queue workflow #47146224911 on b2c8: SUCCESS; internal restart_lltd_unlocked contract and public restart_lltd dispatch both passed.
- Process inventory/integration #47146224916 on b2c8 was IN_PROGRESS at last check; XY-C1 #47145547085 on product-source SHA 373cd was still building.
- AI handoff docs #47146224832 failed because the replacement handoff omitted the exact mandatory end-of-session accuracy checkpoint phrase. This update restores that phrase and the required handoff sections.
- USB storage #47145546839 on 373cd failed only because its old contract expected C-owned optional_daemon_stop_status() for SCUTClient, which now delegates to the locked scutclient.sh script. The revised checker follows the C-to-shell path and asserts identity-bound pl_stop_named, stop-status propagation and lock coverage. Storage workflow path filters now include both shell scripts.
- This slice changes regression/documentation contracts only; no firmware product source. No local full checkout/build is available; L4 remains NOT VERIFIED.

---

## 2026-12-03 — Correct LLTD and PID1 regression assertions after lifecycle lock split

- Parent main SHA: 373cd143ac63dda17e187abb1d7cbb81b23ca7ea.
- Exact LLTD workflow #47145546897: C GNU89/ASan/UBSan lock regression passed; source checker failed only because it searched for LLTD_LIFECYCLE_LOCK_FILE in the C test instead of the header (the header check already existed). Removed that misplaced test marker.
- Exact PID1 queue workflow #47145546984 failed at its inline restart body loop: after the lock split, stop_status belongs to restart_lltd_unlocked(), not public restart_lltd(). Added an explicit internal-worker case while retaining public notification dispatch through restart_lltd().
- These are test-contract fixes only; no production code changed. Exact-head LLTD, PID1, Process, XY-C1 and AI docs workflows must be checked again. L4 remains unverified.

---

## 2026-12-03 — Serialize LLTD RC lifecycle transactions

- Added a dedicated LLTD transaction lock, separate from lld2d's per-interface PID-publication lock. Public start/stop/restart serialize preserved readiness, identity and rollback logic; restart holds one lock across private stop/start.
- Added GNU89 ASan/UBSan lock regressions, source checker/workflow and Process/XY-C1 path filters. Corrected Process checker failures on a3ce by scoping ttyd ordering to its restart arm.
- Process #47143714343 FAILED on parent a3ce due the ttyd checker false positive; AI docs #47143714487 PASS. Prior XY-C1 #47139794929 passed Build/TRX/artifact only for pre-LLTD source 240a. Exact-head validation remains required; no local or hardware build claimed.

---

## 2026-12-03 — Scope shell restart-order assertion to the restart arm

- Parent main SHA: be87ff3471a819b3c54e3633b19216d9dc388116.
- Process workflow #47142572474 reached the shared RC integration checker after all prior process regressions, including the MentoHUST lock-root fixture, passed. It then failed in the SCUT/MentoHUST restart source contract: the assertion searched for func_stop/func_start in the entire case statement, so it incorrectly compared the earlier standalone stop arm against the later start text.
- Narrowed the order assertion to the restart arm itself and retained the fail-closed `if func_stop; then func_start` gate. This changes only the static test contract, not runtime scripts.
- AI handoff documentation #47142572245 passed on exact parent be87ff3471a819b3c54e3633b19216d9dc388116. PID 1 notification queue #47142135623 passed on a43d5c. Exact-head Process and file-size Actions are required for this correction. XY-C1 production-source baseline 240aebb... has Build/TRX/artifact PASS; L4 remains unverified.

---

## 2026-12-03 — Isolate MentoHUST lifecycle test lock root from runner /tmp

- Parent main SHA: a43d5c2724ef3329b980bd3f5070ad85670561b8.
- Exact Process workflow #47141882824 on parent bcad54d3d42c1627f3ec54f661353d13b585da79 passed the previously failing SCUT helper-name contract and advanced to check_mentohust(). It then failed because the MentoHUST harness invoked the real pl_lifecycle_lock_acquire helper without setting PL_LIFECYCLE_LOCK_ROOT; the helper correctly rejected GitHub runner's root-owned system /tmp for this unprivileged process.
- The MentoHUST fixture now points its lock root at its own already-created mode-0700 TemporaryDirectory, matching the SCUT fixture. Production lock validation, flock and inode checks remain enabled; no security check is bypassed.
- PID 1 notification queue #47142135623 passed on a43d5c2724ef3329b980bd3f5070ad85670561b8. XY-C1 firmware validation #47139794929 completed SUCCESS on product-source SHA 240aebb954b257448c77575f97f8c26c9d4634eb, including Build, TRX verification and artifact upload. This Process fixture correction still requires exact-head Actions. No local full checkout/build; L4 remains NOT VERIFIED.

---

## 2026-12-03 — Align PID 1 notification checker with locked shell lifecycle ownership

- Parent main SHA: `bcad54d3d42c1627f3ec54f661353d13b585da79`.
- PID 1 notification queue workflow #47139794538 on ancestor `240aebb954b257448c77575f97f8c26c9d4634eb` failed at the stale assertion that `restart_ttyd()` must stop in C, inspect `stop_status`, then call the C start helper. The same inline checker retained the former C-side optional-daemon stop/start expectations for SCUTClient and MentoHUST.
- Updated the inline checker to validate ttyd's checked mode read and delegation to `ttyd.sh restart`, and SCUT/MentoHUST's checked mode reads plus per-daemon shell-script start/stop/restart delegation. The C-owned vlmcsd and iperf3 contracts remain unchanged.
- No product source changed; the exact-head Process checker helper-name correction is present on this parent and its Process workflow #47141882824 was IN_PROGRESS at the time of this handoff. This PID 1 workflow change must trigger a fresh exact-head run. No local full checkout/build is available; L3/L4 remain unverified.

---

## 2026-12-03 — Correct SCUT/MentoHUST helper-name assertion in optional-app checker

- Parent main SHA: `73e40ed9e7ac1f7fbf777f2a7d61eb20422ff9cc`.
- Exact Process run #47141340777 failed after the SCUT/MentoHUST/ttyd shell regressions all passed. The new C delegation contract assembled the helper name as `scutclient_with_mode` / `mentohust_with_mode`, while the actual private C functions are named `start_scutclient_with_mode` / `start_mentohust_with_mode`. This was a checker typo, not a production failure.
- Corrected the assertion to include the `start_` prefix. The prior 240a architecture change and the already-validated shell lifecycle behavior are unchanged.
- AI handoff documentation #47141341131 SUCCESS on exact `73e40ed9e7ac1f7fbf777f2a7d61eb20422ff9cc`; Process inventory/lifecycle #47141340777 FAILURE on that exact SHA at the above assertion. The current XY-C1 firmware run #47139794929 is still IN_PROGRESS on the earlier firmware source SHA `240aebb954b257448c77575f97f8c26c9d4634eb`; it has not validated this checker-only update.
- No firmware source changed. The new exact-head Process run is required; no local full-checkout test is claimed. L4 remains NOT VERIFIED.

---

## 2026-12-03 — Align optional-app RC checker with script-owned lifecycle transactions

- Parent main SHA: `240aebb954b257448c77575f97f8c26c9d4634eb`.
- Exact Process run #47139794710 on this SHA failed in `check_optional_app_start_status.py::check_rc_optional_daemon_enable_reads`. The first stale assertion still required `optional_daemon_presence()` in the C startup body for ttyd. Commit `240aebb954b257448c77575f97f8c26c9d4634eb` deliberately moved ttyd's inventory/readiness/rollback into `ttyd.sh` under its process lifecycle lock, and likewise moved SCUT/MentoHUST stop/start/restart into their locked scripts. The same checker also still asserted the former C stop-then-start restart implementation for those two clients.
- Updated the checker to require the RC C wrappers to preserve checked enable reads and delegate start/stop/restart to their corresponding scripts, while the shell integration checker continues to assert real lifecycle lock acquisition/release, bounded readiness, targeted rollback, restart ordering and daemon FD closure. Kept the direct C postcondition/rollback assertions for `skipdbv2` and the separate LLTD/RStats contracts.
- No firmware production source changed in this slice. The Process inventory workflow #47139794816 on parent `240aebb954b257448c77575f97f8c26c9d4634eb` was SUCCESS; Crond #47139794418 and Logger #47139794854 were SUCCESS; Process integration #47139794710 failed only at the stale checker assertion described above. XY-C1 #47139794929 was IN_PROGRESS on the parent at Build XY-C1; exact TRX/artifact status remained pending. This checker repair still requires exact-head Process and AI-doc validation.
- No local full checkout was available. This update does not claim local execution; L3 remains pending and L4 NOT VERIFIED.

---

## 2026-12-03 — Isolate SCUT optional-start checker lock files from runner /tmp ownership

- Parent main SHA: `dcdd57c45bcb3dc573f1e9fe8c6c1eb970ffc1a9`.
- The auth-client checked-NVRAM shell regression was made independent of lock behavior by `dcdd57c45bcb3dc573f1e9fe8c6c1eb970ffc1a9`, and the exact Process workflow on that head advanced farther. It then failed in `scripts/check_optional_app_start_status.py::check_scutclient`: the test deliberately sources the real lifecycle helper, whose default lock root `/tmp` must be owned by the current effective UID. GitHub's unprivileged runner uses root-owned `/tmp`, so SCUT exited 1 at lock acquisition before the mocked launcher could return status 29.
- The SCUT checker now sets `PL_LIFECYCLE_LOCK_ROOT` to its already-created private `TemporaryDirectory` for this test case. The real flock/inode/ownership implementation remains exercised; only its configured test path moves away from system `/tmp`. No production behavior or security validation was weakened.
- Exact Process workflow #47138892318 on `dcdd57c45bcb3dc573f1e9fe8c6c1eb970ffc1a9` failed at this fixture-only environment mismatch after the checked-NVRAM shell regression passed. The separate process inventory workflow #47138892378 on the same SHA completed SUCCESS. Exact-head Process and AI-doc runs after this correction are required. XY-C1 #47138283898 on production-source SHA `231af0a2a15a5e0498309210b5046f80dac94b28` remained IN_PROGRESS at its Build XY-C1 step; TRX/artifact steps had not started.
- This is a CI checker fixture fix only; the crond production fix and its exact Crond workflow #47138283648 PASS remain unchanged. No local full checkout is available; physical-router L4 remains NOT VERIFIED.

---

## 2026-12-03 — Fail closed when crond cannot apply the configured timezone

- Parent main SHA: `0993132eec86fa6b0e68423b71c82c24620f0540`.
- `start_crond_unlocked()` called checked `setenv_tz()` as a discarded expression. That helper can return a positive error when the checked NVRAM read, TZ value validation or process-environment update fails. The scheduler could still launch with an inherited/default timezone while RC reported successful startup, allowing cron jobs to run at unintended local times.
- Crond startup now normalizes and checks the timezone result before `_eval()`. A setup failure preserves the positive errno, logs the refusal and returns without launching the scheduler; a missing NVRAM key retains the helper's existing successful empty-TZ compatibility behavior.
- Added GNU89 policy regressions for success, multiple positive errno values and unexpected negative status normalization, plus a source-order contract proving the timezone gate precedes launcher execution. Changed only `services.c`, the crond policy/test, the dedicated crond source checker, and this handoff record.
- Parent validation: Process lifecycle #47135931427 SUCCESS on `e0ee55b22de101aa47ce3667cb32e30bac0264e1`; AI handoff docs #47136466266 SUCCESS on `832ed68c914b8bbd4c6636e388b1eca7325688ad`; XY-C1 #47134312450 SUCCESS on firmware source-equivalent SHA `b6c72eae272304c8d2109bdba7abcfccc47d83e8` (Build, TRX verification and artifact upload passed). This slice changes production `services.c`, so exact-head crond, Process, AI-doc and XY-C1 results remain required.
- No local full checkout was available; host compilation, sanitizer tests and source contracts must be confirmed by Actions. Physical-router L4 remains NOT VERIFIED.

---

## 2026-12-03 — Restore mandatory handoff checkpoint contract after validator failure

- Parent main SHA: `e0ee55b22de101aa47ce3667cb32e30bac0264e1`.
- AI handoff docs #47135931057 failed on this SHA with one reported contract failure: `SESSION_HANDOFF.md` did not contain the mandatory checkpoint heading and the exact statement that the checkpoint is mandatory while document edits are conditional. The prior rewrite had also replaced validator-required current-state, active-task and verification-boundary headings with different labels. Restored the mandatory end-of-session accuracy checkpoint and canonical sections while preserving the true live main base, frozen backup SHA, active CI IDs and first next action.
- Process lifecycle #47135931427 on this parent was IN_PROGRESS at last poll. Its RStats checker update now targets `start_rstats_unlocked()` and asserts public start/stop/restart lock delegation; that source/test result remains pending.
- This is a documentation-validator repair, not a production-source change. The exact AI handoff docs rerun on the resulting SHA must pass; L3 firmware and L4 hardware remain NOT VERIFIED.

---

## 2026-12-03 — Align RStats integration contract with locked startup implementation

- Parent main SHA: `af8e7418faad541f798cfa0bd2945281e8bcd17e`.
- Process lifecycle run #47135051199 on `945817bfbc4c94d42d54eaa856600bc83d2267f3` completed FAILURE in `check_process_lifecycle_integration.py` at the optional-daemon contract: it attempted to locate checked `rstats_enable` and PID/readiness logic inside public `start_rstats()`. The RStats serialization change keeps these operations in `start_rstats_unlocked()`; the public start/stop/restart wrappers acquire the process-associated lock and delegate to their lock-held implementations.
- Updated the optional-start contract to inspect `start_rstats_unlocked()` and added explicit checks that all three public RStats operations acquire the lifecycle lock, delegate to their corresponding unlocked helper, and finish/release the lock. The prior logger-stop contract correction remains in the same checker.
- Process lifecycle run #47135465389 on parent `af8e7418faad541f798cfa0bd2945281e8bcd17e` was IN_PROGRESS when prepared and still contains this stale assertion; its result must be checked, but it cannot validate this update. No production source changed.
- The process workflow executes this checker and its push/PR path filters include it. Exact-head Process lifecycle Actions on this commit are the required L2 evidence. Target firmware L3 and physical hardware L4 remain NOT VERIFIED.

---

## 2026-12-03 — Check serialized syslogd/klogd stop wrappers in process integration

- Parent main SHA: `945817bfbc4c94d42d54eaa856600bc83d2267f3`.
- After the preceding mainline correction moved klogd and syslogd startup assertions onto their lock-held `*_unlocked()` implementations, review of the remaining process integration checker found the same stale assumption for single-daemon stop wrappers: it required public `stop_syslogd()` and `stop_klogd()` to contain `kill_services()` directly. The production entry points now acquire the shared logger lock, delegate to target-specific unlocked helpers, and release the lock while preserving the stop result.
- Updated the integration contract to validate lock acquisition, delegation and lock completion in each public wrapper, then verify the corresponding unlocked function targets only its named daemon and propagates `kill_services()` status.
- Parent exact-head Process lifecycle run #47135051199 was IN_PROGRESS when this change was prepared; its result must be checked but cannot validate this new checker change. Logger workflow #47134312416 and AI handoff documentation #47134312323 passed on ancestor `b6c72eae272304c8d2109bdba7abcfccc47d83e8`. No production code changed in this slice.
- Local full-checkout execution was unavailable. The updated Process lifecycle workflow on this exact commit is the required L2 validation; target firmware L3 and hardware L4 remain NOT VERIFIED.

---

## 2026-12-03 — Align lifecycle contracts with serialized RStats entry points

- Parent main SHA: 2835cb06b42e7507bb677e00e2e1dee28c3d0b6d.
- RStats was moved behind public cross-process lifecycle-lock wrappers: `start_rstats()` now acquires the lock and delegates to `start_rstats_unlocked()`; restart similarly delegates to `restart_rstats_unlocked()`. Its focused stability workflow initially failed on the stale test expectation and was corrected in 2835cb06b42e7507bb677e00e2e1dee28c3d0b6d.
- The exact 6f577f27 run still exposed two dependent stale contracts: the optional-daemon checker searched the public start wrapper for the NVRAM/PID identity checks, and the PID1 queue checker searched the public restart wrapper for the internal stop status. Both checks now target the lock-held implementation; lifecycle-lock semantics remain tested by the RStats-specific workflow.
- Exact-head reruns are pending. No production source changed in this contract-only slice.

---

## 2026-12-03 — Assert telnetd readiness timeout rollback in cross-service contract

- Parent main SHA: 994cf29f79ca1b2529df2a7981f043d70fe1729c.
- Process-lifecycle run #47128199482 reached scripts/check_optional_app_start_status.py after its compiled tests and SSH firewall checker; it failed on an obsolete telnetd direct-return expectation. Commit 994cf29 aligned the success-gate assertion.
- This follow-up also requires the explicit ETIMEDOUT call to telnetd_start_failure_recover() and rejects the obsolete ABSENT-only exit, covering the previously unasserted timeout rollback branch.
- Exact process-lifecycle rerun pending; no production source changed.

---

## 2026-12-03 — Align PID 1 queue contract with SSHD timeout rollback

- Parent main SHA: 47688d5f47d7caef113e9b9a048ffa30439a2159.
- The PID 1 notification queue workflow on 47688d5f47d7caef113e9b9a048ffa30439a2159 passed its compiled notification and SSHD policy regressions, then failed in its inline cross-component source contract: it still required the old direct ABSENT-only SSHD timeout return after `start_sshd_with_mode()` had been hardened to invoke `sshd_start_failure_recover()`.
- Updated that single stale expectation to require the targeted rollback call after `ETIMEDOUT` and to reject the removed direct ABSENT return. The separate process-lifecycle SSH firewall checker was already aligned on 47688; its exact-head run is still in progress.
- No production source changed in this slice. Exact-head queue workflow rerun pending.

---

## 2026-12-03 — Align PID 1 and SSHD lifecycle contracts with current rollback flow

- Parent main SHA: 04ea5926a2eb5bdba37674f54eba081e338e164e.
- Current-main PID 1 notification queue run #47127298888 passed its compiled C regressions, then failed because the inline checker found the first modem-rule restart gate instead of the later modem-type restart gate. The lookup now starts after the modem-type cache publication.
- Process lifecycle run #47127297112 passed the PPPoE relay, generic process-presence, detached-daemon and SSH firewall policy tests, then failed because check_sshd_firewall_status.py still expected the old ABSENT-only timeout return. The current production code correctly routes readiness timeout into targeted stop/rescan recovery; the checker now asserts that recovery and its ETIMEDOUT ordering.
- A separate HTTPD auth/security run #47127297645 had failed on a stale recovery-helper name; concurrent commit 04ea5926a2eb5bdba37674f54eba081e338e164e corrected the contract, and exact HTTPD security run #47127760440 passed.
- These are regression-contract corrections only; no production behavior changed in this commit. Exact-head reruns are pending.

---

## 2026-12-03 — Reconcile detached HTTPD after launcher failure

- Parent main SHA: 326551a937ab53a5ec321c123245a013536eacb7.
- `start_httpd_locked()` returned immediately when the `_eval()` launcher failed. HTTPD may have forked its detached listener before the launcher reports an error, so this bypassed the existing stop/rescan/publication path and could leave an active listener with stale `httpd_started` state.
- Generalized the startup failure recovery helper name and routed launcher errors through it. The same rollback already covers initial/retry waits and uncertain post-launch inventory; it sends a targeted stop, rescans the listener and keeps published state conservative if absence cannot be confirmed.
- Extended the existing HTTPD lifecycle workflow source contract to enforce launcher-failure recovery ordering; the existing GNU89 ASan/UBSan policy test remains part of that workflow. Exact-head results pending; no router runtime result claimed.

---

## 2026-12-03 — Roll back SSH daemon when detached startup misses readiness

- Parent main SHA: 4d0b5bfa75c84af89f35f392b5525722d9288160.
- `start_sshd_with_mode()` performed four detached-child probes and returned the failed ABSENT postcondition directly on timeout. Launcher, wait, and unknown-inventory errors already use `sshd_start_failure_recover()`; the timeout path alone skipped targeted stop and fresh identity scan, leaving a race for a late detached child.
- Timeout now uses the same rollback path, preserving `ETIMEDOUT` while stopping the selected SSH daemon and recording whether a fresh inventory confirms absence.
- Added an SSHD source contract and a focused GNU89 ASan/UBSan workflow reusing the existing SSH daemon policy regression. Exact-head results pending; no SSH runtime or router result claimed.

---



## 2026-12-03 — Correct the UPnP lifecycle checker translation unit

- Exact-head process lifecycle run #47212745231 on `2e2b35843eb022157aedcc9588cd23383aea37fe` compiled and passed the modem WAN status policy regression and `check_modem_wan_start_status.py`, then failed in `check_process_lifecycle_integration.py`.
- The checker located `start_upnp(void)` in `services_ex.c` but incorrectly searched the older `services.c` source buffer for `start_upnp_locked(void)`. The locked implementation is also defined in `services_ex.c`.
- Corrected the source-contract lookup to use the same `lifecycle_services_ex` translation unit. No production runtime code changed; the new exact-head process lifecycle run must pass this regression before the checker repair is considered validated.


## 2026-12-03 — Assert negative GNU base-256 mtime restoration end to end

- The current BusyBox tar host workflow #47213554070 passed every step on `d6e25a6e731cec022d516aaf828f90d5807c4e48`, including the base-256 sign-extension policy unit, parser source contract, host BusyBox build and archive integration.
- Review found the negative-mtime integration case only checked that file data extraction succeeded. That would not detect a regression where the parser accepted the archive but silently replaced the negative timestamp. The fixture now also requires the extracted member's mtime to equal `-1`, which verifies that the signed base-256 value reached the filesystem timestamp path.
- Re-run the complete exact-head BusyBox tar regression for the new test commit. This is host validation; MIPS/uClibc firmware and router runtime remain separate.


## 2026-12-03 — Validate fixed-width legacy TAR octal fields

- Replaced the legacy `strtoull` octal conversion with `bb_tar_octal_field_to_ull()`, which scans the complete fixed-width field, accepts leading spaces and trailing NUL/space padding, rejects signs and non-octal bytes, rejects digits after padding, and checks unsigned overflow.
- Removed the parser's `str[len] = '\\0'` write. The TAR header buffer is now left intact; the code no longer needs to parse numeric fields in reverse order or save/restore the neighboring prefix byte around device-number decoding.
- Added GNU89 policy tests for valid padding, all-padding zero, ULLONG_MAX, overflow, signs, invalid octal digits, digits after both space and NUL padding, and preservation of the following byte. Added archive-level regressions for `+1`, `1 7`, and `1\\0 7` size fields.
- The change is not validated until exact-head BusyBox tar extended-header Actions pass the unit compiler, source-contract checker, and host archive integration.


## 2026-12-03 — Reject TAR owner/device ID narrowing

- TAR header parsing previously retained GNU base-256 values as `unsigned long long` and assigned uid/gid and `makedev()` components directly to narrower target types. On 32-bit router builds, values above the target type could wrap to unrelated IDs or device numbers.
- Added checked uid_t/gid_t round-trip conversions and an explicit UINT_MAX bound for device components. Invalid metadata now fails closed before the file header is used for chown() or mknod().
- Added policy tests for the host's actual uid_t/gid_t width, device component limits and unchanged outputs on failure. Archive tests exercise base-256 uid=2^32 and gid=2^32 and require rejection before member creation.
- Exact-head BusyBox tar CI must pass before this slice is considered complete.


## 2026-12-03 — Validate device numbers for character and block TAR members

- The device-number parser was previously gated only by `tar.devmajor[0]`. A valid zero major encoded as an all-NUL field therefore bypassed parsing of a nonzero (or out-of-range) minor. Character/block members could silently become device 0:0 or reach `mknod()` with default metadata.
- Parse major/minor fields based on the device node typeflag (`3` or `4`) instead of testing the first byte of the major field. Both components now pass the checked unsigned conversion before `makedev()`.
- Added archive regressions for both character and block members with an all-NUL zero major and a base-256 minor of 2^32. They require the parser's explicit range diagnostic and verify no member was created.


## 2026-12-03 — Reject TAR mtime values that do not fit target time_t

- TAR header parsing previously assigned the 64-bit numeric value directly into `time_t`. On 32-bit router builds, positive base-256 timestamps outside the target range could wrap into a different (potentially negative) timestamp.
- Added a checked conversion that interprets the unsigned container's high-range values as the negative two's-complement timestamps produced by the signed base-256 decoder, preserves valid negative timestamps such as -1, and rejects values that do not round-trip through target `time_t`. Unsigned `time_t` targets reject negative archive timestamps rather than silently reinterpreting them.
- Added policy tests for negative timestamp preservation, LLONG_MIN/LLONG_MAX representability on wide vs narrow targets, and unchanged outputs on failures. Exact-head GNU89/ASan/UBSan tar policy and archive integration still need to pass before this change is considered validated.


## 2026-12-03 — Apply fixed-width validation to TAR header checksums

- The checksum path remained an exception after ordinary octal fields were hardened: two `strtoul(tar.chksum, ...)` calls accepted a leading plus sign and stopped at an embedded NUL without checking the remaining fixed-width bytes. Since the checksum field itself is excluded from the checksum sum, junk placed after that NUL could be silently ignored while the header checksum remained valid.
- Reused `bb_tar_octal_field_to_ull()` for all eight checksum bytes, retaining leading-space and trailing NUL/space compatibility while rejecting signs and non-padding bytes after termination. The legacy OldSun signed-byte checksum comparison remains unchanged.
- Added archive regressions that mutate an otherwise valid header to use a leading-plus checksum or a NUL followed by junk; neither member may be extracted.
- Exact-head BusyBox tar workflow #47216530593 on parent `0a93aeb757a4d91a0804c62a6af345b18b5afd2f` passed all host policy, source-contract and archive integration steps. The checksum hardening requires a fresh exact-head run.


## 2026-12-03 — Validate PAX record lengths before narrowing to unsigned

- `process_pax_hdr()` assigned `bb_strtou()`'s `unsigned long` result directly to an `unsigned` record length before checking it against the remaining bounded PAX payload. On 64-bit hosts, a declared length of `2^32 + 18` wrapped to 18 and could be accepted as a valid 18-byte `size=1` record, silently truncating the following member to one byte.
- Keep the parsed value as `unsigned long`, reject it against the remaining header bytes first, and only then narrow to `unsigned` for pointer arithmetic. On 32-bit targets, `bb_strtou()` already reports range overflow; on 64-bit host builds, the remaining-length check now catches the same malformed declaration.
- Added a GNU89 policy regression for values above UINT_MAX where the host type supports them, an archive-level crafted `4294967314 size=1\\n` record that must be skipped without changing the following member's contents, and checker assertions for the parse-before-narrow ordering.
- This parser hardening requires a fresh exact-head BusyBox tar workflow before being considered validated.


## 2026-12-03 — Keep HTTPD regression aligned with unsigned switch PVID output

- Exact-head HTTPD Authentication and Security run `#47218985785` on `7c87ec40d5fe4c3cccf8fa5a616c89e5bf78064c` passed the earlier checks, then failed in its cross-component switch source-contract step with `ValueError: substring not found`.
- The failure was a stale assertion in `.github/workflows/httpd-security.yml`: it still searched for `printf("%d\\n", arg);` after both switch PVID paths had correctly changed their `unsigned int arg` output to `%u`. Updated the contract to require the unsigned format and explicitly reject the old signed format while retaining the error-before-output ordering check.
- No production code changed in this follow-up. A fresh exact-head HTTPD workflow must pass before this checker alignment is considered validated.


## 2026-12-03 — Reject signed PAX record-length prefixes

- Follow-up review of `process_pax_hdr()` found that the record-length token was parsed directly by `bb_strtou()`. The wide-value bounds check already protects against narrowing overflow, but libc's unsigned conversion accepts a leading plus sign. PAX record lengths are unsigned decimal digits; `+11 size=1\\n` could otherwise be treated as a valid record and publish the size override.
- Added a first-byte grammar gate before `bb_strtou()`, with GNU89 unit coverage for valid digits and rejected signs/whitespace/NUL. The malformed archive regression places a signed-length PAX record before a normal member and verifies the later member is still extracted under its original name and contents.
- The updated BusyBox TAR workflow must pass the exact commit before this grammar hardening is considered validated.
