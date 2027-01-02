# 2027-01-02 — Enforce TLS verification for package source downloads

- A top-level `trunk/user` Makefile audit found 17 packages disabling HTTPS certificate validation with `wget --no-check-certificate`. Removed only that bypass flag; retained each source URL and existing wget retry/timeout behavior.
- Added a standard-library checker, unit tests, and a focused GitHub Actions workflow. The checker audits every direct package Makefile for wget `--no-check-certificate`, `--insecure`, and curl `-k`.
- Exact-SHA checks pending. No firmware C source changed; no local repository checkout/build is claimed; physical-router L4 is NOT VERIFIED.

# 2027-01-02 — Pin non-empty Transmission tar validation in tests

- Parent main `8233fa85ca7a5920e5454f9bed3df8740f9a9596` added a full tar member-list temporary file and rejects zero-byte listings. The exact Transmission run #53320854703 then failed only because `tls_verification.sh` still expected the prior `tar -tJf "$temporary_archive"` command.
- Updated the TLS source contract to require a checked full listing and nonempty listing file. Extended `source_download.sh` with a structurally valid zero-member tar.xz fixture, expected rejection/preservation of the previous destination, and cleanup assertions for both `.download.*` and `.listing.*` files.
- The preceding AI handoff run #53320599675 failed because `REFACTOR_ROADMAP.md` was 131800 UTF-8 bytes against a 131072-byte cap. Condensed three already-closed entries while retaining product SHAs and firmware artifact IDs.
- Exact-SHA Actions are the validation gate; no local repo checkout or test execution is claimed. L3 is not applicable to this script/test-only change; hardware L4 remains NOT VERIFIED.


# 2027-01-02 — Make Transmission source downloads atomic and archive-validated

- Parent main: `c62c3844ae635654261ec7146d3cc44763f52a43`. The new Makefile change that restored certificate-verified HTTPS wget still wrote directly to the final `.tar.xz` and skipped any existing file. A partial or non-tar cache could therefore poison later builds.
- Added `download_source.sh`: HTTPS-only, rejects symlink/non-regular targets, reuses only archives passing `xz -t` and `tar -tJf`, downloads to a same-directory `mktemp` path, validates before atomic rename, and cleans every failed staging file.
- Added mock-wget regression for valid cache reuse, partial failure, valid-xz/non-tar response, prior-target preservation, verified retry, symlink victim protection, cleanup, and HTTP rejection. Updated the existing TLS source contract and workflow push/PR filters, syntax checks, and test steps.
- Static review completed. No local repo checkout was available, so the shell tests are not claimed locally; exact-SHA Actions must provide L2. Firmware L3 and hardware L4 are not claimed by this build-helper change.


## 2027-01-02 — Reconcile exact-SHA validation and session handoff

- Handoff base main: `1981ea83c2276a47f248936375a384f3eed22085`; frozen backup remains `72f4f157a084f8184b9597ca5bf334b8080e5807`.
- SoftEther atomic downloader: initial CI found a test harness bug (`mktemp` made a regular file); `0161fdc0f66aaaab4e68fba956b3a8d9e83d3574` switched to `mktemp -d`. Exact SoftEther #53318840043 and Process inventory #53318840045 passed.
- DHCPv6 callback ABA fence: GNU89 ASan/UBSan regression passed; exact product SHA `cbc2fd59dbef15b3595f1231e04467f88b2e82e8` had XY-C1 #53237712187 and both DBDC builds #53237712150 complete Build/TRX/artifact success. Integrated WAN DHCP callback #53309154093 passed on descendant `46bdee05e6b64f65b42005471664fee36ae48bea`.
- PPP IPv6 stale-down owner guard: product SHA `f9da8042885201c7ac0f9e165aefd1c2538a3312`; WAN DHCP callback #53309154093 and route status #53309572790 passed on descendants; f9da DBDC #53307893686 passed both board builds/TRX/artifacts. Its XY #53307893597 failed before Build due to a stale checker; aa20c3 XY #53309572845 was host-only. Latest main XY #53319607738 was pending at last poll.
- RT3352 scheduled wake fallback `ef08f6f27d1afdf682ac4d87405fdb0491072e71`: XY #53302076143 and DBDC #53302075994 completed Build/TRX/artifact; roadmap L3 closed. Guest dual-port disable cleanup L3 is also closed on `3805c1c801693a80c51aedcbac8ee31b2857108f`.
- APCLI selector migration and FRP snapshot audit remain complete. Physical hardware L4 remains NOT VERIFIED.


# 2027-01-02 会话记录

## 2027-01-02 — Repair stale WISP / STA-auto selector source contracts

- The production selectors in `bcb2f4a1949befa25e19a50be511e5bff764a517` now use `wireless_apcli_snapshot_binary_flag()` under their existing NVRAM transaction. Exact push runs exposed stale consumers in `check_guest_lan_isolation_status.py`, `check_modem_wan_start_status.py`, and `check_wireless_wisp_identity.py`; the C/policy regressions preceding those assertions passed.
- Updated each source contract to require the strict binary helper for WISP and STA-auto, and explicitly pin the active WISP reader to the same strict helper. Product C source is unchanged in this checker-only follow-up; exact Actions for its new SHA are the validation gate.
- On `bcb2f4a1949befa25e19a50be511e5bff764a517`, DBDC #53314560783 passed both board builds, RC/TRX verification and artifact upload. XY-C1 #53314560932 stopped at the stale source assertion before firmware build/TRX/artifact; XY-C1 L3 is not established. Physical L4 remains NOT VERIFIED.
- Next: verify all exact-head push checks for the checker repair, then continue AP-client/WISP consumer audit without redoing the completed FRP snapshot audit.


# 2027-01-02 — Make SoftEther source downloads atomic and self-validating

- Parent main: `db392c9b41a3b8e0c41df5449aab1cf4741b9c90`. The old Makefile downloader wrote wget output directly to final `SRC_NAME.tar.gz` and skipped downloads whenever any file existed. An interrupted transfer could leave a truncated cache entry that all later builds skipped.
- Added `download_source.sh`: require HTTPS, reject symlink/non-regular destinations, reuse only files passing `gzip -t` and `tar -tzf`, download to a same-directory private mktemp path, validate before atomic rename, and remove temporary data on failure.
- Added mock-wget regression for valid cache reuse, partial-transfer failure, malformed successful response, prior-target preservation, verified retry, symlink victim protection, cleanup, and HTTP URL rejection. Updated Makefile, staging source contract, workflow path filters/commands.
- No local checkout/build environment was available. Host regression and exact-source CI must establish L2; no firmware L3 or hardware L4 claim.



- main 起点/接力点：`8f2fbe11d5654a16a37a1510ee045fcbd08fe0e5`；备份分支：`72f4f157a084f8184b9597ca5bf334b8080e5807`。
- FRP：`a3891aabbde6ff109cb306c1af8a4e4cc7c6f301` 调整 watchdog cron 只读预检先于 config prepare 发布；回归测试覆盖 cron 失败不发布配置、prepare 失败不 teardown、成功路径顺序。
- Wireless: `5a93b2b9ef6858b78637e79cd9271a3c1066b29b` 修正 checker 的 compact 字符串匹配（空白压缩会作用于字符串字面量）；更早提交包括 schedule 读取错误分类和 guest schedule 七字段快照读取。
- WAN6：修复/迁移多个 callback-aware teardown source contract，避免旧的 public down helper 边界造成误报。
- 当前精确 main SHA 的关联 Actions：
  - Wireless radio state regression: completed/success (53313107301, undefined)
  - XY-C1 Firmware Validation: completed/success (53313107332, undefined)
- 后续第一项：审计 FRP 配置读路径的跨字段快照原子性，补可复现回归测试后再改代码。

---

## 2027-01-02 — Repair embedded AP-client selector workflow assertions

- Parent main: `2d735b4655385a1bd59e9e792c48e86874d74d1b`. The three standalone checkers had been aligned, but the large `wireless-radio-state.yml` still carried two older inline contracts expecting generic integer reads for WISP/STA-auto.
- Exact parent-SHA Wireless radio run #53316845767 completed the C/policy, EEPROM/LED, Ralink config, bridge and guest-LAN checks successfully, then failed in the embedded AP-client snapshot source contract. Updated startup and reconnect assertions to require the transaction-scoped binary reader and reject the old integer calls. Production C and standalone checker files are unchanged.
- Exact #53316845778 AI handoff passed; several MiniUPnP runs passed. Process lifecycle #53316845840, USB modem #53316845726, XY-C1 #53316845895 and Wireless restart marker #53316845748 were still running at last check. New exact-SHA Actions remain required.
- L1 static source-contract review is performed before this commit. No local checkout/toolchain was available, so no local workflow script execution or target build is claimed. Hardware L4 remains NOT VERIFIED.

# 2027-01-02 — Enforce binary parsing for AP-client WISP and auto-connect selectors

- Audited FRPC/FRPS configuration loading: `frp.sh` reads `frpc_enable`, `frps_enable`, and `http_username` via one `nvram get_snapshot_checked`; standalone `frp_script.sh` reads its role flags via one snapshot. The NVRAM CLI snapshot holds one transaction/lock generation, and existing FRP tests/checker cover the no-per-field-read contract. No FRP source defect was found; FRP lifecycle run `#53311021772` passed on `a3891aabbde6ff109cb306c1af8a4e4cc7c6f301`.
- Continued the strict-selector audit: WebUI fields `wl_sta_wisp`/`rt_sta_wisp` are 0/1 LAN-bridge/WAN-WISP dropdowns; `wl_sta_auto`/`rt_sta_auto` are 0/1 checkboxes. Five AP-client snapshot consumers still parsed these as arbitrary integers. They now use the existing transaction-scoped `wireless_apcli_snapshot_binary_flag()`: reconnect STA-auto, restart-start WISP/STA-auto, AP-client startup WISP/STA-auto, WISP configured identity, and active WISP identity. Mode selectors remain on the generic multi-valued parser.
- Added standalone and workflow source contracts requiring strict reads and forbidding generic integer reads at all five call sites. The existing binary-parser regression already covers absent/empty defaults, valid 0/1, and corrupt `-1`, `2`, `256`, and integer extremes. Pre-commit source matrix: PASS; compiler/Actions are pending for the new SHA.


- Exact Wireless run #53312960158 on a5e2c06d22ac40e8041f10207f8b5de78ec4032f progressed through the compiled radio-policy, EEPROM/LED, Ralink config, bridge, and guest isolation checks (all PASS), then failed at embedded source-checker line 645. A second, older assertion still required wireless_apcli_snapshot_int() inside wireless_radio_schedule_state_status_internal(); changed it to require the strict binary helper. Other integer snapshot assertions in the same block are for mode/apply/count, not radio selectors, and remain untouched.
- The earlier helper-shadowing TypeError is resolved: function_body() ran and all source checks up to line 645 passed. The exact new wireless run must be checked after this update.
- XY-C1 #53312960216 is still active at checkout, Build/TRX/artifact pending.


- Exact wireless run `#53312755298` on `5c9a1f11f0f9f050fe3bdcb7025d55ede22fd49c` passed its earlier radio/guest schedule snapshot step and all preceding policy regressions, then failed in step 8 at the newly added strict-snapshot source assertion with `TypeError: 'str' object is not callable`. The embedded checker had previously assigned a local string named `body`, shadowing its convenience function `body()`.
- Changed only the new strict-snapshot assertions to call the unshadowed `function_body()` helper, including the four-consumer loop. The watchdog exact run `#53312755231` passed after its stale parser assertion was corrected. XY-C1 `#53312755299` remains in progress; Build/TRX/artifact are still pending.


- Exact wireless workflow `#53312544713` on `5288528795821aefecded5755f615690acdff28f` failed at step 5, embedded assertion line 95: the combined `wireless_watchdog_schedule_snapshot_status()` contract still expected generic `wireless_apcli_snapshot_int()` for its `radio_key`. The separate radio-schedule assertion already expected the strict reader. Updated the combined watchdog assertion too.
- Exact watchdog workflow `#53312544671` failed at step 14 after all preceding scheduler/NTP tests printed PASS. `scripts/check_watchdog_ntp_lifecycle.py` also had a stale assertion at line 564 requiring the generic parser. It now expects `wireless_apcli_snapshot_binary_flag()`.
- These are checker-only mismatches from the f1 strict-reader production change; no runtime test failure was observed in these steps. XY-C1 `#53312544513` remained in progress at dependency installation; Build/TRX/artifact still pending.


- Exact wireless run `#53312289174` on `f1c70d74bafc0099c7d52a8fe34c02da18b1e558` failed at step 5 because the schedule source assertion still searched for `wireless_apcli_snapshot_int()` on `radio_key`. Exact watchdog run `#53312289021` failed at step 13 on the same stale marker. The production readers now deliberately use `wireless_apcli_snapshot_binary_flag()`; both workflow contracts are updated to require it.
- These are source-checker mismatches caused by the new strict consumer; no runtime regression was reported by these steps. The standalone wireless checker and the inline strict-radio contract already pin all four transactional consumers.
- XY-C1 run `#53312289062` was still at the ccache setup stage; DBDC run `#53312289326` was building both boards. Exact TRX and artifact verification are pending.


- A continued scan found four remaining `rt_radio_x`/`wl_radio_x` consumers still passing those keys through the general `wireless_apcli_snapshot_int()` parser: restart-start radio target, active WISP band resolution, radio schedule status, and the combined watchdog radio/guest snapshot. This bypassed the strict helper already added for direct MLME/manual reads.
- Added `wireless_apcli_snapshot_binary_flag()`, retaining the existing transaction and checked-value copy while using the strict binary parser. Migrated all four radio-key reads; mode, WISP, STA-auto and guest schedule integers retain their existing parsing semantics.
- Extended both the standalone source checker and the workflow's inline contract to require the strict snapshot helper and reject the old generic radio-key call pattern. Existing binary-parser unit tests cover corrupt values and preserve the generic guest/schedule compatibility test. Pre-commit source matrix PASS; exact-SHA wireless and firmware checks pending.
- iNIC checker follow-up `77dbdfd019d2c384344160c8692eb191909c30fb` passed run `#53311862939`. The wireless source-checker repair `d70df9c00ede979967e1bc4a85c4c301d4c62dc1` had its workflow queued at last check.


- Wireless radio run `#53311728519` on `1ed7ac123921a338afc3da3ba72c87a4fa4cefe9` failed in step 8, `Compile and verify radio state publication gates`. The GNU89 wireless policy regression itself printed PASS; the later embedded source checker raised `ValueError: substring not found` because it still searched for `wireless_radio_nvram_flag_status()` in the now-strict `manual_change_radio_status()` path.
- Updated the embedded contracts for manual preflight, manual failed-write readback, MLME state reader, radio-enable reader, and iNIC MII reader to expect the strict binary helper. The generic guest-schedule and notification-policy compatibility assertions remain on the legacy helper.
- The prior `04b45ca` wireless run failed on the same stale source matcher. This workflow-only repair triggers a fresh exact-SHA wireless run; production code is unchanged.


- Exact iNIC signal workflow `#53311639326` on `04b45ca6c84e1ab8244791856f94e524daaab2e2` failed its final source-contract step. Inspection found the stale assertion in `scripts/check_inicd_signals.py` still required `check_inic_mii_rebooted()` to call the legacy truthiness parser. That consumer now intentionally uses the strict binary parser; the checker is updated accordingly. The separate guest-schedule assertion continues to require the legacy parser, preserving its compatibility contract.
- No production source change in this follow-up. The exact wireless-radio, DBDC and XY-C1 builds for `04b45ca` were still pending/in progress when last queried; this new head must be checked for the iNIC and wireless reruns.


- Reviewed the newly queued wireless Actions for `04b45ca6c84e1ab8244791856f94e524daaab2e2` before relying on them and found a mistake in the added Python contract: it rejected the exact generic `"2" => enabled` assertion that must remain for guest/schedule compatibility. Replaced that contradictory negative check with an explicit compacted assertion of the existing legacy test, while keeping strict 0/1 behavior confined to the new binary helper and internal radio-state call sites.
- No production source changed in this follow-up. The `04b45ca` wireless-radio, DBDC and XY-C1 runs were queued/in progress when this was corrected; the new SHA's exact Actions must be checked.


- The shared `wireless_radio_nvram_flag_status()` intentionally retains historical truthiness for guest/schedule flags (its existing regression explicitly accepts `"2"` as enabled). However, `rt_radio_x`, `wl_radio_x`, and the internally-published `mlme_radio_rt`/band state are WebUI/internal binary selectors. These call sites previously interpreted any nonzero integer as radio-on, allowing corrupt persisted state to suppress a required transition or trigger iNIC recovery.
- Added `wireless_radio_nvram_binary_flag_status()` on top of the same checked parser, preserving missing/empty defaults and backend/malformed errors while rejecting values outside 0/1. Applied it only to MLME state reads, iNIC MII health checking, manual radio-state reads, and failed-write readback. Guest/schedule consumers remain on the legacy parser.
- Added boundary regressions for `-1`, `2`, `256`, `INT_MIN`, and `INT_MAX`, including missing/empty, valid 0/1, malformed input, and backend error behavior; the source checker pins all four production consumers and both manual-read paths. Pre-commit structural assertions: pending Actions.
- Previous exact results: LAN bridge `#53310958918`, WAN route `#53310958803`, WAN DHCP `#53310958687`, wireless radio `#53310958659`, and the LAN follow-up `#53310766985` passed on their recorded SHAs. XY-C1 `#53310959138` and DBDC `#53310958949` were still in progress when last checked; do not claim TRX/artifact completion from them.


- `full_restart_lan()` read `lan_stp` using the generic integer parser and later treated every nonzero value as enabled when restoring bridge STP. The WebUI selector exposes only `0`/`1`; corrupt values such as `2` or `-1` were silently accepted. The restart now validates the parsed value with the shared strict boolean policy and aborts preflight on an invalid selector, just as it does on a read failure. Missing values still retain the existing zero default.
- Extended `check_lan_restart_dhcp_stop_recovery.py` to pin read → parse → strict validation → failure gate, using the existing GNU89 boundary regression for the shared boolean policy. Exact-SHA LAN bridge and XY-C1 Actions remain to be inspected.


- Exact LAN bridge run `#53310531530` on `41f7f13af73f4fd34933e037853ab18875e40a65`: the GNU89 bridge/VLAN policy binary compiled with ASan/UBSan and printed PASS, but the source checker then failed with `NameError: compact is not defined`. The checker used a helper that does not exist in this script; replaced it with explicit whitespace normalization. The C policy regression itself passed.
- Follow-up review found another unsafe consumer of persisted radio state: `rc_bridge_init_inic_isolation_reset_required()` treated any nonzero `mlme_radio_rt` as radio-on and could clear iNIC switch isolation. It now requires strict `0`/`1` after a successful checked read; absent/down iNIC still bypasses the read, and read failures retain precedence. Added invalid `-1`, `2`, `256`, `INT_MIN`, and `INT_MAX` regressions.
- Pre-commit source-order assertions PASS. The previous `41f7f13` LAN run is FAIL due solely to the checker NameError; its compiled C policy regression PASS. Exact-SHA Actions and XY-C1 build/TRX for this production follow-up remain pending.


- Production fix: `rc_bridge_wireless_state_read()` consumed `rt_radio_x` and `wl_radio_x` through a full-integer parser but treated every nonzero value as enabled. The WebUI exposes only literal `0`/`1`; corrupt values such as `-1`, `2` or integer extremes could otherwise enter radio startup as enabled. Both bands now pass the shared strict boolean validator before their `mode_x` reads. Invalid state returns `EINVAL`, still closes the NVRAM transaction, and clears the whole snapshot before any bridge/switch side effects. Missing/empty values retain the existing disabled default.
- Added GNU89 policy regressions for both bands and the single-band MII path, including early-stop read counts, transaction close, cleared outputs and first-error precedence over a close error. `check_bridge_init_waits.py` pins the selector-validation order. Pre-commit source assertions: PASS; runtime/ASan/UBSan and exact-SHA Actions are pending.
- This production policy header is included in both LAN bridge regression and XY-C1 firmware input filters. Inspect the new commit's LAN bridge run and XY-C1 Build/TRX/artifact; do not reuse the workflow-only host pass on `aa20c3d` as a production build. Physical router L4 remains NOT VERIFIED.


- Exact run `#53309349578` for commit `e7ade2ba1ee87f049d977ea9a6efaa19e63af4c7` failed in the WAN route-operation source-contract job at the legacy extractor `body(wan6, "int wan6_down(...)")`. Its earlier route/bridge policy and compiled regressions passed; the failure is a stale source boundary introduced by the callback-aware core refactor.
- Updated this workflow to inspect `wan6_down_internal()`, assert PPP callback saved-owner read/match/stale return precede the global DHCPv6 stop, and assert the separate generic administrative snapshot follows that stop. The existing identity/read-failure and teardown ordering checks continue against the captured admin snapshot.
- This is workflow-only. Verify the exact head's route-status and XY-C1 runs; do not count the failed prior SHA as validation.

# 2027-01-02 — Separate callback-owner and administrative teardown contracts

- Parallel main commits `ca6969bc1231a93476a8fa4ff2a503bbdf5bab7c` and `69f8952ae4ff81e9502f916ae7654a007aefc6fe` independently advanced the WAN-DHCP/HTTPD workflow checks. Completed remaining stale assertions: WAN-DHCP now distinguishes the callback preflight snapshot from the generic administrative post-stop snapshot, parses the internal teardown in its second check, and retains the public wrapper presence check; HTTPD's second embedded PPP-down tuple now expects `wan6_down_for_ppp_callback()`.
- The contract asserts saved-owner comparison and stale return before the one global DHCPv6 stop; only matching callbacks proceed. Generic administrative shutdown still stops the client before reading teardown configuration.
- These are workflow-only changes. Exact-SHA Actions on the new head must still be inspected; previous failures were stale source contracts, not production C unit-test failures.

# 2027-01-02 — Update PPP IPv6-down caller contract for owner-aware teardown

- The exact-SHA IPv6 checked-read run `#53308053208` on `32457b6dd0648dfc11d2375428587d4fc0d14e31` passed all ten compiled sanitizer regressions and the PPPoE-MWAN integration tests; its final Python source contract failed only on the legacy assertion that `ipv6down_main()` call `wan6_down(ppp_ifname, unit)`. The production callback now correctly calls `wan6_down_for_ppp_callback()`; updated the assertion to pin that owner-aware wrapper.
- On the subsequent head, DHCPv6 IA and WAN DHCP runs also exposed stale source-boundary checks from the internal refactor. Those were independently aligned to `wan6_down_internal()` in checker follow-up commits `003adb7e3afaf74c3165dda7315b3f9f4e210295` and `bc3765a910c59dfcce995b6a716183217dfc4e4d`; recheck their new exact-SHA runs.
- HTTPD security workflow's DNSMasq inline source contract failed later in its step (all prior steps passed); it is an independent checker failure and is not being attributed to the WAN teardown fix. Root-cause it separately.
- No production source changed in this commit. Exact-SHA Actions are pending on the next main SHA.

# 2027-01-02 — Keep IPv6 teardown source checks aligned with callback-aware core

- Corrected the legacy teardown checker to inspect `wan6_down_internal()` after the refactor and to anchor the administrative stop-before-snapshot assertion to the generic path after `stop_dhcp6c()`. This preserves the old generic teardown contract while separately checking the callback-specific pre-stop owner gate.
- No production source changed in this follow-up. Exact-source IPv6 workflow #53307898010 was queued when this checker adjustment was prepared; check the replacement commit's own run rather than infer a result from the prior SHA.

# 2027-01-02 — Fence PPP IPv6-down callbacks by saved DHCPv6 owner

- Caller audit ruled out a separate logical WAN-unit mismatch: `ppp_wan_unit()` deliberately maps PPPoE-MWAN link names `wan0..wan254` to logical WAN unit 0. It did uncover a link-owner mismatch: each PPP callback carries its own `IFNAME`, while all links share one global DHCPv6 client and one saved `wan0_ifname6`. `ipv6up_main()` may move the shared client to a newer PPP link; a later peer-link `ipv6down_main()` previously stopped that global client and tore down the saved newer owner without checking callback identity.
- Added `wan6_down_for_ppp_callback()`: it reads the coherent saved-owner/service snapshot first, ignores a stale callback whose PPP interface does not match the saved owner, and only then stops DHCPv6 and performs teardown. Generic WAN administrative teardown keeps its prior stop-before-snapshot behavior. Added GNU89 owner-match regressions and exact source-order/caller assertions. Exact-SHA CI pending; do not count earlier SHA workflows.
- Production source parent: `09603a0792ec019f25f007b0f2d211cd60173e57`.

# 2027-01-02 — Correct watchdog scheduler source contract after guest-cache fix

- Exact SHA `07a402b03c13fe79eab1c5b406df7a0cd591b21e`: watchdog policy C regression passed, but `watchdog-signal-stability` failed in the source-contract step because an older assertion still required the pre-fix `if (!enabled) return;` implementation. The failure was isolated to this stale workflow assertion; earlier compile and policy-test steps passed.
- Updated the contract to require the new disabled-band branch and its guest-cache reset policy call. No production source changes in this checkpoint. Exact SHA Actions must be rechecked; the failed run belongs to the prior SHA and does not validate this correction.

# 2027-01-02 — Invalidate stale guest cache when a wireless band is disabled

- Production fix (THIS COMMIT): `watchdog_wireless_band_timecheck()` previously returned on `!enabled` before clearing the guest cache. When a radio-off request had been accepted while guest-ON was cached, disabling the band left stale guest state behind and could suppress the next guest-ON transition after re-enable. Disabled/off bands now invalidate the guest cache and its previous error state.
- Added a focused policy regression and an integration source contract requiring the disabled-band cache reset before the scheduler returns. Local GNU89 `-Wall -Wextra -Werror` ASan/UBSan policy harness: PASS. Full watchdog policy suite and source contract must be checked on the exact push SHA.
- Parent main before this change: `ab36312cfc3a72bd330966936e05254ea08b4c25`; this complete tree/commit is the source milestone (resolve THIS COMMIT to main HEAD on recovery).

# 2027-01-02 — Fix RT3352 scheduled radio wake when all VIFs are down

- Production commit `ef08f6f27d1afdf682ac4d87405fdb0491072e71`: `mlme_radio_rt_apply()` now uses `find_wlan_if_for_radio_control(0)` rather than the UP-only selector in the RT3352 MII build. This preserves the first registered DOWN VIF as a valid control endpoint after scheduled-off restart, while still preferring an UP VIF and failing closed if all candidates are absent.
- Added a semantic source assertion to `scripts/check_wireless_radio_control_error.py`. Existing GNU89 `wlan_ifname_lookup_policy.c` tests cover the registered-DOWN fallback and fail-closed no-interface cases; the caller contract connects that policy to the RT production path.
- Initial exact Wireless radio-state #53302076113 failed only because its embedded assertion still expected the old RT3352 preprocessor branch. Follow-up `f47168b2fb8b001ecad9e977aadfc8ebb8f9f25b` updates the assertion to require the shared radio-control selector; exact Wireless radio-state #53302184331 PASS.
- Exact product-source SHA `ef08f6f27d1afdf682ac4d87405fdb0491072e71`: NVRAM audit #53302076026, Process lifecycle #53302076081 and the associated AP/router, iNIC, 802.1X, process inventory, USB modem, wireless marker, HTTPD and watchdog regressions PASS. XY-C1 #53302076143 and DBDC #53302075994 were still IN_PROGRESS at the last poll (XY-C1 Build and both DBDC cross-builds active; TRX/artifacts pending). Firmware L3 is not yet claimed; router hardware L4 NOT VERIFIED. AI handoff run #53302844233 initially failed because REFACTOR_ROADMAP.md was 175 bytes above its 131072-byte cap; the new top entry has been compacted in this follow-up. Exact documentation validation is pending.

