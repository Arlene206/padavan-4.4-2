## 2026-12-31 — latest continuation: repair WAN IPTV transactional snapshot CI contract

- Parent main SHA: `b3acc36b53cd78a086453ffdb10eef20e05d07b5`; current implementation includes the WAN IPTV static settings generation snapshot (`95f5e9b933e9988a7e2556991243b1451a5850c1`), the aligned VLAN contract fix (`9e5dd891f84185af1b377af1d621b13c91e63354`), and bridge LAN VLAN transaction snapshot (`9a3a7a2688984478ab5c295f5abf408c3ae542c2`) plus stale per-port read removal (`b3acc36b53cd78a086453ffdb10eef20e05d07b5`).
- Confirmed WAN-route run #53003145844 and WAN teardown run #53003414879 failed in the same `scripts/check_wan_manual_gateway.py:148` contract: it still expected the pre-snapshot `viptv_addr_setting` / `viptv_gate_setting` locals. The static IPTV C regression itself passed on parent `fa621b5e94b1881b3f89946c95b3139fd57cef54`; the earlier WAN route failure there was a separate stale `check_wan_vlan_setup.py` assertion, fixed by `9e5dd891f84185af1b377af1d621b13c91e63354`.
- This slice updates only the stale source checker plus this log and handoff. It now enforces snapshot read/error return, validation/copy before VLAN probe, independent callback validation before address/NVRAM/route effects, and regression coverage. No production behavior changed.
- Exact first action: inspect the new commit's exact-head WAN route and WAN teardown push runs; repair only additional concrete failures from their logs. Other current-head Actions on `b3acc36b53cd78a086453ffdb10eef20e05d07b5` include WAN route #53003415277 (queued), WAN teardown #53003414879 (failed on this stale checker), XY-C1 #53003414920 (in progress), Process inventory #53003414885 (in progress), and independent workflows still queued/in progress; do not treat those older-head runs as validation of this new commit.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14` remains `72f4f157a084f8184b9597ca5bf334b8080e5807`; PR #1 remains closed/unmerged. No local compile/test, target firmware L3 or physical router L4 is claimed.

## 2026-12-31 — latest continuation: correct ttyd lifecycle regression checker

- Parent main SHA: `5e84f74ed8ab26e87cecd9dd063a4fc27e575f0f`. The exact-head Process inventory and lifecycle fail-closed run #52976242592 failed only in the Python source checker after the ttyd shell regression itself passed: `check_ttyd()` still required the pre-lock-release success marker. The separate Process lifecycle inventory run #52976242693 passed; XY-C1 Firmware Validation #52976242671 and USB storage hotplug #52976242653 were still running at the last poll.
- Updated `scripts/check_optional_app_start_status.py` to require the new `ttyd_lifecycle.sh` success marker, which includes the lock-release status regression. The test syntax and shell regression were already passing; no production source change is needed for this CI-only correction.
- Exact first action: inspect Process inventory/lifecycle and AI handoff Actions for this correction's exact SHA. Fix any genuine failure from its log, then continue the WINS configuration-generation race review already in progress.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14` remains `72f4f157a084f8184b9597ca5bf334b8080e5807`; PR #1 remains closed/unmerged.
- No local shell/test execution, firmware/TRX build, XY-C1 L3 or physical-router L4 result is claimed.

## 2026-12-31 — latest continuation: refresh Process workflow proxy snapshot assertions

- Main at start: `2e5f1d0b3c818e415c867d91398d5491da63123d`. The earlier Process lifecycle regression failed at the inline LAN/startup contract around line 73 of its embedded Python because it still expected the pre-snapshot XUPnPD function locals and direct NVRAM reads. The same block also encoded stale UDPXY per-key reads. Production now uses two-phase transaction snapshots: a port-only early gate, listener/interface/process/binary preflights, then a full options snapshot before config generation.
- Updated the inline Process workflow contract to assert the current transaction callback wiring, key ownership, preflight ordering, snapshot-only Lua rendering, and fault-injection test coverage for both services. This is a test-only correction; no production code changed.
- At parent SHA `2e5f1d0b3c818e415c867d91398d5491da63123d`, the primary Process inventory job #52974724901 PASS, MiniUPnP/HTTPD/DNSMasq/802.1x/WAN-independent host checks and AI handoff PASS; Wireless DBDC #52974726009, XY-C1 Firmware Validation #52974724804, and NVRAM audit #52974724780 were still running. Recheck exact-head Actions for this correction; physical-router L4 remains NOT VERIFIED.
- Next: inspect the exact-head Process lifecycle result, fix only concrete failures, then continue with another source defect. Frozen backup branch and PR #1 remain unchanged.

## 2026-12-31 — latest continuation: propagate the shared WINS default into DHCP

