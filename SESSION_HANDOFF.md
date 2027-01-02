## 2027-01-02 会话接力（最新核验）

- 本次接手基线 main：`1981ea83c2276a47f248936375a384f3eed22085`（`build(transmission): verify source download certificates`）；备份分支 `backup/pre-plugin-overhaul-2026-11-14` 仍为 `72f4f157a084f8184b9597ca5bf334b8080e5807`，只读；PR #1 已关闭未合并。
- SoftEther 下载修复：提交 `4303da90dbc7668ba5eafa6f88796ccc73a4c7fc`，测试夹具修正 `0161fdc0f66aaaab4e68fba956b3a8d9e83d3574`。最终 exact-SHA SoftEther runtime staging #53318840043 PASS，Process inventory #53318840045 PASS；mock-wget partial/invalid/cache/symlink/HTTP 场景通过。初次 #53318705579 的首因是测试夹具使用 `mktemp` 而非 `mktemp -d`，已修正。
- AP-client WISP/STA-auto 五处严格二值读取及独立/内嵌 checker 已完成：生产 SHA `bcb2f4a1949befa25e19a50be511e5bff764a517`，checker SHA `2d735b4655385a1bd59e9e792c48e86874d74d1b`、`82f1241358386a4c84a15b7f23c56540b09c9c7e`。Wireless host regression #53317131077 PASS；XY-C1 #53317131125 仅 host-only，Build/TRX/artifact skipped；DBDC #53314560783 双板 Build/TRX/artifact PASS。其余 RC C 消费点及 ralink 独立 STA-auto 路径已审查，不要重复。
- DHCPv6 callback ABA 修复 `cbc2fd59dbef15b3595f1231e04467f88b2e82e8`：失败发布前持久化 poison，保留最后有效 token/锁并单调推进 generation。GNU89 ASan/UBSan 排队旧回调回归通过；cbc2 exact XY #53237712187 Build/TRX/artifact PASS、DBDC #53237712150 两板 Build/TRX/artifact PASS。后续集成 WAN DHCP callback #53309154093 在 `46bdee05e6b64f65b42005471664fee36ae48bea` PASS。
- PPP IPv6 stale-down owner guard 生产 SHA `f9da8042885201c7ac0f9e165aefd1c2538a3312`：只有已保存的旧接口 owner 与回调接口相同才执行 teardown。WAN DHCP callback #53309154093、WAN route operation #53309572790 PASS；f9da exact DBDC #53307893686 双板 Build/TRX/artifact PASS。f9da XY #53307893597 因旧 checker 失败未进入 Build，aa20c3 XY #53309572845 也仅 host-only。当前最新 main 的 XY-C1 #53319607738 最近查询仍 IN_PROGRESS，故 PPP stale-down 修复的 XY L3 待完成。对 `net_wan.c` 直接 `wan6_up()` callers 的审查未确认额外竞态，不做猜测性修改。
- RT3352 scheduled radio wake fallback `ef08f6f27d1afdf682ac4d87405fdb0491072e71` 的 XY-C1 #53302076143、DBDC #53302075994 均 Build/TRX/artifact PASS；XY artifact #18468161273、DBDC artifacts #18468265386/#18468250360，roadmap L3 CLOSED。Guest disable 双 bridge candidate 清理在 `3805c1c801693a80c51aedcbac8ee31b2857108f` 的 XY #53298854452、DBDC #53298854264 也完成 L3。
- FRP 跨字段 NVRAM snapshot 审计完成（FRPC/FRPS role 与 http_username 同一 checked snapshot；#53311021772 PASS），不要重做。
- main `40bdef1378261ba9f454b9c46b4d55587d17db35` 的 exact push 检查中，Process inventory #53319607739、detect_link #53319607735、WireGuard #53319607736、Ralink IAPP #53319607718、ZeroTier #53319607810、FRP #53319607748、HTTPD auth #53319607762 PASS；XY-C1 #53319607738 与 USB storage #53319607683 当时仍 IN_PROGRESS。main 此后已继续推进，下一轮须查最新 SHA，不可按旧 SHA 推断。

### 下一项
核验最新 main 的 XY-C1 与 USB storage Actions；XY 构建/TRX/artifact 成功后记录同一源树 L3，失败则读取首个失败步骤修复。随后沿 roadmap 处理下一项真实未闭合缺陷。不要重复 FRP、APCLI 消费点、SoftEther 下载器或已完成 RT3352 L3。硬件 L4 仍 NOT VERIFIED。

# Session handoff — 2027-01-02

## Latest production slice — strict AP-client WISP / STA-auto selectors
- Parent main: `7a5d3bf4df302b91f5abead5bbdda5d9cb9d13d5`. FRP snapshot audit is complete: FRPC/FRPS role flags and `http_username` are loaded with one checked NVRAM snapshot; the CLI holds one transaction/lock generation, existing FRP tests pin the no-per-field-read behavior, and FRP lifecycle run `#53311021772` passed. No FRP source defect was found.
- The WebUI defines `wl_sta_wisp`/`rt_sta_wisp` and `wl_sta_auto`/`rt_sta_auto` as binary 0/1 controls. Five AP-client snapshot consumers had still used the generic integer parser. They now use `wireless_apcli_snapshot_binary_flag()` within their existing transaction: reconnect STA-auto, restart-start WISP/STA-auto, AP-client-start WISP/STA-auto, configured WISP identity, and active WISP identity. Multi-valued `mode_x` reads remain unchanged.
- Standalone and embedded Actions source contracts now require the strict helper and forbid the generic integer helper for all five consumers. Existing parser unit tests cover missing/empty, 0/1, malformed/backend errors, and corrupt integer values. Pre-commit source matrix PASS; exact-SHA Actions pending.
- Next: inspect the new Wireless radio-state run and its exact compiler/sanitizer/source-check results. Continue with related AP-client/WISP call paths and verify XY-C1/DBDC production artifacts before making any L3 claim. Physical router L4 remains NOT VERIFIED.