# 2027-01-02 — Close BusyBox killall firmware L3 validation

- Production SHA 3805c1c801693a80c51aedcbac8ee31b2857108f fixes killall procfs completeness: the scanner's own name match no longer substitutes for an independent non-init inventory witness. Exact BusyBox procps regression #53298854351 PASS.
- XY-C1 #53298854452 PASS on that exact SHA: Build, TRX verification and artifact upload; artifact #18466900939 (13,105,221 bytes).
- Wireless DBDC #53298854264 PASS on the same SHA: JCG-836PRO and JCG-Q10Pro each passed cross-build, DBDC RC/TRX verification and artifact upload. Artifacts #18466203733 (21,694,404 bytes) and #18465869124 (18,560,872 bytes).
- This closes the combined firmware L3 gate for the BusyBox change and the production source tree. Router hardware L4 remains NOT VERIFIED.

# 2027-01-02 — Keep FRP crontab preflight failure diagnostics in its regression

- Parent `b22d20a700f20eb6d440f1d2c950fa09fe77ea69`; commit `e058f754aa038a63266d466ab553a9d54e6e8962`.
- The FRP crontab test now captures logger output and prints it with the failing status if a valid watchdog preflight regresses. This does not change production behavior.
- Exact FRP asynchronous startup regression #53300065533 PASS on this SHA; process lifecycle inventory upload #53300065554 PASS.

# 2027-01-02 — Cover FRP server-only and fully disabled selector snapshots

- Parent `b0364b083710d6f2910611e5de99abfea1e95b85`; commit `b22d20a700f20eb6d440f1d2c950fa09fe77ea69`.
- Added boot tests for `frpc_enable=0, frps_enable=1` (FRP must still dispatch) and `0:0` (FRP must not dispatch). DDNSTO remains independently launchable in both cases.
- Exact process inventory/lifecycle regression #53299824874 PASS; process inventory artifact #53299824843 PASS.

# 2027-01-02 — Fix FRP crontab same-filesystem device validation

- Parent `f3d32340d68dd7facd0b5b8680b4f49dc790c171`; commit `72faac6add9ce216736444cdf26b891d8608e6a1`.
- The joined device comparison used a shell pattern containing `*:* `, which matched every colon-separated pair and rejected valid atomic crontab updates. Validate each device string as a non-empty decimal integer independently, then compare the two values for same-filesystem placement. The source checker now enforces both validations.
- The pre-fix exact FRP run #53298693335 failed at the valid-crontab preflight. Post-fix exact run #53298730579 PASS; process inventory #53298730737 PASS. The later exact e058 FRP run #53300065533 also PASS.

# 2027-01-02 — Make the FRP autostart fixture honor atomic enable snapshots

- Parent `3805c1c801693a80c51aedcbac8ee31b2857108f`; commit `9bbabcd582a36f7e1567d1f0e9792ea6316d5a5e`.
- Process-lifecycle run #53298854592 had failed because the shell NVRAM stub only supported `get_checked`, while the production launcher correctly uses `get_snapshot_checked -- frpc_enable frps_enable`. Updated the stub to return the same Base64 framing for all four selector combinations and to fail atomically when either selector read fails. Added an explicit `frps_enable`-read failure assertion.
- Exact run #53299248493 then reached the fixture test and exposed a second stale expectation for the old single-key log wording; corrected in the subsequent commit `49a5620d2c5542d9ea2e5a783ef86dc0395d56dc`.

# 2027-01-02 — Match the FRP test to the atomic-snapshot failure diagnostic

- Parent `9bbabcd582a36f7e1567d1f0e9792ea6316d5a5e`; commit `49a5620d2c5542d9ea2e5a783ef86dc0395d56dc`.
- Updated the FRP error test to expect the actual `FRP enable snapshot read failed (status=9)` diagnostic rather than the obsolete individual-key `nvram get_checked` diagnostic. The generic optional-launcher status assertion remains in place.
- Exact process-lifecycle #53299482661 completed PASS on this SHA; HTTPD #53299482697 and process inventory artifact #53299482600 PASS.

# 2027-01-02 — Require an independent procfs witness for BusyBox killall

- Parent main: `72faac6add9ce216736444cdf26b891d8608e6a1`; resulting commit: THIS COMMIT.
- `killall_by_name()` previously allowed its own matched BusyBox task to substitute for an independent non-init PID in the procfs completeness gate. An incomplete procfs mount showing only PID 1 and killall itself could therefore pass the gate and miss other daemons. Inventory completeness now requires a distinct non-init task, excluding the scanner; self-match remains only in the final result policy.
- Added a focused GNU89 policy regression proving that self-match does not establish inventory completeness while preserving the historical self-match success result after a complete scan. Updated the semantic source checker. Added XY-C1 and both-board DBDC production-build path triggers for `kill.c` and its policy header, plus trigger-contract tests.
- Focused local GNU89/`-Werror`/ASan/UBSan policy harness: PASS. Full checked-in host regression and exact-head Actions are required after publication.
- Exact-head BusyBox procps, Process inventory, XY-C1, and both DBDC target build/TRX/artifact runs: PENDING at commit creation. No L3/L4 claim for this SHA until those target gates pass; router hardware L4 NOT VERIFIED.

# 2027-01-02 — Persist failed IAPP restart retry in NVRAM fallback

- Parent: `5f0b4056baa347f4e1e2e67f8efdd3d966c8cd32`; commit: `6c0e6146f0b37f54d00e0fc76a2d5b2b2bf1d952`.
- The IAPP restart retry used only a private queue marker. If the marker could not be written, a later unchanged DHCP renewal could miss the failed ancillary restart. Added a temporary NVRAM fallback key; the retry reader now checks both records and treats errors/malformed values as pending. Both stores are updated independently, preserving the first failure status/errno.
- Added GNU89 policy coverage for fallback read/value semantics, update failures, both stores being attempted, clear behavior and first-error retention; static source contract updated.
- Exact SHA `6c0e...` WAN workflow exposed a stale caller-order assertion; the LAN DHCP policy compile/runtime regression passed before the checker failed. The checker was corrected in the following two commits.

# 2027-01-02 — Persist networkmap refresh retry and share dual-marker policy

- Parent: `6c0e6146f0b37f54d00e0fc76a2d5b2b2bf1d952`; commit: `40653ac05f70d6d32e776fec94e7c3250fe03ace`.
- Networkmap refresh also relied only on private/event markers. Added temporary NVRAM fallback key `lan_networkmap_retry`; the reader checks both marker names and fallback, fails closed on read/parse errors, and the writer attempts private marker plus NVRAM update independently.
- Generalized the dual-store callback and pending-state helpers for both networkmap and IAPP; updated GNU89 policy regressions and semantic source checker.
- Exact #53290827709 failed only because the checker referenced `networkmap_retry_pending` before its function-body assignment. The C regression step passed. Exact-SHA NVRAM audit #53290827649 passed 25/25, process lifecycle #53290827656 passed 162/162, and wireless radio #53290827678 passed 28/28. XY #53290827701 and DBDC #53290827732 remained in progress at last poll with no reported failures.

# 2027-01-02 — Correct LAN DHCP retry checker scope; exact host checks pass

- Parent: `40653ac05f70d6d32e776fec94e7c3250fe03ace`; commit: `3aa335667ff28d73193d2884dfdbd9d13a288812`.
- Removed the premature reference to `networkmap_retry_pending`; retained the equivalent source assertion after the checker assigns that variable from `c_function_body()`. No production C changes.
- Exact-SHA WAN DHCP callback #53290913666 PASS (40/40) and HTTPD #53290913711 PASS (52/52).
- XY-C1 #53290913674 completed SUCCESS in host-only mode, but Build/TRX/artifact were SKIPPED and no artifact was generated. Firmware L3 for the production C SHA `40653ac...` is still pending exact runs #53290827701 (XY-C1) and #53290827732 (DBDC).

# 2027-01-02 — Add legacy p910nd to USB printer group-stop rollback snapshot

- Parent: `57d8d9038304c46b84b92dd17206779db4a05ea4`; commit: `acc7e057134f2878e1f35c69533fc5c1ae688536`.
- `stop_p910nd()` owns legacy argv[0] `p910nd` and current per-port `p9100d`…`p9109d`, but the group-stop rollback snapshot captured only per-port names. A partial group stop could therefore remove the legacy default port-9100 daemon without recording it for compensation.
- Snapshot now checks executable-bound `p910nd` and maps it to the same port-zero rollback bit as `p9100d`. Added GNU89 rollback policy coverage, semantic source assertions and a dedicated Actions workflow.
- Exact run #53289007486 passed source contract and rollback policy test; process inventory #53289007435 passed. Later exact build gate belongs to the subsequent combined product source SHA.

# 2027-01-02 — Include legacy p910nd in port-zero startup preflight

- Parent: `acc7e057134f2878e1f35c69533fc5c1ae688536`; commit: `4750a5cc12a6869896bcd4ee3fa034ea7ca16d6f`.
- The port-zero launcher previously preflighted only current argv[0] `p9100d`, although the group stop path also owns legacy `p910nd`. A legacy daemon could be classified as absent and a duplicate TCP/9100 launch attempted.
- Added an alias-aware process-presence callback: current RUNNING wins; only current ABSENT permits scanning legacy `p910nd`; UNKNOWN/invalid observations fail closed with the original scan errno. Added GNU89 tests for RUNNING/ABSENT/UNKNOWN precedence, invalid states and errno retention, plus semantic source checks and Actions wiring.
- Pre-commit semantic review passed. First exact run #53289260413 failed only because its standalone test compile lacked the shared-header include path; dedicated repair is recorded in `ea1118a...` below. USB modem run #53289260343 exposed the same missing include path, repaired separately.
- Process lifecycle umbrella #53289260359 and inventory #53289260493 passed on this exact product source. XY-C1 #53289260420 (59/66) and DBDC #53289260342 (8/14 per board) were IN_PROGRESS at last poll; no firmware L3 claim.

# 2027-01-02 — Repair shared-header include path in USB printer regression workflow

- Parent: `4750a5cc12a6869896bcd4ee3fa034ea7ca16d6f`; commit: `ea1118a9f7edb27aaf7d25504f23293e10de9c0d`.
- Exact printer run #53289260413 showed the p910nd policy test could not find `process_inventory.h`; it resides in `trunk/user/shared/src`. Added that directory to the new dedicated USB printer test compile command.
- Exact run #53289326159 passed all steps: source contract, GNU89 ASan/UBSan group-stop policy test and p910nd alias identity/merge test. AI handoff #53289326154, workflow-size guard #53289326193 and HTTPD #53289326259 passed.

# 2027-01-02 — Repair shared-header include path in USB modem identity workflow

- Parent: `ea1118a9f7edb27aaf7d25504f23293e10de9c0d`; commit: `d52ab27d81c717ec875109494c5a1618df45d55b`.
- USB modem identity run #53289260343 failed at its p910nd policy test for the same missing `process_inventory.h` include path. Added `-I trunk/user/shared/src` to that workflow's existing p910nd test compile command.
- Exact run #53289402077 passed 41/41 with p910nd identity, USB printer executable identity, startup preflight and lifecycle tests passing. AI handoff #53289402061, workflow-size #53289402108 and HTTPD #53289402078 (52/52) passed.
- This commit changes only workflow configuration; the production C source is `4750a5c...`, whose exact XY-C1/DBDC builds remain the current L3 gate.

# 2027-01-02 — Confirm XY-C1 and dual-board DBDC firmware L3

- Parent main: bb1c54446f47bf6f7edbf031bfb1a3b49ac22e3d; result: THIS COMMIT (handoff/status checkpoint only).
- XY-C1 run #53287267988 on firmware source SHA 9f125cf6618fd326438a12532a5dbeb24d0b6090 completed SUCCESS: 67/67 job steps, Build XY-C1, TRX output verification and artifact upload all passed. Uploaded artifact: XY-C1-firmware-9f125cf6618fd326438a12532a5dbeb24d0b6090 (13,104,962 bytes).
- Wireless DBDC run #53287267905 on the same source SHA completed SUCCESS on both JCG-836PRO (BOARD_MT7615_DBDC) and JCG-Q10Pro (BOARD_MT7915_DBDC); both cross-builds, DBDC RC binary/TRX verification and artifact uploads passed. Uploaded artifacts were 21,693,886 and 18,560,208 bytes.
- Process lifecycle inventory #53287267874 passed; its source contract includes USB printer daemon startup/readiness and firmware-update rollback paths.
- Latest checker/host regression descendant #09e3072435ff8b61a911c7b25fac587497e36e82 has all 10 push-triggered Actions PASS. Wireless radio #53288097550 passed all 28 steps without skips, including GNU89 ASan/UBSan radio-policy regression and APCLI/WDS errno assertions.
- Historical exact 9f Wireless check #53287267799 failed because embedded Python checker source had an unterminated string (not firmware build); 1f/522 failures were stale WDS expectations. These were repaired and exact 09e run passed. Compare 9f to current main shows no production C source changes since the built product input; only workflow, checker, test and documentation updates. Firmware L3 is confirmed for XY-C1 + both DBDC boards; physical hardware L4 remains unverified.
- Next work: continue from a distinct caller-backed P1 RC/PID1 or service-lifecycle defect; don't repeat the already-finished startup recovery.

# 2027-01-02 — Wireless errno checker repair verified on exact SHA

- Parent main: 09e3072435ff8b61a911c7b25fac587497e36e82; result: THIS COMMIT (handoff/status checkpoint only).
- Exact SHA 09e3072435ff8b61a911c7b25fac587497e36e82: all 10 push-triggered Actions completed SUCCESS. Wireless radio #53288097550 passed all 28 steps with no skipped steps, including the GNU89/ASan/UBSan radio-policy regression and APCLI/WDS error-source assertions. AI handoff #53288097652, three other MiniUPnP framing/input checks, two remaining MiniUPnP parser/descriptor checks, 802.1X event-loop and HTTPD auth/security checks also passed on the exact same SHA.
- The two stale-checker failures were repaired in descendants: APCLI checker at 1f371391, WDS safe-conversion contract at 52218036, and missing compacted-token parenthesis at 09e307. Product C source was not changed by these checker repairs.
- Product firmware gate remains independent: XY-C1 #53287267988 and Wireless DBDC #53287267905 are still running on product source 9f125cf at the last poll; NVRAM #53287267947 was cancelled. NVRAM #53287501208 passed on checker-only descendant 820aaef. XY-C1 #53287501252 completed in host-only mode with Build/TRX/artifact skipped, so it is not L3.
- Next: inspect exact product-source XY-C1/DBDC workflow outcomes and continue only with a distinct, caller-backed P1 RC/PID 1 startup-result defect. No firmware L3 or physical hardware L4 is claimed.

# 2027-01-02 19:00 UTC+8 — Correct WDS checker compacted INT_MIN token

- Parent main: `52218036a3cc532e6da5aaf5f091cfdab31bffa7`; result: THIS COMMIT.
- Exact Wireless run #53287875133 on `52218036a3cc532e6da5aaf5f091cfdab31bffa7` failed at `scripts/check_wireless_radio_control_error.py:918`: the new WDS checker token was written as `ifsnapshot_status...`, but `compact()` preserves the opening parenthesis and the actual policy is `if(snapshot_status==INT_MIN)returnEIO;`. This is a checker typo, not a policy or regression failure.
- Corrected the expected token. The existing policy returns EIO for an INT_MIN snapshot, delegates negative result normalization to `wireless_radio_error_errno()`, and the regression already covers INT_MIN in both arguments.
- Pre-commit semantic assertions against the fetched production policy and regression sources passed. No C source or runtime behavior changed; exact-SHA Actions must validate the canonical checker.
- On product-source SHA `9f125cf...`, XY-C1 #53287267988 and Wireless DBDC #53287267905 remained IN_PROGRESS; NVRAM #53287267947 was CANCELLED. On `820aaef...`, XY-C1 #53287501252 completed host-only with Build/TRX/artifact skipped, and NVRAM #53287501208 completed SUCCESS. No L3/L4 claim.

# 2027-01-02 — Align WDS startup errno checker with safe normalization

- Parent main: `1f3713916da3498cfaf62dcfc175c0db643a6d1e`; result: THIS COMMIT.
- Exact SHA `1f3713916da3498cfaf62dcfc175c0db643a6d1e` passed the APCLI errno assertions, then failed at the WDS startup errno source contract. The checker still demanded `return -result_status;`, while the implementation correctly uses `wireless_radio_error_errno(result_status)` and separately maps a snapshot INT_MIN to EIO.
- Updated the checker to enforce the safe result converter and snapshot INT_MIN guard, and added explicit markers for both WDS INT_MIN regression cases already exercised in the GNU89 ASan/UBSan test.
- Pre-commit source/checker assertions passed; exact-SHA Actions required.
- Parent `1f371391...`: Wireless radio run #53287702863 failed at WDS source-contract drift after passing the preceding APCLI check. The test binary and earlier source contracts passed before that failing checker assertion.

# 2027-01-02 — Align AP-client errno checker with INT_MIN-safe conversion

- Parent main: `820aaef5afe214b1630b7f1bca4c3f15fd75b8ab`; result: THIS COMMIT.
- Exact SHA `820aaef5afe214b1630b7f1bca4c3f15fd75b8ab` passed the GNU89 + ASan/UBSan wireless radio policy binary and earlier source contracts, then failed in `scripts/check_wireless_radio_control_error.py:853`. The checker still required direct `return -primary_status;` and did not recognize the new `wireless_radio_error_errno()` converter used by the primary/cleanup error paths.
- Updated the checker to require the safe converter for both primary and cleanup negative statuses, preserving the raw -1 captured-errno and positive-errno checks. Added an explicit marker for the INT_MIN primary-status regression already present in `wireless_radio_policy.c`.
- Pre-commit source/checker string assertions passed. Exact-SHA Actions required.
- On parent `820aaef...`: AI handoff #53287501203 PASS; 802.1X #53287501190 PASS; AP/router #53287501395 PASS. Wireless radio #53287501248 failed at the stale checker. XY-C1 #53287501252 and NVRAM audit #53287501208 were IN_PROGRESS at last poll.

# 2027-01-02 — Repair wireless radio CI source assertion after exact-SHA failure

- Parent main: `9f125cf6618fd326438a12532a5dbeb24d0b6090`; result: THIS COMMIT.
- Exact SHA `9f125cf6618fd326438a12532a5dbeb24d0b6090` ran the new wireless radio policy C test successfully with GNU89, AddressSanitizer and UndefinedBehaviorSanitizer. The later HW-NAT source audit did not run to completion: an updated embedded Python assertion at the duplicate module-probe contract was missing the closing quote before `in "".join(...)`, yielding invalid Python syntax.
- Repaired the assertion string and added the missing direct regression that `wireless_radio_restart_status(INT_MIN, 0)` returns -EIO.
- The full Wireless radio Actions on this new commit must verify the embedded Python source audit, followed by all later source contracts.
- Other exact `9f125cf...` checks: AI handoff #53287267775 PASS; workflow size #53287267865 PASS; AP/router #53287267824 PASS; 802.1X #53287268073 PASS. XY-C1 #53287267988, Wireless DBDC #53287267905 and NVRAM audit #53287267947 remained IN_PROGRESS; no L3 conclusion.

# 2027-01-02 — Harden wireless radio errno/status normalization against INT_MIN

- Parent main: `fb6bffe7a97a578bb1de301f5dadb57e0baf1c40`; result: THIS COMMIT.
- NVRAM flag target/change readers and APCLI/WDS startup errno extractors could negate an arbitrary negative status; INT_MIN caused signed-overflow undefined behavior. Other negative-status helpers could propagate INT_MIN as an invalid RC error for later negation.
- Added convention-specific `wireless_radio_error_status()` and `wireless_radio_error_errno()`. INT_MIN maps to -EIO or EIO, while normal positive/negative errno conventions remain unchanged. Applied to VIF aggregation, checked NVRAM flags, module presence, rollback and sticky status merges, APCLI/WDS/iNIC startup, manual toggles and notifications. Raw -1 keeps the captured-errno path.
- Added focused INT_MIN regression assertions across the affected boundaries. Upgraded the radio-policy test to GNU89 + ASan/UBSan with halt-on-error and adjusted the embedded module-probe/manual-toggle source contracts.
- Pre-commit source/test/CI-contract assertions passed. The exact-SHA Actions run must provide the actual compiler/runtime verification.
- Parent `fb6bffe7...`: Wireless radio #53286113320 PASS; restart NVRAM #53286113374 PASS; 802.1X rollback #53286113377 PASS; NVRAM audit #53286113390 PASS; Process #53286113402 PASS; MiniUPnP UDP #53286113341 PASS. XY-C1 #53286113333 and Wireless DBDC #53286113460 were IN_PROGRESS at last poll.

# 2027-01-02 — Prevent INT_MIN overflow in wireless restart error normalization

- Parent main SHA: `e255c498e94d1a004f0d47aa9fb6289d66555c46`; resulting commit: THIS COMMIT.
- `wireless_restart_apcli_snapshot_operation_status()` and `wireless_restart_failure_errno()` negated negative callback statuses below -1. For INT_MIN that operation is undefined behavior. `wireless_restart_failure_status()` also propagated INT_MIN as an invalid negative-errno code; the status channel now normalizes it to -EIO.
- Added explicit INT_MIN guards with `<limits.h>` and a GNU89 regression covering snapshot normalization, negative failure-status normalization, errno extraction and first-failure errno propagation.
- Existing `.github/workflows/wireless-radio-state.yml` already tracks both policy and test in push/pull_request filters and compiles `tests/wireless_restart_policy.c` with GNU89, `-Werror`, ASan and UBSan. Exact resulting-SHA workflow verification is required.
- Parent `e255c498...`: USB modem WDM/NDIS run #53285800084 PASS, including modem module regression and source contract; AI handoff #53285800078 PASS. XY-C1 #53285800061, DBDC #53285800174 and NVRAM #53285800215 remained in progress at last inspection.

# 2027-01-02 — Guard USB modem module probe normalization against INT_MIN

- Parent main SHA: `30563f09fd7aa38034f488d019e66bad9eae1f7a`; resulting commit: THIS COMMIT.
- `rc_modem_module_unload_attempt_status()` and `rc_modem_module_load_group_verified()` normalize negative sysfs probe statuses by negating them. An INT_MIN callback result is outside the valid negative errno range and cannot be safely negated; the old behavior invoked signed-overflow undefined behavior on load, initial unload and post-unload probe paths.
- Added `<limits.h>` and explicit INT_MIN-to-EIO handling at all three sites. Added direct and batch regressions for the three paths, preserving normal -errno behavior and fail-closed group semantics.
- Existing `.github/workflows/usb-modem-identity-stability.yml` already runs `tests/modem_module_reload_policy.c` with GNU89, `-Wall -Wextra -Werror`, ASan and UBSan; it already tracks both changed source and test paths. Exact resulting-SHA Actions verification is required after publication.
- Parent `30563f09...`: WAN route #53285241399 PASS; NVRAM #53285241382 PASS; process inventory/lifecycle #53285241393 and #53285241422 PASS. XY-C1 #53285241463 and DBDC #53285241348 remained in progress; no target-build result inferred.

# 2027-01-02 — Preserve first errno in the boot TCP tweak batch

- Parent main SHA: `7981e76f7a856899873c8420feabe25f8836f821`; resulting commit: THIS COMMIT.
- `write_tcp_tweak()` returns the positive errno from `fput_int()` on ordinary sysctl failures, but `rc_tcp_tweaks_apply()` restored `errno` only when its first callback returned raw `-1`. Later successful writes clear errno and later failures replace it, so the caller received the first status with a missing or mismatched errno.
- The policy now captures the first failure's matching errno for positive status, raw `-1` (captured errno or EIO), and encoded negative errno. `INT_MIN` safely maps to EIO. It still attempts all independent TCP sysctl writes and returns the original first status.
- Added regressions for a positive first failure followed by later failures and by later successful writes, raw `-1`, encoded negative errno, and `INT_MIN`. Updated `scripts/check_network_sysctl_status.py` to enforce the production policy and test cases. The existing WAN route workflow compiles/runs this test with GNU89, Werror, ASan and UBSan.
- On parent `7981e76f...`, WAN route #53284887050 passed the pre-existing network/TCP policy suite and source checker; this new coverage requires a new exact-SHA WAN route run. No local MIPS build or hardware test.

# 2027-01-02 — Preserve first errno for every network sysctl callback status

- Parent SHA: 179dbf25fb1a5754d972b742bbe14fe04a01e0ab; resulting commit: THIS COMMIT.
- Reviewed rc_network_sysctl_apply(): it retained errno only when the first callback returned raw -1. If a callback returned positive EIO and a later callback set errno=EPERM, the helper returned the first status but leaked the later errno. Encoded negative errno results such as -ENOSPC and INT_MIN were also not converted safely into a matching errno.
- The helper now retains the legacy first return status while setting errno from that same first failure: positive statuses map directly, raw -1 uses captured errno or EIO, negative errno statuses decode as -status, and INT_MIN maps to EIO without overflow.
- Extended network sysctl regression coverage for positive-status errno precedence, encoded negative errno and INT_MIN; updated the source contract. Existing WAN-route workflow compiles and executes this test under GNU89/Werror/ASan/UBSan.
- On parent 179dbf..., WAN DHCP callback #53284739697 was in progress; AI handoff docs #53284739665 passed; HTTPD #53284739747 and workflow-size #53284739789 were running. Exact-SHA WAN-route CI for THIS commit remains pending; no local MIPS or hardware L4 claim.

# 2027-01-02 — Align WAN DHCP DAD contract with shared IPv6 executor

- Beijing time: 2027-01-02 18:25 UTC+8. Parent main SHA: 7045f489c02c7c6b170778a0210cd8c255b79af1; resulting commit: THIS COMMIT.
- WAN DHCP callback run #53284196528 on source SHA `7239bf38c1e374d3f13297290f8c90aa8f42afc4` failed at the embedded source-contract assertion requiring `return status;` in `control_if_ipv6_dad()`. The production function now correctly returns `rc_ipv6_conf_apply()`; this was stale CI contract drift, not a failed DAD regression.
- Updated `.github/workflows/wan-dhcp-callback-stability.yml` to load and verify `ipv6_global_conf_policy.h` and its test, require the production shared-executor call plus the two-failure first-errno regression, and add both files to the exact dependency tuple and symmetric push/pull_request filters.
- Pre-commit JavaScript source-contract checks passed: both filter events contain each dependency exactly once, the checker dependency tuple contains each exactly once, and the obsolete assertion is absent. No local firmware or host C build was run for this workflow-only correction.
- Exact-head WAN DHCP callback Actions for THIS COMMIT must be inspected after publication. On preceding main SHA `7045f489c02c7c6b170778a0210cd8c255b79af1`, IPv6 service-type #53284363390 and AI handoff docs #53284363443 passed; XY-C1 #53284363460 was pending.
- MIPS/uClibc L3 and router hardware L4 remain NOT VERIFIED.

