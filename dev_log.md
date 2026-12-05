## 2026-12-05 UTC — Refresh exact-head firmware and audit checkpoint

- Live main: `ad7031b416d8e1349c7a78af9411a9316426aeae`, a docs-only child of the production source tree `c721b71fa7e7e4d922b34f387b7be8e1fe9ab73e`. Frozen backup remains `72f4f157a084f8184b9597ca5bf334b8080e5807`.
- NVRAM transaction-boundary audit #47481535144 / job #145553403773 completed PASS on c721. Other c721 source regressions remain PASS.
- Current-source XY-C1 #47481534938 / job #145553403061 has passed production-input detection and all host prerequisites; Build XY-C1 remains IN_PROGRESS, Verify TRX output and artifact upload are PENDING. The latest log shows active cross-build/configure steps and no failure yet.
- Current-main ad7031 docs-only checks passed: AI handoff #47481814691, MiniUPnP NFQUEUE SSDP #47481814650, UDP framing #47481814629, 802.1x signal/descriptor #47481814659, and select bounds #47481814590.
- Firmware L3 remains pending until the exact c721 build, TRX verification and artifact upload all pass. Hardware/router L4 remains NOT VERIFIED.

---

## 2026-12-05 UTC — Repair disabled-radio manual OFF and persisted wireless no-op reconciliation

- Product parent SHA: `188031d6a335c6f630cef98ed1bd73b35592d57f`; current source checkpoint: `c721b71fa7e7e4d922b34f387b7be8e1fe9ab73e`.
- `2f685ba06c4d5bb6d328dfaa18ae8c835776fe36` separates the manual radio target's NVRAM-write decision from hardware apply, so an already-persisted `radio_x` target still reconciles the runtime radio. `cb58d057103098607f7c15989748e438becc6dd7` applies the same rule to guest-VIF enable/disable, including teardown when the persisted guest flag is already OFF.
- `c721b71fa7e7e4d922b34f387b7be8e1fe9ab73e` fixes a concrete manual-toggle edge: `radio_x=0` must block OFF→ON, but must not short-circuit a request to turn OFF hardware that is still ON. The checked control result is normalized while negative errno is preserved. Added `test_disabled_manual_toggle_can_reconcile_power_off` and corresponding workflow source-contract assertions.
- Checker-only commits `4d83970b64a400f10430a0a315a6df47bfa15a1f` and `a150386951bbe21fee5cc516d87248d23a43809d` update manual-radio and guest-VIF source assertions to match separate `should_write`/`should_apply` semantics. Earlier failures were stale source-contract expectations; exact-head a150 wireless-radio run #47481455603 then passed.
- Exact-head c721 Actions passed: wireless radio #47481534801; watchdog #47481534895; wireless restart marker #47481534841; process inventory #47481534800 and process-lifecycle inventory #47481534927; USB modem #47481534896; iNIC #47481534913; AP/router #47481534936; HTTPD #47481534834; AI handoff #47481534882; workflow-size guard #47481534904.
- Exact-head c721 XY-C1 #47481534938 / job #145553403061: Build XY-C1 IN_PROGRESS; TRX and artifact upload PENDING. NVRAM audit #47481535144 / job #145553403773: IN_PROGRESS. Physical router L4 remains NOT VERIFIED.

---

## 2026-12-05 UTC — Checkpoint current WAN/PPP, wireless and storage checker state

- Parent source/checker SHA: 27d77c9604e19ed9a28ed0a91af81967e51da927.
- Refreshed SESSION_HANDOFF.md with exact-head Actions and next task; preserved its historical tail verbatim. Documentation checkpoint only; product source did not change.
- Current-head XY-C1 #47478275319 and USB storage hotplug #47478275382 were in progress. Ancestor 2b34 wireless, WAN route, NVRAM audit, WAN DHCP, process inventory, Firewall Startup, AI handoff and workflow-size checks passed.
- Hardware/router L4 remains NOT VERIFIED.

---

## 2026-12-05 UTC — Align IPTV restart source guard with checked WAN snapshot

- Parent main SHA: 2b34d98e2c87b401aa7ee77065a73ead756b557f.
- Updated scripts/check_storage_safe_remove.py to assert restart_iptv_locked()'s checked MAN ifname snapshot, valid-existing-VLAN preservation, post-bridge fallback guard and bridge/proxy/stop/start status aggregation.
- Checker-only follow-up to prior IPTV source changes; product source unchanged. New exact-head USB storage and XY-C1 Actions were running.

---

## 2026-12-05 UTC — Treat an already-aligned radio as successful manual change

- Parent main SHA: 2dd0634c60c6c322e463506401e513571096e630.
- Fixed false -EIO from rc_manual_change_radio_status(): after radio_x is saved, control_radio_* returning 0 means hardware already matched the target.
- Added wireless_radio_manual_change_result() to accept 0/1 change results while preserving negative errno; notification snapshot semantics remain separate. Added regression and workflow source guard.
- Wireless #47477925297, WAN route #47477925419, process inventory #47477925306, Firewall Startup #47477925299, AI handoff #47477924918 and workflow-size #47477925332 passed on descendant 2b34. Hardware L4 NOT VERIFIED.

---

## 2026-12-05 UTC — Normalize PPP launch snapshot checker offsets and fixture

- Parent main SHA: 794b5f0a2d273c920e5ca8f77932dd44f897faa1.
- Fixed WAN-route checker indexes that mixed compacted and raw source offsets.
- Corrected the ifname failure fixture so the third PPPoE read is eth0 and access-concentrator/service/options remain aligned; retained six-read failure and cleanup coverage.
- WAN route #47477318283 and NVRAM audit #47477318179 passed on corrected descendant 2dd0634c60c6c322e463506401e513571096e630. Test/checker correction only.

---

## 2026-12-05 UTC — Capture PPPoE interface within coherent launch transaction

- Parent main SHA: 469adf5e0a2cae4315ca5ede11291b32595d1eb0.
- Added interface_name[16] to ppp_wan_option_text_values and read ifname in the same PPPoE transaction as credentials/options; a separate read could observe a different NVRAM generation.
- Launch validates/uses only text_values.interface_name before session teardown, generation changes or options-file publication. Regression mutates fake NVRAM eth0 to eth1 mid-snapshot and proves the captured value remains eth0; read/close failures clear the snapshot.
- PPP options #47477188902 passed. WAN-route checker offset and fixture issues were corrected in the next test-only commit.

---

## 2026-12-05 UTC — Preserve PPPoE interface read failures in daemon launch

- Parent main SHA: 6800392bc1f7a87fca96d4cc9567eb56501cfca1.
- Replaced get_man_ifname(unit) in launch_wan_pppd_locked() with get_wan_unit_value_copy_status() and wan_ifname_snapshot_status(); backend/close errors and invalid names abort before session mutation.
- Added checked-snapshot tests and updated the interface-bounds checker; next commit moved ifname into the coherent options transaction.
- Descendant WAN route #47476694315, EEPROM MTD #47476694265 and XY-C1 #47476694123 passed on 469adf5e0a2cae4315ca5ede11291b32595d1eb0.

---

## 2026-12-05 UTC — Correct WAN interface source-contract expectations

- Parent main SHA: b458043987478a072d5152c927063d1fe6b31837.
- Updated check_wan_ifname_bounds.py to require checked ifname copy, validation and error guard before PPPoE bridge-relay launch; reject the former safe-get-backed selector.
- Checker-only correction; product source unchanged.

---

## 2026-12-05 UTC — Keep valid IPTV VLAN route when WAN fallback is unreadable

- Parent main SHA: 38decd8b011d65f9ea6a342fc4f557126b1cbdb7.
- Refined restart_iptv_locked(): unreadable MAN fallback must not block an already-existing valid IPTV VLAN. Fail early only when no VLAN exists; after bridge setup fail closed if VLAN remains absent and MAN fallback is required.
- Updated source ordering assertions for preflight, bridge/VLAN and post-bridge fallback guards.

---

## 2026-12-05 UTC — Add reusable checked WAN interface snapshot policy

- Parent main SHA: e3ac78b679b6dd1346adb0c75c4bee31d5bcaff5.
- Added wan_ifname_snapshot_status() to clear destination, preserve backend/close errors (or map errno-less failure to EIO), then validate the copied interface token.
- Used in IPTV restart and PPPoE relay policy; added tests and WAN/XY workflow input filters. Follow-up refined VLAN-versus-fallback selection.

---

## 2026-12-05 UTC — Normalize PPPoE checked-read source assertion

- Parent main SHA: d3304ee0775164e474022c2e3cc1fcf1f59d9a21.
- Updated the PPPoE relay checker to normalize whitespace around the line-wrapped get_wan_unit_value_copy_status() call.
- Checker-only change; product source unchanged.

---

## 2026-12-05 UTC — Add shared include path for PPPoE relay sanitizer test

- Parent main SHA: 56fe504dec08d5ab38e2ae9a20a2162b96652844.
- Added -I trunk/user/shared/src to WAN-route host test compile flags for shared process-inventory includes.
- CI integration correction only; product source unchanged.

---

## 2026-12-05 UTC — Fix PPPoE relay sanitizer command continuations

- Parent main SHA: 39bc3b3c36d4fc0454af7cca3ca5767900cf659f.
- Corrected doubled backslashes in WAN-route sanitizer shell command so flags and source paths remain one compiler invocation.
- CI command correction only; product source unchanged.

---

## 2026-12-05 UTC — Check MAN snapshot before PPPoE bridge relay launch

- Parent main SHA: cc909c3d428edfd6a78f167073f642ff361753d2.
- Replaced bridge relay get_man_ifname(0) selector with status-bearing ifname read and validated snapshot. Backend/close errors and invalid tokens refuse launch rather than collapsing into empty safe-get value.
- Added helper, sanitizer regression and source integration checker; WAN-route/XY-C1 filters watch the inputs. Initial Actions exposed shell-continuation/shared-header issues, repaired in follow-ups.

---

## 2026-12-05 UTC — Correct escaped checked-reader assertion in HTTPD workflow

- Parent main SHA: 17bba5fbe62e055992ba76a53123e41b88d2305f.
- Fixed Python assertion escaping to match the checked reader's newline/tab sequence rather than literal backslash characters.
- Workflow checker-only correction; product source unchanged.

---

## 2026-12-05 UTC — Align HTTPD firewall selector assertions with checked runtime interface

- Parent main SHA: 9ec10cabe5c09ac9528559d528e86b3e5dec66b3.
- Updated HTTPD/Firewall Startup guard to match checked wan_if and require NVRAM read/error/validation before raw-rule generation.
- Initial integration exposed stale wan_if_value and legacy-getter expectations; checker-only correction.

---

## 2026-12-05 UTC — Align EEPROM MTD source counts with simplified fallback branch

- Parent main SHA: `204c0af01ee676e9552962305ec09bf718ac590f`.
- Exact EEPROM MTD #47474963118 on `204c0af01ee676e9552962305ec09bf718ac590f`: ASan/UBSan flash-MTD tests, GNU89 factory policy regressions and atomic Ralink publication tests PASS. The production integration checker then failed because it still expected the old count of two positive MTD-completion branches and seven negative branches; removing the two dead overwritten metadata writes converted one existing negative branch into a positive one (three positive, six negative). No source compile or behavioral regression failed.
- Updated only those exact-source branch-count assertions to reflect the deliberate condition simplification; all MAC, country, WPS, TXBF and firmware-identity checks remain enforced. Fresh exact-head EEPROM MTD validation is required.
- Firewall Startup #47474963103 completed SUCCESS and AI handoff #47474963024 was running when last polled; XY-C1 #47474963049 is building with Build/TRX/artifact not yet reported. Hardware/router L4 NOT VERIFIED.

---

## 2026-12-05 UTC — Fail closed on factory firmware-identity NVRAM publication

- Parent main SHA: `c9e43569af87bfa20f80f7c2e972baeff3fe2b4c`.
- Caller trace confirmed `get_eeprom_params()` is a mandatory `init_router()` gate: any nonzero result stops router initialization before wireless modules or services are started.
- Three final firmware-identity writes (`productid`, `firmver`, `firmver_sub`) still used unchecked `nvram_set_temp()`; a failed setter could leave stale identity/version values while startup continued. Replaced all three with the existing errno-capturing checked adapter, preserve the first failure across the group, log it and return it through the existing fatal init gate.
- Removed two earlier unchecked `unknown` writes in the incomplete-kernel-header branch: both were immediately overwritten by the final local fallback values before any read, so they were dead, transient publications. Final fallback behavior is unchanged.
- GNU89 policy regressions now cover first and final metadata setter failures across intervening successful writes. Exact-source integration checks pin all three checked calls, ordering, fatal return, removal of the dead writes and absence of the raw metadata setters.
- Validation: EEPROM MTD and XY-C1 workflows are triggered by `common_ex.c`; exact-head Actions pending. On the current source-equivalent predecessor, Firewall Startup #47474556207, WAN route #47474329695, AI handoff #47474556191, workflow-size #47474556256 and NVRAM transaction audit #47474329633 passed. XY-C1 #47474329889 remains in Build with TRX/artifact pending. Hardware/router L4 NOT VERIFIED.

---

## 2026-12-05 UTC — Normalize firewall checked-ifname source guard

- Parent main SHA: `bffbd178634ba1ad1e97c3a8fd00f98ffc3754d9`.
- Exact-head Firewall Startup #47474329812 on `bffbd178634ba1ad1e97c3a8fd00f98ffc3754d9` failed only in the newly added source-text integration assertion: it expected a single-line `get_wan_unit_value_copy_status()` call, while the production call is intentionally line-wrapped. The checked-copy C source and WAN route regression were not the failing part.
- Updated the workflow guard to normalize source whitespace before asserting the checked `ifname_t` getter and its ordering before the fallback. This is a checker-only correction; production behavior and regression coverage are unchanged.
- Exact WAN route #47474329695 PASS and AI handoff #47474329564 PASS on bff. XY-C1 #47474329889 was in pre-build setup at last poll, with Build/TRX/artifact pending. This checker correction requires a fresh exact-head Firewall Startup run; hardware/router L4 NOT VERIFIED.

---

## 2026-12-05 UTC — Fail closed on unreadable runtime WAN interface in firewall setup

- Parent main SHA: `1a4a006cf1ad22d391e83c668bed49e13560330b`.
- Caller review found one remaining lossy interface selector in `start_firewall_ex_locked()`: `get_wan_unit_value(unit, "ifname_t")` uses `nvram_safe_get()`. A backend failure became an empty string and took the same fallback path as a genuinely absent runtime interface, which can select the configured management interface instead of the active runtime interface.
- Replaced it with `get_wan_unit_value_copy_status()`. Backend/close and overlong-value errors now abort firewall rebuild; a genuinely absent/empty key still uses the established checked `get_wan_ifname()` fallback. The checked copy also prevents truncating a long interface token into a different name.
- Extended the Firewall Startup exact-source integration regression to require the checked `ifname_t` snapshot and prohibit the lossy getter. The underlying checked-copy helper's missing/error/truncation behavior is covered by the WAN NVRAM policy tests in the WAN route workflow.
- Validation before this follow-up: firewall protocol + PPPoE selector Firewall Startup #47474105869 PASS, WAN route #47474105913 PASS and AI handoff #47474105985 PASS on `1a4a006cf1ad22d391e83c668bed49e13560330b`; XY-C1 #47474105924 was in Build at last poll, TRX/artifact pending. This change requires fresh exact-head Firewall Startup, WAN route and XY-C1 gates. Hardware/router L4 NOT VERIFIED.

---

## 2026-12-05 UTC — Check PPPoE manual-interface selector before firewall rule generation