- Parent main SHA: `cb013f8ec642dad086d70d30d24a27b340181b0f`. Samba share stability run #52974364423 passed on that exact SHA. Process inventory/lifecycle #52974200895 remained in progress at last poll after the checker-offset fix.
- Additional concrete mismatch found: the DNSMasq DHCP snapshot still passed literal missing-value default 0 to `wins_enable`, even though `start_wins()` and smb.conf generation use shared `SAMBA_WINS_ENABLE_DEFAULT == 1`. With no custom `dhcp_wins_x`, this could run WINS on nmbd but fail to advertise the WINS server address to DHCP clients.
- This commit reuses the existing shared Samba default in `dnsmasq_nvram_option_policy.h`, adds a regression where both `dhcp_wins_x` and `wins_enable` are absent, and binds the behavior in both the Python source checker and DNSMasq workflow contract. The workflow now triggers when the shared Samba policy header changes.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14` remains `72f4f157a084f8184b9597ca5bf334b8080e5807`; PR #1 remains closed/unmerged.
- Exact first action: inspect DNSMasq lifecycle, Samba share stability, Process lifecycle and workflow-size guard on this commit's exact SHA; fix genuine failures from logs, then continue another independent defect. Do not wait for queued checks.
- No local compile/build or hardware L3/L4 validation is claimed.

## 2026-12-31 — correct rollback-cleanup test path fixture

- Follow-up review caught that the injected post-commit cleanup test built rollback templates beneath the destination filenames instead of the temporary test directory. Corrected both backup templates and the failure-prefix matcher to use the existing temporary directory. The first cleanup commit remains subject to exact-head CI; this fixture correction is committed separately before relying on the result.

## 2026-12-31 — latest continuation: report post-commit XUPnPD rollback-link cleanup failures

- Parent main SHA: `97c180f8f88682ab007fe4c1633ee46836a28fa5`. Confirmed a gap in the shared rollback-capable multi-file publisher: after all destinations were durably published, it discarded each backup hard-link but ignored unlink failures and returned success with `cleanup_status` still zero. XUPnPD's caller only logged recovery paths on publication failure. A persistent cleanup error therefore left an orphaned old-config hard-link with no diagnostic even though the new config pair was committed.
- The publisher now retries backup cleanup through its existing two-pass retry helper, preserves the committed return status, and reports the first cleanup errno through `cleanup_status`. XUPnPD logs the retained common/runtime rollback link paths after a successful pair commit. Added an injected persistent-unlink regression asserting both committed contents and the retained old snapshot; extended the paired-config checker.
- First verification: exact-head DNSMasq lifecycle (C ASan/UBSan + XUPnPD pair source contract), Process lifecycle and AI handoff. Then continue with independent WAN/PPPoE or service lifecycle issue. Router firmware/hardware L4 NOT VERIFIED; frozen backup unchanged.

## 2026-12-31 — latest continuation: repair Process lifecycle checker for XUPnPD two-phase snapshot

- Parent main SHA: `3081e72d5ac34f51fa1a1132e5cfadec6c882657`. On its exact Actions, DNSMasq lifecycle #52972590546 passed the corrected XUPnD paired-config checker. Also PASS: WAN teardown #52972590491, UDP datagram #52972590874, select bounds #52972590556, daemon wait EINTR #52972590603, SSDP header bounds #52972590616, AP/router mode #52972590576, MiniUPnP input safety #52972590755, firewall startup #52972590955, AI handoff #52972590661 and MiniUPnP parser #52972590621. Process lifecycle #52972590916 and Process inventory #52972590852 were in progress; recheck those after this checker-only correction.
- Process lifecycle checker still encoded the old single-snapshot/raw-key XUPnPD implementation. This commit updates it to enforce early port-only snapshot, listener/interface/process/binary gates, then full transactional config snapshot before filesystem mutation; it also requires the two newest regression cases.
- Backup `backup/pre-plugin-overhaul-2026-11-14` remains `72f4f157a084f8184b9597ca5bf334b8080e5807`; PR #1 remains closed/unmerged.
- Exact first action: inspect exact-SHA Process lifecycle, Process inventory, DNSMasq, WAN route, XUPnPD config/security, AI handoff and workflow-size Actions for this checker commit. Fix real failures from their job logs, then continue another independent defect. Do not wait on pending jobs.
- Local shallow clone/test attempt failed because this environment cannot resolve GitHub; no local compile is claimed. Firmware/TRX, XY-C1 L3 and hardware L4 NOT VERIFIED.

## 2026-12-31 — latest continuation: make XUPnPD launch configuration generation-consistent

- Parent main SHA: `4db222d33aa34aeb0a6a1e72a1374a237968886a`. Found `start_xupnpd_locked()` reading `xupnpd_enable_x`, `lan_ipaddr_t`, `udpxy_enable_x`, and `xupnpd_udpxy` in separate transactions, including two NVRAM reads inside the staged Lua line loop. A UI save during staging could generate an HTTP port, LAN address, UDPXY URL port and integration flag from unrelated generations.
- This slice replaces those reads with one checked transaction snapshot (while retaining a one-key disabled-service fast path), validates the address/port pair and UI boolean, and carries the captured values through both generated files. The Lua writer no longer reads NVRAM. Added GNU89 ASan/UBSan fake-transaction tests and updated XUPnPD source checker plus WAN-route workflow.
- Follow-up CI correction commit `4db222d33aa34aeb0a6a1e72a1374a237968886a` corrected UDPXY snapshot-aware checker assertions; exact-head WAN-route, WAN teardown, Process and file-size runs for that correction were pending at last observation. Check the latest SHA's Actions; don't infer PASS from queued states.
- Next: inspect XUPnPD's paired-file commit/recovery path and make sure the snapshot protects every generated Lua value; then continue independent WAN/PPPoE/IPv6 defects. Frozen backup `backup/pre-plugin-overhaul-2026-11-14` at `72f4f157a084f8184b9597ca5bf334b8080e5807` remains untouched; router hardware L4 NOT VERIFIED.

## 2026-12-31 — latest continuation: repair UDPXY snapshot CI contracts

- Current main before this correction: `e82ef8b6e635d21996de0fda9754a78cb0b25094`. The new transactional launch snapshot test compiled and ran in the WAN-route job; its first CI failure was the Python source checker looking for a whitespace-free call while the C invocation includes a space after the opening parenthesis. A second lifecycle checker still expected the UDPXY NVRAM key names inside `start_udpxy_locked()`, although they correctly moved into the new snapshot policy helper.
- Corrected both checker contracts to assert the transaction snapshot ordering and inspect the new policy header. Added the snapshot helper and regression test to Process lifecycle push/PR path filters so future changes trigger the contract job.
- Exact-head WAN-route #52971006976 and WAN teardown #52971006455 failed solely in those obsolete checker assertions; their preceding C policy tests passed. Process lifecycle #52971006511 was still running at the last poll. Workflow-size guard #52971006998 passed. The latest exact-head Actions after this checker-only fix must be checked before treating the slice as complete.
- Next implementation task remains XUPnPD's mixed-generation NVRAM config read: combine `xupnpd_enable_x`, `lan_ipaddr_t`, `udpxy_enable_x`, and `xupnpd_udpxy` into one checked transaction before building the paired Lua config. Frozen backup remains unchanged; router hardware L4 NOT VERIFIED.

## 2026-12-31 — latest continuation: keep UDPXY launch settings in one NVRAM generation

- Parent main SHA: `c7cf5e649defc1d6442b08697167e55147cb619e`. Exact-head push Actions for that SHA: 11/11 completed PASS, including DNSMasq lifecycle #52968706969 and AI handoff #52968706824. The parent DNSMasq combined IPv4/IPv6 startup snapshot checker is now verified. On parent SHA `5c4541bcfebf048ab43c69be80ce60cc911dbf4d`, XY-C1 #52968418013 and Wireless DBDC #52968417990 were still in progress at last poll; both are independent of this host/source slice.
- Found UDPXY startup read `udpxy_enable_x`, `udpxy_clients`, and `udpxy_renew_period` through separate NVRAM transactions. A concurrent UI save could therefore combine an enable port, client limit and multicast-refresh period from different configuration generations.
- This slice adds a checked single-transaction snapshot for the enabled port and option tuple, keeps the disabled-service and MSD Lite no-extra-option behavior, and adds GNU89 ASan/UBSan fault-injection coverage for generation pinning, missing defaults, read/parse failures and transaction-close failures. The workflow's UDPXY startup contract now requires snapshot-before-launch ordering.
- Next: inspect the analogous XUPnPD enable-port/LAN-address/config inputs for generation mixing; then verify exact-head WAN-route, Process, AI and XY-C1 Actions for this commit. Router hardware L4 NOT VERIFIED. Frozen backup `backup/pre-plugin-overhaul-2026-11-14` at `72f4f157a084f8184b9597ca5bf334b8080e5807` remains untouched; PR #1 remains closed/unmerged.

## 2026-12-31 — latest continuation: repair DNSMasq checker for combined snapshot

- Parent main SHA: `5c4541bcfebf048ab43c69be80ce60cc911dbf4d`. Combined IPv4/IPv6 startup snapshot commit `5c4541bcfebf048ab43c69be80ce60cc911dbf4d` ran the DNSMasq DHCP option C regression successfully. DNSMasq lifecycle run `52968418005` failed only in source-contract step 11: rollback checker line 463 still searched for the removed standalone DHCPv6 startup call. Log ended with `ValueError: substring not found`; all prior steps, including host regression builds/runs, passed.
- `THIS COMMIT` updates rollback and lifecycle workflow assertions to require the unified startup snapshot and its pre-stage error gate, assert DHCPv6 fields are consumed from that snapshot, and prohibit the obsolete separate DHCPv6 read. The IPv4-only fallback remains contract-checked.
- Next: verify this exact commit's DNSMasq lifecycle and all other exact-head Actions. At last poll WAN-route and NVRAM transaction audit on parent were in progress; recheck them. Then inspect any new real failures. Router hardware L4 NOT VERIFIED.
- Frozen backup: `backup/pre-plugin-overhaul-2026-11-14` at `72f4f157a084f8184b9597ca5bf334b8080e5807`; untouched. PR #1 closed/unmerged.

## 2026-12-31 — latest continuation: fix rollback checker after unified IPv4 policy snapshot

The exact-head DNSMasq workflow for `609b63709bc48f26fb8e35eea360ce4a35742888` passed `dnsmasq_nvram_option_policy.c` under ASan/UBSan, the integer snapshot source checker, DNSMasq file/durability checks and rollback policy tests. It then failed at `scripts/check_dnsmasq_start_rollback.py:376` because it still demanded five standalone boolean readers for DHCP policy flags now sourced from the unified snapshot. Updated the checker to require all five snapshot field assignments, prohibit separate readers for those keys, and enforce snapshot-before-side-effect ordering. No firmware change in this checker-only repair.

Verify exact-head DNSMasq and other push Actions for the next commit. Local checkout/compiler unavailable; no local test claim. Frozen backup `72f4f157a084f8184b9597ca5bf334b8080e5807` remains untouched. Next source slice: unify DNSMasq IPv6 RA, DHCP mode, static/dynamic IRT selector and DHCPv6 option reads, which currently span multiple independent NVRAM transactions. Also review feature-gated WINS/VLMCSD selectors after that. Router hardware L4 NOT VERIFIED.

## 2026-12-31 — latest continuation: replace broken checker regex with compact token checks

The exact-head DNSMasq run for `74df8c64b705db6b9882357f2b62efe57368431b` compiled/passed the C host regression and failed in `check_dnsmasq_integer_options.py` because the new regex was over-escaped (`re.PatternError: missing ), unterminated subpattern`). Replaced it with deterministic string checks against whitespace-compacted `prepare_dns_dhcpd()`, enumerating the relevant helper names and seven DHCP snapshot keys. This also removes the unnecessary `re` import. Exact-head CI must verify this correction before marking DNSMasq slice passed.

Local checkout/compiler unavailable; no local test claim. Frozen backup `72f4f157a084f8184b9597ca5bf334b8080e5807` untouched. Next source slice: combine the three separate IPv6 RA/DHCP mode/IRT reads with the DHCPv6 option snapshot; then review feature-gated WINS/VLMCSD inputs. Hardware/router L4 NOT VERIFIED.

## 2026-12-31 — latest continuation: key-aware DNSMasq snapshot assertion

The DNSMasq snapshot checker was corrected in commit `c85f6ffcc37adc1e0e03ce622e388bb51459f466`, but its exact-head Actions list returned zero runs despite the path-filtered checker script being listed; CI verification of that script-only change is therefore still outstanding. A second refinement now uses a regex over every `dnsmasq_read_*option` helper to prohibit separate reads only for the seven snapshot-owned DHCP keys. This handles the real `dnsmasq_read_integer_boolean_option` spelling and leaves feature-gated WINS/VLMCSD explicitly outside the snapshot. The previous 19d Actions run confirmed the C snapshot unit regression compiled and passed before the checker failed.

Current commit must receive exact-head Actions verification. Local clone/compiler unavailable, no local test claim. Frozen backup `72f4f157a084f8184b9597ca5bf334b8080e5807` unchanged. Next source task remains DHCPv6 startup selector/option generation consistency; also review WINS/VLMCSD selectors. Router L4 NOT VERIFIED.

## 2026-12-31 — latest continuation: fix DNSMasq snapshot checker false positive

Exact-head Actions for `19d1cd13d5880930da8d650166976a3d1b158c80`: WAN DHCP, WAN route, Process lifecycle, Process inventory, AI handoff docs, Firewall, Samba and numerous other completed workflows passed. DNSMasq lifecycle run `52961386440` failed only at `scripts/check_dnsmasq_integer_options.py:47`: an over-broad assertion banned all integer-option readers in `prepare_dns_dhcpd()`, including the separate compile-time `vlmcsd_enable` input. Its new C host snapshot regression compiled and passed before the checker step. Updated the checker to forbid independent reads only for lease/verbosity and the five DHCP flags actually owned by the snapshot. WINS/VLMCSD are not claimed to be in the unified snapshot and remain a follow-up review item.

The NVRAM transaction boundary audit, XY-C1 firmware validation, Wireless DBDC production cross-build, and VPN server lifecycle were still running at last check. Current fix commit needs its own exact-head Actions verification. Local checkout/compiler unavailable, no local test claim. Frozen backup `72f4f157a084f8184b9597ca5bf334b8080e5807` remains untouched. Next task after CI: review feature-gated WINS/VLMCSD generation consistency and DHCPv6 selector/option grouping. Router L4 NOT VERIFIED.

## 2026-12-31 — latest continuation: complete DNSMasq IPv4 policy generation snapshot

Parent main SHA: `d229a2f3ad5b5b4ead39ccae6b1626e4c0883238`. The DNSMasq IPv4 snapshot now also owns the five router policy selectors (`dhcp_filter_aaaa`, `dhcp_all_servers`, `dhcp_strict_order`, `dhcp_stop_dns_rebind`, `dhcp_proxy_dnssec`), DHCP lease duration and verbosity. They are parsed while the existing NVRAM transaction remains open alongside DHCP enable, LAN identity and pool values. AP mode still skips router-only security flags, disabled DHCP still skips lease read, and missing-key defaults stay zero. Host tests assert coherent values and that invalid lease/verbosity cause transaction close plus zeroed snapshot. Static checker now prohibits separate helper reads inside `prepare_dns_dhcpd()`.

The previous DNSMasq lifecycle run for `d229a2f3ad5b5b4ead39ccae6b1626e4c0883238` passed after the stale rollback guard was fixed. New exact-head Actions for this snapshot extension must be checked after commit; compile sanitizer regression is wired in `dnsmasq-lifecycle.yml`. Local checkout/compiler unavailable; do not claim local test success. Frozen backup `72f4f157a084f8184b9597ca5bf334b8080e5807` remains untouched. First next action: inspect exact-head DNSMasq/AI/docs and other push workflows; investigate any checker or sanitizer failure; then inspect remaining WINS/vlmcsd and DHCPv6 selector generations. Router L4 NOT VERIFIED.

## 2026-12-31 — latest continuation: correct DNSMasq rollback source contract

The DNSMasq workflow on `f910e87f90fbc7b58b0eca993d39f8cb9cde9186` completed all preceding C regression stages successfully, including the new `dnsmasq_nvram_option_policy.c` test and `check_dnsmasq_integer_options.py`. It then failed in `scripts/check_dnsmasq_start_rollback.py` line 439 because the checker still required the old independent `is_dhcpd_enabled_status()` call in `prepare_dns_dhcpd()`. The source now correctly uses the unified `dhcp_nvram_snapshot.dhcp_enabled`; checker updated to assert that value and require the unified snapshot before static-host publication.

Earlier exact-head LAN/route checkers also required adaptation for the same snapshot refactor; their repair is committed as `430a78748d17c81a6d61f9b19025c3f1adec4c50`. Verify all exact-head Actions for the current fix SHA, particularly DNSMasq, WAN DHCP and WAN route. Local checkout/compiler unavailable; no local test claim. Frozen backup `72f4f157a084f8184b9597ca5bf334b8080e5807` remains untouched. Continue with other exact-head failures, then review DHCP lease/options for remaining split config generations. Router L4 NOT VERIFIED.

## 2026-12-31 — latest continuation: synchronize LAN/DNSMasq static regression guards

Parent main SHA: `f910e87f90fbc7b58b0eca993d39f8cb9cde9186`. CI logs exposed two integration-checker assumptions left behind by the earlier NVRAM snapshot edits: the WAN DHCP callback checker demanded the old separate LAN protocol getter, and the WAN route workflow expected the previous DNSMasq snapshot boundary comment. The checker now requires `lan_proto_x` in the four-field LAN identity snapshot, followed by match/resolve from its copied value; the route workflow's slice marker now matches the updated DNSMasq snapshot comment.

This is a test-contract repair, not a firmware runtime fix. The previous DNSMasq helper C unit regression compiled and passed, but its Python source checker failed until compact-offset fix in `f910e87f90fbc7b58b0eca993d39f8cb9cde9186`. Exact-head actions for this repair must be checked, along with still-pending parent workflows. Local checkout/compiler remains unavailable; no local test claim. Frozen backup `72f4f157a084f8184b9597ca5bf334b8080e5807` remains untouched. Next action: inspect WAN DHCP callback, WAN route, DNSMasq, AI docs and other exact-head Actions; fix any failing job from logs. Router hardware L4 NOT VERIFIED.

## 2026-12-31 — latest continuation: repair exact-head DNSMasq checker failure

The `9b274f1aa917792871cdc1c7f177c01a99ffe8d4` DNSMasq workflow failed only at `scripts/check_dnsmasq_integer_options.py`: a new ordering assertion searched un-compacted source for a function call split across lines. Earlier host C compile/test steps, including the updated `dnsmasq_nvram_option_policy.c`, passed. The checker now uses the existing whitespace-compacted `prepare_dns_dhcpd()` body for every offset comparison. Follow-up fix commit must receive its own exact-head Actions inspection; do not treat the failed parent run as a source/test failure.

The source change still co-locates router/AP DHCP selector reads with the LAN/DHCP tuple transaction. Local checkout/compiler execution is unavailable; no local test claim. Frozen backup `72f4f157a084f8184b9597ca5bf334b8080e5807` remains untouched. First next action: inspect the follow-up commit's DNSMasq lifecycle run and other exact-head Actions, diagnose any remaining failure from job logs, then continue the NVRAM-generation review. Router hardware L4 NOT VERIFIED.

## 2026-12-31 — latest continuation: DNSMasq selector/LAN generation consistency

Parent main SHA: `39eb30136710fec532e2bff5dee83f9870c5c4cb`. `prepare_dns_dhcpd()` now gets DHCP enable state from the same NVRAM transaction that snapshots LAN IP, mask, domain and optional DHCP pool settings. Router mode includes `dhcp_enable_x`; AP mode includes `lan_dhcpd_x` and conditionally `lan_proto_x`, preserving the legacy missing-key behavior and avoiding protocol reads when AP DHCP is disabled. Host regressions cover AP enable/disable, missing protocol, and read-failure cleanup; DNSMasq workflow static checks were updated.

Local checkout/compiler execution remains unavailable (GitHub DNS resolution failure); no local build/test claim. First next action: verify exact-head Actions for the new `main` SHA, especially DNSMasq lifecycle stability, Process inventory/lifecycle, AI handoff docs and firmware validation. Diagnose/fix any failure from job logs. Frozen backup `72f4f157a084f8184b9597ca5bf334b8080e5807` remains untouched. Continue LAN/DNSMasq config-generation consistency review after CI. Hardware/router L4 NOT VERIFIED.

## 2026-12-31 — latest continuation: coherent AP LAN identity snapshot

Parent main SHA: `d600961fdc1e66e7bbb977de52479a3c3c4b3eb5`. `start_lan()` now snapshots `lan_proto_x` in the same NVRAM transaction as LAN IP/mask/domain before deciding whether AP mode starts udhcpc or uses manual/static setup. This prevents a concurrent config commit from combining one address/domain generation with a different DHCP selector. The Process workflow's inline source regression requires the selector to appear inside this snapshot and disallows the old independent NVRAM read.

Local checkout/compiler execution was unavailable (GitHub DNS resolution failed); local builds/tests NOT RUN. Exact-head Process + AI handoff push Actions must be verified on the new main SHA. If any failed runs, fetch jobs/logs and fix before handing off. Frozen backup remains `72f4f157a084f8184b9597ca5bf334b8080e5807` and must not be touched. First next action: fetch exact `main` head, inspect all push runs for that commit, then continue checking for other LAN startup selectors read outside their identity snapshot. Hardware/router L4 remains NOT VERIFIED.

## 2026-12-31 — repository continuation status

Only `main` is writable. Frozen backup `backup/pre-plugin-overhaul-2026-11-14` remains `72f4f157a084f8184b9597ca5bf334b8080e5807`; do not modify. Startup recovery was completed once; PR #1 remains closed/unmerged.

Source baseline: `48fcefbe30d834cb2719a1f01206a93b8bf0efe3` (complete VLAN-rule preflight before WAN quiesce, strict switch-base boolean selectors). Parent main for the current workflow correction: `bb9e2144548a28678a82c6170f1edd9cb663f422`; the product C/test source is unchanged from that baseline.

## Latest continuation handoff — finish process lifecycle contract repair

- The earlier Process inventory/lifecycle run #52954506928 (job #163952111643) found a stale source-contract assertion: it expected WAN quiesce before VLAN validation. Production now validates all VID/PCP/tag values and fails before callbacks, then quiesces WAN and programs rules; `test_vlan_topology_rejects_invalid_rules_before_wan_quiesce()` verifies invalid second entries result in zero switch actions.
- The first checker correction commit `bb9e2144548a28678a82c6170f1edd9cb663f422` failed its workflow-level Action #52955361468 before any jobs ran. Root cause: the added Python continuation lines in the YAML `run: |` block lost the block's indentation. This follow-up restores consistent YAML block indentation while retaining the stronger validate → fail-fast → quiesce → programming assertions.
- Exact `4c432049f83459f358fdb8a84cffc6c8937c2de3` Actions: 10/10 triggered workflows PASS, including WAN route #52954887395 and AI handoff #52954887414. Exact `bb9e214...` Process workflow #52955361468 FAILED at workflow parsing / zero jobs; do not count it as a test result. Exact workflow, host C regression, and handoff checks must run on this new correction SHA.
- Earlier `48fcef...` LAN bridge #52954507118, RTL8367 VLAN #52954507030 and NVRAM audit #52954507036 PASS. DBDC #52954507177 and XY-C1 #52954507128 were pending at last poll; recheck current state, but do not wait idly.
- Next: verify the exact-head Process lifecycle Action and AI handoff Action; then continue P1 RC/PID 1 startup-result propagation or a distinct service-lifecycle/rollback issue from the live roadmap. Runtime VLAN callback/re-quiesce review is already complete and found no additional defect.
- Local checkout/compiler runtime unavailable; local tests NOT RUN. The corrected Process workflow must execute its host C/sanitizer tests and source contract before claiming PASS. Physical-router L4 NOT VERIFIED.

## 2026-12-31 — repository continuation status

Startup recovery was completed once. Only `main` is authorized. Frozen backup `backup/pre-plugin-overhaul-2026-11-14` remains `72f4f157a084f8184b9597ca5bf334b8080e5807`; never modify it. PR #1 remains closed/unmerged.

This slice starts from `5619fc1d462f4cf9d6c8c9d36687ba39ebd6616d`. The current source review found a checked-configuration gap in `lan_switch_vlan_nvram_snapshot()`: six persisted VLAN PCP values were silently truncated with `& 0x07`. Invalid values (for example 8 or -1) could therefore be accepted as a different valid hardware priority, bypassing the MTK/RTL backend's explicit 0..7 validation. The snapshot now rejects out-of-range priorities with EINVAL before it closes the NVRAM transaction and before switch/PHY changes. Added boundary/overflow regression coverage and source-contract assertions.

Parent exact Actions at last poll: MentoHUST #52951683793 PASS; Legacy wrapper #52951683792 PASS; HTTPD #52951683878 PASS; 802.1x #52951683925 PASS; MiniUPnP #52951683814, #52951683777, #52951683801, #52951683839, #52951683775 and #52951683830 PASS; AI handoff #52951683869 PASS; workflow-size guard #52951683773 PASS. Process inventory and lifecycle fail-closed #52951683822, USB storage #52951683798, and XY-C1 #52951683821 were in progress at last poll. The earlier `c18efc9...` process-inventory run failed at checked-NVRAM auth-client fixture; `5619fc1...` added an isolated source-copy fixture, and that exact-head process run still needed its final result.

No local checkout/runtime is available: local shell/Python tests NOT RUN. No physical router/hardware validation is claimed.

## Latest continuation handoff — 2026-12-31 (reject truncated persisted VLAN priorities)

- Parent: `5619fc1d462f4cf9d6c8c9d36687ba39ebd6616d`; only main may be advanced. No startup/backup re-audit.
- Source defect: `lan_switch_vlan_nvram_snapshot()` masked persisted `vlan_pri_*` values with `& 0x07`, silently aliasing invalid values (8 -> 0 and -1 -> 7) before the MTK/RTL 3-bit range validators could see them.
- The snapshot now checks each value against 0..7 and returns EINVAL before any switch/PHY side effect. Added a GNU89 policy helper, regression boundaries (0, 7, -1, 8, 256, INT_MIN, INT_MAX), and checker assertions that integration no longer masks the value.
- Parent `5619fc1d462f4cf9d6c8c9d36687ba39ebd6616d` exact-head MentoHUST, Legacy wrapper, HTTPD, 802.1x, AI handoff, workflow-size guard, and six MiniUPnP checks completed PASS. Process fail-closed #52951683822, USB hotplug #52951683798 and XY-C1 #52951683821 were pending at last poll; inspect the new source commit's exact runs.
- Local tests and hardware validation are not claimed. Frozen backup `backup/pre-plugin-overhaul-2026-11-14` remains `72f4f157a084f8184b9597ca5bf334b8080e5807`; PR #1 remains closed/unmerged.

## Previous continuation status — 2026-12-31

Startup recovery was completed once. Only `main` is authorized. Frozen backup `backup/pre-plugin-overhaul-2026-11-14` remains `72f4f157a084f8184b9597ca5bf334b8080e5807`; never modify it. PR #1 remains closed/unmerged.

Current `main` before this hardening slice: `c18efc969e24edc75e2a1addee530e9956f5fbf1`. The absolute ROMFS daemon path is `/usr/bin/bin_mentohust`; the process identity remains `bin_mentohust`. On this parent, MentoHUST path regression #52951421046 and Legacy wrapper #52951420956 PASS, as do AI handoff, workflow-size guard, HTTPD, 802.1x and all listed MiniUPnP runs (12 completed PASS total). Process inventory regression #52951421011 and process lifecycle inventory #52951420949, USB storage #52951420960, and XY-C1 #52951421136 were still in progress at last poll.

The prior `100848ad...` process workflow failure was a fixture mismatch: the auth-client NVRAM harness lacked the fixed ROMFS binary, so the production wrapper correctly returned 127 before the injected NVRAM failure could return 47. The first fixture-repair commit used a production environment override to exercise preflight failures. This slice removes that override so daemon selection is immutable, while using test-only wrapper copies with temporary executable paths in both test harnesses. It retains absent, directory and non-executable preflight cases.

No local checkout/runtime is available: local shell/Python tests NOT RUN. No physical router/hardware validation is claimed.

## Latest continuation handoff — 2026-12-31 (pin MentoHUST production executable path)

- Parent: `c18efc969e24edc75e2a1addee530e9956f5fbf1`; this atomic slice hardens the executable path and test fixtures only.
- Production `trunk/user/mentohust/scripts/mentohust.sh` once again hard-pins `/usr/bin/bin_mentohust`; the environment variable override has been removed to prevent inherited environment from selecting a different executable.
- Host tests create a temporary executable and a private copy of the wrapper with only the literal ROMFS path replaced. The three negative tests still exercise missing, directory and non-executable paths and require status 127 before config publication or daemon launch. The auth-client NVRAM regression now uses the same isolated-copy method.
- `scripts/check_mentohust_binary_path.py` asserts the fixed production path and both test-fixture contracts. Its workflow triggers when either fixture changes. The legacy-wrapper checker also requires the private-copy fixture.
- Parent exact-head Actions: 12 completed PASS including the MentoHUST and Legacy wrapper workflows; process inventory regression, process lifecycle, USB hotplug and XY-C1 were in progress at last poll. Inspect exact-head Actions for this commit; do not assume pending parent jobs passed.
- Next after exact-head CI: continue the targeted `init_bridge()` / switch VLAN + WAN PHY readiness handoff review, which is the next item recorded by the prior handoff. Do not repeat the completed OpenSSH lock/start review or startup/backup recovery.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14` remains `72f4f157a084f8184b9597ca5bf334b8080e5807`; PR #1 remains closed/unmerged.