# 2027-01-02 — Add IPv6 global configuration test paths to workflow contract

- Parent SHA: 7239bf38c1e374d3f13297290f8c90aa8f42afc4; resulting commit: THIS COMMIT.
- On the parent SHA, the IPv6 service-type job compiled and ran the newly added GNU89/Werror/ASan/UBSan IPv6 global configuration errno regression successfully, including the DAD two-failure first-errno case. All earlier C regressions and the main checked IPv6 service-type source checker passed.
- It then failed at the checker's final exact workflow dependency set: the workflow push/pull path filters now include `ipv6_global_conf_policy.h` and `tests/ipv6_global_conf_policy.c`, but `required_ipv6_workflow_paths` did not yet expect those two entries.
- Added the two exact paths to the checker’s required set; no production code or workflow changes in this follow-up. New exact-SHA IPv6 Actions are required to validate the correction.

# 2027-01-02 — Preserve first IPv6 DAD sysctl failure

- Parent SHA: f2086cfdf0631b41d38a73c0454f790a3cc4b985; resulting commit: THIS COMMIT.
- Found that `control_if_ipv6_dad()` attempts `accept_dad` and `dad_transmits` but only retains the first raw status. When both sysctl writes fail, errno can be overwritten by the second call, so WAN6 startup logs/restores a mismatched failure cause.
- Reworked DAD configuration to submit the requested writes to `rc_ipv6_conf_apply()`, which snapshots errno after each operation, normalizes `-1`/errno and `-errno`, tries every requested write, and returns the first failure with matching errno. Added invalid/empty interface validation.
- Extended `ipv6_global_conf_policy.c` with a DAD-specific regression where both writes fail with distinct errno values and the first cause must win. The IPv6 service-type workflow now compiles/runs this test with GNU89, Werror, ASan and UBSan; the source checker verifies production uses the shared executor and both expected sysctls.
- On parent `45740ae...`, Firewall Startup #53283907342, HTTPD #53283907349, AI handoff docs #53283907301 and workflow-size #53283907310 passed. New exact-SHA IPv6 workflow validation remains pending after this commit. No local MIPS/uClibc build or hardware test.

# 2027-01-02 — Fix Firewall Startup heredoc indentation

- Parent SHA: 45740aea745dbe9c95f3fde8009efb0a363c9c2f; resulting commit: THIS COMMIT.
- The Firewall Startup event on 45740 appeared as a failed workflow named ".github/workflows/firewall-startup-stability.yml" and GitHub exposed zero jobs. Inspection found the added router_init_compact assertion's continuation line had no indentation, unlike all surrounding Python in the YAML heredoc.
- Restored the required ten-space heredoc indentation on the assertion. No C source changes.
- On 45740, HTTPD Authentication #53283722743, AI handoff docs #53283722547 and workflow-size guard #53283722557 passed. Firewall validation must be checked again on THIS exact SHA. f4cabda XY-C1 #53283234469 and DBDC #53283234362 were still active at last inspection.

# 2027-01-02 — Point forwarding source assertions at init_router

- Parent SHA: bc5d38a980d733bdb1b52fb5d9263216f90456c7; resulting commit: THIS COMMIT.
- Firewall Startup #53283405790 on 72de1 failed at embedded Python line 286. The assertion used startup_compact, but that variable had been reassigned earlier to compact a different source function. Added a dedicated router_init_compact derived directly from the init_router body and made the forwarding-disable assertion inspect that value.
- HTTPD Authentication #53283234348 on f4cabda failed for the same semantic reason: it searched the boot service-start slice, but the IPv6 forwarding-disable branch is in init_router. Updated the assertion to inspect router_boot, the already extracted compacted init_router body.
- The first HTTPD correction in bc5d used boot_compact, which remained the wrong source range; this commit corrects the target to router_boot.
- bc5d exact-SHA HTTPD #53283531881 queued, AI handoff docs #53283531886 queued, workflow-size #53283531839 running at last observation. This commit must pass exact-SHA Firewall Startup and HTTPD runs before claiming source-contract success. Existing GNU89/Werror/ASan/UBSan IPv4 policy test remains passed; no MIPS/hardware L4 claim.

# 2027-01-02 — Fix multiline IPv6 setter assertion in HTTPD Authentication CI

- Parent SHA: 72de1cb9ec98097a5f0060e24ee76fb9e21af0bd; resulting commit: THIS COMMIT.
- Exact f4cabda HTTPD Authentication run #53283234348 failed in "Check firewall command status reporting": an embedded source check required the IPv6 forwarding setter to be formatted on one source line, while the errno fix intentionally split the arguments across lines.
- Updated the HTTPD embedded assertion to check whitespace-compacted boot source, matching the same correction made for Firewall Startup in 72de1cb9ec98097a5f0060e24ee76fb9e21af0bd.
- 72de1 exact-SHA AI handoff docs #53283405740 PASS; HTTPD #53283405802 was running; Firewall Startup #53283405790 queued; workflow-size #53283405825 in progress at last observation. This fix requires new exact-SHA HTTPD and workflow-size checks. No local MIPS build/hardware L4 claim.

# 2027-01-02 — Fix multiline IPv6 forwarding assertion in Firewall Startup CI

- Parent SHA: f4cabda8e145e1f3baeeadaf94631c28143b4682; resulting commit: THIS COMMIT.
- Exact-SHA Firewall Startup run #53283089520 on 486b8dc failed at embedded workflow Python line 286, not production compilation: its assertion required the IPv6 forwarding sysctl setter to appear on one source line.
- The source deliberately split the set_interface_conf_int IPv6 forwarding call across lines when adding errno capture. Replaced that stale assertion with an exact check against the already whitespace-compacted startup_compact source, consistent with other workflow assertions.
- No unrelated source changed. Exact-SHA run #53283234697 on parent f4cabda was queued at last inspection; this correction needs its own Firewall Startup run. Other f4cabda workflows were also largely queued; no new CI/L3/L4 claims.

# 2027-01-02 — Preserve forwarding-disable errno during firewall rollback

- Parent main SHA: `486b8dc51d5d414eb95da679170301bedc751238`; resulting commit: THIS COMMIT.
- The PID 1 firewall-rejection path already captures and normalizes IPv4/IPv6 forwarding-disable errno, but follow-up review found the shared runtime firewall rollback/recovery helper still aggregated the raw IPv6 sysctl result. A `-1` write failure could therefore be reported/restored as generic EIO.
- `firewall_disable_forwarding()` now clears stale errno, captures the operation errno and normalizes both IPv4 and IPv6 forwarding-disable results through `rc_service_start_status_with_errno()` before logging and first-error aggregation. The existing IPv4 policy also returns positive errno for raw `-1`.
- Extended `check_forwarding_control_status.py` to enforce this order for both rollback writes. The existing service-start errno regression covers the shared normalizer; the checker runs in Firewall Startup Stability CI.
- Exact SHA `486b8dc...`: Firewall Startup #53283089520 was running; IPv6 service-type #53283089498, WAN route #53283089858, XY-C1 #53283089534, DBDC #53283089441, HTTPD #53283089846 and handoff docs #53283089547 were queued. The IPv4 policy regression passed locally under GNU89/Werror/ASan/UBSan. Exact-SHA CI for THIS COMMIT must be checked; no local MIPS or hardware L4 claim.

# 2027-01-02 — Preserve forwarding-disable errno after firewall startup rejection

- Parent main SHA: `6ec24bf92a228bb97b590c6661679b6d490854b1`; resulting commit: THIS COMMIT.
- Found an errno-loss path in the fatal firewall containment guard. The IPv4 wrapper converted a raw `-1` writer result to generic `EIO` even when the writer had set a real syscall errno. The IPv6 disable branch passed a raw `-1` directly into status aggregation, then the final guard restored `EIO` instead of the underlying errno.
- `rc_ipv4_forward_apply()` now clears stale errno before the writer call, preserves positive status returns, maps raw `-1` to the captured errno (or EIO if absent), decodes negative errno statuses and handles `INT_MIN` without overflow. Added regressions for these cases and for positive-status precedence.
- On firewall rejection, PID 1 now captures errno immediately after both IPv4 and IPv6 forwarding-disable operations and normalizes each result through `rc_service_start_status_with_errno()` before diagnostics/first-error aggregation. The final fatal guard therefore restores a positive, meaningful errno.
- Exact `6ec24bf...` CI: IPv6 service-type #53282557732, Firewall Startup #53282557636, WAN route #53282557491, HTTPD #53282557641, AI handoff docs #53282557720 and workflow-size #53282557188 PASS; XY-C1 #53282557761 and DBDC #53282557181 were in progress at last inspection. The IPv4 policy test passed GNU89/Werror/ASan/UBSan locally; the source-contract and exact-SHA Actions for THIS COMMIT remain to be checked. No local MIPS build or hardware L4 claim.

# 2027-01-02 — Require forwarding containment before bridge setup for every unauthorized mode

- Parent main SHA: `62e21af37ac8371d97d202974709c9276fc72fb0`; resulting commit: THIS COMMIT.
- Follow-up review of the AP preflight exposed the same window for router mode with IPv6 configured disabled: the router-only WAN gate correctly blocks WAN after IPv6 init failure, but the initial global forwarding-disable write was still delayed until after `init_bridge()`.
- Moved the IPv6 service-type and forwarding decision to immediately after the checked AP/router-mode snapshot and before loopback/bridge setup. Whenever that decision does not authorize forwarding (AP mode, IPv6 disabled, or invalid/unknown policy state), `ipv6/all/forwarding=0` must be confirmed before bridge creation. The write captures/normalizes errno and returns fatal if containment cannot be verified.
- IPv6 host-stack initialization remains after bridge creation and reuses the precomputed snapshot/policy; no second NVRAM read or divergent policy was introduced. Router mode with IPv6 enabled keeps the normal forwarding path.
- Expanded the GNU89 policy regression and source-order/error-propagation checks in the IPv6 service-type and Firewall Startup contracts. The prior 62e21 exact-SHA Firewall Startup, WAN route, handoff docs and workflow-size runs passed; its IPv6 and HTTPD runs were queued while XY-C1 was in progress and DBDC queued. Exact-SHA Actions for THIS COMMIT must be checked separately. No new firmware L3 claim; hardware L4 NOT VERIFIED.

# 2027-01-02 — AP-mode IPv6 forwarding is contained before bridge setup

- Parent main SHA: `eeb83a089cd24e439932fe1edb651335c842f2b1`; resulting commit: THIS COMMIT.
- Found a fail-open startup gap after router-mode IPv6 WAN gating was added: AP mode and the AP-safe fallback after a failed mode read skip the router-only firewall path. The initial IPv6 setup can fail to write global forwarding=0, yet boot previously continued into loopback/bridge setup with only a degraded result.
- Added an AP-mode preflight immediately after the checked mode decision and before loopback/bridge setup. It explicitly writes `ipv6/all/forwarding=0`, captures and normalizes errno, restores the failure errno and returns fatal before bridge creation when containment cannot be confirmed. Router-mode startup keeps its existing WAN/firewall gate.
- Added a policy regression for AP/router/unknown mode, a standalone source-order/error-propagation contract, and the embedded Firewall Startup contract.
- The 6ae4 parent IPv6, Firewall Startup and WAN route regressions passed; the HTTPD workflow's stale diagnostic assertion was fixed on eeb83a and exact child run #53281753591 passed. Its XY-C1/DBDC builds were pending at last inspection. Exact-SHA Actions for THIS COMMIT must be checked separately. No new firmware L3 claim; hardware L4 NOT VERIFIED.

# 2027-01-02 — FRP cached extraction integrity and SSH firewall selector validation

Main at this checkpoint: `ed81aaee4d3fc5cb6c74df60ed3ff5f0d90eefbc`. Frozen backup `backup/pre-plugin-overhaul-2026-11-14` remains `72f4f157a084f8184b9597ca5bf334b8080e5807`.

Implemented:
- `9e3bb2550fe922e30e77d3eecb5d874eae2f8b54`: extraction-time FRP archive SHA-256 verification, one private verified archive snapshot for both tar passes, and binary-by-binary verification before reusing an existing package. Added forged-package, missing-digest, reuse and race regressions.
- `ed81aaee4d3fc5cb6c74df60ed3ff5f0d90eefbc`: strict parsing of the SSH mode selector in the firewall listener snapshot. Mode 0 disables the listener, modes 1/2 enable it, empty input disables it, missing input preserves the legacy firewall default, and malformed/out-of-range values abort the snapshot. Added GNU89 regressions and source contract coverage.
- Reviewed the VTS per-entry snapshot: enable/count and all indexed rows are read/revalidated in one transaction; no separate source change was justified.

Exact-SHA Actions:
- FRP run #53275251675 PASS and Process inventory #53275251678 PASS on `9e3bb2550fe922e30e77d3eecb5d874eae2f8b54`.
- Firewall Startup Stability #53275688527 PASS, Process inventory #53275688623 PASS and AP/router checked-consumer #53275688580 PASS on `ed81aaee4d3fc5cb6c74df60ed3ff5f0d90eefbc`.
- Still IN PROGRESS at this checkpoint on that exact SHA: XY-C1 #53275688615, NVRAM transaction audit #53275688596, HTTPD security #53275688554 and Wireless DBDC #53275688631. Reconcile before any release claim.

No local target firmware toolchain or physical router was available. XY-C1 L3 is not claimed while the same-SHA Build/TRX/artifact workflow is in progress; physical L4 remains NOT VERIFIED.

Next: reconcile the exact-SHA runs above, then continue RC/PID1 startup-result propagation from `init_router_result_policy.h` and its production consumers. Implement a concrete defect and regression rather than ending at an audit summary. Preserve GNU89 and the immutable backup.

---

## 2027-01-02 — Align FRP publication checker with the injected mv wrapper

- Parent main SHA: 5d6af476ec46e25562d7b5ac01d9b4bb2162b1a8; resulting commit: THIS COMMIT.
- Exact FRP lifecycle run #53271903464 passed all shell syntax and runtime tests, including archive digest mismatch, cache-path replacement during extraction, and the final symlink publish race. The last source-contract step failed because it searched for the literal token `mv -nT` inside the test file, while the regression intentionally dispatches the mock wrapper by checking its first argument equals `-nT`.
- Corrected the contract to require that exact wrapper argument; the production helper contract already requires `mv -nT "$frp_staged_package" "$frp_target"` and verifies the staged source disappeared.
- No source behavior changed. Exact-SHA FRP lifecycle Actions must pass after this checker correction.

## 2027-01-02 — Make FRP package publication no-clobber and directory-safe

- Parent main SHA: 8ee9d44e6ad70566df3e35ab207ec8c14761117c; resulting commit: THIS COMMIT.
- A second publication-boundary race remained after the verified archive snapshot fix: the extractor checked that `./$FRP_NAME` was absent, then used plain `mv source target`. If another process created a symlink to a directory in that interval, normal `mv` could treat the symlink as a destination directory and move the package into its referent.
- Changed publication to `mv -nT` and require the staged source directory to disappear. `-T` forbids directory-container semantics; `-n` avoids replacing a destination that appeared after preflight. A failed/no-op move leaves the private stage for the cleanup trap.
- Added a fault-injected race that creates a symlink to an outside directory immediately before the publish syscall and asserts the symlink/referent remain untouched and the private stage is removed. Updated FRP source contracts.
- Exact-SHA FRP lifecycle Actions are required; the previous snapshot-integrity commit's run is still pending. No local checkout/toolchain or router is available; hardware L4 is NOT VERIFIED.

## 2027-01-02 — Revalidate and snapshot the FRP archive at extraction time

- Parent main SHA: 34eecccd3aab520403627a2d2a7e5829fbe75293; resulting commit: THIS COMMIT.
- Found an integrity gap between the pinned-download and extraction helpers: `frp_download.sh` verified the cached archive, but Make invoked `frp_extract.sh` later using the mutable archive pathname. Replacing that file after download validation could bypass the release SHA check; the extractor only checked tar member names and expected binary presence.
- Pass the pinned `FRP_SHA256` into the extraction helper, copy the archive to a mode-0600 file inside the private extraction stage, verify that snapshot's digest, then use that same snapshot for both tar listing and extraction. The mutable cache pathname is never read again after the snapshot.
- Added regressions for a valid-but-wrong archive digest and for atomically replacing the cache pathname during the tar listing pass; extraction must still publish the bytes from the verified snapshot, with no leaked stage. Updated source contracts.
- Exact-SHA FRP lifecycle Actions are required to validate the helper and fault-injected race. No local checkout/toolchain or physical router is available; hardware L4 is NOT VERIFIED.

## 2027-01-02 — Align VPN lifecycle checker with trusted OpenSSL path

- Parent main SHA: d2d2ba85102326a47fe22b1a4dede572c898d4ac; resulting commit: THIS COMMIT.
- The VPN server lifecycle workflow #53271225704 failed its source contract after the OpenVPN hardening: the checker still required the old bare command `openssl x509 -req`, so the now-quoted trusted invocation `"$OPENSSL" x509 -req` was rejected even though the production change is intentional.
- Updated the source contract to require the trusted variable invocation and both fixed-path choices, while explicitly disallowing the old bare invocation. The PATH-injection runtime regression and fixture assertion are in the current tree from `d2d2ba85`.
- Exact-SHA VPN server lifecycle and OpenVPN certificate Actions must pass on this follow-up.

## 2027-01-02 — Correct OpenVPN test fixture's indented OpenSSL path rewrite

- Parent main SHA: 21c23cb7e3d6d259cf9097d2280e1307c59a7036; resulting commit: THIS COMMIT.
- OpenVPN certificate run #53271225656 passed `bash -n` but failed the new PATH-substitution regression. Production OpenSSL selection is indented inside its conditional, while the test fixture's sed patterns only matched column-one assignments; the system binary ran and the mock argument log stayed empty.
- Updated both trusted-path substitutions to match the actual indentation and made fixture construction assert that the temporary script points to the mock executable before injecting hostile PATH.
- Test-only correction; production pinning remains in `7263efd0`. Exact-SHA OpenVPN Actions must pass on this follow-up.

## 2027-01-02 — Pin OpenVPN crypto operations to the trusted executable

- Parent main SHA: dcbfc203fe288e43f9662416244826b476cd4943; resulting commit: THIS COMMIT.
- The script checked for `/usr/bin/openssl` or `/opt/bin/openssl`, then invoked bare `openssl` at 13 call sites. A privileged run could pass the fixed-path check but execute an attacker-controlled binary earlier in inherited `PATH`.
- Resolve `OPENSSL` once from those trusted absolute paths and use it for digest discovery, key generation/inspection, signing, DH validation and certificate display. The path is assigned internally and cannot be overridden by the caller.
- Extended the host regression to relocate the trusted path only in its disposable fixture, prepend a marker-writing malicious `openssl` to `PATH`, and require the configured mock binary—not the attacker path—to handle digest discovery. Added a source contract rejecting remaining bare crypto commands.
- Exact-SHA OpenVPN certificate Actions are required; no local checkout is available. Hardware L4 is NOT VERIFIED.

## 2027-01-02 — Restore handoff documentation size headroom

- Parent main SHA: 51c30690a4b238c5de259e3ec742b790b484cc9c; resulting commit: THIS COMMIT.
- Exact AI handoff workflow #53270855160 failed because `REFACTOR_ROADMAP.md` measured 131,262 bytes, 190 bytes above the 131,072-byte guard. Removed a superseded maintenance note and compressed two historical checkpoints without changing the module matrix, priority queue, working rules or verification matrix.
- Roadmap is now 129873 bytes (1199 bytes below the hard limit); the exact-SHA documentation workflow is the required confirmation.

## 2027-01-02 — Include shared IPv6 policy dependency in NFS export regression

- Parent main SHA: 4f313f5a1d019e9dd051f6ee49ce808f69d893a4; resulting commit: THIS COMMIT.
- Exact-head USB storage hotplug run #53270393516 failed at the NFS export policy test compile: `storage_nfs_export_policy.h` includes `ipv6_service_type_policy.h` from `trunk/user/shared/src`, but the workflow supplied only `-I trunk/user/rc/src`. The C source and policy are valid; the test harness omitted the production shared include directory.
- Added the shared include directory to that compile and added the shared header to both push and pull-request path filters, so future edits to the header re-run the dependent regression.
- The fix is workflow-only; rerun the exact new SHA before treating the storage workflow as green. The failing run was #53270393516 on ancestor `3c6e631c...`.
## 2027-01-02 — RT3352 guest disable removes stale AP/router bridge membership

- Parent source SHA: `246b7d0dbb4da639a8c7fa4600a3bde9519cbd61`; production commit: `fe45baf44234c9f387767909f08d5e9b2570a645`; workflow-contract synchronization: `f92cfc458be253770e0b6a4ec80d15b087f46da1`.
- Found that `control_guest_rt(0)` detached only the bridge port selected by the current `wan_route_x` state. RT3352 MII can move the guest VIF between `IFNAME_2G_GUEST` and `IFNAME_INIC_GUEST_VLAN`; after an AP/router mode transition, current mode is not evidence of which port still carries stale membership.
- Normal disable now derives a fail-closed cleanup mask and independently attempts both candidate detach operations. The RT rollback path also always covers both candidates. AP/router selector read errors remain recorded as failures; a failed detach does not prevent attempting the other candidate.
- Updated GNU89 policy regression coverage, standalone checker, and both embedded wireless workflow contracts. Exact descendant Wireless regression #53270213170 PASS; AP/router checked-consumer regression #53270393561 PASS on current main. XY-C1 #53270393551 and DBDC #53270393539 were still in progress on current main `3c6e631c30085d1fe66651cee7d88934fa1b3fbd`; no current-head L3 claim. Physical L4 NOT VERIFIED.
- Current main later advanced to `3c6e631c30085d1fe66651cee7d88934fa1b3fbd` with the independent USB printer/modem retry fix. Its exact-head AI handoff, workflow size guard, Process inventory, HTTPD, USB modem identity, MiniUPnP and 802.1x checks passed; XY-C1, both-board DBDC, USB storage and NVRAM audit remained pending at handoff update. See `SESSION_HANDOFF.md` for run IDs and first actions.

## 2027-01-02 — Retry failed USB printer/modem event notifications before mdev drops them

- Parent main SHA: f92cfc458be253770e0b6a4ec80d15b087f46da1; resulting commit: THIS COMMIT.
- The USB printer and modem mdev paths called `notify_rc_status()` only once. A failed queue write/signal was returned to mdev, but mdev does not propagate helper exit status; unlike mass-storage hotplug, no alarm-backed/deferred queue retry was attempted, so the physical event could disappear before PID 1 handled it.
- Reused the existing `storage_hotplug_notify_with_retry()` policy for all four printer/modem add/remove notifications. A failed first queue attempt now invokes `rc_notify_schedule_deferred_hotplug_retry()`; PID 1 persists the retry bit and schedules an alarm, while short-lived mdev callers get the existing bounded second queue attempt.
- Added GNU89 policy regression coverage for all four USB printer/modem event names and exact workflow source-contract checks proving the production notifier invokes the retry policy rather than discarding its initial error.
- No local checkout/compiler or physical router is available. Exact-SHA USB modem workflow must pass before this slice is considered validated; hardware L4 remains NOT VERIFIED.

## 2027-01-02 — Atomically consume ZeroTier planet uploads without a final-check unlink race

- Parent main SHA: aac8ea2542965ac3678970ec8298691de16aaefa; resulting commit: THIS COMMIT.
- Found a final pathname TOCTOU in `zerotier_import_planet_file()`: after the post-commit identity/checksum check, a separate `rm -f "$zt_planet_source"` could delete a newer upload atomically replacing that path in the intervening window.
- Replaced check-then-unlink with a same-filesystem private quarantine rename. The exact moved leaf is rechecked by device/inode/link-count/owner and checksum before deletion; if it is a newer upload, it is restored with atomic no-clobber `mv -nT`, or retained in the private quarantine if a later upload already occupies the source name.
- Added an injected replacement exactly between the final source check and quarantine rename. The regression requires the current import to retain the original file/NVRAM snapshot, restore the replacement upload, and remove the empty quarantine directory. Updated the ZeroTier source contract to forbid direct source unlink.
- Exact-SHA ZeroTier lifecycle Actions will validate shell syntax, the bounded regression and source contracts on this commit. No local firmware toolchain or physical router is available; L3/L4 are not claimed.

## 2027-01-02 — Read NFS IPv6 service mode from the ACL transaction snapshot

- Parent main SHA: 9879e738ff368f2be06ee5a66cbcdf876552dc70; resulting commit: THIS COMMIT.
- Found a configuration-generation race in `write_nfsd_exports()`: it read `ip6_service` with `get_ipv6_type_status()` before opening the NVRAM transaction used to snapshot `ip6_lan_addr` and `ip6_lan_size`. A concurrent IPv6 enable/disable or service-mode change could publish an IPv6 NFS ACL with service mode and address/prefix from different configuration generations.
- Added `ip6_service` to the same 13-key transaction snapshot and parse the captured selector using the shared `ipv6_service_type_parse_status()` policy. Missing/unknown legacy values retain the existing IPv6-disabled default; snapshot read/transaction-end errors still fail closed.
- Added tests for static/DHCPv6 selectors, unknown/empty/missing legacy values, NULL arguments and failure clearing at the new field. Updated the NFS and IPv6 source-contract checks, NFS policy compile include path, and NFS/XY workflow path filters.
- Parent validation: XY-C1 #53266972374 on 9879e738ff368f2be06ee5a66cbcdf876552dc70 PASS (Build, TRX verification and artifact upload #18452254446); process inventory #53266972391 PASS; NFS integrity #53266972385 PASS; MiniUPnP #53266972420 PASS; 802.1x #53266972422 PASS. Both DBDC targets #53266571172 on `811a9bf6160586a8ddb191992a8100f668828121` PASS. These runs do not verify this new source change.
- Next: verify the resulting SHA's NFS, IPv6 service-type, XY-C1 and DBDC Actions. Hardware L4 remains NOT VERIFIED.

## 2027-01-02 — Preserve executable mode for the NFS source verifier

- Parent main SHA: cf816c334701469f27798260ee958214aae98b9b; resulting commit: THIS COMMIT.
- Exact-SHA NFS integrity run #53266853272 failed in its download regression before executing the new rename-failure case: `verify_nfs_source_download.sh` invokes `verify_source.sh` directly, but the helper was committed as mode 100644. This also conflicted with the package Makefile, which invokes the verifier directly.
- Corrected the Git tree mode of `trunk/user/nfs-utils/verify_source.sh` to 100755, matching its shebang and both direct callers. No content or runtime behavior changed.
- Re-ran the regression logic in a local temporary POSIX-shell fixture after the atomic-rename change: cache hit, corrupt cache replacement, digest mismatch preserving old contents, injected `mv` failure preserving old archive and cleaning the temporary file, symlink replacement without touching the target, and directory rejection all PASS. The first GitHub CI attempt failed only because of the missing executable bit; revalidate the full NFS/XY workflows on this mode-fix SHA.
- XY-C1 and DBDC Actions on earlier production SHA `811a9bf6160586a8ddb191992a8100f668828121` were still running at last poll; physical-router L4 remains NOT VERIFIED.

## 2027-01-02 — Preserve the previous NFS source archive on replacement failure