## Latest wireless checker correction — radio schedule target uses strict snapshot helper
- Parent main: a5e2c06d22ac40e8041f10207f8b5de78ec4032f. Wireless run #53312960158 passed the earlier compiled policy, EEPROM/LED, Ralink config, bridge and guest-isolation regressions, then failed at inline checker line 645 because the older wireless_radio_schedule_state_status_internal() assertion still expected generic wireless_apcli_snapshot_int(). It now requires wireless_apcli_snapshot_binary_flag().
- Previous inline helper-shadowing error was resolved: function_body() executed successfully and source checks reached line 645.
- Exact XY-C1 #53312960216 remained active at checkout; Build XY-C1, TRX verification and artifact upload had not completed.
- Next: verify the new wireless run, XY-C1 cross-build/TRX/artifact, and remaining DBDC builds; keep auditing strict radio selectors. Physical router L4 remains NOT VERIFIED.


## Latest wireless inline checker fix — avoid a shadowed helper
- Parent main: `5c9a1f11f0f9f050fe3bdcb7025d55ede22fd49c`. Wireless run `#53312755298` passed the schedule snapshot step and preceding policy tests, then failed in step 8 due to `TypeError: 'str' object is not callable`: an earlier assignment shadowed the inline convenience helper `body()` with a string. New strict-radio snapshot assertions now use the stable `function_body()` parser, including all four migrated consumer checks.
- Watchdog exact run `#53312755231` on `5c9a1f1` PASS after the watchdog parser assertion fix. XY-C1 `#53312755299` is still building; Build XY-C1, TRX verification and artifact upload have not yet been confirmed.
- Next: verify wireless rerun on this SHA, continue XY-C1 build/TRX/artifact and DBDC results, then continue strict selector audits. Physical router L4 remains NOT VERIFIED.


## Latest checker correction — watchdog radio schedule snapshot
- Parent main: `5a93b2b9ef6858b78637e79cd9271a3c1066b29b`. Wireless run `#53312544713` failed step 5 at the inline combined-watchdog assertion (line 95), which still expected generic `wireless_apcli_snapshot_int()` on `radio_key`. Watchdog run `#53312544671` failed step 14 because `scripts/check_watchdog_ntp_lifecycle.py` contained the same stale expectation. Both now require `wireless_apcli_snapshot_binary_flag()`.
- The strict transactional radio-reader production slice remains `f1c70d74bafc0099c7d52a8fe34c02da18b1e558`; this commit only changes checker expectations and session notes.
- On `5288528`, XY-C1 `#53312544513` was installing build dependencies; Build XY-C1, TRX verification and artifact upload had not yet started. DBDC builds from `f1c70d7` were still active previously; recheck exact run results before any L3 claim.
- Next: verify new exact-SHA wireless and watchdog runs, inspect XY-C1 build/TRX/artifact and DBDC outcomes, then continue strict radio/config consumer audit. Physical router L4 remains NOT VERIFIED.


## Latest Actions contract repair — radio schedule snapshot consumers
- Parent main: `f1c70d74bafc0099c7d52a8fe34c02da18b1e558`. Wireless run `#53312289174` step 5 and watchdog run `#53312289021` step 13 both failed only because their inline source assertions still expected generic `wireless_apcli_snapshot_int()` for the `radio_key`. The actual code uses the new strict binary transaction reader; both checks now require `wireless_apcli_snapshot_binary_flag()`.
- The strict-reader production change in `f1c70d74bafc0099c7d52a8fe34c02da18b1e558` is unchanged. Its exact XY-C1 run `#53312289062` was still at cache setup, and DBDC `#53312289326` was compiling both boards; TRX/artifact verification not yet available. iNIC `#53312289037` passed.
- Next: inspect new wireless/watchdog reruns and the exact XY-C1/DBDC build, TRX and artifact statuses. Continue checking strict-selector consumers after CI contract alignment. Physical router L4 remains NOT VERIFIED.


## Latest production slice — strict NVRAM snapshot reads for radio selectors
- Parent main: `27222659c27c55827c3df8d904faf805f668e4b1`. Four remaining radio selector reads used generic `wireless_apcli_snapshot_int()`: restart-start target, active WISP identity, radio schedule status, and watchdog's combined schedule snapshot. All now use new `wireless_apcli_snapshot_binary_flag()` inside the same existing NVRAM transaction and reject values outside 0/1.
- The strict reader is deliberately limited to `rt_radio_x`/`wl_radio_x`; AP-client mode, WISP/STA-auto selectors and guest schedule flags keep their separate existing contracts. Standalone checker and inlined workflow contract pin all four migrated consumers. Pre-commit source matrix PASS.
- iNIC checker follow-up `77dbdfd019d2c384344160c8692eb191909c30fb` passed run `#53311862939`. Wireless workflow repair `d70df9c00ede979967e1bc4a85c4c301d4c62dc1` had its exact run queued at last check; its parent `04b45ca` wireless failure was a stale embedded source assertion, and the C policy regression printed PASS. XY-C1 `#53311639304` and DBDC `#53311639384` remained in progress; no TRX/artifact success is claimed.
- Next: inspect this commit's wireless-radio run, then exact XY-C1 Build/TRX/artifact and both DBDC cross-build/TRX/artifact results. Continue the checked NVRAM consumer audit. Physical router L4 remains NOT VERIFIED.