## Previous continuation status — 2026-12-31

Startup recovery was completed once. Only main is authorized. Frozen backup backup/pre-plugin-overhaul-2026-11-14 remains 72f4f157a084f8184b9597ca5bf334b8080e5807; do not touch. PR #1 remains closed/unmerged.

Current main parent: fce9da9f1a3547dba895ae2ff20600b3cd128330. Source SHA 36a98961d8f049994fae10322a2064603c9ecd88 has 17/17 exact-head Actions PASS, including PPPoE, WAN route/teardown/DHCP, process inventory, VPN, IPv6, 802.1x, MiniUPnP, HTTPD, AI handoff and XY-C1 build/TRX verification. Artifact id 18323437387 (13,083,258 bytes). This is CI evidence, not physical router validation.

No local checkout/runtime is available; local shell tests NOT RUN. The MentoHUST-specific workflow added in this commit is pending exact-head Actions.

## Latest continuation handoff — 2026-12-31 (MentoHUST executable path hardened)

- Parent: fce9da9f1a3547dba895ae2ff20600b3cd128330. Main only; do not repeat startup/backup/PR recovery.
- Package Makefile installs the daemon at /usr/bin/bin_mentohust. BusyBox start-stop-daemon sets startas=execname and calls execvp(startas, argv), so the previous relative bin_mentohust depended on inherited PATH.
- Script now separates mentohust_process_name=bin_mentohust (used for procfs/comm lifecycle identity) from mentohust_binary=/usr/bin/bin_mentohust (used by start-stop-daemon -x). It verifies the installed path is a regular executable after the already-running check but before generating or publishing config credentials.
- Added scripts/check_mentohust_binary_path.py and .github/workflows/mentohust-binary-path.yml to guard the ROMFS destination, launch path, process identity, preflight order, BusyBox execvp semantics and RC caller. Local sh/checker execution NOT RUN here; exact-head workflow pending.
- Next: inspect this SHA's workflow. On PASS, continue OpenSSH func_start idempotence/concurrency and process identity; on FAIL, inspect logs and repair.
- Frozen backup backup/pre-plugin-overhaul-2026-11-14 remains 72f4f157a084f8184b9597ca5bf334b8080e5807; do not touch. PR #1 remains closed/unmerged.