- Parent main SHA: 811a9bf6160586a8ddb191992a8100f668828121; resulting commit: THIS COMMIT.
- Found a concrete source-publication flaw in `trunk/user/nfs-utils/verify_source.sh`: after downloading and SHA-256 verifying a replacement archive, it ran `rm -f "$archive"` before `mv "$tmp" "$archive"`. The comment promised atomic replacement, but the unlink created a visibility gap and, if rename failed (permissions, filesystem or injected error), destroyed the previous archive even though a verified staged replacement was available.
- Removed the pre-unlink and now use `mv -fT` directly from the same-directory temporary file. This uses the rename-over-destination path already used by the repository's BusyBox `nfsd.sh` publication code, atomically replaces a file or symlink itself, and leaves the previous destination intact when the rename fails.
- Extended `verify_nfs_source_download.sh` with a failing-`mv` injection: the helper must return failure, preserve the old archive byte-for-byte, and remove its staged temporary file. Updated the source-integrity checker to prohibit pre-unlink and require the atomic move.
- Exact-SHA NFS source integrity workflow will run on this commit. XY-C1 Build/TRX/artifact and both DBDC builds on parent 811a9bf6160586a8ddb191992a8100f668828121 are still pending at last poll; the USB modem workflow on 811a9bf6160586a8ddb191992a8100f668828121's ancestor 811a9bf6160586a8ddb191992a8100f668828121 was PASS. Current physical-router L4 remains NOT VERIFIED.

## 2027-01-02 — Fail hotplug when USB modem identity metadata cannot be resolved

- Parent main SHA: 93f5e16e21504406d84477c920eab14ea2be7872; resulting commit: THIS COMMIT.
- Reviewed NDIS and control-TTY hotplug ADD handlers after the NDIS fail-closed change. Five identity-discovery failure branches (NDIS USB-parent lookup, NDIS devnum/port validation, TTY interface lookup, TTY USB-parent lookup and TTY devnum/port validation) removed stale metadata but only set `metadata_status = 1` if that cleanup itself failed. When cleanup succeeded, each handler returned zero even though it had deliberately refused to publish the new physical identity and skipped the modem hotplug notification.
- Set the failure result before the best-effort stale-metadata removal in all five branches. Cleanup failure continues to preserve the nonzero result. This matches WDM hotplug's fail-closed behavior and the existing TTY endpoint-inventory rejection path.
- Extended the exact USB modem workflow source-contract regression to check that the nonzero status is set before stale-file cleanup in each NDIS/TTY identity-rejection branch.
- Exact parent XY-C1 firmware run #53265967511 remains in progress; exact parent USB WDM/NDIS workflow #53265967657 PASS. Revalidate all firmware and hotplug checks on this commit. Physical router L4 remains NOT VERIFIED.

## 2027-01-02 — Preserve the USB sysfs lookup pointer type

- Parent main SHA: 2883326e378bd89dfcf00b8548066f7e37edc88f; resulting commit: THIS COMMIT.
- Follow-up review of the new checked USB-parent lookup found that `get_usb_port_by_device()` returns `char *`, but the first implementation stored it in an `int`. That pointer-to-integer assignment is invalid C API usage, can truncate on wider-pointer builds, and can trigger compiler diagnostics even on the 32-bit target.
- Keep the result as `char *` and explicitly pass `port_lookup_result != NULL` to the pure status policy. Updated both the Python integration checker and the workflow's inline assertion to enforce the pointer/bool contract. No change to fail-closed runtime semantics.
- The parent exact-SHA USB modem workflow #53265914435 had just started when reviewed; exact-SHA XY-C1 build for the parent is pending. Re-run both on this commit before claiming validation.

## 2027-01-02 — Update USB modem workflow contract for checked topology lookup

- Parent main SHA: 23b638ccb1d25e75ff5bdcb01bf8556a56f472c9; resulting commit: THIS COMMIT.
- Exact-SHA USB modem workflow run #53265769718 failed in step 19, `Verify WDM discovery, hotplug identity publication and NDIS matching`, at its legacy string assertion requiring the one-line call `get_usb_port_by_device(ndis_ifname`. The production fix intentionally captures result and errno across a multi-line call, then routes failed topology lookup into both WDM and TTY status paths; the failure was a stale workflow contract, not a compiler or unit-test failure.
- Reworked the workflow assertion to normalize source whitespace and verify the new lookup-result → status-normalization → physical WDM/TTY identity ordering, both fail-closed status assignments, QMI error propagation, and the new regression invocation. No production behavior changed.
- Exact-SHA XY-C1 firmware run #53265769886 on parent 23b638ccb1d25e75ff5bdcb01bf8556a56f472c9 was still building when polled; its final Build/TRX/artifact result remains pending. Hardware L4 is not verified. Previous XY-C1 L3 PASS #53264042349 applies only to unchanged production source SHA c7a6bad2de77c07c4ea3125d6442dec7fbee7139.

## 2027-01-02 — Fail closed when NDIS USB-parent identity is unreadable

- Parent main SHA: 53f53ed6f069c7b7083ec3e1b050865001cc3341; resulting commit: THIS COMMIT.
- In `ndis_control_network()`, failure of `get_usb_port_by_device()` left both WDM and TTY discovery statuses at zero. For Huawei NCM, generic CDC-NCM and Sierra transports this could silently degrade to the optional no-control path, because no interface could be tied to the selected physical USB modem. The USB helper may fail on sysfs realpath errors or incomplete topology without returning a usable port.
- Preserve and normalize the USB-parent lookup result before scanning control nodes; when topology is unknown, assign the failure to both identity-scoped WDM and TTY discovery paths so supported transports cannot fall back to an unscoped or silently absent control node. Also preserve WDM discovery errors in the QMI status classifier rather than flattening them into ENODEV; confirmed no-node remains ENODEV.
- Added policy regression coverage for successful lookup, errno preservation, missing errno -> EIO, required-control blocking, and QMI discovery-error preservation. Extended the modem WAN source checker to enforce capture and propagation order. Workflow `USB modem WDM/NDIS physical identity stability` is path-triggered by these files.
- Validation: policy test and integration checker are queued on the commit's exact Actions SHA; firmware build is not run by this workflow. Previous exact-SHA process lifecycle run #53265251501 on 53f53ed6f069c7b7083ec3e1b050865001cc3341 PASSED; XY-C1 L3 build/TRX/artifact PASS remains for production SHA c7a6bad2de77c07c4ea3125d6442dec7fbee7139. Hardware L4 remains unverified.

## 2027-01-02 — Scope AP-mode checker assertion to the split-reader caller

- Parent main SHA: e4456a767cf473c835842f8aed85fc85912a654b; resulting commit: THIS COMMIT.
- Reviewing the prior manual-disconnect checker repair caught a second adjacent assertion that still applied the standalone `ap_mode_status` return contract to every function except `get_wan_ip4()`. `manual_wan_disconnect()` intentionally consumes AP mode from its combined WAN/modem transaction snapshot and has no standalone `ap_mode_status` variable.
- Scoped that assertion specifically to `try_wan_reconnect()`, the remaining function in this loop that uses the separate checked mode reader. Kept the full snapshot/fail-closed/manual stop-path assertions added by the parent commit. No production C changes.
- Exact-head process validation for parent `e4456a767cf473c835842f8aed85fc85912a654b` was still running at last poll; its checker may reach this second stale assertion before this correction. Revalidate the replacement SHA.

## 2027-01-02 — Align process lifecycle contract with manual WAN disconnect snapshot

- Base main SHA: 444efb02feb9cad92ee930de30b43a74513d0cff; resulting commit: THIS COMMIT.
- Exact-SHA process lifecycle run #53264570448 on 444efb02feb9cad92ee930de30b43a74513d0cff failed at step 136, `Verify shared-library and RC integration boundaries`, after the WAN/USB lifecycle assertions passed.
- The failure was a stale source assertion requiring `manual_wan_disconnect()` to call `get_ap_mode_status()`. Production reads AP mode, modem selection/transport and wired protocol through `wan_manual_disconnect_snapshot_read_with()` in one NVRAM transaction; the dedicated WAN IPv4 snapshot regression already covers router/AP, NDIS, wired protocol, read failure and transaction-close failure.
- Updated the process integration checker to enforce the transaction-backed snapshot, fail-closed read gate and snapshot-selected stop path rather than the removed split getter. No production-source behavior changed.
- Verification before this checker repair: all preceding process-lifecycle checks through the USB XHCI boot gate passed; process run #53264570448 failed only at this stale manual-WAN assertion. XY-C1 firmware run #53264042349 remained in progress on the older C-bearing SHA c7a6bad2de77c07c4ea3125d6442dec7fbee7139, at Build XY-C1; TRX verification and artifact upload were pending. L3 remains unverified.
- Next: verify the new checker commit's exact-SHA process lifecycle Actions; separately reconcile the XY-C1 build/TRX/artifact result for its exact C-bearing SHA.

---

## 2027-01-02 — Align process lifecycle integration checker with snapshot-bound NDIS stop

- Base main SHA: c7a6bad2de77c07c4ea3125d6442dec7fbee7139; resulting commit: THIS COMMIT.
- Exact SHA c7a6bad2de77c07c4ea3125d6442dec7fbee7139 process lifecycle regression run #53264042302 failed at `Verify shared-library and RC integration boundaries`, `scripts/check_process_lifecycle_integration.py:3019`. The checker still extracted `stop_wan_usbnet()` and expected it to contain the NDIS control-disconnect/ifdown body. The implementation deliberately moved that behavior to shared `stop_wan_usbnet_interface()`; the hotplug wrapper now delegates to that core and the WAN snapshot wrapper performs a separate identity preflight before delegating.
- Updated the checker to inspect control/ifdown behavior in the common stop core, explicitly assert both compatibility and snapshot-bound wrappers delegate to it, and assert `stop_wan_locked()` orders snapshot-bound stop before generic ifdown with NULL NDIS target and merges NDIS failure into the all-interface status gate.
- Exact SHA c7a6bad2de77c07c4ea3125d6442dec7fbee7139 WAN route #53264042243 PASS; USB modem identity #53264042317 PASS; WAN DHCP #53264042287 PASS; firewall startup #53264042250 PASS; AI handoff #53264042267 PASS. Process inventory #53264042302 was the single reported failure. XY-C1 #53264042349 had cleared all host regression/source contracts and was in `Build XY-C1`; TRX and artifact stages were pending at last poll.
- Checker-only change; production C unchanged. Exact-head process lifecycle job must rerun. XY-C1 L3 is NOT VERIFIED until Build, TRX and artifact all pass on the same C-bearing SHA; hardware L4 NOT VERIFIED.

---

## 2027-01-02 — Update WAN startup checker for snapshot-bound NDIS teardown

- Base main SHA: 3ff3b2c0b31a019259de09b966c61f6edb359ee8; resulting commit: THIS COMMIT.
- Exact SHA a73b983ad2408623823bc6ea8562d40add47ce52 USB modem identity workflow #53263755814 reached the final WAN teardown checks after the earlier identity resolver and shared NDIS stop-core assertions passed, then failed at scripts/check_modem_wan_start_status.py:1983. The checker still expected the removed declaration `int modem_stop_status;` and unconditional `stop_wan_usbnet()` call.
- Updated the checker to match the production path: USB-only initialized status, gated `stop_wan_usbnet_for_identity()`, benign ENOENT/ENODEV only for confirmed absent selected interface, clear the NDIS target before generic ifdown, then merge modem stop status. The ordering assertion now checks the snapshot-bound call after static WAN route teardown.
- Exact SHA 3ff3b2c0b31a019259de09b966c61f6edb359ee8 WAN route run #53263884820 PASS; AI handoff #53263884784 PASS. XY-C1 #53263884770 was still building at the last poll (cross-build stage); firmware/TRX/artifact outcome not yet established.
- No production C changed in this checker-only commit. Exact-head USB modem and XY-C1 checks must rerun. Firmware L3 remains NOT VERIFIED; hardware L4 NOT VERIFIED.

---

## 2027-01-02 — Align WAN route teardown assertion with identity-bound NDIS stop

- Base main SHA: a73b983ad2408623823bc6ea8562d40add47ce52; resulting commit: THIS COMMIT.
- Exact SHA b20f235346ea391123fb742b96acb43a1eddb5eb WAN route run #53263611256 failed in the final WAN teardown source contract at embedded Python line 1062. The assertion still expected stop_wan_locked() to pass usbnet_ifname to wan_teardown_ifdown_interfaces().
- The production path intentionally performs the only authorized NDIS ifdown through stop_wan_usbnet_for_identity(), then clears usbnet_ifname before the generic helper and passes NULL. This avoids the generic helper repeating an unverified raw-name NDIS ifdown. Updated the source contract to require NULL.
- WAN route failure occurred after the earlier route cleanup, PPPoE-MWAN, resolver and LAN IPv6 regression assertions had passed. This is a stale workflow contract, not a source behavior failure.
- Exact SHA b20f235 WAN DHCP callback #53263611152 PASS; AI handoff #53263611114 PASS. WAN teardown #53263496573 PASS on prior commit 60e3497. USB modem identity #53263611068 failed at a different stale checker extraction and is fixed in a73b983; XY-C1 #53263611237 failed at that same checker before firmware build. The new a73b983 exact runs are pending/queued at last poll.
- No C source changed. Exact-head WAN route workflow must rerun; firmware L3 NOT VERIFIED and hardware L4 NOT VERIFIED.

---

## 2027-01-02 — Point modem startup checker at the shared NDIS stop core

- Base main SHA: b20f235346ea391123fb742b96acb43a1eddb5eb; resulting commit: THIS COMMIT.
- On exact SHA b20f235346ea391123fb742b96acb43a1eddb5eb, USB modem identity run #53263611068 passed the previously failing identity-stop preflight contract after the undefined variable repair, then failed at scripts/check_modem_wan_start_status.py:476. A later legacy assertion block re-extracted ndis_stop from stop_wan_usbnet(void), overwriting the earlier shared-core extraction; its control-disconnect assertion therefore inspected the hotplug compatibility wrapper rather than stop_wan_usbnet_interface().
- Changed that stale extraction to reuse ndis_stop_source, the already-validated shared interface-stop core. This retains the intended assertion that the common implementation performs control disconnect and ifdown, without incorrectly requiring the legacy hotplug wrapper to own that behavior.
- The same checker caused XY-C1 #53263611237 to stop before firmware build. WAN teardown #53263496573 PASS on exact SHA 60e3497; AI handoff #53263611114 PASS on SHA b20f235346ea391123fb742b96acb43a1eddb5eb. WAN route #53263611256 and WAN DHCP #53263611152 remained in progress at last poll.
- No C source changed. The exact-head modem/XY-C1 workflows must rerun to establish checker and firmware status. L3 remains NOT VERIFIED; hardware L4 NOT VERIFIED.

---

## 2027-01-02 — Fix the USB modem checker’s undefined identity-stop variable

- Base main SHA: 60e3497aafb81f314abd50e86749c59f36915dc6; resulting commit: THIS COMMIT.
- Exact SHA a30acf7e61977f54c33b2a7bda80afdfe2d57008 USB modem identity #53263265173 failed after the earlier modem startup-policy and broad lifecycle assertions passed. The new check assigned the function body to identity_stop_source but asserted against undefined identity_stop (NameError at scripts/check_modem_wan_start_status.py:304). Replaced the stray compact assignment with the actual identity_stop variable.
- The same checker failure also caused XY-C1 #53263265187's source-validation stage to fail before the workflow could proceed to firmware steps. The job reports Build XY-C1, TRX and artifact upload SKIPPED; this is not firmware L3.
- Exact SHA a30 WAN DHCP callback #53263265159 PASS; AI handoff #53263265252 PASS; workflow-size guard #53263265258 PASS. WAN teardown #53263265142 had a distinct stale duplicate ordering assertion and is repaired by the immediately preceding workflow-only commit 60e3497aafb81f314abd50e86749c59f36915dc6; its exact run #53263496573 was still IN_PROGRESS at last poll.
- This commit is checker-only plus relay docs. It enables the exact-head USB identity/XY-C1 validation to progress to actual C-level compile and the remaining firmware steps. Hardware L4 remains NOT VERIFIED.

---

## 2027-01-02 — Remove the final stale WAN teardown stop assertion

- Base main SHA: a30acf7e61977f54c33b2a7bda80afdfe2d57008; resulting commit: THIS COMMIT.
- Exact SHA b0f9f8c7172e819455984ec6301757eebb3f93e0 WAN teardown run #53263019041 first failed at the status-merge assertion; that multiline source call was normalized in the follow-up.
- On exact follow-up SHA a30acf7e61977f54c33b2a7bda80afdfe2d57008, WAN teardown run #53263265142 passed the replacement assertion for the normalized status merge and all new identity/presence contracts through source check line 242, then failed at line 243 because a second, older ordering assertion still searched for the removed stop_wan_usbnet() call. Replaced that last assertion with the snapshot-bound stop marker.
- This is a source-contract-only correction; no production C or runtime test behavior changed. The workflow triggers on its own path, so the exact new commit will rerun the full WAN teardown host regression.
- Exact SHA a30acf7e61977f54c33b2a7bda80afdfe2d57008: workflow-size guard #53263265258 PASS and AI handoff documentation #53263265252 PASS. USB modem identity #53263265173, WAN DHCP #53263265159, XY-C1 #53263265187 and NVRAM transaction audit #53263265259 were still IN_PROGRESS at the last poll. Earlier WAN DHCP #53263019124 PASS on the same product-source base.
- Firmware L3 remains NOT VERIFIED until a C-bearing XY-C1 run completes Build, TRX verification and artifact upload on that exact SHA. Hardware L4 NOT VERIFIED.

---

## 2027-01-02 — Fail closed when live NDIS identity metadata is unavailable

- Base main SHA: b0f9f8c7172e819455984ec6301757eebb3f93e0; resulting commit: THIS COMMIT.
- Exact-head WAN interface teardown run #53263019041 failed in the inline source contract at its ifdown_status/modem-stop status assertion: the call is intentionally split over lines, while the new checker expected a single-line call. The preceding PPPoE-MWAN, DHCP/VIPTV release, LAN IPv6 and bridge IPv6 regressions passed.
- Exact-head USB modem identity run #53263018765 failed at scripts/check_modem_wan_start_status.py:301: after factoring the shared NDIS stop core, that checker still extracted the legacy hotplug wrapper, which no longer owns the interface-presence probe. The common stop core retains the probe and NDIS control/ifdown behavior.
- Follow-up review found an additional fail-open edge: when the selected NDIS interface was still present but its USB port/node metadata could not be resolved, the new wrapper could return ENOENT; stop_wan_locked() intentionally treats ENOENT as an already-removed target and could therefore release the WAN authentication gate without confirming shutdown. The wrapper now probes the exact selected interface first. Missing interface remains an idempotent ENOENT; absent/unreadable/mismatched physical identity while the interface exists is a hard EXDEV/metadata error.
- Updated both source checkers to inspect the common stop core and enforce the new fail-closed distinction. Added explicit EXDEV status propagation to the pure-policy regression. No runtime behavior assertion was weakened.
- WAN DHCP callback #53263019124 and XY-C1 firmware #53263019093 were queued at the last poll; this follow-up must be validated against a new exact-head run. Full local C/firmware build NOT RUN; hardware L4 NOT VERIFIED.

---

## 2027-01-02 — Bind WAN NDIS teardown to the captured modem identity

- Base main SHA: `c1726d4f9a51576da4dc54594240e1e2b5aa37e2`; resulting commit: THIS COMMIT.
- WAN DHCP callback #53262198984 on exact SHA `c1726d4f9a51576da4dc54594240e1e2b5aa37e2` passed, including LAN deconfig policy, WAN callback interface-before-lease publication, and LAN runtime gateway single-generation assertions. AI handoff #53262199003 and the triggered MiniUPnP/parser, HTTPD/security, 802.1x and workflow-size jobs also passed.
- Review found `stop_wan_locked()` unconditionally called the legacy `stop_wan_usbnet()`, which rescans the first available `wwanX/wethX` modem node without matching the WAN snapshot's `modem_devnum` or `transport_ifname`. This bypassed `wan_teardown_select_interfaces()`: a non-NDIS WAN could stop an unrelated USB NDIS link, and a multi-modem topology could stop the wrong physical device.
- Factored a shared NDIS stop core, preserved the unscoped wrapper for USB hotplug removal, and added `stop_wan_usbnet_for_identity()`. The snapshot-bound path resolves the selected interface's USB port and requires both the captured USB device number and exact interface name before any control disconnect or ifdown.
- `stop_wan_locked()` now invokes the NDIS stop only when the coherent snapshot selects an NDIS transport. It removes duplicate raw-name ifdown; confirmed absence is an idempotent no-op, while identity/control errors are propagated into the all-interfaces-down gate so WAN authentication is not stopped prematurely.
- Added pure-policy regression coverage for exact devnum/interface match, wrong device, wrong interface name, absent node, metadata errors, and invalid inputs. Extended the WAN teardown source-contract workflow to enforce identity-bound stop ordering and forbid a second raw-name NDIS ifdown. No local C test/build was run; exact-head Actions must compile and execute both regressions.
- XY-C1 run #53261910718 on SHA `04218fbbeca1935d03c06009a597d7571193c936` ended SUCCESS as host-only validation: firmware Build, TRX verification and artifact upload were SKIPPED because that commit changed only tests/docs/workflow. It does not establish firmware L3 for this WAN-down product slice; the current C-bearing commit should trigger a real XY-C1 build. Physical L4 remains NOT VERIFIED.

---

## 2027-01-02 — Align WAN DHCP callback workflow with WAN-down identity snapshot

- Base main SHA: `04218fbbeca1935d03c06009a597d7571193c936`; resulting commit: THIS COMMIT.
- On exact SHA `04218fbbeca1935d03c06009a597d7571193c936`, WAN DHCP callback #53261910700 passed the LAN DHCP deconfig source checker and all earlier regression/source steps through #36. It then failed in the workflow's embedded WAN callback contract at the stale expectation for `get_wan_unit_proto_checked_status(unit, &wan_proto)`; the active `wan_down_internal()` uses `wan_modem_identity_snapshot_status(..., USB_MODEM_WAN_IDENTITY_RUNTIME, ...)` and accumulates `identity_status`. Python raised `ValueError: substring not found` when locating the removed getter.
- Updated the workflow contract to require the runtime identity snapshot, its shared `proto_status`/`modem_status` aliases, its checked error branch and identity-status accumulation, while explicitly rejecting the old independent selector getters. No source behavior or test executable changed.
- Exact-source route #53261007591 and USB modem identity #53261007476 passed on parent `e7cbb4c`; exact SHA `04218fbbeca1935d03c06009a597d7571193c936` AI handoff #53261910736 and MiniUPnP parser #53261910737 passed. WAN DHCP #53261910700 failed only at the stale embedded assertion after 36 earlier steps passed. XY-C1 #53261910718 was building; TRX and artifact steps were pending at last inspection.
- No full local checker or firmware build was run. The preceding focused LAN token-normalization reproduction passed. Firmware L3 remains NOT VERIFIED; hardware L4 NOT VERIFIED.

---

## 2027-01-02 — Restore LAN DHCP checker’s normalized argument spacing

- Base main SHA: `e7cbb4cb6d0dd1d27a1ef286a3cccb56d048feeb`; resulting commit: THIS COMMIT.
- Exact-head WAN DHCP callback #53261007575 failed at `scripts/check_lan_dhcp_deconfig.py:1107` after its preceding DHCP callback, interface-name, lease-policy and udhcpc release-policy regressions passed. The checker applies `" ".join(source.split())`, which collapses whitespace runs but retains one space after opening parentheses and commas. Its expected SIGUSR2 and PID-scoped stop tokens had incorrectly removed those spaces, rejecting the correct existing `stop_udhcpc_lan()` implementation.
- Restored the argument spacing produced by the checker’s own normalization. No production C, runtime policy or regression executable changed; no behavior assertion was weakened.
- A focused local Python reproduction of the exact normalization/token assertions passed. The full checker and full host suite were not run locally; no full local checkout/toolchain is available.
- On exact current checker tree `e7cbb4c`, WAN route #53261007591 PASS, USB modem identity #53261007476 PASS, AI handoff #53261007426 PASS and workflow-size guard #53261007557 PASS. WAN DHCP #53261007575 failed only at the checker assertion above. XY-C1 #53261007489 was still building; TRX and artifact steps were pending at last inspection. L3 remains unverified; hardware L4 NOT VERIFIED.

---

## 2027-01-02 — Align WAN-down integration contracts and repair LAN checker tokenization

- Base main SHA: `1a5197d2a005bb51664a1697cd1cad7ce2733775`; resulting commit: THIS COMMIT.
- USB modem identity run #53260692143 on `1a5197d2a005bb51664a1697cd1cad7ce2733775` reached the WAN teardown source contract and failed because it still expected `status = route_status_accumulate(status, modem_status);`. The WAN-down implementation now accumulates the shared `identity_status` once and aliases it to both legacy status variables; the workflow assertion now checks that behavior and both aliases.
- WAN route run #53260692291 failed in `check_pppoe_mwan_status.py`: two duplicated lifecycle contracts still required the removed standalone `get_wan_unit_proto_checked_status()` call and its old protocol-status accumulator. Both now require the coherent `USB_MODEM_WAN_IDENTITY_RUNTIME` snapshot, the shared status aliases, and continued IPv4 cleanup after IPv6 failure.
- WAN DHCP run #53260692275 failed in `check_lan_dhcp_deconfig.py` before reaching WAN assertions. The checker compacted `stop_udhcpc_lan()` whitespace, but its expected call strings still contained spaces, making the first `.index()` deterministically fail despite the source containing both expected calls. Corrected both expected tokens to compact form.
- These are source-contract/test harness fixes; no product C or C regression source changes in THIS COMMIT. The actual LAN stop implementation includes the checked SIGUSR2, deconfig grace wait, and PID-scoped SIGKILL sequence.
- Local test execution is unavailable (no local checkout/compiler). Exact-head Actions after this checker commit are required; firmware Build/TRX/artifact status and hardware L4 remain NOT VERIFIED.
- Next: inspect exact-head WAN DHCP, WAN route and USB modem workflows for these fixes, then check XY-C1/DBDC Build/TRX/artifact outputs before claiming L3.

---

## 2027-01-02 — Use one modem/protocol snapshot during WAN-down teardown

- Base main SHA: `ddb8bc00da8e879d77efb511e61ffea00b6f7a6b`; resulting commit: THIS COMMIT.
- On exact SHA `ddb8bc00da8e879d77efb511e61ffea00b6f7a6b`, WAN route #53260367704 failed in `check_wan_detect_wan_status.py`: its manual-disconnect contract still required the deleted standalone `get_ap_mode_status()` call. The production snapshot implementation was fail-closed; this commit updates that source contract.
- Source review found a generation race in `wan_down_internal()`: it read configured WAN protocol and modem identity through separate NVRAM transactions, then combined them to decide lease-route deletion and authenticator cleanup.
- Replaced those reads with one `wan_modem_identity_snapshot_status(..., USB_MODEM_WAN_IDENTITY_RUNTIME, ...)` call. Wired WAN protocol is read under that same transaction only when no modem is selected. Both previous defensive status variables receive the same snapshot status, preserving conservative lease-route/auth cleanup and returned error aggregation.
- Updated `check_wan_detect_wan_status.py`, `check_wan_dns_read_status.py` and the WAN route workflow's embedded Python contracts for manual-disconnect and WAN-down snapshots. Existing `test_runtime_snapshot_reads_protocol_only_for_non_modem_wan()` covers runtime mode: wired WAN needs protocol, modem identities 1/2 skip it. WAN route workflow recompiles the USB modem policy regression for these changed paths.
- Local checkout/compiler unavailable; local tests NOT RUN. Exact-head host Actions are the verification gate. Firmware Build/TRX/artifact and hardware L4 are NOT VERIFIED.
- Next: inspect exact-head WAN route/AI docs/USB modem/XY-C1 Actions; fix the first causal failure, then review whether `stop_wan_locked()` still makes a separate-generation modem/protocol decision.