## Latest wireless workflow contract repair — strict helper at all radio-state call sites
- Parent main: `77dbdfd019d2c384344160c8692eb191909c30fb`. Wireless run `#53311728519` on `1ed7ac123921a338afc3da3ba72c87a4fa4cefe9` failed in the embedded source checker (step 8), not the compiled policy regression: it still searched for the legacy truthiness helper in `manual_change_radio_status()` and raised `ValueError: substring not found`.
- Updated the embedded workflow assertions for manual preflight/readback, MLME cached state, radio-enabled state and iNIC MLME health check to require the strict binary helper. Guest schedule and notification policy continue to expect the legacy helper.
- No production C changed in this follow-up. Exact `04b45ca` XY-C1 and DBDC builds were still running when last checked; XY build was at an unrelated later PPPoE-MWAN contract step, while one DBDC board was compiling and the other validating source archive. Exact wireless/iNIC reruns on this new head remain pending.
- Next: inspect the new wireless workflow plus iNIC source contract rerun, then inspect XY-C1 Build/TRX/artifact and both DBDC board TRX/artifacts. Continue source audit after resolving real failures. Physical router L4 remains NOT VERIFIED.


## Latest workflow contract repair — iNIC strict MLME state
- Parent main: `1ed7ac123921a338afc3da3ba72c87a4fa4cefe9`. iNIC signal run `#53311639326` failed its final source-contract check because `scripts/check_inicd_signals.py` still expected the old truthiness helper in `check_inic_mii_rebooted()`. The runtime now correctly uses the strict binary helper; updated that assertion. The guest-schedule contract intentionally still expects the legacy parser.
- No production C changed in this follow-up. Recheck the new iNIC and wireless-radio workflows for their exact head SHA. The prior wireless run was still executing, while DBDC/XY-C1 cross-build/TRX/artifact were in progress; do not claim completion until confirmed.
- Next: inspect exact-SHA iNIC, wireless-radio, XY-C1 Build/TRX/artifact and DBDC outcomes. Physical router L4 remains NOT VERIFIED.


## Latest checker correction — retain generic radio flag compatibility
- Parent main: `04b45ca6c84e1ab8244791856f94e524daaab2e2`. The checker added with `04b45ca6c84e1ab8244791856f94e524daaab2e2` had an inverted/duplicated negative assertion that contradicted the intentionally retained generic `"2" => enabled` test. It now positively asserts the legacy generic contract; the new strict binary helper remains limited to MLME/radio-enable state consumers.
- No production source changed here. Exact-SHA wireless radio, DBDC and XY-C1 Actions for the new head need verification. Preceding `04b45ca` Actions were queued/in progress at the time of correction.
- Next: inspect this head's wireless-radio regression and exact XY-C1 Build/TRX/artifact; then continue the checked NVRAM consumer audit. Physical router L4 remains NOT VERIFIED.


## Latest production slice — strict radio/MLME NVRAM booleans
- Parent main: `a3891aabbde6ff109cb306c1af8a4e4cc7c6f301`. The old `wireless_radio_nvram_flag_status()` deliberately retains legacy truthiness for guest/schedule settings. Added a separate strict binary wrapper and applied it only to the internally-published MLME radio state, iNIC MII health check, `rt_radio_x`/`wl_radio_x` state reads, manual toggle preflight, and failed-write readback. Persisted values other than 0/1 now return `EINVAL` rather than being misinterpreted as radio-on.
- Added unit regressions for `-1`, `2`, `256`, `INT_MIN`, and `INT_MAX`, while preserving the generic helper's existing `"2" => enabled` compatibility test. Updated source checker to enforce strict call-site selection and separate parser modes.
- Pre-commit structural assertions and exact-SHA Actions: pending for the resulting commit. The source paths are included in the wireless-radio and XY-C1 firmware workflows.
- Prior confirmed runs: e442 LAN bridge `#53310958918`, WAN route `#53310958803`, WAN DHCP callback `#53310958687`, wireless radio state `#53310958659` all PASS. Earlier LAN bridge `#53310766985` on 6d1 PASS. e442 XY-C1 `#53310959138` and DBDC `#53310958949` remained in progress at last check; no TRX/artifact result is claimed. Current concurrent main `a3891aabbde6ff109cb306c1af8a4e4cc7c6f301` had XY-C1 `#53311021833` in progress at last check.
- Next: inspect this commit's wireless-radio regression and XY-C1 cross-build/TRX/artifact, then repair actual failures and continue the remaining checked-config consumers. Physical router L4 remains NOT VERIFIED.