## Previous handoff — 2026-12-31 (PPPD regular-file preflight)

- Current main parent: `2a2b45087791eed3740fe52c36707062bf79e764`; this commit strengthens the absolute PPPD check to require both a regular file and execute permission, with a directory-path regression (result SHA: THIS COMMIT).
- Normal PPPoE-MWAN startup now validates `/usr/sbin/pppd` with `-f` and `-x` before checked NVRAM reads and destructive old-session cleanup. Cleanup-only remains before the check.
- Tests cover absent PPPD, executable-directory path, preservation of old macvlan and credentials on normal-start preflight failure, and successful cleanup-only operation with PPPD absent. Source contract asserts the order and test labels.
- Exact parent `2a2b45087791eed3740fe52c36707062bf79e764`: PPPoE #52922148773 PASS; WAN DHCP #52922148850 PASS; WAN route #52922148744 PASS; Process #52922148908 PASS; AI handoff #52922148819 PASS. XY-C1 #52922148788 still `in_progress` at last poll. Check exact-head Actions for THIS COMMIT.
- Older 8bee checker-fix exact WAN route #52921873174 PASS; its XY-C1 #52921873194 was still running. The earlier 6f run had PPPoE #52921607517 and WAN DHCP #52921607285 PASS; WAN route failed from stale checker label, corrected in 8bee.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14` remains `72f4f157a084f8184b9597ca5bf334b8080e5807`; do not modify. PR #1 remains closed/unmerged.
- No local test runtime, shell/C test, firmware/TRX build artifact or hardware/router validation is claimed.
- Next: poll exact-head PPPoE, WAN DHCP, WAN route, Process and XY-C1 Actions; inspect any failures. Continue separate PPPoE-MWAN lifecycle review; do not re-audit the completed peer inventory and PPPD preflight fixes.