---

## 2027-01-02 — Remove the second stale link-restored checker contract

- Base main SHA: `80991d4e3c7a170dc65cf86c64e291e0e2e21e8b`; resulting commit: THIS COMMIT.
- The checker/handoff update on `80991d4e3c7a170dc65cf86c64e291e0e2e21e8b` fixed the earlier contract and mandatory handoff heading failure: AI handoff docs #53260126244 completed PASS. WAN route #53260126144 still failed later in the same checker file at line 1628 because a second, duplicate block still required the deleted `get_nvram_match_checked_status()` and `get_wan_unit_value_copy_status()` calls. The updated first link-restored contract had already passed; the failing assertion was the remaining stale duplicate.
- Replaced the duplicate assertion with an ordered contract for the one-transaction snapshot, fail-closed return, static/manual/USB-net skips, checked WISP result and DHCP renew call. The duplicate now also bans all three removed split getters.
- The corrected test-fixture commit `372911960b4c4e19688849bddfe7f5e6b2527716` has XY-C1 host validation #53259943201 PASS: the WAN IPv4 startup snapshot policy regression and its source-contract step both passed under GNU89 + ASan/UBSan. The firmware Build/TRX/artifact steps were SKIPPED because the run reported host-only validation; L3 is therefore NOT VERIFIED.
- On exact SHA `80991d4e3c7a170dc65cf86c64e291e0e2e21e8b`, AI handoff docs #53260126244 PASS; WAN route #53260126144 FAIL only at the stale duplicate assertion described above. Other runs on that SHA (HTTPD, MiniUPnP and 802.1x) completed PASS.
- Product C and test sources are unchanged in THIS COMMIT. Local tests remain NOT RUN due absence of a checkout/compiler. Firmware L4 is NOT VERIFIED.
- Next: inspect exact-head WAN route and AI handoff runs for this fix; then implement the next confirmed WAN-down identity/protocol generation race in `wan_down_internal()` using the existing runtime-mode snapshot API, with regression and source-contract tests.

---

## 2027-01-02 — Align link-restored WAN route contract and handoff headings

- Base main SHA: `372911960b4c4e19688849bddfe7f5e6b2527716`; resulting commit: THIS COMMIT.
- The preceding test-fixture correction `372911960b4c4e19688849bddfe7f5e6b2527716` fixed the new link-restored snapshot fake backend, callback argument order, character literals and missing-`x_DHCPClient` fallback test. Its WAN DHCP callback Action #53259943236 passed; process lifecycle inventory #53259943239 passed. XY-C1 firmware validation #53259943201 and NVRAM transaction audit #53259943247 were still running at last inspection.
- AI handoff docs #53259943195 failed on exact SHA `372911...` because `SESSION_HANDOFF.md` used `## Active source slice` and `## Verification`, while `check_ai_handoff_docs.py` requires exact headings `## Active task` and `## Verification boundary`. This commit restores the required headings and updates stale main-SHA/checkpoint information.
- WAN route Action #53259833249 on product SHA `2d0aeeac28901b276c7f51265310e8cd59d614c5` failed at `scripts/check_wan_dns_read_status.py`: the link-restored contract still required `get_wan_unit_proto_checked_status()` after the source had moved to `wan_ether_link_restore_snapshot_read_with()`. Earlier PPP/route checks passed. This commit changes that checker to assert snapshot, failure, static/manual/USB/WISP/renew ordering and forbids the removed split getters.
- The source snapshot helper and C tests are unchanged in THIS COMMIT. The corrected GNU89 fixture still requires an exact-head XY-C1 compile/run result; no local checkout/compiler is available, so local tests are NOT RUN.
- Next: inspect Actions matching this commit, especially WAN route/DNS and AI handoff, then verify XY-C1 GNU89/ASan/UBSan host test and Build/TRX/artifact stages. Fix the first causal failure if any.

---

## 2027-01-02 — Correct link-restored snapshot host-fixture wiring

- Base main SHA: `2d0aeeac28901b276c7f51265310e8cd59d614c5`; resulting commit: THIS COMMIT.
- Immediate post-commit review caught fixture-construction mistakes in the new regression source before relying on Actions: fake NVRAM members contained literal escape text, the new test adapter passed an extra argument, and NUL-character assertions were over-escaped. These are test-harness defects; production policy/function code is unchanged.
- Corrected fake-backend fields, selector read branches and defaults; fixed the adapter call order and C character literals; added a missing-`x_DHCPClient` regression to preserve the old false-match default.
- Exact-head Actions for the initial source SHA `2d0aeeac28901b276c7f51265310e8cd59d614c5` have not been reconciled. Fresh Actions after this correction must compile and execute the GNU89 sanitizer test before validation claims. Local checkout/compiler is unavailable.
- Next: inspect exact-head XY-C1 sanitizer output, WAN route/USB modem checks and firmware Build/TRX/artifact results; fix any first causal failure atomically.

---

## 2027-01-02 — Snapshot link-restored WAN DHCP renew selectors

- Base main SHA: `04cbeed4478366cf3eb3bb2e3db2ab20e2e60920`; resulting commit: THIS COMMIT.
- Product source SHA `01b868ee43da2904d545d33eddbc78ca89894bc1` exposed stale checker failures: USB modem #53259402225 and WAN route #53259402478 both failed only after their preceding GNU89/route tests passed, because old assertions expected split manual-disconnect reads. Commit `04cbeed4478366cf3eb3bb2e3db2ab20e2e60920` updated those two contracts and handoff, but its exact-head push Actions query returned no runs (no claim of PASS for that checker-only commit).
- Review found another concrete selector-generation race in `notify_on_wan_ether_link_restored()`: it separately sampled `wan0_proto`, `x_DHCPClient` and `wan0_ifname_t` before deciding whether to send a DHCP renew signal.
- Added `wan_ether_link_restore_snapshot_read_with()`, which reads protocol, exact manual-DHCP override and transport interface in one NVRAM transaction. Static WAN exits after protocol; an explicitly disabled manual DHCP client skips the unused interface read; every read/close error invalidates the result and the first error wins.
- Replaced the three separate reads in `notify_on_wan_ether_link_restored()` with the coherent snapshot while preserving static/manual/USB-net/WISP gates and renew error reporting. Added five GNU89 policy cases for dynamic tuple, manual-disabled short-circuit, static short-circuit, read-error precedence and close-error invalidation. Extended the XY-C1 source checker.
- Exact-head source/host/firmware Actions for THIS COMMIT are not yet checked. No local checkout/toolchain is available, so local C/Python execution is NOT RUN; firmware L4 remains NOT VERIFIED.
- Next: inspect exact-head WAN route, USB modem and XY-C1 workflows; fix first causal failure; verify sanitizer/GNU89 host suite and full firmware build/TRX/artifact steps. Then review next independent runtime selector tuple only after current gate reconciles.

---

## 2027-01-02 — Synchronize manual-disconnect CI contracts with snapshot implementation

- Base main SHA: `01b868ee43da2904d545d33eddbc78ca89894bc1`; resulting commit: THIS COMMIT.
- Exact-head SHA `01b868ee43da2904d545d33eddbc78ca89894bc1` passed WAN DHCP #53259402419, WAN DNS #53259402209, WAN interface teardown #53259402528, AI handoff #53259402211, HTTPD #53259402482 and process inventory #53259402443, along with multiple unrelated regressions.
- Two failures were stale source assertions, not product-C/runtime failures: USB modem identity #53259402225 passed all 18 preceding GNU89 regression steps, then its embedded WDM/NDIS contract looked for the removed `get_usb_modem_wan_status()` call in `manual_wan_disconnect()`. WAN route #53259402478 passed preceding route/PPP/DNS tests, then `check_wan_dns_read_status.py` required independent modem/protocol reads and the old NDIS reader.
- Updated the WAN DNS/route checker and USB modem workflow's embedded Python to assert the one-transaction snapshot, failure-abort ordering, AP-mode short-circuit, modem NDIS selector and removal of split readers. The USB contract also verifies the new GNU89 policy regression cases are present and invoked.
- XY-C1 #53259402274 and Wireless DBDC #53259402232 were still IN_PROGRESS on `01b868ee43da2904d545d33eddbc78ca89894bc1`; NVRAM transaction audit #53259402210 and process inventory fail-closed #53259402361 were also IN_PROGRESS at last query. Recheck exact `head_sha` after this checker-only commit.
- Product C and host test sources are unchanged in THIS COMMIT. The five new C regressions are wired into the XY-C1 sanitizer/GNU89 host step; their result remains pending at this checkpoint. Local test execution is NOT RUN (no local checkout/toolchain). Firmware L4 remains NOT VERIFIED.
- Next: inspect exact-head USB modem and WAN route Actions for this repair, verify XY-C1/DBDC Build/TRX/artifact output, then proceed to the independent link-restored DHCP selector snapshot task if gates reconcile.

---

## 2027-01-02 — Make manual WAN disconnect use a coherent selector snapshot

- Base main SHA: `6760fd6d65b5bd984cacf21b0f5e329654d6b41d`; resulting commit: THIS COMMIT.
- Exact-head integration gates on `6760fd6d65b5bd984cacf21b0f5e329654d6b41d` completed PASS: WAN DHCP callback #53258990123, WAN route status #53258990048, USB modem identity #53258990225, AI handoff #53258990142 and workflow-size guard #53258990119. Each inspected run's job concluded `success`.
- Source review found a concrete generation race in `manual_wan_disconnect()`: it separately sampled AP/router mode, USB modem selection, WAN protocol and modem transport type, then chose `stop_wan()` versus `stop_wan_ppp()`. A concurrent modem/protocol update could therefore select a teardown path from mixed generations.
- Added `wan_manual_disconnect_snapshot_read_with()` to sample AP mode, modem selection and modem type (or wired protocol) under one checked NVRAM transaction. Replaced the split reads in `manual_wan_disconnect()`; an earlier read error retains precedence over transaction-close errors and invalidates the complete output tuple.
- Added GNU89 policy regressions for modem NDIS selection, wired PPP selection, AP-mode short-circuiting, read-error/close-error precedence and snapshot invalidation; extended `check_wan_ipv4_startup_snapshot.py` to forbid the previous split selector APIs.
- No local full checkout or firmware toolchain is available; local C/Python suite is NOT RUN. The existing XY-C1 #53258221909 and Wireless DBDC #53258221938 runs remain tied to older production SHA `8de85c9104ceecb273b919d76be8f2ce312ba22c` and are not evidence for this new source. New exact-head Actions are required.
- Next: inspect exact-head WAN/XY-C1/DBDC firmware actions for this source SHA; resolve first causal failure, then review the next concrete WAN teardown/reconnect multi-key selector consumer.

---

## 2027-01-02 — Align WAN modem snapshot contracts and repair callback CI gates

- Base main SHA: `8fd144e4d1ca44a23bc5abd70f4cb65ef4c1d093`; resulting commit: THIS COMMIT.
- Production commits `eea63bddc875471ffc4fa4c5e156716a370db881` and `8de85c9104ceecb273b919d76be8f2ce312ba22c` make WAN-up and DHCP callbacks consume a coherent modem/interface/protocol NVRAM snapshot; the latter preserves an earlier read error before snapshot-mode validation.
- Exact-head Actions then exposed stale contracts: WAN DHCP runs #53258456574 and #53258499764 passed the GNU89 callback/subnet fixtures but failed in `check_wan_dhcp_retry_intent.py` because it still expected the removed `require_protocol` parameter; USB modem run #53258651299 had no job steps because the newly inserted Python assertions were dedented out of the workflow's `run: |` block. WAN route #53258221891 also still expected the removed two-call WAN-up sequence.
- Updated the retry-intent checker to validate the explicit `USB_MODEM_WAN_IDENTITY_DHCP_CALLBACK` branch, ordering of both interface reads, protocol/manual validation and transaction close. Updated the WAN DNS checker for `USB_MODEM_WAN_IDENTITY_RUNTIME`, and strengthened the modem source checker to preserve first-error ordering. Corrected indentation in the USB identity workflow so the inline Python remains inside the step.
- No product C changed in THIS COMMIT. The GitHub Actions host fixtures had passed before the stale checker failures above; no local clone/host suite is available because this environment cannot resolve github.com. Fresh exact-head push workflows are the required regression gate.
- XY-C1 #53258221909 and Wireless DBDC #53258221938 remain IN_PROGRESS on product-source SHA `8de85c9104ceecb273b919d76be8f2ce312ba22c`; confirm Build, TRX and artifact upload before an L3 claim. Firmware L4 remains NOT VERIFIED.
- Next: reconcile exact-head WAN DHCP, WAN route, USB modem, AI handoff and workflow-size Actions; fix the first causal failure if any. Recheck the two exact-source firmware gates, then move to a distinct P1 network-state defect.

---

## 2027-01-02 — Use one NVRAM generation for watchdog radio and guest schedules

- Parent main: `51a8687331c10ae0b63c394bf2621dd30476503c`.
- Fixed a cross-generation race in watchdog scheduling: radio and guest-AP schedules were previously read in separate NVRAM transactions. A concurrent settings update could pair a radio state from one generation with guest settings from another.
- Added `wireless_watchdog_schedule_snapshot_status()`: sample local time once, read radio enable/date/weekday/weekend values and (only when the radio schedule is ON) guest enable/date/weekday/weekend values under one NVRAM transaction. Both watchdog scheduler and cache-refresh callers now consume this snapshot.
- Added a pure resolver with separate radio/guest status channels. Transaction-close failure invalidates all consumers that read the transaction; prior read errors retain precedence; a guest-only failure does not cancel a valid radio state transition. GNU89 tests cover success, disabled/OFF short-circuits, read errors, close errors, precedence and invalid outputs.
- Atomic commits: `f3eebe6eb15f908dcba0f5ee63247f379ca48c67` (production + test + initial workflow); `30eee621a70e52f8f936ec94b39f083065b8262e` (wireless workflow source variable placement); `db29f59a9fb48f9c4d5bc15853ca1e15564c73db` (watchdog workflow contract); `49a79b0cd9157a2dd58607e7b83297fdfda2eb63` (NTP lifecycle source checker); `74d735812815e1f4345d10cb7af85ded780808c8` (checker syntax); `d8a19777f83fae0374c4ca23e52dbd40bfcc5a00` (distinguish `time()` from `localtime()` in the checker). No product-source changes followed `f3eebe6`.
- Exact-SHA validation: NVRAM audit #53256255851 and Firewall Startup Stability #53256255460 PASS on `f3eebe6`; Wireless radio state regression #53256329001 PASS on checker descendant `30eee621`; watchdog signal lifecycle #53256783237 and HTTPD authentication #53256783223 PASS on `d8a19777`. The wireless host policy regression ran in the successful Wireless workflow.
- XY-C1 run #53256329041 on `30eee621` completed SUCCESS but explicitly skipped Build XY-C1, TRX verification and artifact upload because that commit only changed workflow/checker files; it is not L3 evidence. Direct XY-C1 #53256255910 and DBDC #53256255865 on product-source SHA `f3eebe6` were still IN_PROGRESS at last inspection. Do not claim firmware L3 until the direct build/TRX/artifact gates complete; physical-router L4 remains NOT VERIFIED.
- Intermediate exact-head failures were checker integration issues (watchdog source variable placed in the wrong workflow step, stale expectations for separate readers, an extra parenthesis, then a substring count that also matched `localtime`). Each was corrected in a separate checker-only commit; final watchdog signal run on `d8a19777` passes.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14` remains `72f4f157a084f8184b9597ca5bf334b8080e5807`; untouched.
- Next: poll direct XY-C1/DBDC runs for `f3eebe6`; if still pending, continue the remaining multi-key WAN startup/runtime review in `net_wan.c` after the checked WAN IPv4 startup snapshot. Make only evidence-backed source changes and add regression coverage.

---

## 2027-01-02 — Cover unsupported package listener-read suppression

- Parent main: `7fbe6a96db32f7924ae139c7e4b6e89f2ee80437`.
- Extended the firewall-off/NAT-on auxiliary snapshot regression with the complementary supported-policy case where Transmission and Aria package probes both return unsupported. Even with app services enabled, the policy must read only the three NAT selectors and leave daemon support/listener fields disabled.
- The existing GNU89/ASan/UBSan workflow step runs this fixture together with the complete read-failure matrix. Static fixture checks: PASS. Exact-head Actions for THIS COMMIT: PENDING.
- Next: verify exact-head CI, then continue the distinct VTS per-entry consistency slice.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`, unchanged. L3/L4 NOT VERIFIED.

---

## 2027-01-02 — Cover firewall-disabled, non-DMZ auxiliary read suppression

- Parent main: `b6b735ef0cfd0fc5e377d3ae554b643d55a8f9fa`.
- Added a host regression for NAT enabled + firewall disabled + no valid-DMZ app gate. It asserts the single auxiliary transaction reads only Battlenet/VTS NAT selectors, and does not mark Transmission/Aria supported or read their listener keys. This protects the union-of-consumers gate from accidentally changing firewall-off behavior.
- Existing GNU89/ASan/UBSan test step automatically compiles and runs the expanded test source. Static fixture/assertion checks: PASS. Exact-head Actions for THIS COMMIT: PENDING.
- Next action: inspect exact-head CI; then resume the separate VTS per-entry snapshot audit (shared row values across NAT/filter generation) without weakening current fail-closed transaction semantics.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`, unchanged. Firmware L3/L4 NOT VERIFIED.

---

## 2027-01-02 — Align VPN source checker with the additional auxiliary transaction

- Parent main: `2fce2fcf90f2ece06711aaa07e1fdf485d26681e`; exact Firewall Startup Stability #53251311971 passed the remote-listener source checker and its host regression, then failed at `scripts/check_firewall_vpn_snapshot.py`. Its call-site assertions still expected the old NAT/filter/IPv6 builder signatures without `aux_service_snapshot`.
- Updated that checker to assert the auxiliary snapshot is declared and captured after the VPN snapshot but before rp_filter/host mutations, and to require the new argument at all three builder call sites.
- Script-shape checks: PASS. Exact-head Actions for THIS COMMIT: PENDING.
- Next action: inspect the exact Firewall run, repair any remaining stale script contracts, then resume VTS per-entry NVRAM generation consistency.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`, unchanged. Firmware L3/L4 NOT VERIFIED.

---

## 2027-01-02 — Update remote-listener source checker for auxiliary snapshots

- Parent main: `d919447172fe5a2e2f929f91bf2a7ca83646fff3`; exact Firewall Startup Stability run #53251171500 passed all firewall policy and snapshot host regressions through the remote-listener GNU89/ASan/UBSan test, then failed in `scripts/check_firewall_remote_listener_snapshot.py` because the checker expected pre-auxiliary builder signatures and call arguments.
- Updated the source checker to require the auxiliary snapshot parameter on IPv4 NAT, IPv4 filter and IPv6 filter builders/call sites, assert that its transaction capture precedes rp_filter and rule construction, and verify all auxiliary listener fields are consumed from the snapshot. It also asserts that IPv4/IPv6 filter copies remain under `is_fw_enabled`, while NAT retains DMZ use.
- Script-shape checks: PASS. Exact-head Actions for THIS COMMIT: PENDING; Python byte-compilation and the full Firewall regression are the execution gate.
- Next action: inspect exact-head Firewall Startup Stability; resolve the next stale source contract or regression, then continue VTS per-entry generation-coherence work.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`, unchanged. Firmware L3/L4 remain NOT VERIFIED.

---

## 2027-01-02 — Preserve firewall-off filter semantics and align multicast snapshot contracts

- Parent main: `e2cee6bb79de0dfea35f5d334f30815e6aa90969`.
- The auxiliary values are captured for the union of firewall-enabled listeners and NAT+validated-DMZ exceptions. IPv4/IPv6 filter builders must still suppress those app fields when the firewall is off; otherwise DMZ-only settings could accidentally create INPUT/FORWARD exceptions. Wrapped only the filter-builder app assignments in `if (is_fw_enabled)`; NAT continues consuming the shared values for DMZ.
- Updated stale workflow contracts to match the existing shared multicast snapshot in mangle/filter/rp_filter and to include the new auxiliary-snapshot parameters in NAT and IPv4 filter signatures/call sites. Added a regression assertion for firewall-gated app snapshot consumption.
- Targeted source/dataflow checks: PASS. Exact-head Actions for THIS COMMIT: PENDING.
- Next action: inspect this exact Firewall Startup Stability run, fix the first remaining failure, then continue the VTS per-entry generation-coherence audit.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`, unchanged. Firmware L3 and physical-router L4 remain NOT VERIFIED.

---

## 2027-01-02 — Integrate one auxiliary service generation across firewall builders

- Parent main: `8811c7ed7df41000dd4f8d22d5062a941325e0b8`.
- Integrated `firewall_aux_service_snapshot_read()` into startup before rp_filter/sysctl or rule-file changes. Its daemon-read gate is the union of firewall-enabled listeners and NAT+validated-DMZ exceptions, preserving the older DMZ behavior even when the firewall toggle is off.
- IPv4 NAT, IPv4 filter and IPv6 filter now consume identical Battlenet/VTS/Transmission/Aria values before opening rule files. Removed duplicate per-builder reads for `sp_battle_ips`, `vts_enable_x`, `vts_num_x`, and all Transmission/Aria listener keys. Full-cone/loop NAT and DNS-redirection reads remain separate and checked.
- Removed the single-key VTS count helper; the shared snapshot enforces the 0..64 bound before any firewall side effect. VTS per-entry row contents remain a separate outstanding consistency audit.
- Updated workflow source contracts for auxiliary snapshot copies, absent duplicate reads and startup ordering. Static source/dataflow checks: PASS. Exact-head Actions for THIS COMMIT: PENDING; the auxiliary GNU89/ASan/UBSan policy regression had progressed beyond its test step on the immediate parent.
- Next action: inspect this exact Firewall Startup Stability run and fix the first failing step. If green, continue VTS per-entry transactional coherence.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`, unchanged. L3/L4 NOT VERIFIED.

---

## 2027-01-02 — Restore checked SSH brute-force protection in IPv6 rules

- Parent main: `d7e32c15dc6fbd33e08582ef568a1dd09141cdf2`; exact Firewall Startup Stability #53250393963 failed its existing source contract at `ip6t_filter_rules`: the IPv6 builder had the BFP chain and SSH listener jump but never read `sshd_wbfp`, leaving `i_bfp_mode` at zero. IPv4 already performed the checked read.
- Added the same conditional checked integer read to IPv6 when the SSH daemon is enabled and its WAN listener is open, before rule-file creation. Backend read errors now abort IPv6 rule generation rather than silently dropping the BFP policy.
- Targeted source-order and condition checks: PASS. Exact-head Actions for THIS COMMIT: PENDING.
- Next action: verify the firewall run; then continue integrating the auxiliary service snapshot into all IPv4 NAT/filter and IPv6 filter builders.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`, unchanged. L3/L4 NOT VERIFIED.

---

## 2027-01-02 — Correct missing VTS-count read expectation

- Parent main: `7fe31d6305775bd7269037dd21a7d2db6f88e6f3`; exact Firewall Startup Stability #53250285886 compiled the auxiliary regression successfully, then failed one test assertion. The missing-VTS-count fixture enables NAT and VTS, so the checked transaction correctly reads `sp_battle_ips`, `vts_enable_x`, and the absent `vts_num_x` (default zero): three getter calls, not two.
- Corrected the test expectation only; no production change.
- Exact-host failure isolated to this assertion; exact-head Actions for THIS COMMIT: PENDING.
- Next action: rerun the host regression and then integrate the snapshot into the firewall builders.
- Backup branch `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`, unchanged. L3/L4 NOT VERIFIED.

---

## 2027-01-02 — Correct auxiliary service port fallback vectors

- Parent main: `e4f43e89542a346052750a200bdd4355f8cce421`.
- Review of the production constants found the first auxiliary regression draft had reversed Transmission's listening/remote defaults and used incorrect Aria defaults. Correct Padavan defaults are Transmission `51413/9091` and Aria2 `16888/6800`.
- Corrected the policy test's default arguments and assertions. Both Aria stored ports are now deliberately invalid in the fixture, verifying the helper restores the correct configured defaults rather than merely accepting valid stored values.
- Targeted consistency check against `firewall_ex.c` constants: PASS. Exact-head Actions for THIS COMMIT: PENDING.
- Next action: verify exact GNU89/ASan/UBSan regression; then wire the coherent snapshot to all rule builders.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`, unchanged. L3/L4 NOT VERIFIED.

---

## 2027-01-02 — Fix auxiliary snapshot test indentation warnings

- Parent main: `1ef09376465387d1983a272c514ff123a6147560`; exact Firewall Startup Stability #53250151678 passed the preceding host snapshot suites, then the new auxiliary-service regression failed under `-Werror=misleading-indentation` on two compact fake-getter statements.
- Split both statements so the generation-switch condition is visually and syntactically unambiguous. No policy or production behavior changed.
- Test source warning-pattern check: PASS. Exact-head Actions for THIS COMMIT: PENDING.
- Next action: verify the GNU89/ASan/UBSan auxiliary snapshot test and the corrected URL/shared-filter source contract on this exact SHA; then integrate the policy into the three firewall builders.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`, unchanged. Firmware L3/L4 NOT VERIFIED.

---

## 2027-01-02 — Narrow auxiliary policy dependencies and align URL snapshot checks

- Parent main: `449b5b063f73c70905c547b2a6035a56b228e26b`; exact Firewall Startup Stability #53249993523 reached the newly added auxiliary policy test, but its GNU89 compile failed under `-Werror=unused-function` because the broad `firewall_filter_policy.h` pulled in unrelated static PPP validators.
- Moved the two small shared predicates `firewall_unprivileged_port_is_safe()` and `firewall_vts_entry_count_is_safe()` into the already-shared narrow `firewall_filter_entry_policy.h` as `static inline` helpers. The auxiliary snapshot now includes only that narrow header and the remote-listener reader policy, avoiding unrelated filter helpers while preserving call sites and semantics.
- The prior exact Firewall checker run #53249811697 also exposed stale URL direct-reader assertions: IPv4/IPv6 builders already copy URL enabled/inverse/count from `firewall_filter_shared_snapshot`. Replaced those direct-reader checks with snapshot-field and pre-file ordering checks, retaining the IPv4 lightweight-filter reader contract.
- Targeted source/workflow consistency checks: PASS. Exact-head Actions for THIS COMMIT: PENDING.
- Next action: inspect exact-head Firewall run including the new auxiliary GNU89 regression. If it passes, integrate the auxiliary snapshot into the IPv4 NAT/filter and IPv6 filter production builders.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`, unchanged. Firmware L3/L4 NOT VERIFIED.

---

## 2027-01-02 — Add checked auxiliary firewall service snapshot policy

- Parent main: `1836797c5d6ea1ee5966c417de8d0d3d5bb2b041`.
- Added `firewall_aux_service_snapshot_policy.h` to capture Battlenet, VTS enable/count and Transmission/Aria listener settings in one checked NVRAM transaction. NAT and firewall/package gates suppress irrelevant reads; invalid VTS counts fail closed; invalid app ports retain established defaults; read/close errors discard the candidate and preserve the first errno.
- Added GNU89/ASan/UBSan tests for cross-generation consistency, exact read order, disabled/missing settings, conditional reads, port fallback, VTS bounds, each read failure, transaction begin/end failures and first-error precedence.
- Added the new header/test to both firewall push/PR path filters, the inline source-contract dependency list and a dedicated host regression step.
- Static source/test/workflow shape checks: PASS. Local firmware toolchain is unavailable; exact-head Actions for THIS COMMIT: PENDING.
- Next action: inspect this exact SHA's Firewall Startup Stability run and new GNU89 regression. Then integrate the snapshot into IPv4 NAT/filter and IPv6 filter builders and remove duplicate readers. VTS row-by-row consistency remains separate.
- Exact checker-fix SHA `1836797c5d6ea1ee5966c417de8d0d3d5bb2b041`: Firewall Startup Stability #53249811697 was still in progress at this checkpoint.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`, unchanged. Firmware L3 and physical-router L4 remain NOT VERIFIED.