- Parent main SHA: `34bb4f260b52d299d8de8b8a8c194bdc4f0d78a8`.
- Follow-up caller review found a second lossy WAN selector in the same firewall builder: `get_wan_unit_value_int(unit, "pppoe_man")` maps NVRAM read/close failures to zero. On PPPoE with a distinct management interface, this decides whether firewall rules target the PPP interface or the management interface.
- Replaced the legacy integer read with existing `get_wan_unit_value_int_status()`, preserving the missing-key default of zero while aborting on backend, close, or malformed-value errors. The boolean policy preserves the legacy positive-value test and is checked before rule generation.
- Added GNU89 policy cases for absent/default zero, positive and negative values, EACCES/EIO, errno-less failure and null output; the Firewall Startup source contract now requires the status-bearing getter and forbids the old call.
- Validation: predecessor WAN-protocol guard exact Firewall Startup #47473880948 PASS and AI handoff #47473880963 PASS on `34bb4f260b52d299d8de8b8a8c194bdc4f0d78a8`; XY-C1 #47473881003 reached Build XY-C1 at last poll, TRX/artifact pending. This PPPoE selector follow-up requires fresh exact-head Firewall Startup, WAN route and XY-C1 gates. Hardware/router L4 NOT VERIFIED.

---

## 2026-12-05 UTC — Fail closed on unreadable WAN protocol during firewall rebuild

- Parent main SHA: `0f9f8d72c2f0615bdc42b683e9ebbaea4caeaafa`.
- Caller trace found a remaining lossy read: `get_wan_proto()` in `netutils.c` uses `nvram_safe_get()` and maps an NVRAM backend read/close failure to protocol `-1`. `start_firewall_ex_locked()` used this value to select TCP-MSS and PPP/manual-interface rule behavior, then continued toward firewall generation rather than refusing an unknown WAN mode.
- Replaced this with the existing status-bearing `get_wan_unit_proto_checked_status()` API and an explicit policy guard. Backend errors and invalid negative protocol values now return before firewall rules are selected or host network settings are changed; the legacy helper remains untouched for unrelated display/compatibility callers.
- Added GNU89 policy regressions for successful values, EACCES/EIO propagation, errno-less failure, invalid negative values and null output. Extended the Firewall Startup exact-source integration contract to require the checked preflight and prohibit the lossy getter in this function.
- Validation: Firewall Startup and XY-C1 firmware workflows are triggered by this source/test/policy change and require exact-head PASS. Previous country rollback EEPROM MTD #47473102647 PASS on `bf68c803c307d2b94d23e75eaf2fae82029f680a`; XY-C1 #47473102681 was still at Build when last polled. Hardware/router L4 NOT VERIFIED.

---

## 2026-12-05 UTC — Include EEPROM policy header in XY-C1 firmware triggers

- Parent main SHA: `e56a9de6b9787aeb708a93387b00447104683dff`.
- Exact EEPROM MTD run #47472849156 PASS on `e56a9de6b9787aeb708a93387b00447104683dff`: MTD/NAND sanitizer tests, GNU89 country rollback/value policy tests, atomic file publication tests and production integration checker all succeeded.
- The production policy header `eeprom_mtd_read_policy.h` is included by `common_ex.c`, but XY-C1 push and pull-request path filters listed the C file and omitted this header. Added the header to both filters so a production-header change cannot bypass target firmware validation.
- Clarified the rollback diagnostic field as `primary_status` and pinned it in the production checker. This common_ex source touch requests an exact-source XY-C1 build of the corrected header baseline.
- Fresh EEPROM MTD and XY-C1 runs for this commit are pending; do not infer L3 from the previous SHA. Hardware/router L4 NOT VERIFIED.

---

## 2026-12-05 UTC — Fix first country-default rollback build/checker integration

- Parent main SHA: `55ea53b6f82f0e97c2eb92efecdcc0850c69c201`.
- Reviewed the newly published compensation slice before its exact-head checks completed. The policy helper had been placed before the country-code validator definition, the host regression now uses string routines and needed its explicit header, and the source checker extracted the policy function before loading the policy file.
- Moved the helper below its validator, added the self-contained test include, and corrected checker initialization order. No production behavior or regression assertion was weakened.
- Exact-head EEPROM MTD run #47472781354 on parent `55ea53b6f82f0e97c2eb92efecdcc0850c69c201` was still at checkout when this correction was prepared; it does not validate this follow-up. Fresh exact-head EEPROM MTD and XY-C1 checks are required. Hardware/router L4 NOT VERIFIED.

---

## 2026-12-05 UTC — Compensate partial factory wireless country-code writes

- Parent main SHA: `8e755593deccff33ecfed4929e66ea001a85f0e1`.
- Source review found that the country-code initializer held the shared NVRAM transaction lock but issued two independent `NVRAM_IOCTL_SET` operations. If the RT-band default succeeded and the WL-band write failed, `nvram_transaction_end()` only released the lock/cache; the RT default remained applied while initialization returned failure.
- Added an explicit compensation policy. It snapshots whether each defaulted key was absent or empty, restores every attempted write (including the failed call, whose effect may be ambiguous) in reverse order, and returns the original write failure separately from any rollback failure. The production adapter captures errno immediately; incomplete rollback is logged without masking the primary error.
- Added GNU89 regressions for a second-write failure after application, reverse-order rollback, absent-versus-empty restoration, first-write failure compensation, rollback failure reporting, and invalid snapshots. Updated the exact-source checker to pin the production adapter, helper integration, rollback diagnostic and test registration.
- Tests: GNU89 EEPROM policy regression and EEPROM MTD integration workflow are `THIS COMMIT / PENDING`; exact-head push Actions must pass. XY-C1 target build/TRX/artifact is pending the production-input detector on this source change. Hardware/router L4 NOT VERIFIED.
- Backup branch remains frozen and unchanged.

---

## 2026-12-05 UTC — Encode all dynamic AliDNS query parameter values

- Source commit: `d6886a149ef195c91d807238fb2fb49d2d22d9fc`.
- AliDNS signed requests previously interpolated AccessKeyId, SubDomain, DomainName, RR and TTL directly into the query string. Values containing `&`, `=`, spaces, quotes or backslashes could alter parameter boundaries or break curl request configuration.
- Reused the byte-oriented RFC3986 encoder per individual parameter before canonical request signing. Query, add and update paths now encode their raw values independently; wildcard `*` and root `@` are handled by the common encoder rather than ad-hoc substitutions.
- Added shell transport regressions for reserved characters in AccessKeyId/domain/record/TTL, wildcard record names and both add/update paths. The Python source checker pins the per-field encoding and rejects legacy `name1` interpolation.
- Exact d688 Actions: AliDDNS #47471572913 PASS (shell syntax, signed transport, IPv4/IPv6 discovery, DNS/custom-script/lifecycle/CA/HMAC checks and production contract); HTTPD #47471572910 PASS; process lifecycle/inventory #47471572911 and umbrella #47471572916 PASS.
- Exact XY-C1 #47471572915 passed firmware-input detection and was still running Build XY-C1 at last poll; TRX/artifact pending. No L3 claim yet. Hardware L4 NOT VERIFIED.

---

## 2026-12-05 UTC — Normalize all factory EEPROM NVRAM setter failures

- Source commit: `21a022d35ae9dfdc447995338d14da8e1d752d21`; checker repair commit: `4c8df95520ad9e610c3aebc536af3d07ab5e67b4`.
- The four factory MAC NVRAM setters could also leave an unnormalized negative result while later writes proceeded. Consolidated all six required factory writes (LAN/WAN/2.4/5 GHz MACs, `regspec_code`, `secret_code`) behind `eeprom_nvram_set_temp_checked()`, which clears errno, calls the setter and immediately normalizes its result/errno. The caller records the first positive failure and stops before country/SKU/WPS-dependent wireless configuration.
- First exact 21a EEPROM MTD #47471870827 ran the GNU89 C tests successfully but failed a stale production checker that still expected direct `nvram_set_temp()` calls in `get_eeprom_params()`. Updated the checker to inspect the helper, validate all six callsites, ordered MAC failure gate and subsequent required-write gate.
- Exact EEPROM MTD #47471927827 PASS on `4c8df95520ad9e610c3aebc536af3d07ab5e67b4`. Positive return-code regression exact 0c: EEPROM #47471005289 and process inventory #47471005328 PASS.
- Exact 21a XY-C1 #47471870874 remained at Build XY-C1 at the last poll; TRX/artifact pending. Earlier d9 source XY-C1 #47470615730 completed Build/TRX/artifact PASS. Hardware L4 NOT VERIFIED.

---

## 2026-12-05 UTC — Fail closed on regulatory and WPS NVRAM publication errors

- Parent main SHA: `d9d0951ecbc4d56a4e9517a77b52a7b9abc721de`.
- Reviewed `get_eeprom_params()` against its caller and downstream consumers. `regspec_code` is read by the SKU resolver and `secret_code` by the Ralink WPS/auth snapshot, but their factory `nvram_set_temp()` results were ignored. A failed write could therefore leave a stale old value available to later wireless configuration.
- Fixed both required writes by clearing/capturing errno, normalizing `nvram_set_temp()` result/errno with `eeprom_nvram_set_temp_status()`, aggregating first failure and aborting before radio config generation. Added GNU89 regressions for first-error retention, second-write failure and errno-less ioctl failure; checker pins write/status/order/fatal-return integration.
- Exact EEPROM MTD #47470615579 PASS on `d9d0951ecbc4d56a4e9517a77b52a7b9abc721de` (MTD/NAND sanitizer regression, GNU89 policy suite, atomic file publication sanitizer regression and production checker). WAN route #47470615563, WAN DHCP #47470615584, HTTPD #47470615793, process inventory #47470615619 and #47470615583, USB storage #47470615565, NVRAM transaction audit #47470615607, DNSMasq #47470615668, AP/router #47470615559, mdev #47470615594, router NVRAM #47470615642, Crond #47470615603, watchdog #47470615596, USB modem #47470615610 and Firewall Startup #47470615721 PASS.
- Ralink/Wireless secure snapshot contracts and both test workflows passed on checker/workflow descendant `fdd86b9cb0338596c5057c99eb035d2e85f19e4d`: #47470232345 and #47470232363 PASS; workflow-size #47470232348 and handoff validator #47470232286 PASS. XY-C1 #47470232365 was host-only because its detector found no firmware input change; Build/TRX/artifact skipped.
- XY-C1 #47470615730 on the current d9 product source was in Build XY-C1 at the latest poll; TRX/artifact pending. L3 is not claimed yet. Hardware/router L4 remains NOT VERIFIED.

---

## 2026-12-05 UTC — Correct remaining Ralink snapshot cleanup markers

- Parent main SHA: `2ad50ade1122ea8d1a41b174d20fd314cc6b70fb`.
- The first contract correction correctly updated both SKU setup failure paths. Exact Ralink #47470044619 confirmed publication and MII C tests PASS, then exposed a malformed double-escaped raw regex (`re.PatternError`); replace it with an indentation-independent substring search.
- Wireless radio #47470044606 passed the updated SKU assertions and prior lifecycle/policy regressions, then exposed another stale marker: stored-user-config failure also returns through `ralink_config_sensitive_clear_return(..., -1)`. Update only this marker, retaining the required load → failure → discard → rollback → return → publish → rollback → commit ordering.
- Workflow-size guard #47470044629 and handoff validator #47470044594 PASS on `2ad50ade1122ea8d1a41b174d20fd314cc6b70fb`. XY-C1 #47470044624 was still in progress at last poll; verify its final status.
- Country/TXBF production paths remain fail-closed; no additional product-code defect identified. Hardware/router L4 remains NOT VERIFIED.

---

## 2026-12-05 UTC — Repair Ralink snapshot-cleanup source contracts