## Previous handoff — 2026-12-31 (PPPD preflight fixture correction)

- Current main before this test-only commit: `c92cb0aed8619aac389f4ce658aeaba3f71e697e`; this commit corrects the test fixture newline and covers cleanup-only operation while PPPD is missing (result SHA: THIS COMMIT).
- Production preflight `c92cb0aed8619aac389f4ce658aeaba3f71e697e`: normal `mwan.sh` checks executable `/usr/sbin/pppd` before checked NVRAM reads or deleting old macvlans/options. Cleanup-only branch remains before the PPPD check.
- Test fixture issue found before CI result: the new line wrote two literal backslashes, causing the file-content comparison to fail. Corrected to one newline escape. Added a test to hide the fixture PPPD, preserve old state on normal-start failure 127, then successfully remove the stopped-session interface/options in cleanup-only mode without NVRAM or PPPD.
- Source-contract checker now requires both assertions. Check exact-head Actions for THIS COMMIT.
- Previous checker fix `8beec75e1c11f5de2a8229ba9bb444472c884c55`: WAN route #52921873174 PASS; AI handoff #52921873206 PASS; MiniUPnP SSDP M-SEARCH #52921873246 PASS; other MiniUPnP jobs #52921873192/#52921873179/#52921873149/#52921873148 PASS. XY-C1 #52921873194 was still in progress at last poll.
- On `6f32c20c...`: PPPoE multi-WAN #52921607517 PASS, WAN DHCP #52921607285 PASS, Process #52921607333 PASS, AI handoff #52921607268 PASS, MiniUPnP and 802.1x runs listed in dev_log PASS. WAN route #52921607215 failed only due to stale checker label, corrected in 8bee.
- On prior `787f0a...` the CI fail was only the obsolete duplicate test expecting partial route policy; removed in 6f32.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14` remains `72f4f157a084f8184b9597ca5bf334b8080e5807`; do not modify. PR #1 remains closed/unmerged.
- No local checkout/test runtime, local shell/C test, firmware/TRX build result or router/hardware result is claimed.
- First action next: poll exact-head PPPoE, WAN DHCP, WAN route, Process and XY-C1 runs for this commit; inspect any failed step logs. Then continue independent PPPoE-MWAN lifecycle audit without repeating completed peer inventory or PPPD preflight work.

## Previous handoff — 2026-12-31 (PPPoE-MWAN PPPD preflight)

- Current main base before this commit: `8beec75e1c11f5de2a8229ba9bb444472c884c55`; the current logical slice preflights the absolute `/usr/sbin/pppd` binary before NVRAM reads and destructive PPP session cleanup (result SHA: THIS COMMIT).
- New source change in `trunk/user/pppoe/mwan.sh`: after the cleanup-only branch and generic required applet checks, normal startup now requires `-x /usr/sbin/pppd` or returns 127 before old macvlan interfaces/options are removed. Cleanup-only remains usable without PPPD.
- Regression in `trunk/user/pppoe/tests/mwan_lifecycle.sh`: hide the fixture PPPD binary; require status 127, no command/NVRAM side effects, and preservation of old macvlan and credential-bearing options file. Restore the fixture binary before subsequent tests.
- Added `scripts/check_pppoe_mwan_status.py` source contract for this ordering. Check exact-head WAN route, WAN DHCP, PPPoE multi-WAN and XY-C1 Actions for THIS COMMIT.
- Immediately preceding checker repair `8beec75e1c11f5de2a8229ba9bb444472c884c55` updates the route lifecycle contract from the retired test label to the new fail-closed peer inventory regression and asserts the guard's position before first route publication. At last poll, XY-C1 run #52921873194 was in progress; WAN route #52921873174 and multiple other jobs were queued. Verify their exact outcomes.
- On source/test SHA `6f32c20c14dd916628ab61b5586be75112dafa29`: PPPoE multi-WAN #52921607517 PASS; WAN DHCP callback #52921607285 PASS; Process inventory #52921607333 PASS; AI handoff #52921607268 PASS; MiniUPnP UDP #52921607376 PASS; MiniUPnP NFQUEUE #52921607271 PASS; 802.1x #52921607287 PASS. WAN route #52921607215 failed only because its checker retained the obsolete test label; this was updated in 8bee.
- Earlier checker fix `6e9b3967af3d13a37a9aab2fd482561c8c9a05fd`: Process #52921123950, HTTPD #52921123900, LLTD #52921123936, Service ESRCH #52921123941 all PASS.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14` remains `72f4f157a084f8184b9597ca5bf334b8080e5807`; do not touch. PR #1 closed/unmerged.
- No local checkout/test runtime, local shell/C tests, firmware/TRX result or hardware result available; use exact-head Actions only.
- Next: poll exact-head Actions; resolve any real failure from its job logs. Continue PPPoE-MWAN launch/cleanup review after this preflight slice, without repeating earlier audits.