---

## 2027-01-02 — Align MAC filter assertions with shared snapshot ownership

- Parent main: `3703d63ac626106a2e8002f0392d20485136425b`; exact Firewall Startup Stability run #53249453742 failed at the NAT/filter source-contract step after the earlier GNU89 snapshot regressions and preceding assertions passed.
- The stale checker still required direct MAC mode/drop and count readers in both IPv4 and IPv6 filter builders. Production code had already moved all three values into the checked `firewall_filter_shared_snapshot`; both builders copy the snapshot fields before opening the rule file.
- Replaced the obsolete direct-reader assertions with checks for the three snapshot-owned fields and their pre-file ordering. No firmware source changed.
- Targeted source validation across both builders: PASS. Exact-head Actions for THIS COMMIT: PENDING.
- Next action: inspect the exact Firewall Startup Stability run for this commit. Once it passes, continue the auxiliary-service snapshot for Battlenet/VTS gates and Transmission/Aria listeners; keep VTS per-entry row consistency separate.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`, unchanged. Firmware L3 and physical-router L4 remain NOT VERIFIED.

---

## 2027-01-02 — Align udpxy port-range assertion with local builder state

- Parent main: `ced31540054d2c671964f4452b4b46d4536d030a`; exact Firewall Startup Stability run #53249235922 failed at the existing NAT/filter source-contract step after all 22 earlier steps passed.
- The failing check required every IPv4 filter, IPv6 filter and IPv4 NAT builder to contain a direct `firewall_unprivileged_port_is_safe(i_udpxy_port)` call. Production code consistently copies the shared snapshot port to local `lport` and then validates `firewall_unprivileged_port_is_safe(lport)`; the direct-variable assertion duplicated the same semantic check and did not match the builder's established local dataflow.
- Replaced the obsolete direct-expression assertion with a source-order contract that requires `lport = i_udpxy_port;` before the unprivileged-port gate for all three builders. The existing boundary-vector regression for 0, 1023, 1024, 65535 and 65536 remains enabled; no runtime source changed.
- Targeted source-dataflow verification across IPv4 filter, IPv6 filter and IPv4 NAT plus corrected checker shape: PASS. Local full checkout is unavailable; exact-head Actions provide the regression execution.
- Exact push Actions for THIS COMMIT: PENDING.
- Next action: inspect Firewall Startup Stability for this exact SHA. If it passes, begin the pending shared snapshot for Battlenet/VTS feature gates and Transmission/Aria listeners, with conditional reads, first-error/close handling and GNU89 fault-injection coverage; defer per-entry VTS row-generation consistency as a separate audit.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`, unchanged. Firmware L3 and physical-router L4 remain NOT VERIFIED.

---

## 2027-01-02 — Correct firewall listener snapshot assertion boundary

- Parent main: `bcf3679b0d3f75bf78113877823f5bab463d24fc`; exact Firewall Startup Stability push run #53248565342 failed at step 23, “Verify required NAT restore gates WAN startup”. Its earlier shared-filter, remote-listener snapshot and policy regressions passed.
- The failing assertion incorrectly required a direct `firewall_read_integer_setting("udpxy_wport", ...)` inside `ipt_filter_rules()`. The production builder already copies `remote_snapshot->udpxy_wport` before opening its rule file. The workflow's `listener_ports` tuple accidentally listed `http_lanport` twice, shifting the `[9:]` local-listener slice to include the already-migrated udpxy port.
- Removed only the duplicated source-contract tuple entry. The Transmission/Aria local-read checks remain at the existing slice boundary; no firmware source or runtime policy changed.
- Targeted structural check against the live source and corrected workflow tuple: PASS. No local full checkout is available, so the workflow regression itself is validated by exact-head Actions.
- Exact push Actions for THIS COMMIT: PENDING.
- Next action: inspect this commit's exact-head Firewall Startup Stability run. Fix the first subsequent failing assertion if present; after PASS, continue the remaining checked snapshot work for Battlenet/VTS auxiliary gates and Transmission/Aria listeners. Do not claim VTS per-entry generation coherence.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`, unchanged. Firmware L3 and physical-router L4 remain NOT VERIFIED.

---

## 2027-01-02 — Align remote listener source assertions with snapshot ownership

- Base main `cae77efa9a855b5188eca6caee659ed2baff5415`; exact Firewall Startup Stability run `#53247748273` failed at the source-contract stage because listener checks still searched for direct misc HTTP/HTTPS/SSH/FTP/udpxy reads inside the IPv6 builder.
- Those inputs are already copied from `firewall_remote_listener_snapshot` in both builders. Updated workflow assertions to require those snapshot fields before rule-file creation and forbid direct per-builder reads. The IPv6 check excludes only `udpxy_enabled`, which is assigned by the IPv4 builder in the same startup path.
- Transmission/Aria checks remain direct-read expectations because those values have not yet been migrated in this base. Targeted source comparison: PASS; exact-head CI pending.
- Commit: THIS COMMIT. Firmware L3 / hardware L4: NOT VERIFIED.

---
## 2027-01-02 — Align firewall gate assertions with snapshot ownership

- Base main `f2147d5099e46b5d72525d66ccda79a6ba891951`; exact Firewall Startup Stability run `#53247096420` failed at step 23 because the inline workflow still expected direct ping/UPnP/XUPNPD reads in individual builders.
- Current production uses `shared_snapshot` for ping/UPnP/XUPNPD and `remote_snapshot` for IPv6 SSH/FTP state. Replaced obsolete direct-read assertions with snapshot-field assertions and explicit absence checks. No production changes.
- Targeted comparison against current `firewall_ex.c`: PASS. New exact-main workflow result: PENDING.
- Commit: THIS COMMIT. Firmware L3 / hardware L4: NOT VERIFIED.

---
## 2027-01-02 — Fix shared-firewall checker signature extraction

- Base main `be8280d0cf53dffe68397eb2c90e3f892f6aca7e`; exact Firewall Startup Stability run `#53246895661` passed steps 1–15, including the firewall shared-filter GNU89 ASan/UBSan regression (`Firewall shared filter snapshot: PASS`), then failed in `check_firewall_filter_shared_snapshot.py:79`.
- The checker searched the extracted function body for the parameter declaration `const struct firewall_filter_shared_snapshot *shared_snapshot`; brace-aware extraction starts after the opening brace, so that declaration cannot appear in the returned body. The actual production signature was correct.
- Moved the parameter assertion to a bounded signature slice ending at the function's opening brace. The body separately continues to require shared multicast consumption. Targeted signature/body source check: PASS.
- Subsequent firewall steps were skipped after step 16; no full firewall workflow PASS yet. Other exact-head run outcomes are summarized in `SESSION_HANDOFF.md`; NVRAM audit, XY-C1 and Wireless DBDC were PENDING at last poll.
- Commit: THIS COMMIT. Firmware L3 / physical-router L4: NOT VERIFIED.

---
## 2027-01-02 — Narrow firewall shared-snapshot policy test dependencies

- Base main `4ee096d57c4adf7f270a1982465b0acf020d4444`; exact Firewall Startup Stability run `#53246651403` passed the IP, NAT/DMZ and subsequent remote/VPN snapshot checks, then failed compiling the shared-filter snapshot regression.
- `firewall_filter_shared_snapshot_policy.h` imported the broad `firewall_filter_policy.h`, so the focused host test inherited unrelated unused static filter, PPP and netmask helpers and correctly failed `-Werror=unused-function`.
- Moved the unchanged URL-entry-count, MAC-filter-mode and MAC-entry-count validators into the narrow `firewall_filter_entry_policy.h` (`static inline`). Both the broad filter policy and shared snapshot policy use the new header; the snapshot header no longer imports unrelated helpers. Added source-contract checks and both workflow path filters plus the workflow's source inventory entry. No warning flag was disabled.
- Targeted source/dependency self-check: PASS. The exact GNU89/ASan/UBSan shared-filter test and subsequent firewall steps await new exact-main Actions.
- Commit: THIS COMMIT. Firmware L3 / hardware L4: NOT VERIFIED.

---
## 2027-01-02 — Align NAT/DMZ workflow contract with shared snapshot arguments

- Base main `2084fec35093cd41367129971cc8da635724d709`; exact push Firewall Startup Stability Regression `#53246503918` failed at step 12 after the NAT/DMZ GNU89 ASan/UBSan policy binary passed. The earlier IP/NVRAM checker and firewall snapshot stages passed.
- The failing inline Python contract still expected NAT and IPv4 filter declarations/calls without the already-added shared filter snapshot pointer. Updated both function-signature and call-argument expectations to include `&filter_shared_snapshot`; retained the checks.
- Targeted workflow/source marker self-check: PASS. No production C or runtime policy changed. New exact-main Actions: PENDING.
- Commit: THIS COMMIT. Firmware L3 / hardware L4: NOT VERIFIED.

---
## 2027-01-02 — Align firewall IP checker with shared mangle snapshot

- Base main `edb074f4899a903d575fe4fbb87fdfe3e32f85e8`; product-source baseline `276e686106a0135966212f89530826fca83ac36e`.
- Firewall Startup Stability Regression `#53245901001` (push, exact head `276e686106a0135966212f89530826fca83ac36e`) failed at step 6 because `check_firewall_ip_nvram_status.py` still searched for a direct `mr_enable_x` read in `ipt_mangle_rules()` and the old three-argument caller.
- Updated the checker to require `shared_snapshot->multicast_enabled`, forbid a duplicate multicast NVRAM read in mangle, and verify the caller's shared-snapshot read/error gate → four-argument mangle call → restore transaction gate → NAT order. No production C, policy test, or workflow behavior changed.
- Targeted source-contract self-check against the fetched production source: PASS. Full firewall checker/C workflow has not yet rerun on this follow-up SHA; new exact-head Actions: PENDING.
- Commit: THIS COMMIT. Firmware L3 and physical-router L4: NOT VERIFIED.

---
## 2027-01-01 — Complete firmware L3 validation for WAN deconfig callback fixes

- Exact C-bearing SHA `b2a7354f31fe1fa86608bf54a70430dd1603d96c` passed XY-C1 run #53240202669 end-to-end: Build XY-C1, TRX verification and artifact upload (artifact #18443325347, 13,102,304 bytes).
- Both JCG-836PRO/MT7615 and JCG-Q10Pro/MT7915 DBDC cross-builds passed run #53240202663, including DBDC RC binary/TRX verification and artifact upload (artifacts #18441738697 and #18442272351). This establishes firmware L3 for these source changes; no physical hardware L4 claim.

## 2027-01-01 — Fence stale IPTV DHCP/ZeroConf deconfig callbacks before teardown

- Commit `e867d4a4e5ddfeed3237435af386d9e525346562` revalidates the published IPTV mode/interface inside both DHCP and ZeroConf deconfig callbacks, immediately before destructive address/route/lease metadata/multicast cleanup. Added source-order checks and registered regression coverage in the WAN DHCP callback suite.

## 2027-01-01 — Fence stale WAN DHCP/ZeroConf deconfig callbacks before teardown

- Commit `b2a7354f31fe1fa86608bf54a70430dd1603d96c` revalidates the live WAN protocol/manual mode and logical/transport interface inside `udhcpc_deconfig()`, closing the delay between applet dispatch validation and destructive cleanup. Added same-interface DHCP-to-static/PPPoE-MAN regression and a source contract.

## 2027-01-01 — Correct WAN callback checker definition lookup after prototypes

- Commit `81e340439c3fd83cead53c7dacb90552ece8729c` changes the WAN interface checker to select actual helper definitions after forward declarations. Three intermediate checker-only commits failed their exact checker runs due to prototype/newline-anchor selection and were corrected; final exact WAN callback #53240597264 and HTTPD #53240597277 both PASS. XY-C1 #53240202669 and DBDC #53240202663 for source SHA `b2a7354...` were still IN_PROGRESS at the last poll; firmware L3 and hardware L4 are not claimed.

## 2027-01-01 — Revalidate IPTV callback mode and interface with lease state

- `udhcpc_viptv_main()` and `zcip_viptv_main()` validated `viptv_mode`/`viptv_ifname` before dispatch, but their BOUND handlers later snapshotted only `manv_*` lease state. A delayed lease callback could therefore apply a DHCP/ZeroConf address after the same published IPTV interface had switched mode or identity.
- Both `udhcpc_viptv_bound()` and `zcip_viptv_bound()` now include `viptv_mode` and `viptv_ifname` in the same general NVRAM transaction as their previous `manv_*` lease tuple. Each rechecks its required mode and interface before route preflight or address mutation. The VLAN snapshot begin/get/end wrappers use the same underlying `nvram_transaction` callbacks, so this avoids a split-generation read. Added GNU89 policy regression and source-contract ordering checks. Exact-SHA WAN callback/XY-C1/DBDC Actions pending; no hardware L4 claim.
## 2027-01-01 — Revalidate WAN ZeroConf mode and interface with lease state

- `zcip_main()` checked the current ZeroConf mode and interface before dispatch, but `zcip_bound()` later captured only the previous `wanx_*` lease tuple. A WAN reconfiguration between those snapshots could leave a detached ZeroConf config callback applying a link-local address to an interface that had already switched mode or identity.
- `zcip_bound()` now adds the current logical/transport interface, protocol, PPPoE manual selector and manual address to the same NVRAM transaction as the previous ZeroConf lease tuple. It requires the captured mode to remain ZeroConf and the callback interface to remain the configured logical or transport interface before route checks or interface mutation. Added GNU89 policy regression coverage and an ordering source contract. Exact-head WAN callback #53239186792, AI handoff #53239186865, XY-C1 #53239186689, Wireless DBDC #53239187099 and radio-state #53239187056 were QUEUED; USB modem #53239186603 was IN_PROGRESS (last read 2027-01-02 03:02 UTC). No hardware L4 claim.
## 2027-01-01 — Revalidate WAN DHCP mode in the lease identity snapshot

- `udhcpc_main()` fenced the detached client against current protocol/manual mode at callback entry, but `udhcpc_bound()` and `udhcpc_renew()` later took a separate modem/protocol snapshot without repeating that mode check. If the same interface changed from DHCP to static (or PPPoE MAN) between those reads, the old callback could still reach lease application using the new configuration.
- The second identity transaction now snapshots `wan%d_ifname`, `wan%d_ifname_t`, `wan%d_proto`, `wan%d_pppoe_man` and `wan%d_man_ipaddr`; it validates the current logical/transport interface and DHCP/manual mode before returning success. The mode recheck runs for USB-modem and wired DHCP handlers, while the legacy modem identity resolver remains limited to its existing wired path; the extra interface reads are scoped to protocol-aware lease handlers so the resolver-only helper retains its prior behavior. Added policy coverage for unchanged interface identity with a DHCP-to-static transition and source-contract checks for same-transaction ordering. Exact-SHA WAN DHCP callback run #53238721264 on `d5e63ce18cdb3b70954fa302d57925b7efcb452a` completed SUCCESS, as did AI handoff #53238721241. Intermediate run #53238636440 on `b5824a5` failed only at the USB checker's stale combined-guard string after the GNU89 ASan/UBSan policy binary passed; `d5e63ce` updated the checker to the separated guards and the exact descendant run passed. No physical-router L4 claim.
## 2027-01-01 — DHCPv6 callback generation update prevents ABA reuse after failed publication

- A failed session-token write previously unlinked the old token when possible. Because a missing token is accepted as generation zero by a future start, a delayed callback carrying generation `1` could wait behind a successful stop, then acquire the lock after a new start recreated generation `1` and be mistaken for the new client's callback.
- Generation transitions now persist the stable lock's poison marker before attempting publication. The generation helper preserves the last valid token and requires the lock to remain retained on any failed advance; only a successful new-token publication clears poison. Recovery therefore advances from the previous generation (for example, 17 to 18) rather than resetting to 1. The lock marker remains durable for one-shot callback processes that exit.
- Replaced unlink-based coverage with a forked waiting-callback regression: a queued old-generation callback observes poison after the failed write, and recovery publishes a monotonic next generation that still rejects the old token. GNU89 ASan/UBSan coverage and both external/integrated source contracts updated. Exact-SHA WAN DHCP callback Actions are the validation gate; physical router behavior remains unverified.

- Exact-SHA WAN DHCP callback run #53237712371 compiled and passed the GNU89 ASan/UBSan `dhcp6c_callback_generation` regression, including the new queued-callback ABA test. The following source checker failed because the new assertion called `body(...)`, but this file's brace-aware helper is named `function_body(...)` and `body` is already a string holding the startup function slice. Corrected the helper name; production C and regression test did not fail.
- Exact head `346e601c8726968b1606b4a50d82bd71f4e028a8`: WAN DHCP callback #53237834871 passed the DHCPv6 generation/stop-fencing GNU89 regression and standalone source checker, then failed only the integrated source contract's stale stop-log phrase. Concurrent checker-only commit `6a48dba` aligned that assertion. This source cleanup removes remaining obsolete invalidation wording from `net_wan6.c` and asserts the new failure messages; exact-head revalidation is still required.
## 2027-01-01 — RT3352 iNIC guest activation captures bridge mode with radio state

- `control_guest_rt()` previously read `rt_radio_x`/`rt_mode_x` under one NVRAM transaction, then fetched `wan_route_x` separately to choose the iNIC guest bridge port. A concurrent AP/router-mode update could therefore combine a stale radio/mode pair with the new bridge layout (or vice versa).
- Added an optional AP-mode reader to the guest activation snapshot transaction. RT3352 guest activation now captures `wan_route_x` in the same transaction and reuses that value for bridge selection; read/close failures retain the existing fail-closed dual-port rollback. Guest-disable requests keep the checked independent mode read because they do not consume the activation snapshot.
- Added GNU89 regression coverage for ordered same-generation reads, AP-mode read failure/close behavior and invalid callback/output configuration; extended the production source contract. Exact-SHA Wireless radio-state and firmware builds are the validation gate; no physical-router L4 claim.
- Exact-SHA Wireless radio-state #53236195740 compiled and ran the guest-isolation GNU89 test successfully, then stopped at a stale source-checker expectation for three explicit dual-port rollback call sites. The production change consolidates the former immediate mode-read rollback into the common fail-closed path; the checker now asserts the two remaining call sites and their intended ordering.
- Exact-SHA Wireless radio-state #53236377235 then exposed a checker typo: `rollback_failures_before` is declared separately and assigned immediately before rollback, rather than initialized in its declaration. The follow-up contract now checks declaration and assignment separately and uses raw-source offsets consistently for the AP-mode fail-closed cleanup ordering; the C implementation itself needed no change.
- Exact-SHA Wireless radio state #53236656416 passed the guest-isolation and guest-LAN status regressions, then failed the embedded workflow source contract at its remaining legacy `failures_before` identifier. This workflow-only correction now checks the current `rollback_failures_before` declaration, assignment and escalation call; no C runtime failure was reported, and exact-head revalidation is pending.
- The parallel workflow-only follow-up `9491ddc` fixed the legacy identifier but did not yet update the duplicate RT3352 contract lower in the same inline script. This commit aligns its expected dual-port rollback count (2) and checks that guest-disable mode-read failure reaches the shared unknown-mode cleanup guard; no additional production edit was needed.

## 2027-01-02 — Stop watchdog before its one-shot NTP client during firmware teardown

- `watchdog.c::refresh_ntp()` may launch a one-shot `ntpd -qt` client while the watchdog's timer callback is running. Because watchdog termination is deferred until callback completion, batching ntpd and watchdog into one `stop_misc()` inventory could observe ntpd appearing mid-transaction and return `SERVICE_LIFECYCLE_CHANGED`, aborting firmware teardown despite a recoverable race.
- Production commit `90bebddb1fc6c493583f005caf0896e02d76e11a` now stops GPIO/watchdog first, then performs a fresh ntpd/detect_wan stop only after watchdog absence is confirmed. If supervisor stop is not confirmed, ntpd is not signalled (to avoid watchdog respawn); independent detect_wan and SkipDBv2 teardown still run, while first status/errno remain authoritative. Added a pure dependency gate and GNU89 lifecycle regression.
- Checker synchronization: `e086378e3f6fe63964a28befc877ea99f0485d71` updated watchdog/GPIO/HTTPD contracts; `7d34685df1b29b71c8725d62cd6937f5e2244c52` added the lifecycle-policy header to GPIO checker/filter paths; `bd992c5876100d85939a8d7a39ac1f2511107857` updated process/HTTPD source assertions; `118a38aeba0f21ebd67972d0abc31a73f7e20899` fixed the checker to count all three conditional `RECORD_SERVICE_STOP` calls.
- Exact production-source XY-C1 #53233006623 PASS: Build, TRX and upload; artifact #18439511323 (13,101,870 bytes). Exact production-source DBDC #53233006688 PASS on JCG-Q10Pro/MT7915 and JCG-836PRO/MT7615; Build, binary/TRX and upload passed for both, artifacts #18438354905 (18,557,687 bytes) and #18439438127 (21,690,370 bytes).
- Exact checker-main Process #53233879692 PASS, including service lifecycle preflight, watchdog signal notification and firmware-update notification status propagation. HTTPD #53233879707, ESRCH race #53233879754 and LLTD #53233879702 also PASS. Watchdog #53233449900, GPIO #53233449840/#53233537196 and HTTPD #53233673138 passed on checker descendants.
- Initial failures on source SHA `90bebdd` were stale checker expectations for the old combined stop implementation; no C regression failed. Checker fixes are now validated on exact descendants. Firmware L3 is verified for the tested board targets; physical-router L4 remains NOT VERIFIED.

---

## 2027-01-02 — Strict WAN SYN-cookie, LAN DHCP IAPP retry and TCP sysctl error preservation

- WAN startup previously used a generic integer read plus truthiness coercion for `fw_syn_cook`, unlike runtime reload's strict boolean parser. Commit `3dfee9166c8de6ce8f7318456feb3f47f6e6f3bf` now checks the raw NVRAM result and accepts only complete 0/1 values before WAN side effects. Existing GNU89 tests cover malformed, signed, whitespace, overflow and backend-error inputs.
- The checker chain corrected stale getter assumptions in `e09cfd`, `03d36d6`, `43a31a9`, `5c707a1` and `b526cd2`. WAN callback #53229811709 and WAN route #53229811703 PASS on validation descendant `b526cd2`; later exact production-tree callback #53230949179 PASS.
- LAN DHCP IAPP retry in `bb485b672e33aa95a5e75c4809f10a9ea0344602` retains a PID 1 incomplete-action marker after failed `iappd.sh restart` and retries on unchanged RENEW. GNU89/ASan/UBSan policy compile/run passed. The initial source checker false positive was fixed by whitespace normalization in `9e7b503`; callback #53230337758 and #53230949179 PASS.
- Early boot TCP tweaks had a first-error errno loss: `write_tcp_tweak()` logged after raw `-1` writes, while the batch continued later writes that could overwrite errno. Commit `87a9c635b55405492d6da270ea9ea84e262ee325` captures errno before diagnostics, preserves the first raw failure across later writes, and adds GNU89/ASan/UBSan tests for ENOSPC retention and EIO fallback.
- WAN route #53230949322 first failed at a push/pull path-filter mismatch; workflow-only commit `eec865fed1092bc94c05a6c681e0cd008809b7e3` added the init/TCP policy/test paths to the pull_request filter. Exact WAN route #53231096220 PASS, including network sysctl regression, early TCP tweaks regression, WAN VLAN and static source checks.
- Production source SHA `87a9c63`: XY-C1 #53230949191 PASS Build/TRX/artifact (#18438179967); DBDC #53230949258 PASS on both boards with artifacts #18438915643/#18438855749. WAN callback, AP/router consumers, daemon-readiness, WAN teardown, miniupnpd, USB identity, HTTPD, DNSMasq, firewall startup, process inventory/lifecycle, XUPnPD, storage hotplug and NVRAM audit workflows also PASS. Current main `eec865f` differs only by workflow-filter correction. Hardware L4 remains NOT VERIFIED.
---

## 2027-01-02 — Clear accepted DHCPv6 IA-PD withdrawals from LAN address state

- On an accepted DHCPv6 Reply, IA application removes a zero-valid-lifetime/withdrawn prefix before the RC script runs. If no global address remains on `br0`, the callback's clean-miss path previously kept the old automatic `lan_addr6` NVRAM value, allowing a subsequent LAN reload to re-add a withdrawn prefix.
- Commit `b9340dee0ced861653c7456e5c8a528171ef425d` now publishes an empty sentinel on a clean lookup miss; the NVRAM publisher accepts empty only inside the checked native-DHCPv6 + `ip6_lan_auto=1` transaction. Regression now verifies the clear and reports a failed clear rather than silently succeeding; existing lookup-error fail-closed coverage remains.
- Exact WAN IPv6 native route rollback `#53224019266`, DHCPv6 IA `#53224019255`, IPv6 service-type `#53224019349`, WAN DHCP callback `#53224019334` and related IPv6/route/security checks passed on this SHA. NVRAM `#53224019249`, XY-C1 `#53224019217` and DBDC `#53224019293` were still pending at the latest poll.
- Natural valid-lifetime expiry follow-up COMPLETED in `26a609201a11f354bef6295341c0a46e31c3e91a`: `iapref_timo()` now queues/retries a LAN-only `LAN_PD_EXPIRE` callback after confirmed prefix deletion, retains retry state across delete/callback failures, and cancels stale expiry work after a renewed lease reconciles. DNS publication is explicitly skipped for this callback. Exact DHCPv6 IA #53228074854, XY-C1 #53228074826 and Process #53228075109 PASS.

---

## 2027-01-02 — Exact-source validation checkpoint

- Storage-hotplug WINS production SHA `b0f3681`: Process #53221904953 PASS, DBDC #53221904931 PASS on both JCG-836PRO/JCG-Q10Pro, and USB hotplug #53222458221 PASS; XY-C1 #53221904849 remains in its Build XY-C1 job with 62 successful steps and no failure.
- AI handoff size correction #097e109 passes #53223088314. The previous #53222841703 failure was the intended 131,072-byte cap; roadmap now measures 129,479 UTF-8 bytes.

---

## 2027-01-02 — Keep roadmap below the AI handoff size cap