## Latest LAN restart hardening — strict STP selector
- Parent main for this slice: `6d1b22f36769c904a509e813dda08f49ea25701e`. `full_restart_lan()` previously accepted any successfully parsed integer for `lan_stp`, then treated all nonzero values as enabled during bridge STP restoration. The WebUI defines the selector as 0/1. The restart now uses the shared strict boolean validator and stops at preflight on corrupt non-binary values; missing still defaults to disabled.
- The LAN restart checker now requires read → parse → boolean validation → failure gate. Existing GNU89 boundary tests cover the shared helper. Exact-SHA Actions for this new commit remain to be checked.
- Prior slice `6d1b22f36769c904a509e813dda08f49ea25701e`: LAN bridge regression `#53310766985` PASS. XY-C1 `#53310767105` and DBDC `#53310767034` were still building when last checked; do not infer firmware success until the exact run completes.
- Next: inspect exact-SHA LAN bridge, XY-C1 Build/TRX/artifact and DBDC; repair any true failure, then continue the P1 checked-config review. Physical router L4 remains NOT VERIFIED.


## Latest follow-up — repair LAN checker and validate iNIC MLME radio state
- Parent main for this slice: `41f7f13af73f4fd34933e037853ab18875e40a65`. The prior production slice `41f7f13af73f4fd34933e037853ab18875e40a65` added strict `rt_radio_x`/`wl_radio_x` validation; its LAN bridge C policy regression passed under GNU89 + ASan/UBSan, but the following Python source checker failed with `NameError: compact is not defined`. That checker-only failure is fixed here.
- Related production hardening: runtime iNIC VLAN reset also consumed checked `mlme_radio_rt` as a truthy integer and could clear switch isolation for corrupt non-binary values. The policy now requires exact `0`/`1` before requesting that reset; invalid values return `EINVAL`, while read failures and absent/down-interface short-circuit semantics remain intact. Added boundary-value regressions and source-order assertions.
- Pre-commit source assertions PASS. This new commit's LAN bridge and XY-C1 Actions still need exact-SHA verification. The `41f7f13` XY-C1 job was in progress when checked; do not attribute its result to this follow-up.
- Next: inspect the new SHA's LAN bridge workflow first, then XY-C1 Build/TRX/artifact and DBDC results; fix genuine failures. Continue P1 checked-config review afterward. Physical router L4 remains NOT VERIFIED.


## Latest production slice — strict wireless radio selectors
- Parent main before this slice: `aa20c3dc54c18bb32943c916f641bb860f5e4a96`. Production change: `rc_bridge_wireless_state_read()` now validates both `rt_radio_x` and `wl_radio_x` as literal binary selectors before reading each band's `mode_x`; invalid values abort the bridge preflight with `EINVAL`, close the transaction, clear outputs, and cause no switch/interface side effects. Missing/empty retains the legacy disabled default.
- Added executable bridge-policy cases for `-1`, `2`, `256`, `INT_MIN`, and `INT_MAX` on each band, including the single-band MII path, early termination and transaction-close/error precedence. The source checker asserts validation-before-mode ordering. Pre-commit source assertions PASS; Actions for the resulting SHA remain to be checked.
- Previous follow-up status: WAN route-operation run `#53309572790` PASS on `aa20c3dc54c18bb32943c916f641bb860f5e4a96`; XY-C1 run `#53309572845` PASS but its Build/TRX/artifact steps were skipped because that commit contained only workflow/docs changes. This production header change is included by the XY-C1 firmware-input path filter and should exercise Build/TRX on its own SHA.
- Next: inspect the exact new SHA's LAN bridge policy regression and XY-C1 cross-build, TRX verification and artifact upload. Repair any real failure; then continue the remaining P1 router/network configuration-snapshot review. Physical router L4 remains NOT VERIFIED.


## Latest route-status workflow follow-up
- Exact WAN route-operation Actions run `#53309349578` failed only because `wan-route-status.yml` still extracted `int wan6_down(...)` as the full teardown implementation after it moved into `wan6_down_internal()`. Earlier route/bridge policy tests passed.
- Updated its source contract to check callback saved-owner validation before global DHCPv6 stop and the administrative snapshot after stop, preserving existing identity and cleanup ordering checks. Workflow-only.
- Exact-SHA route-status and XY-C1 status for this new commit remain to be verified.


## Latest workflow correction — split PPP callback and admin teardown assertions
- Main advanced concurrently through `ca6969bc1231a93476a8fa4ff2a503bbdf5bab7c` and `69f8952ae4ff81e9502f916ae7654a007aefc6fe`; those commits updated parts of the HTTPD/WAN-DHCP checks. This follow-up finishes the remaining stale assertions.
- WAN-DHCP now parses `wan6_down_internal()`, verifies callback owner snapshot/match/stale return precede global DHCPv6 stop, verifies the second generic admin snapshot follows stop, and retains the public `wan6_down()` wrapper. HTTPD's final embedded PPP IPv6-down tuple now checks the callback-aware API too.
- Next: inspect exact-SHA runs for WAN DHCP callback, HTTPD, WAN IPv6 rollback, 6rd, IPv6 service-type and XY-C1; repair only genuine remaining failures. Physical L4 remains unverified.


## CI follow-up — callback-aware IPv6-down caller assertion
- Fixed the remaining stale contract in `scripts/check_ipv6_service_type_status.py`: it previously expected `ipv6down_main()` to call generic `wan6_down()`, but the production fix deliberately routes PPP notifications through `wan6_down_for_ppp_callback()`.
- The prior exact SHA `32457b6dd0648dfc11d2375428587d4fc0d14e31` passed all compile/sanitizer and PPPoE-MWAN tests; final source contract failed solely on this old call-site assertion. Other WAN/DHCP checker boundary updates are present on main at `bc3765a910c59dfcce995b6a716183217dfc4e4d`; verify their new runs independently.
- Current first next task: inspect the exact-SHA IPv6 contract after this correction and triage the unrelated HTTPD/DNSMasq inline contract failure; do not re-audit startup protocol or historical slices.