## Previous handoff — 2026-12-31 (PPPoE-MWAN checker contract repair)

- Current development branch is `main`; this atomic checker/docs commit is based on `6f32c20c14dd916628ab61b5586be75112dafa29` (result SHA: THIS COMMIT).
- Source fix `787f0a905c54883ab1f1f17414b445cdb42b2416`: `detect.sh` fails closed after probing all peers if any still-present PPP interface cannot be inspected. No new private routes, fwmark selectors, classifier or NAT policy is emitted for an incomplete snapshot.
- Test repair `6f32c20c14dd916628ab61b5586be75112dafa29` removed an obsolete duplicate test that expected the now-forbidden partial policy. Exact-head results on `6f32c20c...`: PPPoE multi-WAN #52921607517 PASS; WAN DHCP callback #52921607285 PASS; Process lifecycle inventory #52921607333 PASS; AI handoff #52921607268 PASS; MiniUPnP UDP #52921607376 PASS; MiniUPnP NFQUEUE #52921607271 PASS; 802.1x #52921607287 PASS. WAN route #52921607215 failed only because `scripts/check_pppoe_mwan_status.py` still expected the old removed test label, after the new source regression passed. Its checker contract has now been updated and strengthened; check exact-head Actions on THIS COMMIT.
- XY-C1 Firmware Validation #52921607270 was still `in_progress` on `6f32c20c...` at last poll. Recheck its exact outcome and job logs. On prior `787f0a...`, XY-C1 had reached the PPPoE regression but failed on the duplicate stale test, not on a reported compiler error.
- Earlier exact-head Process and HTTPD checks on checker-only SHA `6e9b3967...`: Process #52921123950 PASS, HTTPD #52921123900 PASS, LLTD #52921123936 PASS, Service lifecycle ESRCH #52921123941 PASS.
- On source SHA `dbef5c22...`: WAN DHCP #52920518881 PASS, Process inventory #52920518866 PASS, NVRAM audit #52920518856 PASS. XY-C1 #52920519113 and Wireless DBDC #52920519099 were still in progress at last check; recheck exact IDs.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14` remains `72f4f157a084f8184b9597ca5bf334b8080e5807`; do not modify. PR #1 remains closed/unmerged.
- No local checkout or local test runtime is available. No local shell/C tests, firmware/TRX result or hardware result is claimed.
- Next: poll exact-head WAN route, WAN callback, PPPoE-MWAN, Process and XY-C1 workflows for this checker commit; address any real failures by logs. Then continue the separate PPPoE-MWAN startup preflight/lifecycle audit.

## Previous handoff — 2026-12-31 (PPPoE-MWAN regression repair)