- Removed the duplicate latest WINS/VLMCSD block already recorded in `SESSION_HANDOFF.md` and `dev_log.md`; compacted five completed historical entries while retaining their core outcomes and relevant validation references.
- `REFACTOR_ROADMAP.md` is now 129479 UTF-8 bytes, below the 131,072-byte handoff contract limit with margin. Documentation-only change.

---

## 2027-01-02 — Accept split-line storage function signature in WINS checker

- The Samba rerun on `fa68ca36ab2e76814f2723063160be8864954bd3` passed the inline workflow stage but the standalone `check_samba_wins_restart_refresh.py` failed because it searched for `int start_stor_apps(void)`; the actual C definition uses the valid split-line form `int\nstart_stor_apps(void)`.
- Changed the checker marker to the function identifier, leaving the function-body and before/after WINS lifecycle assertions intact. Checker-only; no C runtime source changed.

---

## 2027-01-02 — Align storage hotplug workflow with WINS before/after policy

- Exact USB storage hotplug run `#53221904894` on `b0f36811b7a8052a301e289f684d21d582728153` passed the other 68 steps and failed in the inline whole-caller-graph assertion at Python line 899. It still searched for the removed single post-state `wins_selector_status` read from the pre-fix implementation.
- Updated `.github/workflows/storage-hotplug-stability.yml` to require pre-start and post-start WINS snapshots, then the shared transition policy and queued DHCP refresh in order. Existing nmbd presence and first-error assertions remain. Checker-only; production source unchanged.

---

## 2027-01-02 — Correct Samba inline checker for wrapped WINS reads

- Exact Samba run `#53222173744` on `618970e7d81424da2bcea7a0e1f2aba246bdb0f5` failed at Python line 593 with `ValueError: substring not found`. The inline checker expected the pre/post `samba_read_boolean_status()` calls on one physical line, but the C source correctly wraps the arguments across lines.
- Changed the order markers to the stable assignment/call prefixes (`wins_before_read_status = samba_read_boolean_status(` and `wins_after_read_status = samba_read_boolean_status(`) while keeping the before → run_samba → after → policy → DHCP notification ordering assertions. Checker-only change.

---

## 2027-01-02 — Align Samba workflow contract with storage WINS snapshots

- Exact Samba configuration stability run `#53221904887` on `b0f36811b7a8052a301e289f684d21d582728153` failed in its inline source contract because `.github/workflows/samba-share-stability.yml` still searched for the removed post-state-only `samba_wins_dhcp_refresh_required()` call.
- Updated the workflow assertions to require pre/post WINS selector reads around `run_samba()`, the transition-aware `samba_wins_dhcp_refresh_required_for_restart()` policy, and DHCP refresh queue ordering. This is checker-only; the storage-hotplug runtime fix is unchanged.

---

## 2027-01-02 — Capture both WINS selector endpoints during storage hotplug

- Found an incomplete counterpart to the earlier `restart_smbd()` fix in `start_stor_apps()`: it detected nmbd presence changes and failed-start/absent recovery, but gated DNSMasq refresh using only the post-start `wins_enable` value. If the selector changed from enabled to disabled across the hotplug start, the code could retain DNSMasq's previously rendered local DHCP option 44 because the post-state-only gate returned false.
- Reused `samba_wins_dhcp_refresh_required_for_restart()` for the hotplug transition. The caller now snapshots the checked selector before `run_samba()`, reads it again only when nmbd presence requires reconciliation, and queues DNSMasq refresh if either side was enabled or either read was unknown. Stable disabled-to-disabled state avoids an unnecessary reload.
- The existing GNU89 policy test already covers enabled-to-disabled, disabled-to-enabled, both-disabled and unknown endpoint cases. Extended the Samba source contract to require the storage caller's before → daemon transition → after → policy → queued refresh ordering.

---

## 2027-01-02 — Retain VLMCSD recovery obligation across boot-time listener denial

- Found a second path into the protected-listener stop registry that bypassed the runtime recovery latch: `init_router()` calls `services_prepare_boot_listener_policy()` before `start_services_once()`. When boot mode cannot be read, that preflight contains/stops VLMCSD and boot startup skips it. The existing runtime latch was only set in `services_refresh_protected_listeners_runtime_policy()`.
- The firewall policy deliberately allows a later verified AP-mode refresh to recover local listeners even when boot-mode NVRAM was unreadable. Without a boot latch, that successful recovery promoted runtime authorization but left VLMCSD stopped and `_VLMCS._tcp` absent.
- Centralized the pending-latch policy and apply it in both boot preflight and runtime revoke paths before containment. The obligation survives grants until both VLMCSD start and DNSMasq refresh succeed. Added GNU89 cases for initial boot denial, repeated denial, canonical grant preservation, and noncanonical allow fail-closed behavior; extended the firewall source contract to require boot-latch-before-containment ordering.
- Firmware C change requires exact-SHA Firewall Startup, DNSMasq lifecycle, Process lifecycle and XY-C1 Build/TRX/artifact validation.

---

## 2027-01-01 — Fix second compact-form assertion in firewall recovery checker

- The follow-up Firewall Startup Stability run on `8bbe68d2cee1a34a802d8851049c26c23a5f48eb` passed the earlier condition but reached line 702 and failed because the checker searched compacted source using the whitespace-preserving token `return rc_first_service_start_status(`.
- Corrected the token to `returnrc_first_service_start_status(`. The failure is confined to the source-contract checker; production C and its behavior are unchanged. The next exact-SHA Firewall Startup Stability run is authoritative.

---

## 2027-01-01 — Align DNSMasq KMS checker with the new recovery latch

- The DNSMasq lifecycle workflow on `027a9bb341fe06266a9753eca2a84c247ad41857` failed at `check_dnsmasq_integer_options.py:239`. Its prior order assertion searched the first `if (!allow_listeners)`, which is now the new pre-stop latch assignment for VLMCSD recovery, rather than the later guarded DNS refresh block.
- Updated the source contract to anchor the refresh gate after `services_stop_protected_listeners_on_revoke()` and then assert the DHCP refresh call follows that gate. This changes only checker interpretation; runtime ordering remains unchanged. Exact-SHA DNSMasq and firewall workflows must be checked on this commit.

---

## 2027-01-01 — Fix firewall runtime recovery checker whitespace mismatch

- The exact-SHA Firewall Startup Stability run for `027a9bb341fe06266a9753eca2a84c247ad41857` reached `check_firewall_remote_service_revocation.py` and failed at line 699 before unit-test compilation. The checker had compacted the source text but searched it using a whitespace-preserving token for `if (remote_authorization_status != 0)`.
- Corrected the assertion to search the compact form `if(remote_authorization_status!=0)`. This is a test-checker-only correction; the VLMCSD recovery implementation is unchanged. The new commit must be checked on its own exact SHA.

---

## 2027-01-01 — Restore VLMCSD after runtime firewall authorization returns

- Found a real lifecycle gap in `services_refresh_protected_listeners_runtime_policy()`: a denied firewall/mode refresh stops `vlmcsd` and refreshes DNSMasq, but a later verified authorization grant only restores remote VPN listeners. The protected local service was left stopped indefinitely even when `vlmcsd_enable=1`; its `_VLMCS._tcp` SRV record therefore stayed absent until a separate manual restart/boot.
- Added a retry latch for the KMS daemon. A later refresh restarts it only after protected/remote/UPnP containment succeeds and the runtime mode state is promoted. DNSMasq is then rebuilt from live process inventory. The latch clears only when both daemon start and DNS refresh succeed; failures preserve the first error and leave recovery pending for a later refresh.
- Added unit coverage for canonical grant/containment gates and latch retention, plus source integration assertions for revoke → promote → start → DNS refresh → retry ordering. The firewall startup stability workflow is the exact-SHA validation target.

---

## 2027-01-01 — Tighten WINS/VLMCSD DHCP refresh regression coverage

- Added an explicit stable-WINS-enabled restart case: when `restart_smbd()` restarts Samba while `wins_enable` remains enabled before and after, DNSMasq still must refresh because `nmbd` was restarted. The policy already returns the required refresh; the missing case is now pinned in the C unit test and source checker.
- Extended the DNSMasq integration checker to verify that PID 1's `RCN_RESTART_NMBD`, `RCN_RESTART_WINS`, and `RCN_RESTART_VLMCSD` paths merge both daemon-operation and DNS refresh results in the required order. It also asserts runtime firewall-revocation DNS refresh errors participate in the returned status, not just diagnostics.
- Test-only change; no runtime source behavior changed. The Samba share-stability and DNSMasq lifecycle Actions on this exact commit are the required verification.

---

## 2027-01-01 — Withdraw firmware-update WINS refresh false positive

- Follow-up inspection of `services.c::stop_services_internal()` showed that `stop_services_without_usb_printer(0)` does not stop `nmbd`; the nmbd stop belongs to `stop_services_lan_wan()`, which firmware preparation does not call. Therefore the WINS/DHCP option-44 scenario proposed in commit `46475b8c79de26778460df320d3e62656ecca127` was incorrect.
- Reverted the unnecessary Samba-triggered DNSMasq restart and restored the pre-existing VLMCSD-only KMS refresh behavior. Firmware update's normal service stop group does stop VLMCSD; the existing rollback path refreshes KMS DNS after its restore attempt. No WINS production defect was established by this investigation.
- The exact-head Process lifecycle run for the withdrawn implementation was still in progress at correction time; the corrected commit will trigger fresh validation.

---

## 2027-01-01 — Refresh DHCP WINS state after firmware service teardown

- `stop_services_without_usb_printer(0)` stops `nmbd` while DNSMasq remains active. The DNSMasq renderer advertises the router's local DHCP option 44 only when live process inventory confirms `nmbd`; without a post-stop reload, clients could retain a stale local WINS endpoint during firmware preparation.
- Consolidated the existing VLMCSD KMS-discovery refresh with the Samba/WINS refresh into one conditional DNSMasq restart. Samba-capable builds always converge after the stop group (including partial-stop failures); VLMCSD-only builds retain the prior active-daemon condition. The refresh result is included in the first-error and firmware-abort gates. A valid external `dhcp_wins_x` value remains independently published by the renderer.
- Extended the firmware-update source contract to require the new ordering and failure propagation. Exact-head Process lifecycle validation is pending for this commit.

---

## 2027-01-02 — Align process lifecycle integration checker with idempotent LAN DHCP stop policy

- Exact Process lifecycle run #53217545587 on source commit `29fa5776f9c063621415fa7a5af7683100bca671` failed only because `scripts/check_process_lifecycle_integration.py` still required the pre-refactor raw `signal_errno` capture and literal grace-wait constant. Production code now accepts a missing/exited interface-scoped client as an idempotent stop, fails closed on unknown identity, checks deconfig grace status and preserves the primary errno before no-force termination.
- Updated the integration source contract to assert the current helper policy and complete stop ordering. This is checker-only; no firmware C source changed. Exact-head Process lifecycle validation is triggered by THIS COMMIT and must be inspected on its own main SHA.

---

## 2027-01-02 — Gate GPIO daemon readiness and repair process-lifecycle CI contract

- GPIO startup source/test sequence `a23897ed73cf9e9e9c6a7d379d1e8e3693be36bd` through `80a5a07b9b1e01ea58bdaed528941ed7222e7d80` serializes daemon ownership, bounds UNKNOWN/EAGAIN-only preflight retries and publishes readiness only after subscriber setup plus event-state initialization.
- Exact production SHA `80a5a07`: GPIO `#53214616744`, AP/router `#53214616818`, HTTPD `#53214616710`, Process inventory audit `#53214616677`, SkipDBv2 `#53214616733`, NVRAM `#53214616763`, XY-C1 `#53214616689` and DBDC `#53214616669` PASS. XY-C1 Build/TRX/artifact PASS (13,100,801-byte artifact); both DBDC boards Build/TRX/artifact PASS (18,556,457-byte and 21,688,891-byte artifacts). These prove L3 for `80a5a07`; L4 remains NOT VERIFIED.
- Process lifecycle `#53214616637` exposed a stale workflow-only GPIO assertion. Commit `3186a4c522484db1aa5f300192a5d6ed46b3b297` moved the assertion to the actual policy helpers and added the header to both symmetric path filters; corrected exact-head Process run `#53215476261` PASS on `3186a4c`. Other runs on that SHA: HTTPD `#53215476588`, MiniUPnP `#53215476284/#53215476218/#53215476216/#53215476266/#53215476273`, workflow size guard `#53215476334` and 802.1x `#53215476235` PASS.
- AI handoff validator `#53215476227` failed because `SESSION_HANDOFF.md` lacked the required literal `Before context exhaustion`; this checkpoint adds it and updates stale run states. Its replacement exact-head run is pending.
- No physical-router L4 or local full firmware build was performed.

## 2027-01-02 — Repair WAN DHCP renew reconciliation after LAN subnet changes

- Source/test commit `14b0a0175b55522fa0202a86c72bc09482ca67f3` fixes WAN IPv4 and IPTV unchanged-lease renewal paths that could leave an active WAN address overlapping a newly changed LAN subnet. Renew now obtains LAN IP/netmask from one checked NVRAM snapshot and forces BOUND reconciliation on overlap.
- Source/test follow-up `b3bcc48a2e4e7bfbc5bf7d5b9d1025c318e5b63e` makes previous-address overlap tri-state. Only a valid old IP/mask proven non-overlapping may preserve a conflicting renew; invalid or missing old metadata is UNKNOWN and forces full BOUND cleanup. Added GNU89 policy coverage for UNKNOWN.
- Checker-only commits `9348b403adf7da7d617a9eb0b9ab420c05c33d84`, `46114cee9e88b7ed0b2f0c4e75c5c3e9b7e730df`, `696a064d4f4b7421f63af77371d4dae4c55a93b7`, and `5a2fcf3fd112b4af1097bad310949099055b417e` corrected multiline whitespace, comment-sensitive matching and Python regex escaping. Earlier WAN workflow failures were checker-only; final exact-main workflow passed.
- Exact `5a2fcf3` WAN DHCP callback state stability `#53209400072` PASS (40/40 steps) and HTTPD Authentication/Security `#53209400151` PASS. Both runs are attached to the exact current main SHA.
- XY-C1 `#53209168880` and Wireless DBDC `#53209168867` remained IN_PROGRESS at last poll on production/test SHA `b3bcc48a2e4e7bfbc5bf7d5b9d1025c318e5b63e`; XY-C1 host checks had passed, Build was running, TRX and artifact upload were pending. L3 is NOT VERIFIED; physical-router L4 is NOT VERIFIED.
- Audited PID 1 startup results, `start_services_once()`, `stop_services_internal()`, stop-group errno aggregation and shutdown/firmware callers; no new reproducible ignored-result defect was found. Next: `stop_misc()` partial-stop behavior and `firmware_update_restore_misc_services()` rollback.
- No local full firmware toolchain or physical router was available.
---

## 2027-01-02 — Close PID-file signal authority races and reject malformed firewall grants

- Firewall source/test commit `c369eb9239e4b52b15346f1ece7300f423ff70e4` accepts only the canonical grant value `1` at the UPnP and VPN boot setter boundaries. Added GNU89 coverage for malformed integers and updated the remote-service source contract.
- Process source/test commit `dfe41e02341e0a4999d353f51d2dd6ec1219d321` re-reads the current PID-file authority after path-backed signal dispatch returns `ESRCH`, preserving replacement/live targets as retryable and retaining unknown-state errors.
- Follow-up process source/test commit `9bac56eb575a582504396b6eda874e5459da383b` applies the same authority revalidation to both earlier identity-loss exits. The integration checker now requires all three path-backed authority checks before snapshot release.
- Exact `9bac56e` Process inventory and lifecycle fail-closed regression `#53206463207` PASS (159/159 steps, no failures or skips); Service lifecycle ESRCH `#53206463133`, HTTPD `#53206463084`, VPN `#53206463127`, detect_link `#53206463143`, AP/router `#53206463192`, Process lifecycle inventory `#53206463128`, LLTD `#53206463152`, watchdog `#53206463118`, and NVRAM audit `#53206463115` also PASS.
- Exact-head XY-C1 Firmware Validation `#53206463147` PASS on `head_sha=9bac56eb575a582504396b6eda874e5459da383b`: Build XY-C1, Verify TRX output, and upload-artifact all PASS; unexpired artifact `XY-C1-firmware-9bac56eb575a582504396b6eda874e5459da383b` (13,100,272 bytes, ID `18428632271`) exists. Wireless DBDC production cross-build `#53206463081` also PASS on the same exact SHA.
- Exact-head L3 production validation is therefore VERIFIED for `9bac56eb575a582504396b6eda874e5459da383b`. AI handoff docs contract `#53207910634` PASS on docs SHA `31e89f2b8df4aebb59782368d38b6b0e40f05bcd`. Physical hardware L4 remains NOT VERIFIED. No full local firmware build was available; the focused local GNU89/ASan/UBSan check covered an isolated errno-policy helper only.
- Next distinct P1: review LAN DHCPv4 multi-WAN and DHCPv6 callback integration in `net_lan.c`/`net_lan6.c`, excluding the already completed LAN status snapshot and DHCPv6 IA teardown/Reply error fixes.

---

## 2027-01-02 — Fail closed on noncanonical firewall listener grants

- Production/test commit: `c34c4f099213572e6cc0e534af429b6118840fc4`.
- Found that the firewall listener policy used C truthiness for an authorization input: `if (start_allowed)` skipped revocation for any nonzero integer, and `start_allowed ? 0 : EACCES` treated values such as `2` or `-1` as a grant. Neighboring live-mode authorization paths already required exact `== 1`; malformed selector values must not bypass listener containment.
- Changed the start-status and stop/containment fast path to accept only `start_allowed == 1`. Added GNU89 policy regressions for `2` and `-1`, including assertions that denied/noncanonical values still invoke every stop callback. Updated both firewall source-checker contracts.
- Exact `c34c4f0` Firewall Startup `#53199644089` PASS, HTTPD `#53199644198` PASS, MiniUPnP lifecycle `#53199644232` PASS, AP/router `#53199644242` PASS, and Process lifecycle inventory `#53199644091` PASS.
- Exact `c34c4f0` XY-C1 `#53199644109`, Wireless DBDC `#53199644187`, Process inventory/fail-closed `#53199644139`, and NVRAM audit `#53199644123` remained IN_PROGRESS at checkpoint. No current-source L3 or hardware L4 claim.
- The earlier exact `1af85d9` Firewall Startup `#53199414896` and HTTPD `#53199414904` both PASS. Failed checker iterations `#53199113477` and `#53199233491` were diagnosed from logs and corrected before the green current Firewall Startup run.
- No local checkout/toolchain/router was available; all validation claimed here is from GitHub Actions.

- The AI handoff documentation contract `#53199923495` on doc commit `a7d1c56` failed on the missing literal `one atomic main commit` and exact section headings; corrected the document contract here. Recheck the next exact-head documentation run before closing the handoff checkpoint.
- Follow-up checkpoint: AI handoff documentation contract `#53200057165` PASS on doc commit `5eb85a7`; Process inventory/fail-closed `#53199644139` and NVRAM transaction audit `#53199644123` also PASS on source/test SHA `c34c4f0`. XY-C1 `#53199644109` and Wireless DBDC `#53199644187` remain IN_PROGRESS on that same source/test SHA.
---

## 2027-01-02 — Restore mandatory handoff checkpoint and record firewall restore errno fix

- Main source parent: 39afa78ecd8b672205e4e309bebd1c89a4890ba7. Current documentation commit repairs the handoff contract and records CI state; no product source changes.
- Exact Firewall Startup #53198393451 PASS on 39afa78. The new firewall restore callback snapshots errno immediately after doSystem(), performs diagnostic logging, then returns a status whose errno still represents the original command failure. Its focused GNU89 regression and workflow source-contract step passed.
- AI handoff documentation contract #53198288108 (f4edac3) and #53198393527 (39afa78) failed because SESSION_HANDOFF.md omitted the required mandatory end-of-session checkpoint heading/wording. This commit restores the required section and exact headings; validate its own exact-head run before calling the docs contract repaired.
- Service lifecycle snapshot-release errno regression #53198143190 PASS on 18ce03a; process inventory/fail-closed #53198143157 and inventory audit #53198143171 also completed PASS on 18ce03a. XY-C1 #53198143183 was host-only (firmware build/TRX/artifact skipped).
- Other 39afa78 exact runs PASS: process lifecycle inventory #53198393513, IPv6 service-type #53198393458, AP/router #53198393524, HTTPD #53198393552, FULLCONENAT #53198393463, VPN #53198393549, WAN DHCP #53198393501, workflow-size guard #53198393468. XY-C1 #53198393537, DBDC #53198393508, NVRAM #53198393502 and WAN route #53198393526 remained in progress at checkpoint.
- No local toolchain or hardware router is available. Current production L3 and hardware L4 are not claimed.

---

## 2027-01-02 — Preserve service lifecycle probe errno across snapshot release

- Beijing time: 2027-01-02 04:56 (UTC+8).
- Found an errno propagation defect in service_lifecycle_probe_targets(): after the current inventory was ABSENT, exact identity validation could return UNKNOWN/EACCES or the second absence confirmation could return CHANGED/EAGAIN. Releasing the temporary snapshot invoked the configured allocator release callback, which could replace the primary operation errno with EBUSY. The result enum remained UNKNOWN/CHANGED, but the errno contract was broken.
- Source commit: 5969e5091d2c419d19e36e08cce3fd20f85250a4. Both failing branches now capture a normalized primary errno before releasing the snapshot and restore it before returning.
- Regression follow-up: 18ce03a4b04db049e9c1b64bb5519baac742dd8d. Added a post-TERM UNKNOWN validation case (EACCES despite a release callback that sets EBUSY) and strengthened the existing same-name replacement probe case to assert EAGAIN survives release. Updated the integration checker and exact workflow source contract.
- Exact 5969e509 Service lifecycle ESRCH run #53198028884 PASS (GNU89 compile, ASan/UBSan runtime, inline source-contract checks). Exact 18ce03a Service lifecycle run #53198143190 was IN_PROGRESS; Process inventory/fail-closed #53198143157 QUEUED; inventory audit #53198143171 and XY-C1 #53198143183 IN_PROGRESS. Poll exact-head results before claiming the strengthened tests passed.
- Firewall Startup #53197862869, XY-C1 #53197862647, HTTPD #53197862760, AP/router #53197862767, MiniUPnP #53197862666 and Process inventory audit #53197862746 all PASS on 5708aab. These do not validate later service lifecycle production changes.
- No local checkout/compiler or hardware router was available. Current-main TRX/artifact L3 and router L4 remain unverified.

---

## 2027-01-01 — Propagate GPIO LED discovery failures into PID 1 boot status

- Parent main: `384eb2b681af93f73f89430c5abfd11b8118e3a7`. `rc_led_control_one()` previously interpreted `search_gpio_led()` returning mask zero as a valid absent-device result, even when `opendir()`, `readdir()` or `closedir()` had failed. PID 1 therefore treated boot LED setup as successful while the LED inventory was unreadable.
- Added `search_gpio_led_status()` backed by a callback-driven scan-cache policy. Complete empty scans remain cacheable; transient/incomplete scans preserve the previous cache/output and return the errno-style failure so the next call retries. `rc_led_control_one()` now propagates that error into the existing first-error PID 1 boot LED aggregation. Legacy `search_gpio_led()` remains available for noncritical callers.
- Added GNU89 regression cases for first-scan failure, unchanged output/cache, retry success, valid empty caching, negative-error normalization and invalid arguments. Extended the GPIO scan source guard and RC LED boot source contract; both focused workflows watch the shared header/source and tests.
- Atomic source commit: `aef17c84e5b4336a19927fa9ebd71157fcb6056f`. Follow-up checker commits: `f59ccf821d146a741a6cf20a26b3d1c6f424ec75` (make the checked signature explicit) and `3b936f5068b13cf96189255b8dc5fbab4e21ddea` (correct the failure diagnostic). No force update; each `main` update used expected-SHA compare-and-swap.
- Exact `aef17c8` GPIO sysfs/device-tree retry workflow #53195805655 PASS (GNU89 `-Wall -Wextra -Werror`, ASan/UBSan C regression and source checker). Exact `aef17c8` RC LED boot regression #53195805621 PASS, including the checked NVRAM, PID 1 boot LED, GPIO brightness-write tests and source contract. Exact latest checker head `3b936f5` GPIO scan workflow #53195897475 PASS. XY-C1 #53195897525 (exact `3b936f5`) was still running its pre-build host checks; XY-C1 #53195805040 and Wireless DBDC #53195805130 (exact production source `aef17c8`) were still building at the last poll. Do not infer a firmware build/TRX/artifact pass from completed host tests.
- No local checkout/build environment or physical router was available. Exact-source production TRX/artifact L3 and router L4 remain unverified.
- Next: poll #53195897525, #53195805040 and both jobs in #53195805130; diagnose any failed step from its log. Then continue a distinct caller-backed P1 service/network result-propagation defect, without reopening the completed WINS/DHCP/WAN identity audits.

---

## 2027-01-01 — Fence same-name process replacement across signal and stop-wait validation

- Base SHA: `27c1208e1a38164961415e0c8a16889acee1c1d9`; resulting commit: THIS COMMIT (service lifecycle policy, GNU89 fake-ops regression, and exact test workflow assertion).
- Found a service-name target TOCTOU in `service_lifecycle_signal_targets()`: the initial and preflight inventory could contain PID A; a later exact-PID validation could report A absent after A exited, while PID B with the same service name appeared after the preflight rescan. The old `PROCESS_PRESENCE_ABSENT` branch silently skipped A and returned `STOPPED`, so reload/notification callers saw success although no signal reached B.
- Added a generation-aware selector rescan before accepting an absent identity and skipping its signal. A new same-name identity outside the captured set returns `SERVICE_LIFECYCLE_CHANGED/EAGAIN`; unreadable/inconsistent state remains fail-closed. Existing behavior for an ordinary exit with no replacement remains STOPPED.
- Added a deterministic injected interleaving: preflight sees A, the second validation drops A and publishes B, and notification must return CHANGED with zero signals. The ESRCH race workflow now requires this test to be registered and runs it under GNU89, ASan and UBSan.
- Immediate diff review found the injection trigger counter was initially declared on the fake context but accessed on a fake service; test-only follow-up `29a5c17` moved it to the owning struct. Exact `29a5c17` Actions passed service ESRCH #53191849244, watchdog #53191849160, process inventory #53191849444, process fail-closed #53191849199, NVRAM audit #53191849596, MiniUPnP #53191849309/#49334/#49289/#49282/#49253/#49177, 802.1x #53191849263, AP/router #53191849295, HTTPD #53191849163 and AI docs #53191849469. XY-C1 validation job #53191849281 passed but uploaded no artifact, so current-source TRX/L3 artifact is unverified.
- Follow-up review found the analogous wait-probe race: the probe could scan ABSENT, validate the original PID absent, and miss a same-name replacement published during validation. THIS COMMIT adds a post-validation tri-state rescan and a fake-process regression. Exact-SHA Actions are pending; local checkout/toolchain and physical router are unavailable.

## 2027-01-01 — Fix embedded WAN DHCP workflow contract for graceful ZeroConf stop