- Parent main SHA: `4eccd7db86fa808ebabead97a7a60a0838167dc0`. The factory wireless country-code transaction and checked TXBF calibration publication were reviewed with their tests; no additional production defect was established.
- Exact-source EEPROM MTD and XY-C1 validations passed for TXBF publication source `76119099000fc474d144d5945a261b429ae235e6` (#47463524685 and #47463524507), and for diagnostic follow-up `cf0fccb218b1af3b24f195a9209594648cdff986` (#47463684967 and #47463684992). XY-C1 runs included Build XY-C1, TRX verification and artifact upload.
- Ralink source SHA `a68865e76f247ac65b8f1b8c1cbd307fa83bff4b`: atomic publication and MII policy C tests passed, but #47461038647 exposed checker drift (direct `return 0;` expected instead of secure-clear return). Wireless radio #47461038541 likewise reached the Ralink publication and earlier lifecycle policy PASS steps before an inline contract failed on a stale bare-`return -1;` assumption. XY-C1 #47461038648 passed Build/TRX/artifact.
- Updated the Ralink checker to find the secure-clear return independent of indentation and include the complete expression; updated the wireless workflow contract for both secure-clear SKU failure returns. Exact-head Actions for this documentation/checker-only repair are pending; do not claim them until checked.
- Hardware/router L4 remains NOT VERIFIED.

---

## 2026-12-05 UTC — Exact-head storage hotplug and XY-C1 validation

- Parent main SHA: `44dfad8fdb035eb331ad1e156056bae28689b205`; this commit is continuity-only.
- USB storage hotplug #47468822940 PASS on exact main `44dfad8fdb035eb331ad1e156056bae28689b205`, including the final safe-remove source contract. The checker now follows the actual split between checked public wrappers and `*_with_enable_state()` runners, preserving process tri-state, cached preflight, executable, rollback and firewall-transition assertions.
- XY-C1 Firmware Validation #47468822846 PASS on the same exact SHA, including build, TRX verification and artifact upload. Compare against product-source anchor `f7ec87ab14eb8522cf08a812993655028ac5b2e6`: no production files changed after the validated firmware baseline.
- Process lifecycle #47467271934 PASS (138 steps) on `6a22d00958b0c313779dd1995620b1ea66fd8af6`. Firewall restore source `5d9a228f172d769151965d73b24b096c8b14866c`: XY-C1 #47427259062 PASS on source SHA; FULLCONENAT #47427664214 PASS on workflow-only descendant `82d63b7aabd54011570bf82475b1e304f287846d`. Ralink SKU transaction source SHA `b9f423797a2b76471b2415fe80c9b3ec95795673`: Ralink #47424161244 and XY-C1 #47424161206 PASS.
- Next source review: wireless country-code NVRAM error handling (`fb80007eea5f7a79dae7c8fd65a0c044d04e57fe`) and TXBF NVRAM publication/diagnostics (`76119099000fc474d144d5945a261b429ae235e6`). Seek a concrete missing rollback/error-propagation edge and extend the existing host regression before changing production code.
- Backup branch unchanged. Physical router/wireless L4 remains NOT VERIFIED.

---

## 2026-12-05 UTC — Match whitespace-compacted restart marker

- Parent main SHA: `5247b26eb28c786d43020a56843945938a4b7395`; this commit changes only the safe-remove checker and continuity notes.
- USB hotplug #47468602240 on `5247b26` passed the earlier caller graph/Optware/storage policy checks, then the newly granular check identified the exact mismatch: the expected helper string had a space after the comma but was searched in a whitespace-stripped function body. Corrected the expected marker, retaining the complete marker and order checks.
- XY-C1 firmware build, TRX verification and artifact upload #47468602150 on `5247b26` all PASS (50 steps). Production paths remain unchanged from the validated source baseline. Physical router L4 remains NOT VERIFIED.

---

## 2026-12-05 UTC — Diagnose storage restart contract markers independently

- Parent main SHA: `83b152990b2a6c854682efe0d8b5ec33e2457d57`; checker/docs-only checkpoint.
- USB hotplug #47468261448 on `83b1529` passed the broad caller graph, BusyBox/ash Optware lifecycle regression, storage eject inventory, EINTR wait, swap policy and related checks. The final safe-remove checker failed in the aggregate Transmission restart contract.
- Split that compound assertion into named required markers plus an explicit order check. This preserves all prior semantics: pre-restart presence, checked enable/mount snapshot, stop success, helper launch, post-restart tri-state probe, UNKNOWN firewall suppression, transition predicate, and no lossy NVRAM firewall matching. The goal is precise next-run diagnostic rather than weakening assertions.
- XY-C1 and process lifecycle historical PASS details remain tied to their exact SHAs; no production code changed. Physical router L4 remains NOT VERIFIED.

---

## 2026-12-05 UTC — Keep public wrappers for cold storage startup

- Parent main SHA: `55acc35f051a47279a1392e2e0e897ef020c3e20`; checker-only follow-up changes `scripts/check_storage_safe_remove.py`, `SESSION_HANDOFF.md`, and `dev_log.md`.
- Review against `services_stor.c` confirmed `start_stor_apps()` intentionally calls `run_torrent_with_start_state()` / `run_aria_with_start_state()`, which own their checked enable reads. Only restart functions with an already-read enable/mount snapshot invoke `run_*_with_enable_state()`. Restored the integration assertion to the actual cold-start wrapper call.
- The 55acc USB hotplug run #47468050839 was still running its ash/Optware lifecycle stage at the last poll; it does not validate this follow-up. Fresh exact-head Actions are required. No production source changes; hardware/router L4 remains NOT VERIFIED.

---

## 2026-12-05 UTC — Rebase safe-remove lifecycle checks onto enable-state runners

- Parent main SHA: `0f1fa25da92d8b46144d503424bc35651e4cad4b`; only `scripts/check_storage_safe_remove.py`, `SESSION_HANDOFF.md` and `dev_log.md` change.
- USB hotplug #47467353974 passed the caller graph, but its final safe-remove step failed because process-state assertions still targeted `run_ftp_with_start_state()`, while that function now only checks the FTP enable flag and delegates to `run_ftp_with_enable_state()`. Parallel media-daemon checks had the same obsolete wrapper assumptions.
- Retargeted presence, start rollback, media-link publication and executable-inspection contracts to the five `*_with_enable_state()` runners. Added/retained explicit checked-wrapper delegation assertions. The bulk storage start path deliberately uses public wrappers; restart code with an existing preflight snapshot reuses it directly.
- Process lifecycle #47467271934 on `6a22d00` PASS (138 steps). XY-C1 build/TRX/artifact #47465924449 PASS for unchanged product source `f7ec87ab14eb8522cf08a812993655028ac5b2e6`. No hardware/router L4 validation claim.
- Fresh exact-head hotplug run required to establish PASS for this checker repair.

---

## 2026-12-05 UTC — Align Samba hotplug restart contract with preflight ordering

- Parent main SHA: `6a22d00958b0c313779dd1995620b1ea66fd8af6`; this slice changes only `.github/workflows/storage-hotplug-stability.yml`, `SESSION_HANDOFF.md` and `dev_log.md`.
- Exact-head hotplug run #47467111502 failed in the final source-contract step at the Samba restart assertion. That assertion still required `stop_samba_locked(1)` before mount inventory. The production code correctly checks Samba enable, conditionally reads WINS enable, verifies mounted-storage inventory, executes restart preflight, then stops and proves daemon absence before choosing Samba or WINS startup. Updated the checker to enforce those safety gates and one lock release.
- Storage checked-enable #47467111525 PASS on parent `f7597c1`. Process lifecycle #47467271934 on parent `6a22d00` was still running at last poll after its storage-runner contract repair; its outcome remains pending.
- XY-C1 build/TRX/artifact #47465924449 and NVRAM #47465924385 remain confirmed PASS for the unchanged production source SHA `f7ec87ab14eb8522cf08a812993655028ac5b2e6`. Physical router L4 remains NOT VERIFIED.

---

## 2026-12-05 UTC — Reconcile process-lifecycle contracts with storage snapshot runners

- Parent main SHA: `f7597c13521b907687b9e05111fd28ca97a7905e`; this checker-only checkpoint changes `scripts/check_process_lifecycle_integration.py`, `SESSION_HANDOFF.md` and `dev_log.md`.
- Earlier process-lifecycle run #47465924339 on production source `f7ec87ab14eb8522cf08a812993655028ac5b2e6` passed its compiled and shell regressions up through the RC file write/close check, then failed with `IndexError` at the old storage launcher contract (line 233). Production code had split checked public wrappers from `*_with_enable_state()` launchers; the checker still expected the prior monolithic DMS/Firefly/Torrent/Aria bodies.
- Rewrote the storage contracts to validate the snapshot-consuming launch helpers (disabled gate, tri-state process inventory, executable support, launch result and post-launch check) independently from the public checked-enable wrappers. Updated Firefly/MiniDLNA config sections and media-link caller checks to point to those helpers.
- Exact current-parent run #47467111525 Storage service enable PASS. Hotplug #47467111502 was still in progress at last poll after its stale FTP source ordering assertions were repaired. Firmware Build/TRX/artifact remain PASS on f7ec production input SHA via run #47465924449; NVRAM audit #47465924385 PASS. No hardware/router L4 claim.
- No production source code or firmware build inputs changed in this commit. Fresh exact-head Actions are required to validate the revised integration checker.

---

## 2026-12-05 UTC — Fix final DMS and FTP hotplug source-contract mismatches

- Parent main SHA: `b5a710518c2036702ff1706d1fe8d9def414944f`; checker-only correction is `THIS COMMIT`.
- Exact-head storage-service-enable run #47466735634 passed the GNU89/ASan/UBSan policy regression, then failed its source contract because the expected DMS wrapper call kept a space after the comma while the source was whitespace-normalized. Corrected the expected call to its compact form.
- The storage-hotplug checker still expected FTP mounted-storage inventory after `stop_ftp_locked()`. Production `restart_ftpd()` intentionally performs enable read → mount inventory → restart preflight → stop → failure handling → cached-snapshot start. Updated the integrated graph assertion to enforce this order and snapshot use.
- XY-C1 firmware run #47465924449 for production source SHA `f7ec87ab14eb8522cf08a812993655028ac5b2e6` completed SUCCESS: Build XY-C1, TRX verification and artifact upload all PASS. The intervening commits through `b5a710518c2036702ff1706d1fe8d9def414944f` change only checker/docs/handoff files; confirm the compare contains no production firmware inputs before carrying this L3 result forward.
- Hardware/router L4 remains NOT VERIFIED.

## 2026-12-05 UTC — Fix MiniDLNA wrapper signature in storage enable checker

- Parent main SHA: `fa5abff633612367493a132a92121b9aaa53bea6`; checker correction is `THIS COMMIT`.
- Exact-head run #47466554823 passed the GNU89/ASan/UBSan service-enable policy regression, then failed the integration checker because it searched for `int run_dms(...)` as a contiguous string. The C definition intentionally places the return type and function name on separate lines; updated the checker to match the function name/signature as stored in the source.
- Exact-head vsftpd #47466554886 PASS; libdisk share-list #47466554783 PASS; MiniDLNA config #47466554876 PASS; other completed MiniUPnP, 802.1x, workflow-size and handoff checks passed. Storage hotplug #47466554794 remains in progress, with all focused tests through BusyBox/ash setup already PASS and later checks pending.
- The exact-source XY-C1 build from production commit `f7ec87ab14eb8522cf08a812993655028ac5b2e6` still needs final Build/TRX/artifact result checked. This commit changes only CI contract/docs, not firmware source. Hardware/router L4 remains NOT VERIFIED.

## 2026-12-05 UTC — Reconcile snapshot-helper CI contracts after restart preflight refactor

- Parent main SHA: `f7ec87ab14eb8522cf08a812993655028ac5b2e6`; checker correction is `THIS COMMIT`.
- Exact-head Actions for `f7ec87ab14eb8522cf08a812993655028ac5b2e6`:
  - Storage service-enable run #47465924469: GNU89/ASan/UBSan policy executable PASS; source-contract step failed because the checker’s tuple table had an accidental duplicate DMS row (tuple arity mismatch).
  - vsftpd run #47465924468: configuration publication regression PASS; source-contract step failed on obsolete post-stop mount checks and the old public `run_ftp()` call. The checker now enforces enable/mount/preflight before stop and cached-state startup.
  - Storage hotplug run #47465924443: every focused C/shell regression PASS; caller-graph contract failed because it still inspected the old public DMS/Firefly and start-state Transmission/Aria bodies instead of the new snapshot-consuming helpers.
  - MiniDLNA configuration checks now follow the split startup helper/public wrapper contract.
  - Firefly config run #47465924567 PASS; Samba config run #47465924494 PASS. NFS/NFQUEUE/IPv6/firewall/USB identity and inventory checks visible in this run set passed.
  - Share-list run #47465924394: GNU89/ASan/UBSan regressions PASS; checker falsely required the XY-C1 workflow to list the libdisk Makefile exactly once, although it is already watched by two path entries. Changed the assertion to require at least one match.
- XY-C1 run #47465924449 on `f7ec87ab14eb8522cf08a812993655028ac5b2e6` was still building at last poll; it predates this checker-only commit and must not be used to certify the final handoff SHA. Hardware/router L4 remains NOT VERIFIED.

## 2026-12-05 UTC — Preflight MiniDLNA restart and reuse checked enable snapshot

- Parent main SHA: `9dd358f1576ffd95577c946dbdb18be228285c11`; this production slice is `THIS COMMIT`.
- MiniDLNA's remaining restart path stopped minidlnad before checking mounted storage, then re-read `apps_dms` inside the post-stop startup helper. A transient mount/NVRAM failure could therefore take down a healthy media server.
- Split `run_dms()` into a checked public wrapper and `run_dms_with_enable_state()`. `restart_dms()` now validates `apps_dms` and, when enabled, the complete mount inventory before stopping; it passes the same enable snapshot to startup and does not probe mounts again after stop.
- Expanded the exact-string/storage host source contracts to cover DMS and the previously refactored Firefly/Transmission/Aria helpers. Updated the hotplug caller-graph contract to assert preflight-before-stop. Previous hotplug run #47465221776 passed all focused C/shell regressions but failed its source contract on stale expected startup-call names after helper extraction.
- Exact-head storage, hotplug, FTP and XY-C1 validation is pending for this new production SHA. Parent XY-C1 run #47465221620 remained at Build XY-C1 at last poll. Hardware/router L4 remains NOT VERIFIED.

## 2026-12-05 UTC — Correct normalized FTP and storage runner source contracts

- Parent main SHA: `944c6254610759dba599be38457d43df5928ea54`; checker correction is `THIS COMMIT`.
- Exact-head storage run #47465221579 passed the GNU89/ASan/UBSan policy regression but failed the integration assertion because the expected snapshot-helper call still contained a space after the comma after the source had been whitespace-normalized. Corrected that expected call exactly.
- Exact-head vsftpd run #47465221617 failed because its legacy source check still expected `ftp_read_enabled_status()` inside the lower-level runner after the checked enable snapshot had been split into `run_ftp_with_enable_state()`. The stale check also expected restart to call the public rereading wrapper. Updated the contract to verify the lower-level runner consumes the provided state and the checked wrapper reads once before delegation.
- Exact-head Samba workflow #47465221593 passed. XY-C1 firmware run #47465221620 was still in progress at last poll; Build/TRX/artifact completion remains required. No production C source changed in this correction. Hardware/router L4 remains NOT VERIFIED.

## 2026-12-05 UTC — Preflight FTP and Samba mount inventory before daemon restart

- Parent main SHA: `06631bf4e886b8b70a240f7c255de1408392c8ba`; source change is `THIS COMMIT`.
- FTP and Samba restart paths had one remaining instance of the same last-known-good outage pattern. Both queried mounted-storage inventory only after stopping their daemon(s); a transient /proc/mounts read failure therefore left a healthy service down even though the restart could not safely proceed.
- `restart_ftpd()` now reads the enabled flag and, when enabled, obtains/validates the mount snapshot before stopping. Explicitly disabled FTP can still be stopped without a storage probe. The checked FTP enable snapshot is passed to `run_ftp_with_enable_state()`, eliminating a second post-stop NVRAM read.
- `restart_smbd()` now validates the mount snapshot before any stop signals and reuses it for the existing Samba-vs-WINS restart decision. The post-stop process-absence proofs remain after stop.
- Updated FTP, Samba and storage source-contract workflows to pin preflight-before-stop and snapshot reuse. Storage run #47464856959 on parent `06631bf4e886b8b70a240f7c255de1408392c8ba` passed the GNU89/ASan/UBSan policy test but still failed at the expected runner call because the checker retained a space after the comma; that normalized-source assertion is fixed in this commit.
- Exact-head FTP/Samba/storage and XY-C1 firmware validation are pending for this production SHA. The previous XY-C1 run #47464556277 was still building at last poll on the earlier production input. Hardware/router L4 remains NOT VERIFIED.

## 2026-12-05 UTC — Fix normalized snapshot-wrapper source assertion

- Parent main SHA: `b9cb223d74daff8637bca92db29f705cdfb8ebb1`; correction is `THIS COMMIT`.
- Exact-head storage run #47464712311 passed the GNU89/ASan/UBSan policy executable but the source-contract step failed at the new delegation assertion: the test compared a call string containing a space after the comma against whitespace-stripped source. The production C wrappers were correct; normalized the expected call string before comparison.
- Parent Firefly credential/config run #47464556190 passed. Parent XY-C1 build #47464556277 was still in progress at last poll. Rerun the storage contract against this correction; no production source changed in this commit. Hardware/router L4 remains NOT VERIFIED.

## 2026-12-05 UTC — Align storage restart contract with snapshot helper split

- Parent main SHA: `14640bb712a948030413da097b3cacff6eb19878`; checker correction is `THIS COMMIT`.
- Exact-head storage-service-enable run #47464556149 on parent 14640bb712a948030413da097b3cacff6eb19878 passed its GNU89/ASan/UBSan policy executable but failed the source-contract step: the old checker still expected run_itunes()/run_torrent_with_start_state()/run_aria_with_start_state() to contain the entire startup body. The production refactor correctly moved that work into *with_enable_state() helpers and retained checked public wrappers.
- Updated the workflow contract to check the lower-level helpers for side-effect ordering and the public wrappers for checked reads + one-time snapshot delegation. The newer Firefly check also now locates the multiline int run_itunes(void) signature correctly. This commit changes the checker only; rerun exact-head host and firmware validation.
- Firefly configuration/credential workflow #47464556190 passed on parent 14640bb712a948030413da097b3cacff6eb19878. XY-C1 run #47464556277 was still building at last poll. Hardware/router L4 remains NOT VERIFIED.

## 2026-12-05 UTC — Preserve Firefly daemon on restart preflight errors

- Parent main SHA: `1e0319ab3bc38933f2c7675cb5b188e3f71ab86d`; source change is `THIS COMMIT`.
- The same concrete stop-before-check defect also existed in restart_itunes(): it stopped mt-daapd, then run_itunes() read apps_itunes and inspected the mounted-storage inventory. A transient NVRAM or /proc/mounts failure could therefore take down a healthy Firefly daemon.
- Split run_itunes() into a checked public wrapper and a lower helper that consumes the validated enable snapshot. restart_itunes() now performs NVRAM and (when enabled) mount preflight before stopping, then reuses that snapshot without a post-stop re-read. The existing Transmission/Aria fixes remain in place.
- Extended the source-contract workflow to enforce Firefly's preflight order and snapshot reuse. Exact-head host regression and XY-C1 firmware Actions are pending for this new production SHA. Hardware/router L4 remains NOT VERIFIED.

## 2026-12-05 UTC — Correct checked-start helper delegation syntax

- Parent main SHA: `64acf9139ec14247fcfc4ae1ef4ba94e4e1affdf`; correction commit is `THIS COMMIT`.
- Follow-up review caught malformed C call expressions in the new run_torrent_with_start_state() / run_aria_with_start_state() wrappers: the helper declaration text had been emitted in the call site. Replaced them with ordinary argument calls to the already-defined checked-snapshot helpers.
- This is a compiler-blocking correction to the preceding Transmission/Aria preflight change. Exact-head GNU89/ASan/UBSan and XY-C1 Actions must validate this correction; do not reuse the parent run. Hardware/router L4 remains NOT VERIFIED.

## 2026-12-05 UTC — Preflight Transmission and Aria restarts before stopping live daemons

- Parent main SHA: `cf0fccb218b1af3b24f195a9209594648cdff986`; source change is `THIS COMMIT`.
- `restart_torrent()` and `restart_aria()` previously stopped the running daemon before their nested start helper checked `trmd_enable` / `aria_enable`. A transient NVRAM read error therefore returned failure only after taking down a healthy service. They also stopped first and only then queried mounted-storage inventory; an incomplete inventory similarly left the service down.
- Both restart paths now read enable state and, when enabled, require a complete mount inventory before any stop. The single checked enable snapshot is passed into the lower startup helper, avoiding a second post-stop read. Disabled services may still be deliberately stopped without requiring a mount probe.
- Added GNU89 policy regression for first-error preservation, errno-less inventory failures and invalid inventory states; the existing source contract now checks preflight-before-stop and no post-stop re-read.
- Exact-head storage-service-enable and XY-C1 firmware Actions are pending for this production source SHA. Parent SHA `cf0fccb218b1af3b24f195a9209594648cdff986` has EEPROM MTD #47463684967 PASS; its XY-C1 #47463684992 was still building at the last poll. Do not carry parent L3 evidence forward. Hardware/router L4 remains NOT VERIFIED.

## 2026-12-05 UTC — Correct TXBF EEPROM diagnostic escape

- Parent main SHA: `76119099000fc474d144d5945a261b429ae235e6`; this checker/source cleanup is `THIS COMMIT`.
- Corrected the two TXBF out-of-scope diagnostics to use a single C newline escape rather than printing a literal backslash-n. The EEPROM integration checker now pins the exact diagnostic string.
- Preceding TXBF production change passed exact-head EEPROM MTD run #47463524685 (GNU89 policy regression, sanitizer tests, atomic publication and production integration all PASS). This follow-up is a firmware source touch, so it requires its own exact-head checks; predecessor XY-C1 run #47463524507 was still building and does not validate this SHA. Hardware/router L4 remains NOT VERIFIED.

## 2026-12-05 UTC — Propagate Ralink TXBF calibration publication failures

- Parent main SHA: `858a787bcef95c0d620a38a3132ea5e67a913dfd`; source change is `THIS COMMIT`.
- `get_eeprom_params()` now derives TXBF enablement only from a complete, non-erased calibration read. The legacy void NVRAM setter is replaced by one checked `nvram_wlan_set_int_status()` publication; an error is logged and propagated so router initialization cannot continue with stale TXBF state.
- Added GNU89 policy coverage for erased data, usable calibration, short reads, backend errors and invalid buffers. The EEPROM integration checker requires both calibration-read gates, a single checked publication and boot-error propagation, and forbids the legacy setter in this path.
- Exact-head EEPROM MTD and XY-C1 firmware validation are pending for this commit; do not reuse ancestor results for this source SHA. Hardware/router L4 remains NOT VERIFIED.

## 2026-12-05 UTC — Preserve wireless country defaults on NVRAM read errors

- Source commit: `fb80007eea5f7a79dae7c8fd65a0c044d04e57fe`, parent `9217eb68332ef90032706c9448f78b506f7ca698`.
- `get_eeprom_params()` no longer uses lossy `nvram_wlan_get()` plus ignored void setters for the 2.4/5 GHz country-code defaults. Both country keys are read under one NVRAM transaction before either write; the factory fallback is applied only to absent/empty keys. Read, set and transaction-end errors stop boot before wireless configuration.
- Added policy tests for absent/present/empty values, backend errors with/without errno, invalid result codes and invalid output pointers. Updated the EEPROM source-contract checker to verify checked transaction ordering and failure propagation.
- Exact run #47462479546 EEPROM MTD policy PASS: shared MTD sanitizer regression, GNU89 policy compile/run, atomic EEPROM publication regression and production integration checker all succeeded.
- Other exact-head host workflows passed: router mode, process lifecycle inventory, USB modem identity, WAN route/DHCP callback, firewall, crond, PID 1 mdev, USB storage hotplug, DNSMasq, HTTPD auth, watchdog and AP/router checked consumers.
- Exact-source XY-C1 run #47462479648 is still IN_PROGRESS on `fb80007eea5f7a79dae7c8fd65a0c044d04e57fe`; Build XY-C1 active at last check; TRX and artifact pending. Earlier source `a68865e76f247ac65b8f1b8c1cbd307fa83bff4b` did pass Build/TRX/artifact in #47461038648.
- NVRAM transaction boundary audit #47462479449 remains IN_PROGRESS at raw ioctl/kernel-caller audit, no failed step reported. Hardware/router L4 remains NOT VERIFIED.

## 2026-12-05 UTC — Record secure-clear Ralink regression PASS

- Main SHA: `7fde7e009843ba809e405cf7feb9de1802a6f011`; production firmware source remains `a68865e76f247ac65b8f1b8c1cbd307fa83bff4b`.
- Ralink wireless configuration durability #47461480093 PASS and AI handoff docs #47461480106 PASS on exact main SHA `7fde7e009843ba809e405cf7feb9de1802a6f011`. GNU89 ASan/UBSan regression binary compile/run steps and all source-contract assertions, including volatile snapshot clearing on every generator return, passed.
- Other triggered host regressions (MiniUPnP datagram framing, descriptor bounds, NFQUEUE SSDP framing, 802.1x event-loop safety) also passed.
- XY-C1 #47461038648 remains IN_PROGRESS on exact firmware SHA `a68865e76f247ac65b8f1b8c1cbd307fa83bff4b`; all pre-build steps passed, Build XY-C1 active, TRX and artifact steps pending.
- Earlier production SHA `98f5661b388ac21868d6a7fd497fb0f93dcf9ffe` has full XY-C1 L3 PASS and artifact #15906203793. Hardware/router L4 remains NOT VERIFIED.

## 2026-12-05 UTC — Use regex to locate top-level secure-clear return

- Parent main SHA: `775dc908f7efa0f69d394844dfe169fdb5cb5ada`; firmware source remains `a68865e76f247ac65b8f1b8c1cbd307fa83bff4b`.
- Ralink check #47461300067 again passed both GNU89 ASan/UBSan regression binaries, then failed the publication source checker: the prior fix searched for literal escaped `\\n\\t`, so Python could not find the success return. AI docs #47461300088 PASS.
- Replaced the fragile string search with a multiline regex anchored to a line with exactly one leading tab and the secure-clear return call. This distinguishes the top-level success return from the nested two-tab failure return and avoids escape-level ambiguity.
- This checker-only update does not alter firmware inputs. XY-C1 #47461038648 remains IN_PROGRESS on source SHA `a68865e76f247ac65b8f1b8c1cbd307fa83bff4b`.
- Hardware/router L4 remains NOT VERIFIED.

## 2026-12-05 UTC — Update durability checker for secure-clear return wrapper

- Parent main SHA: `a68865e76f247ac65b8f1b8c1cbd307fa83bff4b`; production source SHA remains `a68865e76f247ac65b8f1b8c1cbd307fa83bff4b`.
- Ralink regression #47461038647 failed only in its final source-contract step: checker expected literal `return 0;` after SKU transaction commit, while the security fix routes every generator return through `ralink_config_sensitive_clear_return()`. Both GNU89 ASan/UBSan unit binaries compiled and ran successfully. AI handoff docs #47461038554 PASS.
- Changed the commit-failure region boundary to the top-level secure-clear success return and assert the failure branch calls the secure-clear wrapper with original `-1`. No firmware source changed in this follow-up.
- XY-C1 #47461038648 remains IN_PROGRESS on exact source SHA `a68865e76f247ac65b8f1b8c1cbd307fa83bff4b`; Build/TRX/artifact are not yet completed. Prior source `98f5661b388ac21868d6a7fd497fb0f93dcf9ffe` has proven L3 PASS and uploaded artifact #15906203793.
- Hardware/router L4 remains NOT VERIFIED.

## 2026-12-05 UTC — Securely erase Ralink auth snapshot on every generator exit

- Parent main SHA: `4eeddcc6248d1ba304860998eb48cff75bca5f33`.
- The Ralink auth snapshot contains WPA/WEP credentials, Radius shared secret and AP-client PSK. Review found the stack-local snapshot was not securely erased after config publication or on early/error returns.
- Added `ralink_config_sensitive_clear_return()`, which uses volatile byte stores to clear the full snapshot and then returns the original status unchanged. Routed all 13 `gen_ralink_config()` return sites through it, including unsupported-band returns, input/symlink/publication failures and success. Existing errno, rollback and atomic publication sequences remain in their original order.
- Added source-contract regression requiring the volatile-store implementation and proving every generator return passes the entire snapshot through the wipe helper with only the original `-1`, `0` or `1` return values.
- Parent source `98f5661b388ac21868d6a7fd497fb0f93dcf9ffe` has exact XY-C1 L3 PASS (Build/TRX/artifact). Previous source `4eeddcc6248d1ba304860998eb48cff75bca5f33` had Ralink #47460659674 PASS and AI docs #47460659070 PASS; its XY-C1 run #47460659090 was still building. This new production source requires fresh exact-head checks. Hardware/router L4 remains NOT VERIFIED.

## 2026-12-05 UTC — Correct WEP key-type rollback diagnostic

- Parent main SHA: `c49d6d1514985f1341442243b669b3adf2e7fc09`.
- XY-C1 run #47459074551 completed SUCCESS on production source `98f5661b388ac21868d6a7fd497fb0f93dcf9ffe`: Build, TRX verification and artifact upload all passed. Artifact #15906203793 is `XY-C1-firmware-98f5661b388ac21868d6a7fd497fb0f93dcf9ffe` (12,936,627 bytes). Hardware/router L4 is still NOT VERIFIED.
- Ralink regression #47460221642 and AI handoff docs #47460223417 both PASS on exact parent SHA `c49d6d1514985f1341442243b669b3adf2e7fc09`.
- Source review found a misleading rollback warning after `nvram_wlan_set_int_status(..., "key_type", ...)` failure: it said “WEP key read failure” despite the failing operation being a write/update. Corrected the diagnostic to “WEP key type update failure”. Primary error capture, atomic file discard, SKU symlink rollback, and errno restoration are unchanged.
- Extended the source-contract test to pin the corrected diagnostic and reject the stale read-failure wording. This changes firmware source, so this new SHA needs fresh exact-head Ralink/AI and XY-C1 validation. Hardware MIPS/router behavior remains unverified.

## 2026-12-05 UTC — Broaden Ralink generator NVRAM-read prohibition

- Parent main SHA: `100142d35f227b4628a959ff9e9117252046e6a6`; firmware source remains `98f5661b388ac21868d6a7fd497fb0f93dcf9ffe`.
- Expanded the Ralink source-contract regex from just `nvram_wlan_get*` to all direct `nvram_*get*` families (including safe/checked/getall forms) plus `nvram_match/invmatch`. This prevents a future change from bypassing the coherent snapshot via a different getter name.
- This commit changes only checker, handoff and dev log; it does not invalidate the running XY-C1 build. Prior exact-head Ralink/AI checks: #47459777402 PASS and #47459777244 PASS on `bca07eb`; current docs check #47459955933 PASS on `100142d`.
- XY-C1 #47459074551 remains IN_PROGRESS on exact firmware SHA `98f5661b388ac21868d6a7fd497fb0f93dcf9ffe`, Build in progress with TRX/artifact pending. Hardware L4 NOT VERIFIED.

## 2026-12-05 UTC — Record global Ralink getter regression PASS

- Main parent: `bca07eb207a76d9578c099792f0e866855dd3eb4`; production firmware source stays at `98f5661b388ac21868d6a7fd497fb0f93dcf9ffe`.
- Ralink regression #47459777402 PASS on exact checker SHA `bca07eb207a76d9578c099792f0e866855dd3eb4`; both Ralink publication and MII policy regression binaries compiled and ran successfully under GNU89, `-Wall -Wextra -Werror`, ASan and UBSan, and the generic no-direct-WLAN-getter source contract passed.
- AI handoff documentation contract #47459777244 PASS on the same exact SHA.
- XY-C1 #47459074551 continues IN_PROGRESS on the exact firmware source SHA `98f5661b388ac21868d6a7fd497fb0f93dcf9ffe`; Build XY-C1 in progress, TRX verification and artifact upload pending at last inspection.
- No physical router test is claimed; hardware L4 remains NOT VERIFIED.

## 2026-12-05 UTC — Enforce zero direct WLAN getters in Ralink generator

- Parent main SHA: `ed0886a795e5d8ef6eb53fe459c4189d538541ed`; firmware source SHA remains `98f5661b388ac21868d6a7fd497fb0f93dcf9ffe`.
- The full generator scan already found zero direct `nvram_wlan_get()` / `nvram_wlan_get_int()` callsites. Existing checker coverage pinned migrated selectors individually but did not globally forbid future direct getter additions.
- Added a generic regex assertion over the extracted `gen_ralink_config()` function body. Any later direct WLAN getter invocation now fails the Ralink source-contract check.
- This is checker/handoff/log only and does not change firmware inputs or the in-progress XY-C1 source SHA. Prior checker SHA `7898d592a663ce9915cb9dfbf1e4648f45f79da1` had Ralink and AI PASS; this checker commit needs exact-head validation. XY-C1 #47459074551 still runs on production SHA `98f5661b388ac21868d6a7fd497fb0f93dcf9ffe`, Build in progress with TRX/artifact pending at last inspection.
- Hardware MIPS/router L4 remains NOT VERIFIED.

## 2026-12-05 UTC — Record exact-head Ralink/AI validation and XY-C1 state

- Latest main before this docs refresh: `7898d592a663ce9915cb9dfbf1e4648f45f79da1`; production firmware source is `98f5661b388ac21868d6a7fd497fb0f93dcf9ffe`.
- Ralink wireless configuration durability regression #47459169455 PASS on main SHA `7898d592a663ce9915cb9dfbf1e4648f45f79da1`; compile/run for config publication and MII-mode policy both succeeded. AI handoff docs #47459169503 PASS on the same SHA.
- NVRAM transaction boundary audit #47459074563 PASS on source SHA `98f5661b388ac21868d6a7fd497fb0f93dcf9ffe`.
- XY-C1 #47459074551 remains IN_PROGRESS on the unchanged firmware-source SHA `98f5661b388ac21868d6a7fd497fb0f93dcf9ffe`, at Build XY-C1 with TRX and artifact steps pending.
- The latest full-generator scan found zero direct `nvram_wlan_get*` calls. Reviewed shared-userland transaction semantics: the exclusive lock spans reads, cache values are copied before another read, and transaction end securely clears the cache.
- No hardware/router validation is claimed.

## 2026-12-05 UTC — Strengthen HT_EXTCHA channel-policy source contract

- Parent main SHA: `98f5661b388ac21868d6a7fd497fb0f93dcf9ffe`; no production source files changed in this follow-up.
- Review found the HT_EXTCHA checker had an ineffective negative assertion for a malformed compact string. Replaced it with positive assertions for the channel-8..13 regulatory max clamp, channel-14 bandwidth disable, separate 5 GHz channel whitelist cases and default invalid-channel guard.
- Re-scanned the full production `gen_ralink_config()` at source SHA `98f5661b388ac21868d6a7fd497fb0f93dcf9ffe`: zero direct `nvram_wlan_get()` or `nvram_wlan_get_int()` callsites remain. Structured conversion calls for fixed TX mode and multicast rate are preserved.
- Ralink/AI Actions for the source commit were in progress at the last check; this checker-only commit requires fresh exact-head Ralink/AI runs. It does not affect XY-C1 firmware source inputs; production-source XY-C1 verification remains bound to `98f5661b388ac21868d6a7fd497fb0f93dcf9ffe`.
- Hardware MIPS/router L4 remains NOT VERIFIED.

## 2026-12-05 UTC — Snapshot 2.4 GHz HT extension-channel selector

- Parent main SHA: `ea875d8cb65f27fbc6e0799fe78ba85bfafb0567`.
- The HT_EXTCHA generator branch only reads the 2.4 GHz `HT_EXTCHA` selector through index-0 getter; 5 GHz derives extension direction from its separate channel whitelist. The 2.4 GHz output truth-normalizes the raw selector, forces extension for channels 1–4, clamps against the per-channel/regulatory maximum for channels 8–13, and disables HT bandwidth on channel 14.
- Added a checked transaction read of `rt_HT_EXTCHA`, default 0, only for `!is_aband`. Replaced only the late getter with the snapshot value; all existing generator-side channel policy branches remain unchanged.
- Extended the source checker to pin the 2.4 GHz read gate and the retained channel/regulatory boundary checks; direct getter is forbidden in the output block.
- Previous mrate commit `ea875d8cb65f27fbc6e0799fe78ba85bfafb0567` had Actions queued at last check. Current source requires exact-head Ralink/AI/XY validation. Hardware MIPS/router L4 remains NOT VERIFIED.

## 2026-12-05 UTC — Snapshot multicast rate selector transactionally

- Parent main SHA: `c3410af4281be3f067137892877cfca73d420eb3`.
- The generator read selected-band `mrate` late, then passed the raw integer plus `is_aband` and an output pointer to `calc_mcast_tx_mode()`, which derives the serialized multicast PHY mode and MCS.
- Added selected-band checked transaction read of `wl_mrate/rt_mrate` with default 0. The converter invocation is otherwise unchanged and still sets both outputs, preserving existing mapping.
- Extended the source contract for the key/default, converter arguments and removal of the direct getter. No conversion policy changed.
- Prior exact source `b3efc060026917bcc13dffadc65f674da93a31af` Ralink/AI PASS; its XY-C1 run was still starting. The immediately preceding MCS source SHA `c3410af4281be3f067137892877cfca73d420eb3` has its own Ralink/AI/XY Actions queued; current commit requires fresh exact-head checks. Hardware MIPS/router L4 remains NOT VERIFIED.

## 2026-12-05 UTC — Snapshot primary and guest MCS mode selectors

- Parent main SHA: `b3efc060026917bcc13dffadc65f674da93a31af`.
- The generator read selected-band `mcs_mode` and `guest_mcs_mode` directly, then independently passed each raw integer to `calc_fixed_tx_mode()` with the same band and PHY-mode arguments. The helper's two return/output values drive FixedTxMode and HT_MCS for the primary and guest SSIDs.
- Added checked transaction reads of `wl_mcs_mode/rt_mcs_mode` and `wl_guest_mcs_mode/rt_guest_mcs_mode`, each preserving missing/empty default 0. The generator still invokes `calc_fixed_tx_mode()` unchanged with the captured values and original parameters, preserving output mapping.
- Extended the source contract for selected-band keys/defaults, unchanged converter calls, and removal of both late direct getters.
- Previous exact source `b3efc060026917bcc13dffadc65f674da93a31af` Ralink and AI docs PASS; its XY-C1 run #47458796145 was still setting up Build at the last check. Current commit needs its own exact-head validation. Hardware MIPS/router L4 remains NOT VERIFIED.

## 2026-12-05 UTC — Snapshot 5 GHz TX beamforming pair transactionally

- Parent main SHA: `9c97cfb5725190db0d3486213955f95f0127976f`.
- The generator read `wl_txbf` and `wl_txbf_en` separately inside `if (is_aband)`, enabling ITxBfEn/ETxBfEnCond/ITxBfEnCond only when `txbf > 0 && txbf_en == 1`.
- Added both checked integer reads to the auth snapshot transaction, defaulting each missing/empty selector to 0 and retaining the original 5 GHz runtime guard. Added a pure policy resolver to preserve the strict positive and exact-equals-one predicate; all three serialized fields use the same resolved result.
- Added a GNU89 regression truth table for zero/negative/positive txbf and zero/negative/other-positive/exact-one txbf_en. Extended the production checker for key selection, defaults, runtime gates, helper use, three outputs and removal of both direct getters. Existing Ralink Actions compile this unit with `-Wall -Wextra -Werror -fsanitize=address,undefined`.
- Previous production SHA `9c97cfb5725190db0d3486213955f95f0127976f` had its Ralink/AI/XY workflows still starting; exact-head validation for this new source SHA is required. Hardware MIPS/router L4 remains NOT VERIFIED.

## 2026-12-05 UTC — Snapshot 2.4 GHz turbo-QAM selector transactionally

- Parent main SHA: `a06cab33a76600353cf4c5cdd19acb19ce15efd7`.
- The 2.4 GHz 7615/7915 generator block previously serialized the raw result of `nvram_wlan_get_int(0, "turbo_qam")` directly as `G_BAND_256QAM`; it did not normalize the value to a boolean.
- Added checked `rt_turbo_qam` capture with default 0 to the Ralink snapshot, compiled only under the existing `USE_WID_2G == 7615 || 7915` guard and read only when `!is_aband`. The generated output now uses the snapshot field and preserves the raw integer value.
- Extended the source contract to pin the key, fallback, compile/runtime gates, direct raw serialization and removal of the direct getter. The helper uses the existing checked integer parser inside the same NVRAM transaction.
- Exact-head Ralink, AI handoff and XY-C1 Actions are pending at commit creation; previous source SHA `a06cab33a76600353cf4c5cdd19acb19ce15efd7` had Ralink and AI PASS, XY-C1 still building. Hardware MIPS/router L4 remains NOT VERIFIED.

## 2026-12-05 UTC — Snapshot WME no-ack text selector transactionally

- Parent main SHA: `c3a35bbeb7b9555532ba21bc4647807b2ea186db`.
- The generator read `wme_no_ack` after taking the WME integer snapshot, then enabled AckPolicy only when the raw text matched lowercase `"on"`; missing/empty or any other spelling disabled it. Existing WME and PHY-mode gates applied afterward.
- Added bounded checked text capture of the selected-band `wl_wme_no_ack/rt_wme_no_ack` value in the same NVRAM transaction. The generator still uses the exact case-sensitive `strcmp(..., "on")` conversion, then retains the original WME and band-specific PHY-mode restrictions.
- Extended the source contract for the selected-band key, snapshot consumption, exact legacy string comparison and direct getter removal. The shared text snapshot helper preserves empty-on-missing and reports backend/length errors.
- Exact-head Ralink, AI handoff and XY-C1 Actions are pending at commit creation. Physical MIPS/router validation remains NOT VERIFIED.

## 2026-12-05 UTC — Snapshot Ralink internal IGMP snooping selector

- Parent main SHA: `672b768860fa0180dd38815ce763e9bf1275f534`.
- The generator previously initialized `IgmpSnEnable` to 0, then under `USE_IGMP_SNOOP || USE_RT3352_MII` performed an unchecked selected-band integer read and normalized every non-zero value to 1. When neither compile option was present, serialization remained 0.
- Added the selected-band `wl_IgmpSnEnable/rt_IgmpSnEnable` transaction read with default 0 and the established non-zero resolver under the identical compile-time gate. The output now consumes the checked snapshot; if the feature gate is absent, the zeroed snapshot preserves the old default.
- Extended the source contract to pin the exact band-key selection, default, resolver, compile guard, snapshot output and removal of the direct getter. Existing GNU89 nonzero policy tests cover the legacy normalization behavior.
- Exact-head Ralink, AI handoff and XY-C1 Actions are pending at commit creation. Hardware MIPS/router validation remains NOT VERIFIED.

## 2026-12-05 UTC — Snapshot 5 GHz MU-MIMO selector transactionally

- Parent main SHA: `54d8f7124d8f57e8ad53893a59c3149115a4a3ac`.
- The supported 5 GHz 7615/7915 generator branch read `mumimo` late through `nvram_wlan_get_int(1, "mumimo")`. The old truth test mapped any non-zero value to MUTxRxEnable=1 and MuMimoDlEnable=1, while MuMimoUlEnable remained 0; zero/missing mapped all three to 0.
- Added selected 5 GHz `wl_mumimo` to the same checked NVRAM transaction, missing/empty default 0 and existing non-zero-to-1 normalization. The same compile-time 7615/7915 condition and `is_aband` runtime gate apply to the read and resolver. Output now uses the normalized snapshot for both enabled fields and keeps MuMimoUlEnable fixed at 0.
- Extended the production source contract for the exact key, default, resolver, both runtime gates, two output uses, and removal of the legacy direct getter. Existing GNU89 unit coverage tests the shared non-zero resolver.
- Exact-head Ralink, handoff-doc and XY-C1 Actions are pending at commit creation. A fresh XY-C1 run on this production source SHA is required; physical MIPS/router validation remains NOT VERIFIED.

## 2026-12-05 UTC — Pin Ralink 5 GHz runtime gate in the source contract

- Follow-up review found the first band-steering source assertion required the 7615/7915 compile guard but did not independently require the `is_aband` runtime gate around both the checked read and normalization. The production code already had both gates; this was a regression-contract coverage gap, not a production behavior change.
- The checker now extracts the guarded snapshot block and asserts the checked `wl_band_steering` read and non-zero resolver each remain under `if (status == 0 && is_aband)`. It also pins the output inside the 5 GHz band-steering block and rejects a direct integer getter there.
- This validation-only slice does not modify firmware inputs; XY-C1 build for production SHA `2d18b1826cf56f6ee1845b8c3b1127a38917f88a` continues independently. The new checker and handoff-log Actions must run against this commit's exact SHA. Hardware/router L4 remains NOT VERIFIED.

## 2026-12-05 08:51 CST (UTC+8) — Snapshot 5 GHz band-steering flag transactionally

- Parent main SHA: `d26fe1fa0d7a34ce6b4ba7c3460c8f1bf332353d`.
- The 5 GHz 7615/7915 generator branch read `band_steering` through a direct integer getter and normalized every non-zero value to an emitted 1. That late read could not report a backend failure and could observe a different NVRAM generation than the rest of the generated configuration.
- Added a 5 GHz-only checked transaction read of `wl_band_steering`, default 0, and reused the established non-zero normalization policy. Both the supported-chip compile guard and `is_aband` runtime guard are preserved; 2.4 GHz paths do not gain a new read. The driver output now uses the snapshot field.
- Extended the production source contract to pin the exact key, default, resolver, compile gate, snapshot output and removal of the direct getter. Existing GNU89 policy coverage exercises the shared non-zero resolver.
- No local toolchain/test run was available; exact-head Ralink regression and AI handoff Actions are the required host validation. They are pending at commit creation. Physical MIPS/router validation remains NOT VERIFIED.
- Resulting main commit: THIS COMMIT.

## 2026-12-05 UTC — Snapshot Ralink greenap while preserving its generator local

- Migrated the simple scalar `greenap` / output `GreenAP` from a direct integer getter. Its legacy behavior is precisely nonzero-to-1, zero/missing-to-0.
- Added a selected-band `wl_greenap/rt_greenap` transaction read with default 0 and normalized it through the shared nonzero policy. Assigned the normalized field back to the original generator local before writing the output, preserving any subsequent uses of that local.
- Added source-contract assertions for the exact read, default, resolver, snapshot output and legacy getter removal. Existing GNU89 unit coverage validates the shared normalization policy.
- Updated handoff and dev log atomically with source, checker and session checkpoint. Physical MIPS/router validation remains NOT VERIFIED.

## 2026-12-05 UTC — Snapshot Ralink HT/VHT LDPC from one checked selector

- The legacy generator read `ldpc` once, mapping raw 1 or 3 to HT_LDPC=1 and raw 2 or 3 to VHT_LDPC=1; all other values disable the respective feature.
- Added selected-band `wl_ldpc/rt_ldpc` to the checked NVRAM transaction with missing/empty default 0. A pure resolver derives both normalized outputs from the same raw value. The old lossy getter and `i_ldpc` local are removed.
- Added GNU89 tests for the full 0/1/2/3 truth table, negative/unknown values, INT_MIN/MAX and invalid output pointers. The source checker requires the selected-band key, one checked read, both resolver outputs, both serialized fields and no direct getter.
- Updated the handoff with exact parent `cc5c2e0...` CI states and the remaining scalar-audit task, while preserving the cross-session mandate and historical section.
- Source, policy helper, tests, checker, handoff and development log are committed as one complete Git tree. Physical MIPS/router validation remains NOT VERIFIED.

## 2026-12-05 UTC — Snapshot Ralink HT/VHT STBC from one checked selector

- The legacy generator read `stbc` once but used the raw value to derive two outputs with separate bit tests: HT_STBC is enabled for raw 1 or 3; VHT_STBC is enabled for raw 2 or 3. All other values disable both.
- Added selected-band `wl_stbc/rt_stbc` to the checked transaction with missing/empty default 0. A pure resolver now derives both normalized snapshot fields from the same raw read. The old lossy getter and `i_stbc` local are removed; both output groups use snapshot fields.
- Added GNU89 policy tests for the full 0/1/2/3 truth table, invalid values, INT_MIN/MAX and NULL output pointers. The source checker requires exact transaction key, resolver, both output uses and no direct getter.
- Refreshed the handoff checkpoint from parent `ef84d60...`, recording exact-head Ralink and docs PASS and the pending NVRAM/firmware runs. The cross-session mandate and historical section remain intact.
- Source, helper, tests, checker, handoff and dev log are written in one full Git tree and atomic commit. Physical MIPS/router validation remains NOT VERIFIED.

## 2026-12-05 UTC — Snapshot Ralink HT_BAWinSize transactionally

- The generator previously read `HT_BAWinSize` with a lossy getter and substituted 256 when the integer was below 1 or above 256. Empty/missing legacy integer conversion yields 0, so the checked snapshot uses missing default 0 and the policy resolver then maps it to 256; valid values 1 through 256 are unchanged.
- Added selected-band `wl_HT_BAWinSize/rt_HT_BAWinSize` to the checked NVRAM transaction. Malformed values, backend errors and transaction-close errors now prevent driver config publication; numeric out-of-range fallback remains 256.
- Added GNU89 unit coverage for inclusive endpoints, an interior value, 0/missing, values below/above the range, INT_MIN/MAX and a NULL output pointer. Source-contract assertions require the exact transaction read/resolver/snapshot output and forbid the direct getter.
- Updated the handoff checkpoint with parent `f67478e...` and its exact-head in-progress CI state. The cross-session mandate and historical notes are preserved.
- Source, policy, tests, checker, handoff and dev log are committed atomically. Physical MIPS/router validation remains NOT VERIFIED.

## 2026-12-05 UTC — Snapshot Ralink HT_AutoBA once per selected band

- The generator previously read `HT_AutoBA` via a lossy integer getter, converted every non-zero value to 1, and wrote the same value to both sides of `HT_AutoBA=%d;%d`.
- Added selected-band `wl_HT_AutoBA/rt_HT_AutoBA` to the checked transaction with missing/empty default 0. The existing truthiness resolver retains the legacy conversion; both output positions now use the same snapshot field. Backend, parse and transaction-close errors abort publication.
- Extended the source-contract checker to require exact selected-band key, resolver, both snapshot-backed output uses and removal of the direct getter. The shared resolver already has GNU89 unit coverage for zero, positive/negative values, INT_MIN/MAX and invalid pointers.
- HT_EXTCHA remains deferred because 2.4 GHz output depends on channel and regulatory maximum while 5 GHz uses a channel whitelist. Handoff records the reasoning and next HT_BAWinSize range task.
- Source, checker, handoff and dev log are committed atomically. Physical router validation remains NOT VERIFIED.

## 2026-12-05 UTC — Snapshot Ralink HT_MpduDensity with checked range validation

- The generator previously read `HT_MpduDensity` through a lossy integer getter and substituted 5 only for values below 0 or above 7. Zero is valid; the legacy integer-getter path converts a missing/empty NVRAM string to 0, so the checked snapshot uses missing default 0 rather than incorrectly imposing default 5.
- Added selected-band `wl_HT_MpduDensity/rt_HT_MpduDensity` to the same checked transaction, default 0, with a pure resolver retaining [0,7] and fallback 5 for numeric out-of-range values. Malformed text, backend read failures and transaction-close failures now abort before driver config publication.
- Added GNU89 tests for zero and upper endpoint, an in-range middle value, both out-of-range edges, INT_MIN/MAX and invalid output pointer. Source-contract checks require exact selected-band key/default, resolver and snapshot-backed output, and prohibit the direct getter.
- Corrected the previous handoff's tentative "missing default 5" note; code semantics show missing/empty resolves to 0, which is valid. The handoff preserves the cross-session mandate and full historical section.
- Source, reusable policy, tests, checker, handoff and dev log are one atomic tree/commit. Physical MIPS/router validation remains NOT VERIFIED.

## 2026-12-05 UTC — Snapshot Ralink HT_OpMode with its Greenfield PHY-mode gate

- The legacy generator read `HT_OpMode` independently, mapped any non-zero value to 1, then forced it to 0 unless 2.4 GHz used `PHY_11N` or 5 GHz used `PHY_11N_5G/PHY_11VHT_N_MIXED`. It reused the resolved value later to select WDS PHY mode.
- Added selected-band `wl_HT_OpMode/rt_HT_OpMode` to the checked transaction. PHY eligibility comes from the same validated `gmode` snapshot; a pure policy resolver preserves non-zero semantics while enforcing the existing band-specific gate.
- The paired `HT_OpMode=%d;%d` and both WDS Greenfield branches now consume `auth_snapshot.ht_opmode`; removed the direct getter and stale `i_gfe` local.
- Added GNU89 tests for supported/unsupported PHY gating, zero/non-zero values, INT_MIN/MAX and invalid arguments. Source-contract assertions verify exact band predicates, checked key, resolver, all four snapshot uses and getter removal.
- Updated handoff with exact parent CI states and next HT_MpduDensity task. Source, policy, tests, checker, handoff and log are committed atomically.
- Physical router validation remains NOT VERIFIED.

## 2026-12-05 UTC — Snapshot HT_RDG once for both Ralink driver flags

- The generator previously read `HT_RDG` through a lossy getter, normalized every non-zero integer to 1, and serialized the result twice as both `HT_HTC` and `HT_RDG`. A backend read failure could silently become zero.
- Added selected-band `wl_HT_RDG/rt_HT_RDG` to the checked NVRAM snapshot with missing/empty default 0. Reused the established non-zero resolver; both driver outputs now consume the same `auth_snapshot.ht_rdg` value. Backend, malformed-value and transaction-close failures abort publication.
- Extended the source-contract checker to require the exact selected-band read, shared resolver, both snapshot-backed output uses and absence of the direct getter. Existing GNU89 unit coverage already exercises the shared truthiness policy for zero, signed non-zero values, INT_MIN/MAX and invalid output pointers.
- Updated the handoff baseline to parent `34a2c60...`, recorded the APSD unification and exact-head pending CI states, and documented the next HT_OpMode band-gating task.
- Source, checker, handoff and dev log are committed in one complete tree. Physical router validation remains NOT VERIFIED.

## 2026-12-05 UTC — Unify Ralink APSD output on one checked WME-gated snapshot

- `gen_ralink_config()` read `APSDCapable` twice: once for `APSDCapable/UAPSDCapable` and again for `ApCliAPSDCapable`. Each getter result was converted with non-zero truthiness and then forced off when WME was disabled. Independent reads could mix generations and silently disguise NVRAM backend failure as a disabled capability.
- Added the selected-band `wl_APSDCapable/rt_APSDCapable` read to the existing checked transaction, defaulting missing/empty values to 0. A pure resolver preserves integer truthiness and applies the already validated WME gate. All three serialized capabilities now use the exact same resolved snapshot field; both lossy getters are removed.
- Added GNU89 unit coverage for zero/non-zero values with WME on/off, signed extremes, invalid WME selectors and invalid output pointers. Extended the source checker to enforce one transactional read, snapshot-only serialization and no legacy getter.
- Updated the handoff checkpoint to parent `de1d8025...`, including exact-head CI successes and outstanding NVRAM/process/firmware checks. Historical notes and the cross-session mandate remain intact.
- Source, policy, test, checker, handoff and log are committed as one atomic tree. Physical MIPS/router validation remains NOT VERIFIED.

## 2026-12-05 UTC — Snapshot conditional Ralink BGProtection selector

- The generator used a lossy WLAN getter for `gmode_protection`. It only consumes that selector on 2.4 GHz when the resolved PHY mode is `PHY_11BG_MIXED` or `PHY_11BGN_MIXED`; elsewhere BGProtection is always off (2).
- The auth snapshot now defaults BGProtection to 2 and, only for those two selected 2.4 GHz modes, reads `rt_gmode_protection` through the open NVRAM transaction. "auto" maps to 0, "on" maps to 1, and empty/unknown strings map to 2, matching the legacy branch. Backend or overlong text errors abort before publication.
- Added a pure mapping helper, GNU89 unit cases for all recognized/default paths and null arguments, plus source-contract checks for the exact conditional read and removal of the direct getter.
- The source, policy, tests, checker, current handoff and dev log are written in a complete tree and atomically committed in THIS COMMIT. Exact-head CI must be checked before asserting PASS.
- Hardware/router L4 remains NOT VERIFIED.

## 2026-12-05 UTC — Snapshot Ralink TxBurst and PktAggregate transactionally

- `gen_ralink_config()` previously read `TxBurst` and `PktAggregate` with separate lossy NVRAM getters and converted every non-zero integer to 1. A read failure could therefore silently disable a feature and a concurrent update could mix generations with the already checked wireless selectors.
- Added selected-band `wl_TxBurst/rt_TxBurst` and `wl_PktAggregate/rt_PktAggregate` reads through the existing checked transaction. Missing/empty retains the legacy zero default; all successfully parsed non-zero integers continue to serialize as 1, preserving compatibility. Read, parse and transaction-close failures abort before publication.
- Added a pure truthiness normalizer and GNU89 tests for zero, positive/negative values, INT_MIN/INT_MAX and invalid output pointers. The production source checker requires both transactional reads and snapshot use and forbids the direct legacy getters.
- Updated the session handoff current main baseline and next task while preserving the mandate at the top and all historical notes. The source, test, checker, handoff and log are one atomic tree/commit.
- Exact-head CI must be polled before any PASS claim; physical MIPS/router behavior remains NOT VERIFIED.

## 2026-12-05 UTC — Snapshot Ralink TxPreamble transactionally

- `gen_ralink_config()` previously read `preamble` through the lossy WLAN getter and locally normalized values outside [0,1] to long preamble. A backend NVRAM failure therefore looked like a valid default and the value was outside the transaction generation used by the rest of the driver config.
- Added selected-band `wl_preamble/rt_preamble` to the checked auth/config transaction, with missing/empty default 0 and legacy numeric range fallback to 0. The output now consumes only `auth_snapshot.tx_preamble`; read, parse and transaction-end failures abort publication as for the other snapshot selectors.
- Added pure GNU89 policy tests for both valid values, low/high out-of-range values, INT_MIN/INT_MAX, and invalid output pointer; extended source-contract assertions to require the transaction read/resolver and forbid the old getter.
- Restored the required cross-session execution-mandate heading at the top of `SESSION_HANDOFF.md`, which was missing after an earlier rewrite. Handoff records the concurrent main advance to `8c28023...` and its exact-head CI status; the stale expected-SHA update was rejected without force.
- This source/policy/test/checker/handoff/log slice is committed atomically in THIS COMMIT. Exact-head Actions results must be checked after push.
- Physical MIPS/router validation remains NOT VERIFIED.

## 2026-12-05 UTC — Snapshot Ralink PHY chain counts transactionally

- `gen_ralink_config()` previously read `stream_tx` and `stream_rx` with independent lossy getters before opening the auth/config snapshot transaction. Backend failures could silently become the minimum one-stream fallback, and concurrent UI updates could produce a driver file whose antenna counts came from a different NVRAM generation than its channel/security selectors.
- Added both values to the existing checked transaction snapshot. Missing values retain the legacy effective default of one; malformed integers and NVRAM/transaction-close errors now stop publication. A small pure resolver preserves low/high normalization against the board's antenna count and the existing zero-chain unsupported-band behavior.
- Added GNU89 policy coverage for in-range, low, high, zero-capacity, and invalid resolver inputs, plus source-contract assertions proving both band-specific values are transaction-read and the generator no longer uses the direct getters.
- Production/policy/test/checker/handoff change: THIS COMMIT. Ralink wireless configuration durability and AI handoff documentation Actions are triggered on this exact SHA; their results must be checked live before being claimed.
- Physical MIPS/router validation remains NOT VERIFIED.

## 2026-12-04 UTC — Ralink WEP and auth-selector fail-closed publication

- WEP key type in `gen_ralink_config()` previously made three lossy `nvram_safe_get()` reads and ignored the `key_type` NVRAM write result. Replaced this with one `nvram_get_checked()`, a pure length resolver, and `nvram_wlan_set_int_status()`. Backend read/write errors discard the staged config and roll back any active SKU symlink transaction while preserving the primary error. Missing/unsupported lengths keep the legacy behavior.
- Auth/encryption selection previously consumed lossy getters for `auth_mode`, `wpa_mode`, guest equivalents, `wep_x`, and both cipher selectors. A backend read error could look like an empty auth mode and leave the generator's default `OPEN/NONE` mode in the replacement file. Added a checked, bounded NVRAM transaction snapshot for all seven selectors and abort before opening/publishing the replacement config on read, parse, size or close failure. Missing optional keys retain historical empty/zero defaults.
- Main commits: WEP source/policy/tests `8ec998d4c11728e72171652a8924c948bd2808f8`; WEP checker order correction `cb0cc5603cfe5a0036a6960d390f96f0349afe1c`; auth snapshot source/policy tests `e1c6370f08e45a01c64d26e6a5f4fa8d22504d3a`; checker-scope corrections `1b5e454f6087bbeb81db963aa7ca0f0221bcebc0` and `4a458dcee4cc10298b4ee2336786b74ac286e29a`.
- Ralink regression #47444207060 is SUCCESS on exact current main `4a458dcee4cc10298b4ee2336786b74ac286e29a`; both GNU89 ASan/UBSan test binaries and the production source-contract checker passed.
- Wireless #47443895161, NVRAM #47443895064, Process lifecycle #47443895135, Process inventory #47443895077, HTTPD #47443895141, AP/router #47443895123 and EEPROM/MTD #47443895181 all SUCCESS on product-source SHA `e1c637...`.
- XY-C1 #47443895114 is still validating the exact `e1c637...` product tree: detector/prerequisites #40–42 PASS, Build #43 IN_PROGRESS at last poll, TRX #44 and artifact #45 PENDING.
- Hardware/router L4 NOT VERIFIED.

## 2026-12-04 UTC — Snapshot AP-client reconnect selectors atomically

- `reconnect_apcli()` previously read `wl_mode_x` / `rt_mode_x` and AutoConnect through independent NVRAM getters. A concurrent UI/config update could mix two configuration generations and choose reconnect behavior from an inconsistent mode/AutoConnect pair.
- Added `wireless_apcli_reconnect_snapshot_status()` to read both selectors under one checked NVRAM transaction; AutoConnect remains a conditional read only for APCLI modes. The RT3352 MII 2.4 GHz path retains its legacy no-AutoConnect-read behavior. Transaction-close failure invalidates success and all outputs are cleared on failure.
- Added pure GNU89 policy regression coverage for read-error propagation, output clearing, non-APCLI short-circuit, APCLI AutoConnect enabled/disabled, RT3352 MII skip and invalid arguments. Updated Wireless workflow source contract to verify transaction ordering and prohibit split getters in `reconnect_apcli()`.
- Production/test commit: `3ea2ea9570d0c223a1e518492e6d63af189b464b`; immediate follow-up `c3a4dc32273c43ebb8b426bb897fa20dd1f6e32f` restores the existing startup text-copy helper and corrects stale reconnect checker expectations. Both commits are on main.
- Exact current-head checks on `c3a4dc32273c43ebb8b426bb897fa20dd1f6e32f`: Wireless #47441803213 PASS; NVRAM audit #47441802790 PASS; Process inventory #47441802761 PASS; Process lifecycle #47441802854 PASS; HTTPD #47441802905 PASS; AP/router #47441802779 PASS; restart marker #47441802752 PASS; watchdog #47441802845 PASS; iNIC #47441802907 PASS; USB identity #47441802833 PASS; AI docs #47441802794 PASS; workflow-size guard #47441802774 PASS.
- Exact-head XY-C1 #47441802778 has passed firmware-input detection and is still IN_PROGRESS at Build #43; TRX #44 and artifact upload #45 are pending. Earlier XY-C1 #47439871012 passed Build/TRX/artifact on the older APCLI startup SHA `e3d553bded9d94726a30b205fde7a7b67d3761a6`, not this reconnect change.
- Hardware/router L4 NOT VERIFIED.

## 2026-12-04 UTC — Validate checked WAN interface before multicast sysctl writes

- The IGMP/MLD sysctl path previously obtained its interface through `get_man_ifname()`, which is backed by `nvram_safe_get()` and hides backend errors as an empty interface name. It could proceed with an invalid `/proc/sys/net/.../conf//` target instead of reporting the NVRAM read failure.
- `set_igmp_mld_version()` now reads WAN unit 0 `ifname` through `get_wan_unit_value_copy_status()`, validates/copies it with `wan_ifname_copy()`, and only then snapshots `force_igmp` / `force_mld` and performs the sysctl operations. Empty, path-like, or overlong names and backend errors stop before any write.
- Added C regressions for valid, empty, path-separator, overlong, null-destination and zero-sized interface names. The first test draft used an over-escaped NUL character constant; corrected before the final exact-head run.
- Source commit: `fbdb94a2a9c2175cd7e5227528fba4aaf681e4f9`; checker correction: `583a2b7ad6f25af6888542ea7a9f18ccf4a1d6f9`; interface test: `7df0c03f0c6758f8f90ca2ea8f2aba36086795f3`; NUL literal correction: `3452751e4980df743736c22f5533c09ba04f7352`.
- Exact WAN route / network sysctl #47437007724 PASS and Process inventory #47437007708 PASS on `3452751`. NVRAM transaction boundary #47436364559 and Firewall Startup #47436364728 PASS on product source `fbdb94a`. XY-C1 #47436364582 on `fbdb94a` remains in progress at Build #43; TRX #44 and artifact #45 are pending. Hardware L4 NOT VERIFIED.

## 2026-12-04 UTC — Close the P1 multicast, conntrack and AP-client WAN consistency slice

- `set_igmp_mld_version()` now owns the interface name and reads IGMP/MLD selectors coherently from one checked NVRAM transaction; the resolver preserves historic value domains while backend failures abort the sysctl update. `set_nf_conntrack()` uses checked NVRAM and bounds the legacy default by the board's low-memory conntrack ceiling.
- AP-client WISP detection now reads mode, radio, WISP enable and SSID for both supported bands under a single NVRAM transaction. Resolver tests cover conditional read failures, short-circuit gates and invalid results; a transaction-close failure invalidates even a previously selected AP-client.
- Exact validation: Wireless radio state #47435018655 PASS on checker descendant `982d81c`; WAN route #47437007724 PASS on `3452751`; WAN route #47434625892, USB modem #47434625980 and Firewall Startup #47434625933 PASS on their recorded ancestor/checker SHAs. The latest XY-C1 #47436364582 is still building the combined product-source tree `fbdb94a`; do not infer Build/TRX/artifact success from host tests.
- Production commits: IGMP/MLD snapshot `c2ec94b`, conntrack checked read `96a6f62`, AP-client WISP transaction `f84a480`. Physical wireless and router L4 remain unverified.

## 2026-12-05 — Repair FULLCONENAT source contract after firewall errno hardening

- Exact-SHA firewall regression #47427258994 passed the new `firewall_restore_transaction_apply()` errno-preservation behavior and tests on `5d9a228f172d769151965d73b24b096c8b14866c`.
- FULLCONENAT lifecycle #47427259002 then failed only at a static assertion that still required a direct `firewall_restore_transaction_abort()` call inside the apply function. The production function now deliberately calls `firewall_restore_transaction_abort_preserving_errno()` on its failure paths.
- Updated the FULLCONENAT contract to require the preserving helper and reject the obsolete direct call. The namespace regression and MIPS object build were skipped after the static assertion failure; rerun them on the resulting exact SHA.
- Corrected FULLCONENAT lifecycle run #47427664214 completed SUCCESS on checker/docs descendant `82d63b7aabd54011570bf82475b1e304f287846d`, including the preserving-abort contract, namespace regression and MT7621 MIPS32r2 object build. NVRAM audit #47427258821 also completed PASS. XY-C1 #47427259062 on product tree `5d9a228f172d769151965d73b24b096c8b14866c` has a passing firmware-input detector and is IN_PROGRESS at Build #43; TRX #44 and artifact upload #45 remain pending. Hardware L4 NOT VERIFIED.

## 2026-12-05 — Preserve primary errno across firewall restore rollback

- `firewall_restore_transaction_apply()` previously invoked rollback/snapshot cleanup directly on invalid input, snapshot callback failure/invalid output, duplicate snapshot paths, snapshot-capacity exhaustion and command/apply failure. Those secondary callbacks can overwrite the original errno, despite an existing preserving-abort helper.
- Apply-path aborts now route through `firewall_restore_transaction_abort_preserving_errno()`. Invalid input/output returns EINVAL, capacity exhaustion ENOSPC, duplicate snapshot path EEXIST, and callback failure without errno EIO; callback-provided primary errno survives rollback and unlink.
- Added fault-injection regressions for apply/snapshot errno precedence and malformed successful snapshot output. The firewall workflow static contract now requires the production helper call and the new tests. Exact-head firewall regression #47427258994 PASS on `5d9a228f172d769151965d73b24b096c8b14866c`; corrected FULLCONENAT lifecycle #47427664214 PASS on `82d63b7aabd54011570bf82475b1e304f287846d`, including the MT7621 MIPS32r2 object build. XY-C1 #47427259062 for the combined product tree `5d9a228` is IN_PROGRESS at Build #43; TRX/artifact pending.
- Parent main SHA: `854866db666c7aebc54667ce86212af80eb3fc37`; new commit: THIS COMMIT. Frozen backup unchanged; hardware L4 NOT VERIFIED.

## 2026-12-05 — Align VPN route snapshot validation contracts

- Parent VPN code switched remote-route setup to a single checked NVRAM transaction for `vpnc_dgw`, `vpnc_rnet`, `vpnc_rmsk`, `lan_ipaddr` and `lan_netmask`. Several legacy assertions still required independent per-key readers or assumed LAN fields were read after remote selector validation.
- Updated the VPN route lease, NVRAM-state and VPN lifecycle checkers to enforce ordered field collection, transaction begin/get/end adapters, and fail-closed snapshot handling. Updated the WAN route workflow inline contract as a separate small commit.
- VPN server lifecycle #47426864268 completed SUCCESS on exact SHA `06307860e8164fe87f5a465d4b45d1f4d2942ca1`; WAN route #47426961301 completed SUCCESS on `854866db666c7aebc54667ce86212af80eb3fc37`; NVRAM transaction boundary #47426230056 completed SUCCESS on source `5e7f63b29e3c63c5a568392baa6a48163ce39b0c`.
- XY-C1 #47426229998 completed SUCCESS on exact VPN source `5e7f63b29e3c63c5a568392baa6a48163ce39b0c`: input detection, Build #43, TRX #44 and artifact upload #45 all PASS. The later combined VPN/firewall source tree `5d9a228f172d769151965d73b24b096c8b14866c` is still building in XY-C1 #47427259062 (Build #43 in progress; TRX/artifact pending).

## 2026-12-05 — Scope Ralink SKU transaction activation to the 5 GHz band

- `gen_ralink_config_2g()` passes `is_aband=0` to the shared generator. The 5 GHz SKU block used an unbraced `if (is_aband)`, leaving `sku_transaction_active = 1` outside the condition. Every 2.4 GHz generation then reached `ralink_config_symlink_transaction_commit()` with the zeroed, inactive transaction, received EINVAL, and returned failure after publishing the .dat file.
- Added braces so the 5 GHz SKU selection and transaction activation execute together only for `is_aband`; the 2.4 GHz transaction remains activated only by its own successful SKU update.
- Extended `check_ralink_config_mode_policy.py` with balanced-brace parsing for both band branches, requiring the appropriate `symlink_sku_file()` and activation flag to be inside the matching condition. The checker also requires exactly two transaction-activation assignments. Existing Ralink host workflow compiles/runs the atomic publication fault-injection suite and executes this checker; XY-C1 already covers `ralink.c`.
- Parent main SHA: `7c43a763f0d3b7f3e462497aeb87bc98b7a4be19`; resulting commit: THIS COMMIT. Exact-head Ralink and XY-C1 validation pending. Frozen backup remains untouched; hardware L4 NOT VERIFIED.

## 2026-12-05 05:18 UTC+8 — Compensate for ambiguous NVRAM publication failures

- Confirmed the shared NVRAM close policy returns `-1` when a successful ioctl is followed by a failed device `close()`; the transaction API also reports lock-release failure after an otherwise successful mutation. The caller therefore cannot assume a failed setter left the old value intact.
- `wireless_radio_state_transition()` previously restored prior hardware power on MLME-state publication failure but did not restore the snapshotted MLME NVRAM flag. It now republishes the previous state only after hardware rollback succeeds; the original publish error remains primary and a failed compensating publish is exposed as `rollback_status`.
- Applied the same ambiguous-commit recovery to RT3352 iNIC transitions: after a failed ON publication, isolate and power off, then republish OFF only if power-off succeeded; after a failed OFF publication, retry the idempotent OFF publication because hardware is already isolated/off. Original error is preserved.
- Tests model a publication that commits and then reports failure, assert the previous NVRAM state is restored, exercise a failed compensating publication and verify primary/rollback errors remain distinct, verify iNIC OFF retry and check no OFF publication follows failed hardware rollback. The wireless workflow asserts the new compensation code and test is present.
- No NVRAM backend behavior was changed. Main parent: `cf3f013266e76c6e0be181c409ab61f663900a77`; this is an RC radio-policy source/test change and requires exact-head host and firmware validation.
- Beijing time: 2026-12-05 05:18 UTC+8.

## 2026-12-05 05:02 UTC+8 — Inspect the locked IPTV restart body in Process checker

- On exact SHA `739c870234200292b291f796ed7263145c4ec253`, USB storage workflow #47421301326 completed PASS, confirming the locked IPTV startup/restart calls now satisfy the storage source contract. Process workflow #47421301439 progressed beyond the earlier XUPnPD/UDPXY body failures and failed at inline Python line286, where `iptv = body(net, "restart_iptv(int is_ap_mode)")` still extracted the public lock wrapper and later asserted that the internal `config_bridge()` operation was in it.
- Corrected the inline extraction to `restart_iptv_locked(int is_ap_mode)`, so subsequent bridge/stop/start status assertions inspect the transaction already protected by the public API mutex. No product C or shell source changed.
- XY-C1 run #47421301595 completed SUCCESS in host-only mode: firmware input detection passed, Build/TRX/artifact steps #43–#45 were SKIPPED, and host-only report #46 passed. This is not a new firmware L3 build.
- AP monitor regression on b990 remains confirmed by its Actions log PASS marker; exact hardware/runtime L4 remains NOT VERIFIED.
- Base main SHA: `739c870234200292b291f796ed7263145c4ec253`; resulting commit: THIS COMMIT. Beijing time: 2026-12-05 05:02 UTC+8.

## 2026-12-05 04:56 UTC+8 — Correct final IPTV source-check assertions

- The AP shell regression passed in Process run `47420603699` on `b9904b8b98ed458696dbfb2aab1f1924acc7fa72`, including the new partial-output plus nonzero `ps` failure injection. The overall run then failed at the separate inline LAN integration checker, whose XUPnPD and UDPXY body extractions still targeted public mutex wrappers. Updated both to `*_locked` implementations.
- Storage run `47420816134` on `fcd506a39780321116c8ecf34794f306d90e177a` failed the compound IPTV restart contract at line1439. Reinspection shows the remaining stale assertion was the AP-mode UDPXY status call `start_udpxy(IFNAME_BR)`; the XUPnPD assertion was already updated. Corrected the UDPXY call expectation to `start_udpxy_locked(IFNAME_BR)`.
- Corrected the prior interim diagnosis in SESSION_HANDOFF: the storage assertion failure was UDPXY, not XUPnPD. No firmware C or installed shell source changed in this checker-only slice.
- XY-C1 AP-source run #47420603773 was still running at last poll (Build #43 in progress, TRX #44 and artifact #45 pending); AP monitor regression itself is PASS, but firmware L3 has not yet been established on b990.
- Base main SHA: `fcd506a39780321116c8ecf34794f306d90e177a`; resulting commit: THIS COMMIT. Beijing time: 2026-12-05 04:56 UTC+8.

## 2026-12-05 04:46 UTC+8 — Finish IPTV locked-helper source-check alignment

- The corrected storage checker on `cc587a9c5b966e6b9368e264afcf00e598ff0082` advanced past its former missing `stop_igmpproxy_with_viptv()` failure and passed the storage caller-graph checks, then failed at line 1439 because one AP-mode restart assertion still expected `start_xupnpd(IFNAME_BR)`. The actual transaction correctly invokes `start_xupnpd_locked(IFNAME_BR)` while already holding the lifecycle lock.
- Updated the final assertion to match the internal lock-held helper. This is another checker-only correction; no C or shell production source changed in this slice.
- `cc587a9c5b966e6b9368e264afcf00e598ff0082` XY-C1 workflow #47420355630 completed SUCCESS. Its host-only vs firmware-build step details must be checked before making any L3 statement. Process #47420355658 was cancelled by the subsequent source push.
- AP monitor fail-closed production fix and partial-output ps failure regression were committed at `b9904b8b98ed458696dbfb2aab1f1924acc7fa72`; exact Process and XY-C1 runs are still pending at this poll.
- Base main SHA: `b9904b8b98ed458696dbfb2aab1f1924acc7fa72`; resulting commit: THIS COMMIT. Beijing time: 2026-12-05 04:46 UTC+8.

## 2026-12-05 04:39 UTC+8 — Fail closed on AP monitor process-scan errors

- `ap_start_auto_monitor()` previously piped `ps -w` into grep and interpreted empty output as an absent monitor. A failed process scan could therefore launch a duplicate background AP monitor.
- Capture and check the `ps -w` exit status before interpreting its output. On scan failure return nonzero without removing the staged replacement script or its private directory. Use a literal shell case match against the successful captured output, avoiding the old grep pipeline.
- Extend `ap_script_lock_cleanup.sh` with a fault injection where the `ps` stub emits a matching monitor line but returns nonzero. Assert the helper fails, leaves the replacement script and directory intact, and does not launch a duplicate. Existing-running and monitor-absent happy paths remain covered.
- Process workflow path filters already include the source and test. XY-C1 workflow already watches the AP source path. Exact-head Actions are required; no local shell execution was available through the GitHub connector.
- Base main SHA: `cc587a9c5b966e6b9368e264afcf00e598ff0082`; resulting commit: THIS COMMIT. Beijing time: 2026-12-05 04:39 UTC+8.

## 2026-12-05 04:36 UTC+8 — Repair IPTV integration checker lock-helper references

- The checker repair at `33162dac8a0d8319a395d407a95f198f9082c28e` allowed the IPTV lock regression and serialized-entrypoint checker to execute and PASS (Process run #47419424457 steps #99/#100). The same Process run later failed at `check_process_lifecycle_integration.py:555`, where the old contract still extracted `start_udpxy()` rather than `start_udpxy_locked()`. USB storage run #47419424579 failed at `check_storage_safe_remove.py:1415` on the renamed `stop_igmpproxy_with_viptv_locked()` body.
- Updated both checkers to inspect internal lock-held UDPXY/XUPnPD/IGMPproxy start/stop/restart implementations and calls; the public APIs remain separately declared and lock wrappers are covered by the dedicated lifecycle-lock checker. Product C source is unchanged.
- Previous exact-head checks on 33162 remain: WAN route #47419424340 PASS; WAN DHCP #47419424769 PASS; DNSMasq #47419424388 PASS; AI handoff docs #47419424684 PASS. The two corrected workflows require revalidation on this commit.
- XY-C1 build baseline #47417744366 on product SHA `2da507d1bef397833c7a53f498ec936b1cd43a11`: Build #43 PASS, TRX #44 PASS and artifact upload #45 PASS. Hardware/router L4 remains NOT VERIFIED.
- Base main SHA: `33162dac8a0d8319a395d407a95f198f9082c28e`; resulting commit: THIS COMMIT. Checker-only change; no firmware C source changed.
- Beijing time: 2026-12-05 04:36 UTC+8.

## 2026-12-05 04:23 UTC+8 — Repair IPTV lifecycle source-check contracts

- The IPTV lifecycle lock milestone renamed the implementation bodies to `*_locked` helpers and made public APIs acquire/release the shared lock. Five existing source-contract checks still extracted those now-thin public wrappers, so they failed before reaching the new lock regression. Align the UDPXY, IGMPproxy, XUPnPD startup/config, and storage inline checks with the lock-held implementation bodies; keep wrapper serialization assertions in the dedicated IPTV lifecycle-lock checker.
- Add the relevant checker paths to Process lifecycle push/PR filters. The WAN route, WAN DHCP, and DNSMasq workflows already include their affected checker scripts; the storage workflow edit re-enables its own regression.
- Product C source is unchanged in this milestone. The firmware source baseline remains `2da507d1bef397833c7a53f498ec936b1cd43a11`; this commit is checker/workflow/log/handoff maintenance only.
- On the exact product-source baseline, Process #47417744724, WAN route #47417744930, WAN DHCP #47417744710, DNSMasq #47417744597, and USB storage #47417744707 failed in stale source-contract assumptions. Process #47417744724 stopped at the XUPnPD checker, so IPTV lock test steps #99/#100 were skipped. Process inventory #47417744810 passed. XY-C1 #47417744366 remained in progress at the last poll (Build step #43 in progress; TRX #44 and artifact #45 pending).
- Host tests were not run outside Actions. Exact-head validation for this checker repair is required after publication.
- Base main SHA: `2da507d1bef397833c7a53f498ec936b1cd43a11`; resulting commit: THIS COMMIT.
- Beijing time: 2026-12-05 04:23 UTC+8.

## 2026-12-04 — Serialize IPTV proxy lifecycle transitions

- UDPXY/XUPnPD/IGMPproxy starts and stops relied on process-presence preflight but lacked a shared transaction lock. Concurrent starts could both observe ABSENT; a stop could finish while another start was still preparing config and that start could subsequently launch.
- Add one stable-inode cross-process lock to standalone start/stop APIs and the complete combined IPTV restart path. The internal composite functions use lock-held helpers instead of recursively acquiring the public wrapper.
- Boot-time AP proxy startup now calls a single locked `start_iptv_proxies()` API, preventing bulk stop from interleaving between UDPXY and XUPnPD startup.
- Add GNU89/ASan/UBSan lock contention, hardlink/symlink, invalid path, bounded EINTR and interrupted wait tests; add semantic source assertions for lock coverage and non-recursive internal calls. Extend Process workflow push/PR filters and test steps.
- Parent main `3d26114d63dd742871e99d8d0fd8bc431121dca5`; exact Process run #47415236597 passed AP #100/#101 and integration #119. XY-C1 #47415236539 was still at Build #43 with TRX/artifact pending; require exact new-head validation. Frozen backup unchanged; hardware L4 NOT VERIFIED.

## 2026-12-04 — Prevent AP startup side effects during helper imports

- sh_ezscript.sh's connAPSite() sources ap_script.sh to import its publication helpers. Without a direct-execution guard, this replayed the complete router startup body during each scan, including unconditional NVRAM default resets (ap_check/ap_black/ap_rule) and config/monitor initialization.
- Guard the startup body behind basename(ap_script.sh) while leaving shared helper declarations available to the sourcing worker.
- Add shell syntax/static checks and a sandboxed runtime import test. The sandbox relocates /tmp, /home/root and /etc/storage references into a disposable temp tree, stubs nvram/ps/logger, and asserts helper visibility with no NVRAM set operations.
- Parent main b5e89b5bccdbd3b009cb9cfb35e99655ab610d3c; exact-head validation pending. Frozen backup 72f4f157a084f8184b9597ca5bf334b8080e5807 unchanged; hardware/runtime L4 NOT VERIFIED.

## 2026-12-04 — Restore AP offline-network blacklist recording toggle

- The AP worker reads the NVRAM selector into `ap_black` and uses it to filter existing blacklist entries, but its post-connect Internet probe and blacklist append branch tested the unassigned `apblack` spelling. Enabling blacklist mode therefore did not record APs that connected without Internet access.
- Correct the condition to use `ap_black`; add a source regression requiring both the candidate-filter and post-connect-record branches to use the same selector and rejecting the typo.
- Parent main `be1555413d78a5605ec5e305c957eb08b035d971`; exact-head Process lifecycle #47414612764 and XY-C1 #47414612856 were still at initial setup when checked. Require new exact-SHA validation. Hardware L4 NOT VERIFIED.

## 2026-12-04 — Retry AP site surveys using each band's own result

- Both 2.4 GHz and 5 GHz scan blocks checked the never-populated `wds_aplist` variable for `get_site_survey:No BssInfo`; retry output was also stored there, while later parsing consumed `wds_aplist2g` / `wds_aplist5g`. Empty survey responses therefore bypassed retries, and a retry could not update the consumed result.
- Correct both bounded retry checks/assignments to use the matching per-band result variable. Add a regression contract requiring exactly two correct error checks and three fetch assignments (initial + two retries) per band, while forbidding the generic variable.
- Parent main `e28f9fa3a74ed0545f09be77f0ee3374b718f0c7`. Process lifecycle/companion checks passed on this parent; XY-C1 #47414307745 was at Build #43 with TRX/artifact pending. Require exact new-head Process and XY-C1 validation. Hardware L4 NOT VERIFIED.

## 2026-12-04 — Clean AP publisher staging after destination substitution

- Both identical `ap_publish_tmp_config()` copies detected a final-component symlink/non-regular destination after staging but returned without removing the private stage file and directory. A destination replacement at that check could therefore leak the stage directory on each rejected publish.
- On the unsafe-destination branch, clean the process-owned private stage and remove only the still-empty, still-owned initial placeholder; the cleanup helper refuses to remove a symlink or non-regular replacement.
- Add an injected test producer that swaps the destination to a symlink after stage content is written; assert rejection, preservation of the referent and zero leaked stage directories. Move the test EXIT cleanup trap immediately after TMP_DIR creation.
- Parent main `002e7c4062f12761ce5529d0eaf47a90cfbda4ec`; Process lifecycle AP steps #100/#101 and integration #119 passed on that parent. XY-C1 #47413616685 was at Build #43, TRX/artifact pending; the new source SHA needs exact-head validation. Frozen backup unchanged; hardware L4 NOT VERIFIED.

## 2026-12-04 — Enforce sticky /tmp throughout AP scan worker

- The AP scan worker still checked /tmp type and symlinks but did not require sticky-bit protection on config publication, lock allocation, scratch creation or cleanup.
- Reuse ap_script.sh's allowlisted owner-verification helper for /tmp/ap2g5g.txt and /tmp/ap2g5g; reserve missing output exclusively before rename and remove only our empty placeholder after failed first publication.
- Require sticky /tmp for worker publishing, lock, scratch allocation and cleanup. Add non-sticky directory regressions for all four paths.
- Restore the explicit final-component symlink/non-regular check inside both ap_publish_tmp_config() copies before atomic rename to satisfy the shared process-lifecycle integration contract. Move TMP_DIR initialization before the monitor write-status regression's first use.
- Parent main 290b79f71f57e2139b0e96677f78a9ff0aa9913a; exact-head Actions pending. Frozen backup 72f4f157a084f8184b9597ca5bf334b8080e5807 unchanged; hardware/runtime L4 NOT VERIFIED.

## 2026-12-04 — Correct the AP monitor write-failure regression parser

- The AP monitor write-status regression now checks production helper results and verifies that a failed heredoc write is handled before chmod and monitor launch.
- Correct its embedded AWK program: cleanup line detection must use pattern/action pairs, not standalone top-level if-statements. This preserves the intended ordering assertion while keeping the AWK source syntactically valid.
- Current parent/source SHA before this regression correction: d019c40bb6d0fecd291199e51acf412e0c73c0cf. Exact Process and XY-C1 Actions are required for the resulting commit; frozen backup stays 72f4f157a084f8184b9597ca5bf334b8080e5807.
## 2026-12-04 — Fail closed when AP monitor script generation is incomplete

- ap_script.sh generated the private sh_apauto monitor via heredoc cat but ignored its exit status. Filesystem exhaustion or another write error could leave a truncated executable that was chmodded and launched.
- Capture the heredoc status immediately after EOF. Only chmod and launch on zero; otherwise log, remove the incomplete script and directory, and skip startup.
- Extend ap_script_lock_cleanup.sh to run the production status helper with success/failure values and statically assert that the guard and cleanup precede chmod and monitor launch.
- Parent main fdd95b7deb9130fb5ae1f073b45831f29dfd6fe5; AP worker tests passed on 1c5a771. The intervening fdd95b7 AP source changes and this new change need exact-head Actions.

## 2026-12-04 — Protect AP relay config destination ownership

- Both top-level and generated sh_apauto.sh copies of ap_publish_tmp_config() lacked sticky-/tmp and existing destination owner validation; a missing target was not reserved before atomic rename.
- Add identical helpers to both copies: restrict targets to ap2g5g.txt/ap2g5g, require real sticky /tmp, reject symlink/non-regular nodes, create missing targets with noclobber + umask 077, verify current uid via BusyBox id/stat, and enforce mode 0600.
- Stage allocation and cleanup also require sticky /tmp. On first-time publish failures, remove only the empty owned placeholder created by this invocation; retain existing published configs.
- Regressions cover initial target reservation, mode/owner, dangling symlink refusal, non-sticky /tmp refusal, simulated foreign ownership, and cleanup of the first blacklist test workspace.
- Parent main 1c5a7713f6695fda6cd0751b00ce5b06f6634d90; exact-head host/firmware validation pending. Frozen backup 72f4f157a084f8184b9597ca5bf334b8080e5807 unchanged; hardware L4 NOT VERIFIED.

## 2026-12-04 — Require owned sticky-/tmp AP blacklist path

- Review of initial snapshot/atomic-append code in 16d5c9e found a remaining race when /tmp/apblack.txt was a regular file owned by another uid: sticky /tmp would allow that owner to unlink or replace it between validation and cat/mv. A missing path also needed an exclusive initial create before reading.
- Add a shared path-preparation helper requiring sticky /tmp, regular non-symlink destination, exclusive noclobber creation if missing, current-uid ownership verification via BusyBox stat/id, and mode 0600.
- Both snapshot and atomic append now run this guard. Unsafe snapshot validation aborts this scan and releases its lock instead of continuing with an empty blacklist. SSID/BSSID lookup is fixed-string and treats read errors as fail-closed.
- Extend tests for missing-path creation, owner/mode, sticky-directory requirement, prior symlink/dangling-symlink/directory cases, repeated appends, injected rename failure and operator reset.
- Parent main 16d5c9e2d800d5413c9cfb82090f713ec5692d5a; exact-head host/firmware validation pending. Frozen backup remains 72f4f157a084f8184b9597ca5bf334b8080e5807; hardware L4 NOT VERIFIED.

## 2026-12-04 — Protect AP temporary blacklist reads and writes

- Privileged `sh_ezscript.sh` read `/tmp/apblack.txt` for candidate matching and appended with `echo >>`, permitting a planted symlink to redirect a root-owned append. Keep the existing ephemeral location and documented operator reset command (`echo "" > /tmp/apblack.txt`).
- Snapshot the global blacklist into the worker's private mode-0700 directory after rejecting symlinks and non-regular destinations. Match SSID/BSSID against the private mode-0600 snapshot rather than reopening the shared path for each candidate.
- Replace direct append with a private staged copy, one appended record, mode 0600 and final `mv -f` replacement. Recheck destination before rename; rename replaces a final-component symlink instead of following it. Fail closed on symlink, directory, copy, chmod or rename errors.
- Extend private workspace cleanup to validate and remove only four known regular files (site_survey, apc, blacklist, blacklist.update). Add tests for empty and repeated append, mode, injected rename failure, live/dangling symlinks, directory rejection, operator reset and cleanup of all private artifacts.
- Parent main `87878fc3349bcd6ab436acac8416d820de73e24d`; exact-host AP scratch allocator validation was in progress on that SHA (Process lifecycle #47410076331). XY-C1 #47410075407 was in progress before Build #43; older #47407366307 passed Build/TRX/artifact on `808d150`, which predates private scratch changes.
## 2026-12-04 — Correct AP scratch allocator identity and cleanup

- Review of 9fe0473e8635fff304a45e5123abba5fc120416d found the allocator used the literal "$" instead of the shell PID "$$", making all invocations share predictable path prefixes. Its recursive cleanup also lacked a path/child-type guard, and result files inherited the caller umask instead of being explicitly private.
- Use a true PID-qualified bounded-mkdir namespace, exclusive mode-0600 result files inside the mode-0700 directory, and cleanup restricted to the current process's expected attempt paths and two regular files. Avoid recursive rm -rf.
- Extend the regression to assert the PID-qualified retry path, both file modes, and rejection of cleanup paths outside the process-owned namespace.
- Parent main 9fe0473e8635fff304a45e5123abba5fc120416d; exact-head host and firmware validation for the correction pending. Hardware/router runtime L4 remains NOT VERIFIED.

## 2026-12-04 — Isolate AP scan matching scratch files

- After the AP scan-config and exclusive lock regression passed on `22bafaa`, review found further privileged writes to predictable `/tmp/ap2g5g_site_survey` and `/tmp/ap2g5g_apc`. Their fixed global names allowed pre-planted symlinks to redirect worker writes, and concurrent invocations could share intermediate results.
- Add a process-unique mode-0700 scan work directory under `/tmp`, allocated by bounded atomic `mkdir` retries with a PID-qualified name. Restore the caller umask after allocation. Replace all matching scratch reads/writes with files inside this private directory.
- Register an EXIT cleanup trap after directory creation; the worker already runs as a short-lived `sh_ezscript.sh` process from `ap_script.sh`, including success paths that call `exit`, so cleanup covers those exits. Signal handlers exit and therefore run EXIT cleanup.
- Extend AP lock regression to plant a symlink at attempt 0, require allocation to retry to a private directory at mode 0700, prove writes do not affect its target, and check cleanup removes only the owned directory.
- Parent main `22bafaa49e3a51c6bcd492c904fdecae1403852f`; exact AP lock/migration tests and companion workflows passed there. XY-C1 run #47407366307 on `808d150` remains in progress (Build active; TRX/artifact pending); #47408503581 on `22bafaa` skipped firmware steps, so no L3 claim yet. `/tmp/apblack.txt` remains for a separate security slice.
## 2026-12-04 — Restore AP scan config between symlink and lock tests

- The AP worker regression failed because the fixture removed `/tmp/ap2g5g` while testing dangling/live symlink and directory destinations, then ran lock acquisition without recreating the published config. The production lock helper correctly returned failure because its non-empty-config precondition was not met.
- Restore a valid published config after all publication rejection cases and before the lock tests. Remove temporary xtrace instrumentation after isolating the fixture precondition via a local POSIX-shell reproduction.
- Parent main `d970b368eaaddf36dc47ba6970fff6cc17b43778`; its Process lifecycle run was still progressing toward AP step #100. New exact-SHA Process and XY-C1 runs are required; no AP worker pass claimed yet.
## 2026-12-04 — Diagnose AP scan-config/lock regression

- Exact-head Process lifecycle run #47407366380 on `808d1509ff7145cbf65a052ed0d2beefeb829d66` failed at AP test step #100. The source and test passed `sh -n`; existing AP private-config publication and monitor process-count tests passed, but the new scan-config/lock block exited nonzero before its PASS marker.
- Add scoped shell xtrace around only the new scan-config/lock regression to identify the first failing command in the next exact-head run. No pass is claimed for this new block yet.
- XY-C1 #47407366307 on the same SHA remains in progress (Build active; TRX and artifact pending). Companion process inventory, AI handoff, MiniUPnP UDP/NFQUEUE/select and 802.1x checks passed.
## 2026-12-04 — Preserve AP scan-lock ownership under contention

- Finalize the AP worker hardening with a literal process-ID staging suffix `$$`, and make the caller return immediately when exclusive lock creation fails. Without this early return, the function could fall through to its final lock cleanup and delete another worker's lock.
- Extend the regression with static assertions that the legacy `touch /tmp/apc.lock` and direct config redirection are gone, and that the caller returns on lock contention before entering scan work. The concurrent fixture independently requires exactly one `acquired` and one `busy` result.
- Parent main `050b2592fab3beaa925529f1ee10309d3050d5fc`; preceding drafts `dcd294f` were not pushed to main. Earlier Process #47406446644 and XY-C1 #47406446814 were still running on `050b259` at last poll and cannot validate this final correction. Backup remains unchanged; L4 NOT VERIFIED.

## 2026-12-04 — Harden AP worker temporary config and scan lock

- Privileged `trunk/user/scripts/files/usr/bin/sh_ezscript.sh` opened predictable `/tmp/ap2g5g` with a direct `>` redirection and then used `touch /tmp/apc.lock` after a separate `[ ! -f ]` check. A dangling symlink in either path can redirect a root write; the lock check is also a TOCTOU race that permits two simultaneous workers to proceed.
- Add `ap_publish_scan_config()`: reject symlinked/non-regular input or destination, stage filtered config under an atomically claimed mode-0700 directory, chmod the file 0600, then atomically rename it into place. No direct redirection opens the predictable destination.
- Add `ap_acquire_scan_lock()`: verify a real /tmp and a nonempty published config, then create the lock with `umask 077; set -C; : >` in a subshell. Exclusive creation rejects existing files, symlinks and directories; simultaneous workers cannot both win.
- Extend `ap_script_lock_cleanup.sh` with temporary-tree tests for normal config publication, dangling/live symlink preservation, non-regular/missing inputs, lock mode, duplicate acquisition, symlink/directory rejection and a two-worker race. Add `sh_ezscript.sh` syntax and source-path coverage to the Process lifecycle and XY-C1 workflows.
- Parent main `c1504cd477522dd286c086029febc41878ef3e23`; XY-C1 #47405155459 is IN_PROGRESS on that parent SHA and includes the previous AP migrator. Frozen backup `72f4f157a084f8184b9597ca5bf334b8080e5807` unchanged; no L4 claim.

## 2026-12-04 — Include AP migration helper in XY-C1 build trigger

- The installed AP helper `trunk/user/scripts/files/usr/bin/ap_script_migrate.sh` is part of the firmware image, but the explicit `.github/workflows/xy-c1-firmware-validation.yml` path filter covered `autostart.sh` and `ap_script.sh` without the migration helper. Consequently the helper's production change did not independently trigger a target image build.
- Add the installed helper to the main-only XY-C1 push path filter. The workflow already watches its own YAML, so this filter correction schedules a fresh build from the current tree and covers future changes to the helper.
- AP host regressions are green on `85cfbf7c3d1a8e8f604c7194a5f84d6ea9710b1f`: HTTPD #47404453631 PASS; Process lifecycle #47404453639 PASS, 136/136 steps including AP migration; Process inventory #47404453628 PASS; AI docs #47404453942 PASS; MiniUPnP UDP #47404453626, NFQUEUE #47404453664, select #47404453638 and 802.1x #47404453603 PASS.
- Parent main `6d0c871202a0fe865210df073566f30764a73081`; frozen backup `72f4f157a084f8184b9597ca5bf334b8080e5807`. The older XY-C1 #47403047399 still targets `3af4c53`, not the AP helper. No current-main firmware validation/L3 claim yet; hardware L4 NOT VERIFIED.

## 2026-12-04 — AP migration ash compatibility validated

- The AP migration fixture initially failed on `49ef161` because POSIX `sh`/dash ignores operands supplied to the dot builtin. The production helper correctly requires exactly two positional arguments; the test now uses `set -- "$stored" "$template"` before sourcing the helper in both digest-present and digest-absent subshells.
- Exact-head `85cfbf7c3d1a8e8f604c7194a5f84d6ea9710b1f`: HTTPD Authentication/Security #47404453631 PASS, including AP migration and every downstream security regression; Process lifecycle #47404453639 PASS, all 136 steps including AP migration step #101; Process inventory #47404453628 PASS; AI handoff #47404453942 PASS; MiniUPnP UDP #47404453626, NFQUEUE #47404453664, select #47404453638 and 802.1x #47404453603 PASS.
- The earlier #47403929434 HTTPD and #47403929092 Process failures on `49ef161` are superseded by the corrected fixture and passing exact-head runs; keep the historical failure visible rather than relabeling it as a pass.
- Main at this checkpoint: `85cfbf7c3d1a8e8f604c7194a5f84d6ea9710b1f`; frozen backup remains `72f4f157a084f8184b9597ca5bf334b8080e5807`. WireGuard XY-C1 #47403047399 is still running on `3af4c53` (Build active; TRX/artifact pending) and does not cover AP migrator changes. Hardware/router runtime L4 NOT VERIFIED.