- Live development branch: `main`; source/test base before this commit `787f0a905c54883ab1f1f17414b445cdb42b2416`; this commit removes two stale duplicate assertions in `trunk/user/pppoe/tests/detect_status.sh` (result SHA: THIS COMMIT).
- Source fix `787f0a905c54883ab1f1f17414b445cdb42b2416` is sound against its focused new regression: the first `FAIL_PPP0` case passed in both PPPoE multi-WAN #52921333389 and WAN DHCP callback #52921333261. Both Actions then failed later at a second duplicate legacy case still expecting PPP1's address to be installed into routes after PPP0's probe failure. That old expected behavior contradicts the fail-closed source change. The duplicate legacy `FAIL_PPP0` and absent-PPP1 cases have been removed; the earlier stronger test remains.
- Parent Actions #52921333389 (PPPoE multi-WAN) and #52921333261 (WAN DHCP callback) are FAIL due only to the duplicate stale assertion described above. Recheck corresponding runs for this test-only repair SHA and inspect complete results.
- Current SHA `787f0a905c54883ab1f1f17414b445cdb42b2416` other Actions at last poll: Process inventory #52921333260 in progress; XY-C1 Firmware Validation #52921333204 in progress; multiple unrelated MiniUPnP and lifecycle jobs queued/in progress. Older checker predecessor #52921123950 remains pending. LLTD #52921123936, Service lifecycle ESRCH #52921123941 and HTTPD #52921123900 passed on checker-only SHA `6e9b3967...`.
- Prior source SHA `dbef5c22...`: WAN DHCP callback #52920518881, Process inventory #52920518866, and NVRAM audit #52920518856 passed; XY-C1 #52920519113 and DBDC #52920519099 remained in progress at last poll. Continue checking exact SHA; do not transfer build evidence.
- PPPoE-MWAN source fix details: after probing all configured peers, `detect.sh` now exits on a still-present peer probe error before publishing any new private route, fwmark selector, classifier or NAT rule; refreshes cache and preserves first error. Consolidated test verifies PPP1 still probed, error 44 preserved and policy remains unpublished.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14` remains `72f4f157a084f8184b9597ca5bf334b8080e5807`; never update. PR #1 remains closed/unmerged.
- No local checkout, shell/C tests, firmware/TRX build or hardware test was performed. All test claims must be tied to exact-head Actions.
- First action for the next continuation: resolve this commit SHA and poll exact-head PPPoE multi-WAN, WAN DHCP, Process and other Actions; fix any real failure by its own log. Then continue remaining PPPoE-MWAN launch/cleanup review without re-auditing the completed peer-inventory fix.

## Previous handoff — 2026-12-31 (PPPoE-MWAN incomplete-inventory guard)
## Previous handoff — 2026-12-31 (PPPoE-MWAN audit)

- Current `main` before this documentation checkpoint: `cdce75fcdb4eca4cd2bf42c9140d491e65bfb3f1`; latest production-source commit remains `a9e8c71fe15a44ed92b7652332ba5fd1ceaf5df7`.
- Exact-source Actions on `a9e8c71fe15a44ed92b7652332ba5fd1ceaf5df7`: WAN DHCP callback #52919387239 PASS (includes compiled and executed PPP IPv4 callback publication regression); NVRAM transaction boundary audit #52919387238 PASS (all 24 job steps); Process inventory #52919387180 PASS; HTTPD #52919387173 PASS; AP/router #52919387188 PASS; workflow-size #52919387226 PASS; AI handoff #52919387248 PASS.
- Still running at this checkpoint, exact same source SHA: XY-C1 Firmware Validation #52919387179 and Wireless DBDC production cross-build #52919387121. Both were last observed `in_progress`, with no failure recorded. Recheck their exact run IDs; do not infer L3 or DBDC success.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14` remains `72f4f157a084f8184b9597ca5bf334b8080e5807`; do not modify it. PR #1 remains closed/unmerged.
- Continued read-only PPPoE-MWAN inspection: `trunk/user/pppoe/detect.sh` owner-tagged process lock/recovery guard, iptables-save rule tokenization and exact comment ownership, reserved policy-table discovery, route flush-before-rule-delete ordering, rollback/retry behavior; `mwan.sh` and `net_ppp.c` private options staging, partial-start rollback/callback fence, 0600/root-owned options/PID-file identity validation, and PPPD start verification. Existing fault-injection tests cover command failures, cleanup retry, stale/orphan tables, PID reuse/live owner, invalid NVRAM and address handling. No additional production defect was confirmed, so no source patch was fabricated.
- This continuation performed remote source inspection only. No local checkout/runtime is available; no local tests, local C compile, firmware/TRX/MIPS build, or physical-router test was performed. The CI PASS claims above are only the named exact-SHA Actions.
- First action for the next GPT: recheck XY-C1 #52919387179 and DBDC #52919387121 for source SHA `a9e8c71fe15a44ed92b7652332ba5fd1ceaf5df7`; then continue source review of the PPPoE-MWAN callback/lifecycle interaction and the remaining `mwan.sh` launch/cleanup failure boundaries. Only implement a concrete reproduced or source-proven defect with a focused regression.

## Previous handoff — 2026-12-31 (PPP IPCP endpoint validation)

- Live development branch: `main`; latest source commit: `a9e8c71fe15a44ed92b7652332ba5fd1ceaf5df7` (parent `c7eeb05926f126eb1073b329cf5309f68241c372`).
- Confirmed defect fixed: PPPD IPCP `IPLOCAL` / `IPREMOTE` values were checked only for IPv4 syntax/nonzero, then configured on the WAN interface and published to NVRAM. This admitted class-zero, loopback, multicast and class-E literals. `ppp_wan_ipup_apply_address()` now requires `wan_ipv4_literal_is_usable_unicast()` for both endpoints before any interface or NVRAM side effect. Private and link-local unicast remain valid.
- Regression adds invalid endpoint cases for `0.1.2.3`, `127.0.0.1`, `224.0.0.1`, `240.0.0.1`, and `255.255.255.255` in both local and peer positions, verifies no callback side effects, and confirms link-local IPCP values remain accepted.
- Exact-source WAN DHCP Actions run #52919387239 completed SUCCESS. Its “Compile and run PPP IPv4 callback publication regression” step completed SUCCESS; the entire `wan-dhcp-callback` job completed SUCCESS. The workflow also completed all its later PPP callback, DHCPv6 and LAN DHCP checks.
- Other exact-source Actions at this checkpoint: HTTPD #52919387173 PASS; Process inventory #52919387180 PASS; workflow-size #52919387226 PASS; AP/router #52919387188 PASS; AI handoff contract #52919387248 PASS. XY-C1 #52919387179, Wireless DBDC #52919387121, and NVRAM audit #52919387238 were still IN_PROGRESS. No failure was observed. Recheck these exact SHA runs before making any L3 claim.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14` remains `72f4f157a084f8184b9597ca5bf334b8080e5807`; do not modify it. PR #1 remains closed/unmerged.
- No local checkout was available. Do not claim local C compilation, firmware/TRX/artifact validation, MIPS runtime, or router/hardware testing. The C regression was compiled and run by the exact-source GitHub Actions job above.

## Current source task / next actions

1. Poll the three still-running exact-source Actions listed above. Investigate any genuine FAIL by its own job logs; do not treat PENDING as failure or infer results from another SHA.
2. Continue the partial PPPoE-MWAN / multi-WAN policy-routing slice from the current source. The PPP ip-up trust boundary is now covered; do not re-audit the fixed IPCP endpoint validation. Look for a concrete remaining failure/rollback/identity defect, implement only when evidenced, and add a focused regression.
3. Keep the current firmware boundary honest: XY-C1 L3 requires successful Build, TRX verification and artifact upload on the same production source SHA. Wireless DBDC and physical-router L4 are separate evidence.

## This session's source commit

- `a9e8c71fe15a44ed92b7652332ba5fd1ceaf5df7`: `fix(ppp): reject non-unicast IPCP WAN endpoints`.
- Atomic source/test/workflow tree contains exactly:
  - `trunk/user/rc/src/ppp_wan_ipup_policy.h`
  - `trunk/user/rc/src/tests/ppp_wan_ipup_policy.c`
  - `.github/workflows/wan-dhcp-callback-stability.yml`