- Base SHA: `23c04bbba41a010ff6fa2554bc1e33be3fa5d612`; resulting commit: THIS COMMIT (one duplicated inline workflow assertion plus handoff/log update; no production C changes).
- The exact `23c04bb` WAN DHCP callback run #53191146860 failed at the workflow's embedded Python source contract (job #164716569399, assertion line 1858). All 36 preceding test/compile/source checks passed, including the ZeroConf shutdown GNU89/ASan/UBSan regression and the WAN retry-intent checker; the embedded workflow block still expected `kill_services(services, 3, 1)` in `wan_viptv_dynamic_stop_callback()`.
- Production `net_wan.c` correctly uses bounded non-forced `kill_services(services, 30, 0)`. Updated the embedded contract to the actual graceful-stop behavior. WAN route run #53191146878 already PASS on `23c04bb`; the other exact runs shown in the same push batch (AI docs, MiniUPnP test families, 802.1X and HTTPD) also PASS.
- No production source behavior is changed. Local checkout/toolchain and physical router remain unavailable; current-source XY-C1 Build/TRX/artifact and router L4 are NOT VERIFIED.

## 2027-01-01 — Align WAN DHCP retry and VLAN source contracts with graceful ZeroConf stop

- Base SHA: `a4a4d257c235bde09f6648b0b5da359ef8bd85bd`; resulting commit: THIS COMMIT (two host source-contract corrections and current handoff checkpoint; no production C changes).
- Exact WAN DHCP callback #53190844236 failed at `check_wan_dhcp_retry_intent.py`: the IPTV dynamic stop callback is now required to drain `zcip-viptv` non-forcibly with `kill_services(services,30,0)`, but the checker still expected the old `(3,1)` force-kill.
- Exact WAN route #53190844240 failed at `check_wan_vlan_setup.py`: it still expected both ZeroConf names in `svcs_wan[]`; current `stop_wan_locked()` intentionally places them in `svcs_zcip[]`, drains them before the IPTV lifecycle lock, and later stops the remaining `svcs_wan[]` inventory. WAN teardown #53190844219 already PASS on the same SHA, and its new source contract validates the new order.
- Updated both checkers to validate bounded non-forced monitor draining, distinct process inventories, and pre-lock drain ordering. All relevant workflow path filters already include both scripts. Exact reruns are pending on THIS COMMIT.
- Reviewed every ZeroConf stop caller; no additional stop caller was found outside the two expected adapters. WAN callback identity-to-lease generation review remains a negative finding because stop/restart drains those callbacks before WAN identity reselection; no unsupported production fix is added.
- No local checkout/toolchain or current-source XY-C1 build is available; physical-router L4 remains NOT VERIFIED.

## 2027-01-02 — Align ZeroConf lifecycle source contracts with graceful pre-lock drain

- Beijing time: 2027-01-02 03:52 (UTC+8).
- Base SHA: `bb03e3faaa57b197a7aaf6850313fa8ffac597df`; resulting commit: THIS COMMIT (two stale checker contracts plus handoff; no further production source changes).
- WAN DHCP callback run #53190462992 on `bb03e3f` compiled and ran the new GNU89/ASan/UBSan ZeroConf shutdown regression successfully, and `scripts/check_wan_zcip_lifecycle.py` passed. It then failed at `scripts/check_iptv_nvram_status.py`, whose old contract required both ZeroConf processes inside `svcs_wan[]` and a force-kill stop. WAN teardown run #53190463172 failed at its embedded equivalent assertion; the preceding DHCP release and LAN IPv6/bridge IPv6 tests passed.
- Updated both contracts to require the two process identities in the separate `svcs_zcip[]` list, a bounded non-forced stop before the IPTV lifecycle lock, exclusion from the later `svcs_wan[]` list, and the dynamic IPTV rollback's non-forced stop. Existing proxy lock/identity stop ordering and remaining WAN daemon stop ordering are preserved.
- Exact-head validation of THIS COMMIT is required for both WAN DHCP callback and WAN teardown workflows. Current production firmware build and physical-router L4 remain unverified; no local checkout build is available.
- Next: check both exact-head Actions, then recheck the pending process-lifecycle, storage-hotplug and DBDC jobs from parent `bb03e3f`; continue a distinct caller-backed lifecycle defect.

## 2027-01-02 — Close manual wireless PID 1 dispatch verification

- Base SHA: `c3e70006baf629a0c7cedc05fd7b74809bea4ce3`; resulting commit: `879d64e403638632c0129e06e14b90741bff732d` (wireless workflow source-contract correction).
- The exact wireless run #53186862458 on `c3e7000` failed only at the old GPIO callback assertion, which still expected direct radio/guest helper calls from six `gpio_btn` callbacks. Updated `.github/workflows/wireless-radio-state.yml` to require each callback to enqueue the correct PID 1 event, prohibit direct state/driver/bridge mutation, and verify the queue helper checks/logs notification failure.
- Static cross-file validation confirmed all six GPIO callbacks map to their header event values and PID 1 dispatch branches; the broader workflow already checks 18 manual event definitions and 14 CLI aliases. Exact `879d64e` Wireless radio state run #53187013703 PASS, including all policy, guest isolation, schedule, GPIO and status propagation steps. Workflow size #53187013705, AI handoff docs #53187013780 and HTTPD #53187013745 also PASS.
- Exact `879d64e` XY-C1 run #53187013720 succeeded as host-only because its diff had no production firmware inputs; Build/TRX/artifact stages were skipped. The unchanged production source tree at `2f1e7eecdf46186d52ec8be9311c4bd42f919b64` passed Build XY-C1, TRX verification and artifact upload in #53185931321; artifact #18419853368 (13,099,245 bytes). Compare `2f1e7`..`879d64e` contains only workflow/checker/docs paths, not production source.
- On parent `c3e7000`, WAN DHCP callback #53186862598 PASS; NVRAM audit #53186862543 PASS; WAN route #53186862139 PASS; DNSMasq #53186862556 PASS; Firewall Startup #53186862617 PASS; Samba share #53186862535 PASS; LAN bridge/wireless wait #53186862483 PASS; manual LAN resolver route #53186862073 PASS; DBDC builds #53186862417 both completed successfully. XY-C1 #53186862541 remained in progress at the last poll.
- The experimental strict AP gateway cleanup from `97b25d3` was reverted in `c3e7000` to preserve deletion of legacy abbreviated IPv4 routes; no such change remains in the production source.
- Local checkout/compilation and physical-router tests were unavailable. L4 remains NOT VERIFIED.
- Next: review callback identity-to-lease snapshot generation consistency in `wan_interface_callback_status()`, `udhcpc_bound()`, `udhcpc_renew()` and `wan_dhcp_renew_state_snapshot()`; implement only after a deterministic regression proves an unsafe interleaving.

## 2027-01-02 — Enforce PID 1 queue semantics in wireless status workflow

- Base SHA: `97b25d347db942944331c956fa3302fd85e244b5`; updates the wireless workflow's inline source contract and handoff/roadmap recovery data.
- Exact wireless run #53186166826 on `4b2df87255413db10faef8c872b34633effef43a` passed the shared alias-dispatch and guest-isolation checkers, then failed in the final inline assertion because it still required `ret = rc_manual_toggle_radio_status(...)` and `rc_manual_change_radio_status(...)` directly inside short-lived applets. Those applets now correctly return `notify_rc_status(RCN_MANUAL_WIFI_...)`.
- The obsolete source gate is replaced with 14 explicit CLI contracts: exact alias→notification mapping, macro definition, PID 1 matching checked operation, merged action status, and no direct radio/guest mutations in `rc_main`.
- Parent `e0db48e` already added `notify_rc.h` to both wireless and MiniDLNA trigger path lists. Parent `97b25d3` added LAN resolver gateway-before-route-teardown validation; its dedicated resolver route #53186563331 and LAN bridge/wireless settle #53186563309 PASS. WAN DHCP callback #53186563545 was FAIL at last poll and is next to triage; other process, HTTPD, NVRAM, DBDC, wireless, networkmap, XY-C1 and WAN-route jobs remained pending.
- Local compilation is unavailable because container DNS cannot resolve github.com. This exact workflow correction is pending CI; no compile, firmware or hardware result is claimed.
- Next: confirm the full wireless workflow passes and diagnose the WAN DHCP callback failure, then continue an independent P1 service-lifecycle/network-state slice.

## 2027-01-02 — Track notification header dependency in MiniDLNA workflow

- Beijing time: 2027-01-02 03:15 (UTC+8).
- Base SHA: `4b2df87255413db10faef8c872b34633effef43a`; resulting commit: THIS COMMIT (workflow and canonical recovery-record update; no production C behavior changed).
- The shared checker scripts/check_rc_service_alias_dispatch.py, invoked by MiniDLNA's first regression step, reads trunk/user/shared/src/notify_rc.h. The workflow already tracked the checker itself but not this header, so a header-only correction could leave the MiniDLNA checker stale and downstream tests unexecuted. Added the header to both push and pull_request path filters; lists remain identical. The workflow file itself is also tracked, so this correction triggers exact-head validation.
- Fresh validation is required: MiniDLNA #53185634711 on older parent e0127f0 failed before its GNU89/ASan/UBSan and transactional config tests due the stale shared checker; wireless #53186166826 was queued on 4b2df872. No local host test or L3/L4 validation is claimed.
- Next: verify exact-head wireless and MiniDLNA Actions, then continue the P1 RC/PID 1 startup-result or service-lifecycle defect.

## 2027-01-02 — Align guest isolation source contract with PID 1 notification dispatch

- Beijing time: 2027-01-02 03:13 (UTC+8).
- Base SHA: `2f1e7eecdf46186d52ec8be9311c4bd42f919b64`; resulting commit: `4b2df87255413db10faef8c872b34633effef43a` (checker-only).
- Wireless radio-state #53185931312 passed the serialized manual Wi-Fi dispatch checker and preceding radio/guest policy regressions, then failed at scripts/check_guest_lan_isolation_status.py:935: four assertions still expected manual_change_guest_rt/wl() directly in RC CLI aliases. Those aliases now queue RCN_MANUAL_WIFI_*_GUEST_* events for PID 1. The checker now requires each exact event enqueue and prohibits direct mutation; the companion dispatch checker still verifies PID 1's operation and status merge.
- No production C source changed. Replacement wireless validation #53186166826 was queued on this commit. No local checkout tests, firmware build or hardware test are claimed.

## 2027-01-02 — Separate manual wireless event macro names from replacement values

- Beijing time: 2027-01-02 03:11 (UTC+8).
- Base SHA: `e0127f01259bc5c34dfaa5562f88363d0fa27eb9`; resulting commit: `2f1e7eecdf46186d52ec8be9311c4bd42f919b64` (four whitespace-only header corrections).
- The shared PID 1 dispatch checker required a literal space after each event macro identifier, while four token-adjacent #define forms in notify_rc.h failed that contract. Added a visible separator to the four event definitions without changing their replacement strings or runtime semantics.
- The wireless workflow on this SHA passed the alias dispatch checker but later exposed the independent stale guest-isolation caller assertion; that was corrected in 4b2df872. Exact firmware and hardware validation are not claimed.

## 2027-01-01 — Serialize manual Wi-Fi and guest transitions through PID 1

- Base SHA: `af76d0242c5a096bca6bb88f74513e59b98d2b1b`; this atomic source commit is the new `main` head.
- Caller review found that CLI aliases for radio power/enable and guest enable, plus all six GPIO button callbacks, called the manual wireless/bridge operations directly from short-lived `rc` and `gpio_btn` processes. At the same time PID 1 handled scheduled controls and whole-band restarts. On boards where radio control delegates to `restart_wifi_rt/wl()`, shared driver teardown/reload could overlap; concurrent guest changes could interleave bridge membership and isolation operations.
- All manual power-toggle/on/off, persisted radio-enable toggle/on/off, and guest-enable toggle/on/off requests now enqueue named notification events. PID 1 performs the existing checked functions and merges their result into the notification's failure marker. CLI and GPIO paths share the same serialized execution path; no per-process direct driver/bridge mutation remains at these entry points.
- Expanded `check_rc_service_alias_dispatch.py` to verify all 18 event definitions/handlers, all public RC aliases, six GPIO callback mappings, no direct operation calls in those entry points, and result merging. Wireless workflow now tracks `notify_rc.h` in both push and PR filters.
- Exact-head wireless-radio-state Actions are pending. Local test execution remains unavailable because this container cannot resolve github.com; no firmware build or hardware validation is claimed.
- Previously validated in this session: networkmap ARP snapshot #53183573661 PASS; storage hotplug #53183842350 PASS; AI docs #53183842368 PASS; process lifecycle #53183573753 PASS; HTTPD #53183842354 PASS; 802.1X #53183842188 PASS; six MiniUPnP checks #53183842261/#53183842306/#53183842259/#53183842314/#53183842348/#53183842256 PASS. XY-C1 #53183842383 passed its job but skipped Build/TRX/artifact stages, so no L3 claim.
- Next: validate the wireless dispatch change on its exact SHA, then continue another caller-backed P1 slice.

## 2027-01-01 — Align storage hotplug WINS source contract and restore handoff checkpoint accuracy

- Base SHA: `b5386798872e624e2ff14ac6a8c625279ccd3068`; resulting commit: THIS COMMIT.
- The networkmap signal/lifecycle workflow #53183573661 PASS, including the GNU89 ARP snapshot regression and source checker; workflow-size #53183573627 PASS. Process lifecycle #53183573753, HTTPD #53183573601, 802.1X #53183573623 and six MiniUPnP checks #53183573619/#53183573626/#53183573653/#53183573655/#53183573658/#53183573687 PASS.
- AI docs #53183573689 failed only because the handoff omitted the exact mandatory-checkpoint sentence; restored the repository-required wording.
- Storage hotplug #53183103293 on product SHA 1752e307 completed FAIL after its test steps passed. Its source checker still expected samba_nmbd_presence_may_have_changed(), while the caller uses samba_nmbd_dhcp_refresh_required(before, after, service_status). Updated the stale contract and added an assertion that the launch status participates in that reconciliation call.
- On exact SHA 06c859, Samba #53183358139 PASS. On the networkmap source SHA, XY-C1 #53183573710 and NVRAM transaction audit #53183573633 were still in progress at last poll.
- A local clone/host-test attempt failed because the container could not resolve github.com; no local compile/test is claimed. The exact networkmap GitHub Actions host regression did pass.
- Next: verify storage-hotplug and AI docs on THIS COMMIT, then close pending XY-C1/NVRAM checks before selecting a distinct caller-backed P1 task.
## 2027-01-01 — Snapshot networkmap ARP inputs in one checked NVRAM transaction

- Base SHA: `06c8590ad710f3303b2e24de352fcf1f17ea73f6`; resulting commit: THIS COMMIT.
- Caller review found `nmap_init()` read `lan_hwaddr`, `lan_ipaddr_t` and `lan_netmask_t` with three independent `nvram_safe_get()` calls. DHCP lease publication updates the LAN address/netmask tuple transactionally, so a scan could mix generations; each safe getter also hid backend/lock failures as empty strings.
- Added one checked begin/get/end snapshot under the shared-userland NVRAM transaction lock. Values are copied before the cache's next read; missing, oversized, read-failed or release-failed snapshots are rejected and cleared. The first read error remains primary over a later release error.
- Added GNU89/ASan/UBSan policy regression coverage for the single ordered transaction and begin/read/missing/oversize/release failure paths. Updated source-contract assertions, both workflow path filters and the Makefile dependency.
- Exact-head networkmap Actions are pending. Local tests NOT RUN (no checkout); no firmware/TRX or L4 hardware validation is claimed.
- Prior 96f8484 SHA had XY-C1 Build, TRX verification and artifact upload PASS (#53181237335; artifact `18419062395`). That result is not evidence for this changed source tree.
- Next: verify networkmap Actions on THIS COMMIT, reconcile parent HTTPD #53183358230 and any pending WINS-hotplug run, then continue a distinct caller-backed P1 service-lifecycle/network-state review.

## 2027-01-01 — Align Samba lifecycle source checker with failed-start WINS reconciliation

- Base SHA: `1752e307a65a8037ed255dc39df4bc23e5d88867`; resulting commit: THIS COMMIT.
- Samba share #53183103275 passed the GNU89 config-publication and detached-daemon rollback tests, then failed at the old inline source assertion in `start_stor_apps()`. It still searched for `samba_nmbd_presence_may_have_changed()`; product code now gates the refresh via `samba_nmbd_dhcp_refresh_required(before, after, service_status)`. Updated the checker to require the new helper call and preserve after-scan -> refresh-policy -> DHCP enqueue order.
- The new policy regression for stable ABSENT -> ABSENT with failed `run_samba()` passed in the same Samba workflow before the later inline checker failed.
- Storage hotplug #53183103293 was running its Transmission/Aria startup status checks at last poll, with no preceding failed step.
- No production C changes in this checker-only commit. Local host tests NOT RUN; target firmware/TRX and L4 router validation NOT VERIFIED.
- Next: verify exact-head Samba and storage-hotplug workflows; then continue a separate P1 source issue.

## 2027-01-01 — Reconcile WINS DHCP publication after stable-absent failed Samba hotplug start

- Base SHA: `5c19725601787ff070402191a5ceb427c65ef7ff`; resulting commit: THIS COMMIT.
- Caller trace found a stale-publication gap in `start_stor_apps()`: it refreshed DNSMasq only when the before/after nmbd inventory differed. If nmbd had already crashed before the pre-scan and the subsequent `run_samba()` retry failed, the inventory remained ABSENT -> ABSENT and no DHCP refresh was queued. DNSMasq's local WINS option is process-gated; `watchdog.c` has no nmbd recovery/refresh monitor, while explicit restart notification paths are separate.
- Added `samba_nmbd_dhcp_refresh_required(before, after, samba_start_status)` to refresh on the usual presence transitions and also on failed Samba startup with nmbd absent at both endpoints. Stable absent/success and stable running/unrelated-failure remain no-refresh. The caller retains the checked WINS selector gate, preserving no-refresh when WINS is disabled and fail-closed refresh when the selector is unreadable.
- Extended GNU89 policy regression and storage-hotplug source contract. Fresh exact-head Samba and storage-hotplug Actions are required; no local checkout/host tests, firmware artifact or L4 device validation.
- Prior WINS selector-generation fix remains PASS on product SHA `96f8484...`: Samba run #53181656332 (22 steps) and workflow-size #53181656429. AI docs #53181884107, MiniUPnP #53181884083 and 802.1X event-loop #53181884110 PASS on its checker-only descendant.
- Next: inspect exact-head Samba/storage/AI/size Actions for THIS COMMIT; then recheck the original XY-C1, storage-hotplug and process-lifecycle runs.

## 2027-01-01 — Restore required handoff section heading

- Base SHA: `f8a9d2fd08ef059bb7e995d97972b421a7c764f8`; resulting commit: THIS COMMIT.
- Samba share configuration stability #53181656332 PASS on `f8a9d2fd08ef059bb7e995d97972b421a7c764f8`; all 22 job steps passed, including config publication/rollback regressions, inline WINS generation-order contract and the new standalone `check_samba_wins_restart_refresh.py`.
- Workflow-size guard #53181656429 PASS on `f8a9d2fd08ef059bb7e995d97972b421a7c764f8`.
- AI handoff docs #53181656375 failed only because the handoff used `## Active source task` instead of the checker's required exact heading `## Active task`. Restored the canonical heading; atomic commit wording and the `Before context exhaustion` rule are already present.
- Other exact-head workflows on `f8a9d2fd08ef059bb7e995d97972b421a7c764f8` were still running at last check; this doc-only commit should re-run handoff validation.
- Next: verify AI docs on the new SHA and reconcile remaining CI tied to the WINS source change. No local tests, target firmware/TRX or L4 hardware checks claimed.

## 2027-01-01 — Fix WINS post-state checker token and handoff checkpoint wording

- Base SHA: `0d3e7012248c809f777e222cb33bd12be80ba43f`; resulting commit: THIS COMMIT.
- Fresh Samba run #53181468004 compiled and ran both C regressions, then stopped in the updated inline source contract. The traceback was at embedded Python line 568: the post-state getter is split over two C source lines, so the exact literal including `&wins_after_enabled` and whitespace did not match. Changed the source check to locate the stable function-call prefix and independently assert the output argument in the relevant span.
- Fresh AI handoff run #53181467824 reached the documentation checker and failed only because the handoff lacked the literal phrase `Before context exhaustion`. Added that phrase and the required action to the mandatory checkpoint rule.
- Workflow-size guard #53181467899 PASS on parent `0d3e7012...`. The Samba standalone WINS helper checker was skipped by the inline source-check failure and needs a fresh run.
- Storage hotplug #53181237289, XY-C1 #53181237335 and process lifecycle #53181237436 on `96f8484...` were still running at last poll; storage daemon start/stop #53181237364 PASS on that parent SHA.
- No local host tests. No target firmware/TRX/artifact PASS or L4 hardware validation claimed.
- Next: verify the new exact-head Samba inline/standalone checks and AI docs; reconcile the older in-progress storage/XY-C1/lifecycle runs.

## 2027-01-01 — Repair Samba WINS and AI handoff checker expectations

- Base SHA: `96f8484a3c6b9e946b1fd769706144b620d25b12`; resulting commit: THIS COMMIT.
- Samba run #53181237326 compiled and ran the GNU89/ASan/UBSan process-policy regression, including the new WINS before/after selector cases, then failed in its inline Python source contract at line 566. The contract still required `samba_wins_dhcp_refresh_required()` in `restart_smbd()`; production now uses the dual-snapshot `samba_wins_dhcp_refresh_required_for_restart()` after a checked post-transition read. Updated the inline assertion to require unlock -> post-state read -> dual-snapshot decision -> DNSMasq refresh and reject the removed helper.
- AI handoff run #53181237226 failed because the handoff rule did not contain the exact literal phrase `one atomic main commit`. Reworded the rule so the checker can validate the same complete-tree, one-commit, expected-SHA non-forced CAS procedure.
- The new standalone WINS checker was skipped by the earlier inline failure; both inline and standalone checks need fresh exact-head validation.
- Storage hotplug #53181237289, workflow-size #53181237367, XY-C1 #53181237335, storage-stop #53181237364 and process lifecycle #53181237436 were pending/in progress at the last poll. No firmware/TRX/artifact PASS is claimed; local tests and L4 hardware NOT RUN.
- Next: verify exact-head Samba, AI docs and size guard, then reconcile outstanding runs before resuming P1 lifecycle work.

## 2027-01-01 — Close the WINS selector-generation race during Samba restart

- Base SHA: `d6033b463d50db2818c6c04e4e0698633cd84ce9`; resulting commit: THIS COMMIT.
- Caller trace found that `restart_smbd()` made its DHCP option-44 refresh decision from the preflight `wins_enable` read, while `run_samba()` / `start_wins()` independently re-read the selector under their own publication locks before rendering/starting nmbd. A concurrent 0 -> 1 change could therefore start WINS but skip the DHCP refresh.
- Added a post-transition checked WINS selector read and a policy that refreshes on either enabled endpoint or either unknown/invalid selector; stable 0 -> 0 still avoids a needless dnsmasq restart. Added GNU89 policy cases for 0 -> 1, 1 -> 0, stable disabled, unknown/invalid reads and no attempted restart. Added exact source-order contract.
- This commit is the implementation and regression; exact-head Samba/storage/XY-C1 Actions must provide verification. No local checkout, target firmware or L4 hardware test is available.
- Next: inspect exact-head Actions for this commit, then continue the next distinct P1 service/network-state defect.

## 2027-01-01 — Align wireless radio errno checker with coherent iNIC selector snapshot

- Base SHA: `e3627d64c492b7cfbe497e2ad2c507dd0c81cc77`; resulting commit: THIS COMMIT.
- Exact Wireless radio run #53179570416 passed source/policy steps 3–25, then failed in step 26, `Verify wireless radio-control errors retain their backend cause`. The complete job log shows `scripts/check_wireless_radio_control_error.py:785` raised `ValueError: substring not found`.
- Root cause: this source contract still expected removed `policy_status / cannot read inic_disable` and `auth_mode_status / cannot read authentication mode` failures directly inside `start_wifi_ap_rt_internal()`. Current implementation uses one checked `wireless_inic_start_config_snapshot_read(&inic_snapshot)` for both selectors and returns through `operation_status` with diagnostic `iNIC startup aborted: cannot read coherent startup configuration`. Updated the checker to validate that single operation-status/errno-restore path, while preserving guest schedule and non-iNIC error checks.
- No production C changed. Snapshot policy GNU89/Werror/ASan/UBSan regression PASS in Wireless 802.1X boot rollback #53178833192 on product SHA `a3a642f...`; USB modem checker #53179398628 PASS on `1d596203...`.
- On `e3627d64c492b7cfbe497e2ad2c507dd0c81cc77`: AI docs #53179570468, workflow size #53179570456, 802.1x event-loop #53179570407, HTTPD #53179570431 and the listed MiniUPnP regression runs PASS. XY-C1 #53179570414 concluded success but Build/TRX/artifact were SKIPPED because this descendant had no additional firmware-input change; no new L3 claim.
- Local host tests NOT RUN (no checkout); L4 hardware NOT VERIFIED.
- Next: verify exact-head Wireless checker and docs/size/source workflows, then resume a distinct P1 service lifecycle/network consistency defect.



## 2027-01-01 — VTS per-entry NVRAM snapshot consistency

Implemented a single immutable VTS row snapshot for IPv4 NAT and filter rule generation. The snapshot transaction rechecks `vts_enable_x` and `vts_num_x` alongside all indexed rows to detect stale auxiliary-snapshot state; it returns `EAGAIN` on gate/count drift and skips dormant VTS reads while NAT is disabled. Added a standalone GNU89 regression for generation pinning, gate/count races, read/close error paths, protocol defaults, source wildcards and OTHER protocol handling. Updated dependent workflow/source checkers as CI failures exposed old assumptions. Latest source SHA: `9a2c80f123f9d1320fa0113912dd2dd5722c9a25`.

Verification caveat: earlier Actions failures were diagnosed and fixed in follow-up atomic commits. The latest exact-SHA Actions result for `9a2c80f123f9d1320fa0113912dd2dd5722c9a25` remains unconfirmed at this handoff point; inspect the exact run/job logs before calling this slice green. No full firmware image build was run.


## 2027-01-01 — VTS dormant NAT state and edge-case regression

At `94dcfeb41bb2f5bc7ef454bf099b3836717dd887`, corrected the dormant-NAT path so an enabled/configured VTS table does not block startup when global NAT is disabled; the helper returns an empty snapshot without opening an NVRAM transaction. Extended the test to cover this exact state, oversized live row count, and an OTHER-protocol-number getter failure. Actions lookup:
- MiniUPnP NFQUEUE SSDP packet framing regression #53255033446: completed/success; NFQUEUE IPv4/UDP framing: completed/success
- MiniUPnP UDP datagram receive framing regression #53255033468: completed/success; udp-receive: completed/success
- 802.1x event-loop, descriptor and RADIUS safety #53255033507: completed/success; Signal deferral, FD_SET and RADIUS datagram bounds: completed/success
- MiniUPnP SSDP M-SEARCH header bounds regression #53255033488: completed/success; ssdp-header: completed/success
- MiniUPnP select descriptor bounds regression #53255033482: completed/success; bounds: completed/success
- MiniUPnP network and lease text input safety #53255033504: completed/success; text-policy: completed/success
- MiniUPnP options parser whitespace and pointer safety #53255033472: completed/success; config-line: completed/success
- AI handoff documentation contract #53255033469: completed/success; validate-handoff-records: completed/success