## IPv6 teardown checker follow-up
- The first callback-owner refactor moved shared teardown into `wan6_down_internal()`. Updated the existing checker to inspect that core and distinguish the callback preflight snapshot from the administrative path's historical stop-before-snapshot ordering; no production change.
- Exact-SHA IPv6 service-type workflow #53307898010 was queued on the preceding source SHA when this follow-up was made; verify the new head independently.

## Latest network fix — stale PPP IPv6-down callback ownership
- `ppp_wan_unit()` maps all PPPoE-MWAN per-link `LINKNAME` values to one logical WAN unit 0; the defect was not separate NVRAM units. Each PPP callback still carries its own `IFNAME`, while the global DHCPv6 client and saved `wan0_ifname6` identify one active owner. A stale peer-link down callback could stop DHCPv6 and tear down a newer saved owner.
- Added `wan6_down_for_ppp_callback()`, which reads the same coherent service/owner snapshot before stopping the global client and returns without side effects when the callback IFNAME does not match the saved owner. Generic WAN stop retains its original stop-before-snapshot ordering. Regression tests cover matching, stale, empty and missing names; source contract pins pre-stop ownership validation and the `ipv6down_main()` caller.
- Exact-SHA Actions for this source slice must be verified; hardware L4 remains NOT VERIFIED.