- Commit was created from complete blobs/tree and moved `main` with non-force expected-SHA update. No per-file intermediate commits and no backup-branch mutation.

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`; default/development branch `main`.
- Current parent before this continuity checkpoint: `b449a6c82704f5d6653349dce502726d2c9d003c`; its tree SHA was `b722842ecad679086d137e9edea59912345ddcbf`.
- Production source baseline includes the multi-WAN PPPD exact `argv[2]` identity validation and the IPv6 PPP teardown generation fence documented below. This checkpoint adds continuity records only.
- Canonical continuity files: `SESSION_HANDOFF.md`, `REFACTOR_ROADMAP.md`, root `dev_log.md`.

## Active task — Firewall / NAT / Netfilter

Continue the partial Firewall/NAT/Netfilter roadmap slice from the live production source. The current core restore path uses table snapshots, reverse-order rollback, persistent snapshot cleanup tracking, private rule-file staging, lifecycle serialization around `start_firewall_ex()`, checked rp_filter snapshot/compare-and-restore, and private hook staging.

This session reviewed the transaction state machine, snapshot file helpers, rule-file creation/flush/cleanup, hook staging/cleanup registry, lifecycle lock, rp_filter policy, and the boot default-table restore callers. No new production defect was confirmed, so no product-source change was made. Do not invent a code change merely to create a commit.

Relevant live source blobs at the reviewed parent:
- `firewall_ex.c`: `01ca66630514fa95935fd940274832d1eacfc6eb`
- `firewall_restore_transaction.h`: `b4a1476e9682713df4de086c8134cd1ae081efe8`
- `firewall_snapshot_file.h`: `b557af82139bbe414a7718e4ad9ff50f8ece7231`
- `firewall_rule_file.h`: `0e90c23e554d48fcee04848c38cf88ea870ffa8a`
- `firewall_hook_file.h`: `fc88a354a0f6308f8cef573bbf57a38e05fec0ee`
- `firewall_lifecycle_lock.h`: `64cc73555f45186a5af1cda9ab139549ff4ed849`
- rp_filter policy/test were inspected; exact production code includes guarded interface presence, a complete 0..2 parser, compare-and-restore, and fail-closed forwarding behavior.

## Exact first action for the next GPT

1. Fetch live `main` and inspect push-triggered Actions for that exact SHA; never assume it is still `b449a6c82704f5d6653349dce502726d2c9d003c`.
2. Continue the Firewall/NAT/Netfilter audit at `firewall_ex.c`: verify the boot-time standalone default restores in `rc.c` remain sequenced safely against the locked full rebuild path, using actual call paths/process execution rather than assuming an unproven race. Then continue any remaining unreviewed firewall rule/hook call paths and implement only a concrete defect with a focused regression.
3. Use the established atomic Git data transaction for any multi-file fix; update the dev log and this handoff with actual tests and exact-SHA Actions. Pending runs do not block independent work.

## Verification boundary for this session

- The exact parent Actions listed above are observed as completed SUCCESS; this includes the Process inventory/lifecycle workflow that was previously pending/stale in the prior handoff.
- This session performed remote source inspection only. It did not run C host tests, a local firmware build, XY-C1 cross-build/TRX verification, or router/hardware tests.
- No new production-source defect was confirmed in the reviewed firewall slice; there is no product-source commit from this session.
- Next session must update this checkpoint only when task, SHA, validation boundary, blocker, or first action materially changes.

## Prior production fix — PPP IPv6 teardown

`ipv6down_main()` first validates the PPP callback's generation token while holding the PPP session-state lock. It then used to check the current global `ip6_wan_if` selector and return without teardown if the current config no longer selected PPP. The selector is mutable and may already describe the next WAN config, while the authenticated callback still belongs to the old PPP generation. That early return could strand the old IPv6 runtime state.

Removed only the down-callback selector gate. After a valid callback-session admission, `ipv6down_main()` now always calls `wan6_down(ppp_ifname, unit)`; that teardown selects the persisted `ifname6` owner and probes interface presence before cleanup. The IPv6-up callback deliberately retains its checked selector read and fails closed when interface ownership is unknown; this change does not authorize stale callbacks because generation validation remains first.

The source-contract checker now requires the down callback order:
`ppp_wan_callback_session_enter()` → `wan6_down()` → resolver refresh,
and rejects any `is_wan_ipv6_if_ppp` gate in `ipv6down_main()`. It continues to require the checked selector gate for `ipv6up_main()`.

## Verification boundary — historical source SHA `7dca3a6df241cad5e7d86f29c060399325771268` (not current)

Completed successfully:
- IPv6 service-type checked-read #52893983153; job `ipv6-service-type` completed PASS. It includes the PPP WAN IPv6CP checked-read regression, IPv6 teardown optional-name regression, transactional IPv6 startup and DHCPv6 snapshots, IPv6 cleanup wait-status, and the integration source checker.
- WAN route operation status #52893983131; job `wan-route-status` completed PASS. All listed steps passed, including PPPoE relay checked-interface, DHCP route input/ownership, static-route teardown, WAN teardown selection, WAN/interface cache route flush, conntrack cleanup, WAN IPv6 identity/teardown, and result propagation.
- WAN DHCP callback #52893983266; job `wan-dhcp-callback` completed PASS. Includes DHCPv6 callback generation/stop fencing, PPP callback state-file locking/atomic publication, PPP IPv4 publication, WAN IPv6 identity/teardown and callback-order regressions.
- Process lifecycle inventory #52893983189, Process inventory/lifecycle fail-closed #52893983441, NVRAM transaction audit #52893983093, VPN server lifecycle #52893983235, PPP options file #52893983473, PPP option value policy #52893983167, HTTPD security #52893983141, AP/router checked-consumer #52893983245 also completed PASS on the exact same SHA.
- The latest run query returned 13 runs for this SHA: 11 completed success, 2 still running.

Still pending when last polled:
- XY-C1 Firmware Validation #52893983151; job `Cross-build XY-C1 firmware` was in progress. TRX verification and artifact upload had not completed.
- Wireless DBDC cross-build #52893983182; both JCG-Q10Pro / BOARD_MT7915_DBDC and JCG-836PRO / BOARD_MT7615_DBDC firmware builds were in progress. TRX verification and artifact upload had not completed.
- Pending is not PASS or FAIL. Poll those exact runs; inspect logs if either fails. No local host compilation was run directly in this session. No firmware/TRX/artifact success or physical-router L4 is claimed.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. This is a cross-conversation engineering handoff and every session MUST inspect the live repository state before ending, then reconcile the exact current source SHA and relevant Actions state.

Before context exhaustion, preserve the first actionable task, source SHA, test evidence and unresolved CI boundary. Use one atomic main commit for each logical source/test or justified documentation repair. Do not create a no-op commit. If the checkpoint facts and first action are already accurate, leave the file untouched. A relevant exact-head Action moving from PENDING to PASS/FAIL is checkpoint information and must be reconciled before handoff.

# Cross-session execution mandate

This repository is one continuous development stream across GPT conversations. Continue implementation rather than stopping at analysis or documentation. A pending Actions run is not a stop condition.

- One logical source/test task per atomic commit. For multi-file work, create every blob, create one complete Git tree, create one commit with the current main parent, and then update main using `force:false` and `expected_sha`.
- Never force-push, alter the frozen backup, or expose a multi-file half-commit. If expected-SHA update fails, inspect live main and rebuild against it; do not force.
- For each source or documentation commit, add a newest-first `dev_log.md` record with Beijing time, parent/result SHA (or THIS COMMIT), changed paths, defect/fix, tests actually run, exact Actions head SHA/status, remaining risks and next action.
- Keep `SESSION_HANDOFF.md` exact and actionable. Update in place only when task, SHA, validation boundary, blocker or first action materially changes. Do not chase documentation-only SHAs with repeated handoff commits. The checkpoint edit in this session is itself logged as THIS COMMIT; resolve its SHA during the next recovery.
- Preserve historical log records. Archive only when the development protocol's batch thresholds are reached; current `dev_log.md` is far below its 384 KiB early trigger and 512 KiB hard limit.
- Do not claim tests, local compilation, firmware artifacts, or hardware results that were not observed.

## Completed work to avoid repeating

- WAN PPP custom-option and TTY command-option hardening is closed; validation blocks unsafe TTY command hooks/transport overrides while allowing normal LCP tuning. See historical `dev_log.md` entries.
- PPPoE-MWAN private route/rule ownership cleanup is closed with exact XY-C1 firmware L3 evidence for its own source SHA; do not conflate that historical evidence with this checkpoint's code SHA.
- WAN DHCP remote-listener readiness, WAN route result/ownership checks, IPv6 SIT endpoint-route ownership and startup/teardown status policies have dedicated prior regression suites. The current session inspected their relevant call paths without confirming another defect.
- Process lifecycle ESRCH rescan, networkmap partial-ESRCH refresh, PID 1 startup errno propagation and the other work recorded in `dev_log.md` remain historical completed slices; do not reimplement them absent new failing evidence.

## Historical PPP custom-option checkpoint

WAN custom options reject TTY channel execution hooks (`init`, `connect`, `disconnect`, `welcome`, `pty`) and transport overrides (`notty`, `socket`). The scope is the WAN custom-options writer; serial/USB modem option files do not use that validator. Regressions include bare and key-value spellings, quoted fragments reassembled by PPPD `getword()`, and allowed ordinary LCP tuning. This task is closed; detailed source/Actions history remains in `dev_log.md`.