## Repository state
- Repository: Arlene206/padavan-4.4-2; authorized branch: main.
- Main immediately before this target-profile/handoff refresh: 6eb34de1a6b05bb3b629eb72242679832a8886d8.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`; do not modify.
- Startup recovery, protocol and branch-state verification were completed once this session. Do not repeat the broad audit.
- This session's production-source commit is `ef08f6f27d1afdf682ac4d87405fdb0491072e71`; the workflow-contract follow-up is `f47168b2fb8b001ecad9e977aadfc8ebb8f9f25b`.
- No force pushes, feature branches, or PRs. Continue with full blob set → complete tree → parented commit → non-force expected-SHA main update.

## Completed production fix — RT3352 radio wake with all VIFs down
- In `trunk/user/rc/src/net_wifi.c`, `mlme_radio_rt_apply()` previously selected `find_wlan_if_up(0)` only under `USE_RT3352_MII`. After a scheduled-off restart every registered VIF may be DOWN, so this helper returned NULL and manual radio wake stopped with `-ENODEV` before issuing the MLME power command.
- Changed the RT 2.4 GHz path to use the already-shared `find_wlan_if_for_radio_control(0)`: it prefers an UP VIF and otherwise selects the first present registered VIF, while still failing closed when no VIF exists.
- Added a semantic caller assertion to `scripts/check_wireless_radio_control_error.py`. The existing `wlan_ifname_lookup_policy.c` GNU89 regression already covers DOWN-main fallback, later-UP priority, missing interfaces and invalid input; the source contract now pins the production RT path to that tested helper.
- Product commit: `ef08f6f27d1afdf682ac4d87405fdb0491072e71` (`fix(wireless): allow RT3352 radio wake with down VIFs`).
- Its first Wireless radio-state run #53302076113 exposed a stale embedded workflow assertion that still expected the old RT3352 special case; the assertion was updated, not weakened, in commit `f47168b2fb8b001ecad9e977aadfc8ebb8f9f25b` (`test(wireless): assert RT3352 down-VIF radio lookup`).
- Exact follow-up Wireless radio-state run #53302184331 PASS, including the updated source contract and GNU89 policy test.

## Exact-SHA verification
- Product source SHA `ef08f6f27d1afdf682ac4d87405fdb0491072e71`:
  - XY-C1 Firmware Validation #53302076143 PASS: Build XY-C1, TRX verification and artifact upload; artifact #18468161273 (`XY-C1-firmware-ef08f6f27d1afdf682ac4d87405fdb0491072e71`, 13,105,277 bytes).
  - Wireless DBDC production build #53302075994 PASS on both targets: JCG-Q10Pro Build + DBDC RC/TRX + artifact #18468250360 (18,560,654 bytes); JCG-836PRO Build + DBDC RC/TRX + artifact #18468265386 (21,694,247 bytes).
  - Repository-standard combined firmware L3 gate is CLOSED for this exact production source SHA. These XY-C1/DBDC images do not establish physical RT3352/MII hardware behavior; target-specific macro coverage still needs confirmation. Hardware L4 is NOT VERIFIED.
  - NVRAM transaction boundary audit #53302076026, Process inventory/lifecycle #53302076081, AP/router checked-consumer #53302076145, iNIC signal lifecycle #53302076020, Wireless 802.1X rollback #53302076082, process inventory #53302076015, USB modem identity #53302076006, wireless restart marker #53302076096, HTTPD security #53302076144 and watchdog signal lifecycle #53302076086 PASS.
  - Wireless radio-state #53302076113 initially failed only because its embedded contract expected the old RT3352 preprocessor branch. The assertion was corrected in workflow-only commit `f47168b2fb8b001ecad9e977aadfc8ebb8f9f25b`; exact Wireless radio-state #53302184331 PASS with the new shared DOWN-VIF fallback contract.
- Workflow-only SHA `f47168b2fb8b001ecad9e977aadfc8ebb8f9f25b`:
  - Wireless radio-state #53302184331 PASS; HTTPD security #53302183847 PASS; workflow-size #53302183923 PASS; AI handoff validation #53302184078 PASS.
  - XY-C1 host workflow #53302183894 PASS but intentionally skipped firmware Build/TRX/artifact because this commit changes only workflow text. It is not a firmware L3 result.
- Documentation checkpoint:
  - Initial AI handoff run #53302844233 failed because REFACTOR_ROADMAP.md was 131247 bytes (175 bytes above its 131072-byte cap).
  - The roadmap entry was compacted in `b16e6ca45bee08a93e6462f56408087f448245da`; exact AI handoff validation #53303027999 PASS. MiniUPnP text-policy #53303028055 and SSDP-header #53303027985 also PASS on this docs SHA.
  - Latest handoff-only refresh `6eb34de1a6b05bb3b629eb72242679832a8886d8` passed AI handoff validation #53303277289.
- The exact XY-C1 and dual-DBDC L3 evidence above belongs only to production source SHA `ef08f6f`. Hardware L4 remains NOT VERIFIED.

## CI follow-up — watchdog source-contract assertion
- Exact SHA `07a402b03c13fe79eab1c5b406df7a0cd591b21e` watchdog C policy test passed; the workflow failed only because a legacy source assertion still expected the removed early-return line `if (!enabled) return;`. The new check now asserts the explicit disabled-band branch and guest cache reset helper.
- This follow-up changes only `.github/workflows/watchdog-signal-stability.yml`, this log, and this handoff. Validate the workflow on the new commit SHA; do not count the earlier failed run as a production regression.

## Latest P1 fix — disabled wireless-band guest-cache invalidation
- Source change and regression are in THIS COMMIT (the commit containing this handoff checkpoint): `watchdog_wireless_band_timecheck()` now clears the guest scheduler cache and previous guest error when a band is disabled and its resolved radio target is OFF. Previously the `!enabled` early return bypassed the guest-cache reset already performed by the enabled-but-radio-OFF path.
- Changed files: `watchdog.c`, `watchdog_wireless_state_policy.h`, `tests/watchdog_wireless_state_policy.c`, and `watchdog-signal-stability.yml`. Added GNU89 policy coverage and an exact caller/source-order assertion. Focused host sanitizer harness PASS; full exact-SHA Actions results must be read from main history and the push event.
- Parent main before this change: `ab36312cfc3a72bd330966936e05254ea08b4c25`. Product baseline for this checkpoint is THIS COMMIT; resolve it to the current main HEAD rather than relying on an earlier SHA.

## First task for the next session
1. Investigate the caller/ownership contract for DHCPv6 teardown before changing it: `wan6_down()` stops the global DHCPv6 client before reading the unit-specific interface snapshot. Trace its `net_wan.c` and `net_ppp.c` callers and confirm whether a different WAN unit's active DHCPv6 client can be affected; do not assume the apparent global-vs-unit mismatch is a bug until caller evidence proves it.
2. Continue the distinct P1 network/wireless/router-state queue after that focused audit. Do not repeat completed service-lifecycle, broad procfs or RT3352 radio-wake reviews.
3. Keep exact-SHA CI states accurate; PENDING is not PASS. Hardware L4 remains unverified unless tested on a physical router.

## Commit and compatibility rules
- For each logical production change: finish all blobs, create one complete Git tree, one parented commit, then update `main` with `force:false` and the current `expected_sha`.
- Tests precede commit; Actions are checked by exact push SHA. A failed checker must be diagnosed from its first causal step and corrected without weakening behavioral assertions.
- Preserve GNU89 and legacy firmware compatibility, checked NVRAM snapshots, first-error/errno semantics, fail-closed behavior and backup immutability.
- No local full firmware toolchain or physical router was available in this session; hardware L4 is NOT VERIFIED.

## Continuity
The older handoff material below is historical and is superseded by this current section. Preserve the frozen backup and archives. No force-push; construct complete trees and update `main` with a non-force expected-SHA lease.

---

# Cross-session execution mandate

## Current repository state

- Live main at the start of this slice: c7a6bad2de77c07c4ea3125d6442dec7fbee7139; fetch it again before every write.
- WAN teardown uses one coherent modem NVRAM snapshot. NDIS stop is bound to the selected interface, USB port and devnum; only confirmed interface absence is idempotent ENOENT, while an extant interface with unresolved identity fails closed.
- Recent commits: b0f9f8c introduced snapshot-bound NDIS stop; a30acf7 added fail-closed interface preflight; 60e3497 fixed teardown order contract; b20f235 / a73b983 / c7a6bad corrected WAN and USB source checker expectations.
- Frozen backup backup/pre-plugin-overhaul-2026-11-14: 72f4f157a084f8184b9597ca5bf334b8080e5807; verified unchanged. Never modify it. PR #1 remains closed/legacy.
- Main-only atomic blob → complete tree → parented commit → expected-SHA non-force update. No local full firmware toolchain or router; XY-C1 L3 needs Build + TRX + artifact PASS on one C-bearing SHA; hardware L4 NOT VERIFIED.

## Active task

### WAN-down snapshot integration and CI contract repair

- `wan_down_internal()` now calls `wan_modem_identity_snapshot_status(..., USB_MODEM_WAN_IDENTITY_RUNTIME, ...)` once and aliases the result to `proto_status` and `modem_status`. This prevents protocol/modem identity decisions from crossing NVRAM generations while retaining conservative lease-route/auth cleanup.
- This commit updates two duplicate PPPoE-MWAN contracts to expect the runtime snapshot and shared status accumulation.
- USB modem workflow source assertion now expects accumulation of `identity_status`, not a second accumulation of `modem_status`.
- LAN DHCP checker token expectations now match the whitespace-compacted function body; the source already contains both PID-scoped SIGUSR2 and SIGKILL calls.

## Verification boundary

- Exact SHA c7a6bad2de77c07c4ea3125d6442dec7fbee7139:
  - WAN route #53264042243 PASS.
  - USB modem identity #53264042317 PASS.
  - WAN DHCP callback #53264042287 PASS.
  - Firewall startup policy #53264042250 PASS.
  - AI handoff #53264042267 PASS.
  - Process inventory #53264042302 FAIL at `scripts/check_process_lifecycle_integration.py:3019`: stale checker expected NDIS disconnect/ifdown to remain inside legacy `stop_wan_usbnet()`; production has factored it into `stop_wan_usbnet_interface()`. This commit updates that checker and the related ordering assertions.
  - XY-C1 #53264042349 had passed all host regressions and reached `Build XY-C1`; TRX verification and artifact upload were pending at last poll. No final L3 status yet.
- Earlier exact SHA `60e3497aafb81f314abd50e86749c59f36915dc6`: WAN teardown #53263496573 PASS. Exact SHA `3ff3b2c0b31a019259de09b966c61f6edb359ee8`: WAN route #53263884820 PASS and AI handoff #53263884784 PASS.
- No local C/firmware build; hardware L4 NOT VERIFIED.

## Exact first action for the next GPT

1. Fetch live main and verify the frozen backup still points to `72f4f157a084f8184b9597ca5bf334b8080e5807`.
2. Inspect the process lifecycle regression run triggered by this checker update. Confirm it passes line 3019 and reaches the subsequent modem RAS checks; fix any next stale contract or true source issue.
3. Reconcile XY-C1 run #53264042349 for SHA `c7a6bad2de77c07c4ea3125d6442dec7fbee7139`: Build XY-C1, TRX output verification and artifact upload must all PASS on that same SHA to establish L3.
4. Continue independent source review only after those gates close; do not weaken behavior assertions to make the check green.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional.

Every session MUST inspect live `main`, the frozen backup and relevant exact-head Actions before ending. A relevant exact-head Action changing from PENDING to PASS/FAIL is checkpoint information. If all checkpoint facts and the first action are already accurate, explicitly conclude the check with no file change and no commit. Do not create a no-op commit.

## Continuous execution mandate

- Continue across conversations as one developer; recover once, then execute.
- One logical source slice, one atomic main commit; tests precede commit and exact-SHA Actions follow it.
- PENDING never blocks independent work; diagnose FAIL from the first causal step.
- Before context exhaustion, finish the safe current slice and record exact main SHA, tests, CI state and the next first action.
- Preserve safety, architecture, compatibility, GNU89 constraints and required tests. Do not invent tests, commits, builds, artifacts or hardware results.
- Do not ask the user what to do next.


## Earlier active work (completed; retained as continuity context)
### Firmware-update miscellaneous service shutdown

- Production commit `90bebddb1fc6c493583f005caf0896e02d76e11a` fixes a teardown race: watchdog callbacks can spawn a one-shot `ntpd -qt` process while watchdog termination is deferred. A single combined `kill_services(ntpd, detect_wan, watchdog, gpio_btn)` inventory could then report a changed process set and abort firmware update spuriously.
- `stop_misc()` now stops GPIO/watchdog first and waits for their complete lifecycle transaction. Only confirmed `SERVICE_LIFECYCLE_STOPPED` permits a fresh stop transaction for watchdog-owned ntpd plus detect_wan. If supervisor stop is not confirmed, ntpd is deliberately left alone (watchdog may still respawn it), while detect_wan and SkipDBv2 are still attempted. First-error/status preservation remains intact.
- Added pure policy `service_lifecycle_dependent_stop_allowed()` and GNU89 regression coverage for STOPPED versus FAILED/UNKNOWN/TIMEOUT/CHANGED and invalid values.
- Checker synchronization is complete: `e086378` updates watchdog/GPIO/HTTPD contracts; `7d34685` adds the policy header to GPIO checker and both workflow filters; `bd992c5` refreshes process/HTTPD source checks; `118a38a` corrects the three `RECORD_SERVICE_STOP` macro occurrences in the process checker.

### LAN DHCP IAPP restart retry

- Production commit `bb485b672e33aa95a5e75c4809f10a9ea0344602` adds a PID 1 incomplete-action marker after `iappd.sh restart` fails following a LAN DHCP lease commit. Unchanged RENEW retries; marker probe errors conservatively request retry; marker create/clear uses existing locked marker operations.
- GNU89 + ASan/UBSan policy compile and test passed. Exact callback #53230337758 and later production-tree callback #53230949179 PASS.

### DHCPv6 IA-PD withdrawal and natural expiry

- `b9340dee0ced861653c7456e5c8a528171ef425d` fixed accepted-Reply withdrawal: a confirmed clean address miss publishes the empty `lan_addr6` sentinel only inside checked native-DHCPv6 + automatic-LAN mode.
- `26a609201a11f354bef6295341c0a46e31c3e91a` completes natural valid-lifetime expiry: timer expiry queues a retryable LAN-only callback, preserves DHCPv6 DNS state, fences by interface/generation, retries prefix deletion/callback delivery, and cancels stale work after lease refresh.
- DHCPv6 IA retry #53228074854, XY-C1 #53228074826 and Process #53228075109 PASS on the relevant source/validation commits. The older follow-up note in `dev_log.md` has been corrected to reflect completion.

### WAN SYN-cookie and early TCP sysctl error handling

- `3dfee9166c8de6ce8f7318456feb3f47f6e6f3bf` changed WAN startup to use `nvram_get_checked()` + `rc_network_sysctl_parse_syncookies_status()`; malformed, signed, whitespace, out-of-domain, overflow and backend-error values fail closed before WAN side effects.
- Production commit `87a9c635b55405492d6da270ea9ea84e262ee325` fixed early boot TCP tweak error handling. `write_tcp_tweak()` captures raw write errno before diagnostics; `rc_tcp_tweaks_apply()` preserves the first failure after attempting later independent writes. GNU89 regressions cover first-ENOSPC preservation across later EIO and EIO fallback when errno is absent.
- `eec865fed1092bc94c05a6c681e0cd008809b7e3` added the new init/TCP policy/test inputs to both WAN-route workflow filters. Exact WAN route #53231096220 PASS.

## Verification boundary

- Exact latest-main SHA `81e340439c3fd83cead53c7dacb90552ece8729c`:
  - WAN DHCP callback state stability #53240597264 — completed SUCCESS. This includes the WAN interface checker, DHCP interface rollback policy, and IPTV DHCPv4/ZeroConf deconfig errno regression steps.
  - HTTPD Authentication and Security #53240597277 — completed SUCCESS.
- C-bearing source SHA `b2a7354f31fe1fa86608bf54a70430dd1603d96c`:
  - Most focused push checks completed SUCCESS, including Process lifecycle inventory #53240202609 and NVRAM transaction boundary audit #53240202789.
  - WAN DHCP callback #53240202390 failed because the checker was still anchoring a callback helper prototype; the fix is in descendant checker SHA `81e3404...`, and exact latest WAN callback #53240597264 now passes.
  - XY-C1 Firmware Validation #53240202669 completed SUCCESS on exact source SHA `b2a7354...`: `Build XY-C1`, `Verify TRX output`, and artifact upload all passed. Artifact #18443325347 (`XY-C1-firmware-b2a7354f31fe1fa86608bf54a70430dd1603d96c`, 13,102,304 bytes).
  - Wireless DBDC production cross-build #53240202663 completed SUCCESS on exact source SHA `b2a7354...` for both boards. Each `Cross-build firmware`, `Verify DBDC RC binary and TRX`, and artifact upload step passed: JCG-Q10Pro artifact #18442272351 (18,558,224 bytes); JCG-836PRO artifact #18441738697 (21,691,319 bytes).
  - These runs were triggered by the C-bearing source SHA `b2a7354...`; all required Build/TRX/artifact stages are complete and successful. They establish L3 for that source SHA.
- Exact source SHA `e867d4a4e5ddfeed3237435af386d9e525346562` is superseded by the general WAN deconfig fix `b2a7354...`; do not treat its older in-progress firmware runs as current release evidence.
- Firmware L3 for the WAN deconfig fixes IS VERIFIED on exact source SHA `b2a7354f31fe1fa86608bf54a70430dd1603d96c`: XY-C1 Build + TRX verification + artifact upload passed; both DBDC board builds + TRX verification + artifact upload passed. This is cross-build/firmware artifact evidence, not physical-device validation.
- Physical-router flash/behavior L4 is NOT VERIFIED.

## Exact first action for the next GPT

1. Read the live `main` head and confirm the frozen backup remains `72f4f157a084f8184b9597ca5bf334b8080e5807`; another session may have advanced `main`.
2. The exact-source firmware gates for `b2a7354f31fe1fa86608bf54a70430dd1603d96c` are complete: XY-C1 #53240202669 and both DBDC builds #53240202663 passed Build/TRX/artifact upload. Preserve these artifacts as L3 evidence; physical L4 remains unverified.
3. Continue with an independent concrete defect investigation. The recent LAN-bound daemon review found no new issue; do not re-audit already completed WAN deconfig work.
4. The documentation checkpoint parent `a6a71863c37de29e64f6b01cc9a34fda650672f6` passed AI handoff contract #53241517914 and all seven concurrently triggered MiniUPnP/802.1x safety workflows (#53241517867, #53241517910, #53241517859, #53241517959, #53241517899, #53241517946, #53241517894). For every source slice: edit source, add GNU89/runtime regression and source contract, run tests, create one atomic commit, then inspect exact-SHA Actions. PENDING does not block independent work. Use non-force `expected_sha` updates only.
5. Update `SESSION_HANDOFF.md` before context exhaustion with the verified head SHA, exact tests/Actions, and the next first action. Keep hardware L4 marked NOT VERIFIED absent device evidence.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional.

Every session MUST inspect the live repository state and relevant exact-head Actions before ending. A relevant exact-head Action changing from PENDING to PASS/FAIL is checkpoint information. If all checkpoint facts and the first action are already accurate, explicitly conclude the check with no file change and no commit. In particular, do not create a no-op commit.

## Continuous execution mandate

- Follow one atomic main commit per logical source slice, with tests and exact-head Actions.
- PENDING never blocks independent work; diagnose FAIL from the first causal step.
- Before context exhaustion, complete the safe current slice and record the exact main SHA, relevant tests, CI state and next first action.
- Keep compatibility, architecture, first-error semantics and GNU89 constraints.
- Never invent tests, commits, builds, firmware artifacts or hardware results; preserve the frozen backup and historical archives.
