## 2026-12-31 — Make C function extraction ignore comments and literals

- A WAN route source checker reported an unterminated-function error while extracting `start_wan_internal()`. Updated the affected checker helper(s) to count braces only in C code, ignoring braces inside strings, character literals and line/block comments. This preserves the same extracted function contract and avoids false parser failures from non-code text.
- The exact affected checker files were identified programmatically from the `unterminated function` diagnostic; no production C source changed in this parser repair.
- Exact-head WAN route/DNS checks must confirm the parser fix. No local test execution is claimed.

## 2026-12-31 — Align checked WAN configuration contract with preflight snapshot

- WAN startup now reads route mode, protocol, interface and physical MTU through one checked NVRAM snapshot before the unit loop and before WAN side effects. The exact-head `check_wan_dns_read_status.py` failure retained an older requirement for physical WAN configuration to be read by the prior getter path.
- Updated that source contract to require the preflight snapshot call and its MTU/interface/protocol fields, preserving the checked-read requirement while matching the single-generation design.
- Static validation of the fetched source confirms one snapshot declaration and the preflight/read fields; this is not a substitute for CI. The relative shared-header include correction and this contract change still need exact-head Actions.

## 2026-12-31 — Make WAN AP-mode policy include self-contained for host tests

- The exact-head WAN IPv4 startup policy compile failed because the host test compiler could not resolve `ap_mode_read_policy.h` from `trunk/user/rc/src/wan_ipv4_startup_snapshot_policy.h` using the test's narrower include search path.
- Changed the header to include the shared policy by a path relative to its own location (`../../shared/src/ap_mode_read_policy.h`). This avoids depending on a caller-specific `-I trunk/user/shared/src` flag and keeps production/test consumers resolving the same helper definitions.
- This is a compile-path fix only; exact-head WAN IPv4, WAN callback, WAN route and XY-C1 Actions must validate it. No local compile is claimed.

## 2026-12-31 — Repair WAN snapshot host regression and exact-SHA source contracts

- Exact b788485 WAN DHCP callback #53065938941 reached the WAN startup snapshot policy compile and failed because its standalone host command omitted the shared include root, even though the production header correctly includes shared `ap_mode_read_policy.h`. Added `-I trunk/user/shared/src` to that test compile command and direct unit assertions for bridge/router parsing, missing-key compatibility, read failures and snapshot mismatch.
- Exact b788485 WAN route #53065938908 passed the preceding NAT, PPP demand and DNS/manual-mode checks, then failed because the final source assertion still required a per-unit snapshot read. Updated it to require the actual one-time unit-0 preflight read.
- Exact b788485 AI handoff #53065938905 exposed that the durable handoff used different wording for the required one atomic main commit rule. Updated the checkpoint with the exact canonical phrase and current run states.
- No production C changes in this repair. No local compiler is available; exact successor-SHA push Actions are required. XY-C1 #53065938918 and Process inventory #53065938915 were pending at last inspection; no L3 or L4 result is claimed.
- Commit: THIS COMMIT (resolve SHA on next recovery).

## 2026-12-31 — Align WAN and VPN source checkers with refactored startup APIs

- The WAN startup implementation now reuses one function-scope configuration snapshot read before side effects, but the interface-name and modem status checkers still looked for the removed per-unit read. Updated those assertions to require `wan_ipv4_startup_snapshot_read(0, &startup_snapshot)`.
- The WAN PPP launch wrapper now requires `expected_ifname` and forwards it through the lifecycle-locked helper. Updated the VPN lifecycle source contract to verify that argument and the early null/empty-interface rejection before unit validation and lock acquisition.
- These were checker-only causes observed on exact d237e8c: WAN DHCP callback #53065319711; WAN route #53065319712; VPN lifecycle #53065319463; USB modem #53065319728; Firewall Startup #53065319697; Process lifecycle #53065319645; XY-C1 #53065319630. Relevant preceding C/policy regressions passed; XY-C1 stopped before the firmware build step. No production C changed in this milestone.
- No local checkout/compiler was available. Exact successor-SHA push Actions are required; no L3 firmware or hardware L4 result is claimed.

## 2026-12-31 — Fix WAN startup snapshot ownership and test literals

- Re-inspection of exact d237e8c source found a serious shadowing bug: start_wan_internal() had the correctly initialized function-scope startup_snapshot, but the existing WAN loop still declared a second block-local snapshot with the same name. The loop therefore parsed an uninitialized tuple instead of the mode/config snapshot acquired before WAN side effects. Removed the inner declaration; the one function-scope object now serves both the early AP-mode gate and subsequent protocol parsing.
- Fixed four malformed '\\0' character constants in the new AP-mode/read-error policy tests; they must be the single-backslash C null character constant '\0'.
- Updated the WAN snapshot checker to assert exactly one declaration, one pre-loop read, no per-unit reread, and parse only after the loop begins. Updated the PPPoE manual-mode checker to expect the same preflight snapshot rather than a removed per-unit read.
- This repair is source/test/checker-only and is not yet validated by Actions. Exact-head WAN IPv4, WAN callback, WAN route and XY-C1 runs are required; local compiler is unavailable.

## 2026-12-31 — Fence WAN startup against a stale router-mode caller

- The boot path caches is_ap_mode before LAN/DNSMasq startup and later enters start_wan_internal() using that earlier branch. LAN and DNSMasq now each validate wan_route_x in their own configuration transaction, but start_wan_internal() previously performed TCP sysctl, callback-link, VLAN/WISP/IPTV, NAT/resolver and route setup before it read wan_route_x at all. A concurrent router→AP change could therefore allow stale WAN startup to proceed.
- Extended wan_ipv4_startup_snapshot with is_ap_mode and read wan_route_x first in the same transaction as WAN protocol/interface/MTU/PPP/IPoE configuration. When bridged, policy returns the AP-mode marker without reading WAN-only keys; when missing, the selector retains legacy router default. Read and transaction-close failures invalidate the whole snapshot.
- Hoisted the snapshot read to the top of start_wan_internal(), before wan_vars_reset_status handling and every WAN setup side effect. AP mode rejects the stale start with EAGAIN and propagates that status to the remote-service gate, preventing router-only VPN/UPnP listeners from being authorized by the caller's cached false Boolean.
- Added GNU89 policy cases for AP-mode WAN-key suppression, missing selector defaulting to router, and route-selector read failure closing/clearing the snapshot. Updated the dedicated WAN startup checker and embedded WAN callback/WAN route workflow assertions. No local compiler is available; exact-head Actions are the validation gate.

## 2026-12-31 — Fix integer/string ordering bug in LAN mode source contract

- Exact 139aae9 WAN DHCP callback #53064751736 passed the compile/policy suite and failed only in the embedded Python checker with `TypeError: '<' not supported between instances of 'int' and 'str'` at line 2252. The new assertion compared source offsets against the route-field token string instead of its offset.
- Converted the route-field token to `start_route_field_at = start_lan_compact.index(start_route_field)` before comparing all source positions. This keeps the intended ordering contract intact; no production C changed.
- Exact 139aae9 HTTPD Security #53064751704 PASS, 802.1x #53064751748 PASS, AI handoff #53064751696 PASS. XY-C1 on production SHA 8678ecf #53064353255 remains active in Build XY-C1; TRX/artifact pending.

## 2026-12-31 — Update WAN callback workflow for LAN mode-generation snapshot

- Exact 6ac21ce WAN DHCP callback #53064559020 compiled and passed the DHCP and LAN runtime/deconfig policy binaries, then failed the embedded workflow source assertion because it still expected lan_domain at identity_fields[2]. The production LAN snapshot now stores wan_route_x at index 2 and lan_domain at index 3.
- Updated the embedded assertion and strengthened it to require the selector field, router/AP counts, and selector parse/compare to occur after the transaction snapshot but before br0 address configuration. The workflow watches net_lan.c and its own YAML, so this correction will trigger a fresh exact-head run.
- Exact 6ac21ce HTTPD Security #53064559014 PASS and AI handoff #53064559025 PASS. XY-C1 #53064559039 is still running; no TRX/artifact result yet. The production SHA 8678ecf has DNSMasq lifecycle, AP-mode, handoff and process-inventory PASS; its XY-C1 build remains in progress at last poll.

## 2026-12-31 — Complete LAN deconfig checker index migration

- Exact-head e005fcde WAN DHCP callback #53064089104 passed the LAN DHCP runtime/deconfig policy binary, then failed the source checker at line 1482 because its remaining AP protocol field marker still expected identity_fields[3]. The LAN mode fence correctly inserted wan_route_x at index 2, so lan_proto_x is index 4.
- Updated the last stale protocol-field marker and its ordering contract to index 4. DNSMasq mode-generation fence commit 8678ecf has exact-head DNSMasq lifecycle PASS (#53064353122), AP-mode consumer PASS (#53064353086), AI handoff PASS (#53064353063), and process inventory PASS (#53064353068).
- Exact-head XY-C1 on 8678ecf #53064353255 remains in progress with Build XY-C1 active; TRX/artifact not yet completed. No L3 claim.

## 2026-12-31 — Fence DNSMasq startup against stale AP/router mode

- LAN startup now verifies its caller-selected mode against wan_route_x in the LAN identity transaction, but DNSMasq can be started later from the same cached caller Boolean. Its own DHCPv4/DHCPv6/static-host startup transaction previously omitted wan_route_x, leaving a gap where a concurrent mode change after bridge setup could publish dnsmasq configuration using the old mode.
- dnsmasq_startup_nvram_snapshot_read() now captures wan_route_x and compares it with is_ap_mode inside the same transaction that captures DHCP, IPv6 and static-host settings. A mode drift returns EAGAIN and clears all output snapshots; a backend read failure is propagated and the transaction is still closed. Missing wan_route_x retains the legacy router-mode default.
- Added GNU89 policy regressions for both mismatch directions, matching AP mode, missing router default and mode-read failure/transaction cleanup; expanded the DNSMasq source checker to enforce transaction and call ordering. Local compilation is unavailable; dnsmasq-lifecycle Actions on the exact commit are the test gate.

## 2026-12-31 — Finish aligning the LAN DHCP snapshot checker index

- Exact-head aa6f504 AP/router mode regression #53063928804 passed both its GNU89 policy binary and AP/router source-contract checker.
- Exact-head WAN DHCP callback #53063928730 passed the LAN DHCP runtime/deconfig policy binary and earlier array/index checks, then failed on one redundant legacy assertion still expecting lan_dns2 at index 6. Updated this final assertion and its ordering check to index 7, matching the eight-entry snapshot with wan_route_x at index 2. Product source unchanged.
- Exact-head XY-C1 #53063928762 remained in progress at last poll; Build/TRX/artifact had not started yet. The current checker-only correction will run on the next SHA.

## 2026-12-31 — Refresh LAN snapshot checker contracts for the mode fence

- Exact 7086 AP-mode consumer run #53063670319 passed the compiled AP-mode policy test, then failed because the checker compared un-compacted multiline C calls as single-line strings. Normalized the LAN startup body for call/order assertions.
- Exact 7086 WAN DHCP callback #53063670514 passed the LAN DHCP runtime/deconfig policy binary and failed only at the old source contract requiring a 7-element snapshot array with AP fields at indexes 2–6. The newly added router-mode selector makes the array size 8, uses index 2 for `wan_route_x`, shifts AP fields to 3–7, and uses counts 3/8. Updated the checker to this actual source contract; no product code changed in this correction.
- Exact-head AP-mode, WAN DHCP, WAN route and XY-C1 Actions on the replacement SHA must validate the corrected contracts.

## 2026-12-31 — Make the LAN mode policy dependency explicit

- Follow-up build review found `net_lan.c` used `rc_ap_mode_read_status()` and the new snapshot comparison helper through transitive includes. Added the direct `ap_mode_read_policy.h` include so the dependency remains explicit and robust to unrelated header changes.
- Reordered the header comments so the legacy fallback contract documents its own helper. The production behavior and regression contract are unchanged; exact-head Actions remain the compile gate.

## 2026-12-31 — Fence LAN startup against a stale AP/router mode selection

- `rc.c` selects AP/router mode before bridge initialization and passes that Boolean into `start_lan()`. The LAN identity transaction previously captured IP/netmask and, for AP mode, domain/protocol/gateway/DNS, but not `wan_route_x`; a concurrent route-mode update could therefore make the branch choice disagree with the NVRAM generation that supplies the interface/resolver tuple.
- Added `wan_route_x` to the same transaction for both router and AP startup. `start_lan()` now parses the captured selector and rejects a mismatch with the caller's earlier mode using `EAGAIN` before `br0` IP configuration or dependent service activation.
- Extended the existing GNU89 AP-mode policy regression to cover both drift directions and Boolean normalization. The AP-mode checker now enforces snapshot/compare ordering before bridge activation. Exact-head AP-mode, WAN, HTTPD and XY-C1 Actions are the validation gate; no local compile is available.

## 2026-12-31 — Update WAN firewall recovery contract to the fenced PPP launch API

- Exact 47a4 XY-C1 host validation #53062652599 passed the WAN firewall UPnP refresh status checks, then failed `scripts/check_wan_firewall_status.py` because its three ordered-operation markers still expected `launch_wan_pppd(unit, wan_proto)`. The production call includes the original `wan_ifname` to enforce the PPP protocol/interface snapshot generation.
- Updated the three call markers to the three-argument API. This checker is already included in XY-C1, WAN DHCP callback, and WAN route path filters, so the new source-check contract will rerun on the next main SHA. No production C source changed.
- Exact 47a4 WAN DHCP callback #53062652722, HTTPD Security #53062652645, USB modem identity #53062652646, AI handoff #53062652819, Firewall Startup #53062652665 and workflow file-size guard #53062652697 PASS. XY-C1 is host-only and failed at the stale WAN firewall checker; Build/TRX/artifact were skipped. Process inventory #53062652682 remained in progress.

## 2026-12-31 — Normalize DHCP snapshot invocation tokens in the WAN route checker

- Exact-head 47a4 WAN route run #53062652760 passed the GNU89/ASan/UBSan policy suite through the XUPnPD regressions, then failed the source assertion `WAN DHCP must read dynamic-route intent in the transactional hostname/VCI option snapshot`. The cause was comparing a no-whitespace expected call against the spaced-normalized source body.
- Added a whitespace-free token stream for the snapshot invocation and `-O33/-O121/-O249` ordering checks, while leaving other source assertions on the readable spaced form. Exact new-SHA WAN route Actions are required.
- On 47a4, WAN DHCP callback #53062652722 PASS, HTTPD Security #53062652645 PASS, USB modem identity #53062652646 PASS, AI handoff docs #53062652819 PASS, Firewall Startup #53062652665 PASS, and workflow file size guard #53062652697 PASS. XY-C1 #53062652599 and Process inventory #53062652682 were still running at last poll. No firmware L3 claim.

## 2026-12-31 — Reconcile PPP launch interface contract and WAN snapshot checker

- Exact 84f072b WAN route run #53062288971 failed in `check_wan_vlan_setup.py` because generated `snprintf()` argument checks searched raw multiline source while the implementation's call spans lines. Updated the assertions to use the whitespace-compacted function body; route-add and IPTV checked-read requirements remain unchanged.
- Exact 84f072b HTTPD Security #53062288940 failed at an embedded assertion requiring the obsolete two-argument `launch_wan_pppd(unit, wan_proto)` call. Exact ancestor XY-C1 host regression #53061365504 failed in `check_modem_wan_start_status.py` at the same stale API expectation. The public launcher now takes `(unit, wan_proto, wan_ifname)` so it can fence PPP option publication against the expected interface generation. Updated both contracts and assert the wrapper validates and forwards `expected_ifname`.
- Added `scripts/check_wan_vlan_setup.py` to the WAN DHCP callback workflow's push/PR path filters so the shared DHCP snapshot contract change triggers that regression. No product C source changed; exact-head Actions on this replacement SHA are required.

## 2026-12-31 — Pin WAN DHCP route-option use after the snapshot gate

- Follow-up review of the new `check_wan_vlan_setup.py` contract found its route-option order check used an over-broad fallback token, which could not represent the actual `-O33/-O121/-O249` argument sequence. Replaced it with explicit ordered positions for all three options after `option_snapshot.request_dynamic_routes`.
- This is a checker-only correction to the just-published `1869e8f`; no product source changed. Exact-head Actions on the replacement SHA are still required.

## 2026-12-31 — Align DHCP snapshot source contracts with coherent startup generation

- Exact-head WAN DHCP callback #53061882117 reached its embedded source checker and failed because the checker expected the vendor-class selector to be tested before hostname sanitization; production code correctly builds the hostname argument before checking the vendor-class argument. Corrected the ordering contract to match actual execution.
- Exact ancestor WAN route #53061365481 failed only in `check_wan_vlan_setup.py`: it still required the old independent checked `dr_enable_x` read in `start_udhcpc_wan()`. The production path now includes dynamic-route intent in the same three-key transaction as hostname and vendor class. Updated the contract while retaining direct checked-read requirements for route-add and IPTV DHCP, plus the transaction missing/read/close-failure regression matrix.
- No product C source changed. Local checkout/compiler is unavailable; exact-head push Actions are required to validate both checker corrections.

## 2026-12-31 — Correct WAN DHCP source contract return-count expectation

- The first rerun after aligning the embedded WAN DHCP source contract passed the earlier checks but failed at the next source assertion: it expected one `return option_status`, while the safe key-format validation adds one early return for each generated NVRAM key plus the snapshot failure return (three total).
- Corrected the validation count to three. No runtime source change was needed; exact-head CI rerun remains the gate.

## 2026-12-31 — Update WAN DHCP workflow contract for atomic option snapshot

- Exact-head WAN DHCP workflow #53061224282 for `2f6b6208a6840f3db0cadae48ef1e30ee7927187` failed at its embedded source-contract step, not at compilation: the workflow still asserted the former two scalar hostname/VCI reads and two error gates. The new three-key transaction intentionally removes those getters and has one snapshot error gate.
- Updated the workflow contract to require generated `wanN_hostname`/`wanN_vci` keys, one `rc_wan_udhcpc_option_snapshot_read_with()` call, no independent hostname/VCI or dynamic-route getters, correct option-use ordering, and the success/missing/read-failure/close-failure regression matrix. Exact-head rerun is required.
- The separate `scripts/check_wan_dhcp_retry_intent.py` now has the same transactional option invariant. No local compile/test result is claimed.

## 2026-12-31 — Assert both identity fields are read before PPP generation mismatch rejection

- Exact 83a WAN route #53061150319 passed compilation but failed the new protocol mismatch regression: the test expected one text read, while the snapshot intentionally reads both protocol and interface before comparing the identity pair. Updated the assertion from one to two text reads, preserving zero integer option reads.
- Tightened `check_ppp_wan_options.py` to require both protocol- and interface-mismatch test cases to assert the two-read/no-option-read boundary. AI handoff docs #53061150336 passed on 83a; XY-C1 #53061150604 was in progress. Exact-SHA validation pending.

## 2026-12-31 — Snapshot WAN DHCP startup options in one NVRAM generation

- Found that `start_udhcpc_wan()` read unit hostname, vendor class and global dynamic-route request flag in three separate checked reads. A UI update between them could launch a client with an option tuple that never existed as one configuration generation.
- Added a single three-key `rc_wan_nvram_copy_snapshot()` policy for `wanN_hostname`, `wanN_vci` and `dr_enable_x`. Existing empty/missing defaults are retained; any read or transaction-close error clears the tuple and prevents udhcpc launch.
- Added success, each optional-key absence, each-key failure and transaction-close failure tests to the existing WAN NVRAM policy suite. Extended the retry-intent source checker to reject a return to independent scalar getters. Exact-head WAN DHCP Actions will provide regression results; no local compile/test or router result is claimed.

## 2026-12-31 — Fix PPP snapshot text reader argument forwarding

- The 791bd WAN route run #53060806797 failed at compile time: the new snapshot path called `ppp_wan_option_text_values_read()` with four arguments, omitting the existing `is_pptp` mode flag required by its five-argument declaration. The same compiler run also reported the invalid-mode test signature mismatch; that was corrected in follow-up f0a5e883a593087bc4d3f2c8703a03e66e3dfb85.
- Passed both `is_pppoe` and `is_pptp` to the text reader and updated the source checker to pin that forwarding. Exact-SHA WAN regression will verify the correction.

## 2026-12-31 — Complete invalid-mode PPP snapshot API migration

- Post-commit call-site audit found the invalid-mode regression still called `ppp_wan_option_config_snapshot_read()` without the new expected-interface argument. Updated it so all nine test calls use the current signature.
- Added a source-checker assertion for the migrated invalid-mode invocation and corrected a policy-header indentation issue.
- Parent source commit: `791bd2788ef655aae96954ab39bff3972019c6ea`; this follow-up's exact-SHA CI is pending.

## 2026-12-31 — Reject WAN PPP launch after protocol/interface generation changes

- Physical WAN setup uses an earlier `wanN_proto/ifname` snapshot; PPP options were read later without verifying identity still matched. A GUI edit could combine new PPP settings with an already-configured old link.
- Added first-read identity validation inside the PPP NVRAM transaction and passed the original `wan_ifname` through the locked launch. Mismatch returns EAGAIN before PPP option reads/session changes.
- Added changed-protocol/interface tests, transaction closure and output clearing. Exact-SHA verification pending.

## 2026-12-31 — Synchronize DNSMasq and PPPoE snapshot source contracts

- DNSMasq run #53059470452 on `9ff9928264581887d5de820d82edc0ef343714cd` reached its final source contract, then failed because the embedded Python helper locator searched for a literal backslash-n. Changed it to anchor on the actual `lan_up_manual_with_snapshot(char *lan_ifname, char *lan_dname,` signature; lock, resolver staging and rollback assertions remain against the delegated helper.
- AI handoff run #53059470496 on 9ff rejected `REFACTOR_ROADMAP.md` at 131185 bytes (limit 131072). Compacted long matrix/history rows and the WINS note; current roadmap is 129493 UTF-8 bytes.
- PPPoE-MWAN lifecycle #53059352105 PASS on source SHA `44492edefcd491baa9a1dd6b3d0715a5553f14f1`. XY-C1 #53059352055 passed PPPoE shell behavior and snapshot regressions but failed the old Python checker, which expected eight scalar `nvram get_checked` reads and omitted `base64`; Build/TRX/artifact were skipped. Updated the checker to pin the ordered eight-key `get_snapshot_checked` transaction, field decode order and base64 preflight.
- Exact 9ff Workflow File Size Guard #53059470424 PASS. Replacement-SHA DNSMasq, AI docs, PPPoE checker and XY-C1 Actions are pending; no firmware L3 or router L4 claim.

## 2026-12-31 — Update DNSMasq manual-LAN resolver source contract after snapshot extraction

- Exact SHA `a0b7eaaadf854975118b29bbffe2479a29fb5cf4` DNSMasq run #53059128333 passed the checked-option NVRAM regression, including the new strict WINS 0/1 parser tests. It failed later at the static daemon/RC contract because the checker still expected lock/route/resolver publication code inside `lan_up_manual()`.
- The live wrapper now snapshots `lan_gateway`, `lan_dns1` and `lan_dns2` in one transaction and delegates to `lan_up_manual_with_snapshot()`. Updated the workflow to assert wrapper validation/snapshot/delegation ordering separately from helper validation, lock, route, staging, rollback and errno behavior.
- This validation-contract correction is based on main `44492edefcd491baa9a1dd6b3d0715a5553f14f1`, which also contains the concurrent PPPoE-MWAN source slice. Exact-head DNSMasq, PPPoE-MWAN and XY-C1 results are pending; no local test or L3 claim.

## 2026-12-31 — Reject non-boolean DNSMasq WINS selectors

- Commit `a0b7eaaadf854975118b29bbffe2479a29fb5cf4` fixes a selector-domain mismatch: DNSMasq previously treated `wins_enable=2` or `-1` as enabled while Samba's shared WINS configuration rejects anything except 0/1.
- Added `dnsmasq_nvram_boolean_selector_status()` for WINS only; preserved the legacy generic integer-truth helper and its regression. Snapshot tests now use valid `wins_enable=1` and reject `2`, `-1` and malformed text while closing the transaction and clearing every output. The checker pins strict parsing and regression invocation.
- On exact SHA `a0b7eaa`, the GNU89/ASan/UBSan checked-option NVRAM C test passed in DNSMasq run #53059128333. That workflow subsequently failed at an unrelated stale manual-LAN wrapper source assertion; follow-up checker correction is committed separately. No firmware or hardware result is claimed.

## 2026-12-31 — Snapshot PPPoE-MWAN startup settings atomically

- Found a generation-mixing race in `trunk/user/pppoe/mwan.sh`: eight checked scalar reads for PPP sync/count, VLAN enable/ID, credentials and MTU/MRU could observe different NVRAM generations, producing a mixed configuration before replacing PPP sessions.
- Replaced them with one ordered eight-key `get_snapshot_checked` transaction. The helper validates exact field count/framing, decodes each base64 field (including the explicit empty-field marker), and fails closed before any interface/options mutation on transport or decoding errors. The base64 applet is now a preflight dependency.
- Updated the lifecycle fake-NVRAM to model one snapshot call; regressions inject failure for each individual key and malformed truncated, invalid-base64, empty-field and extra-field responses, asserting that existing interfaces/options survive and no network/PPPD side effects occur. Exact-head PPPoE-MWAN Actions are pending; no local shell test is claimed.
- This transaction guarantees one coherent configuration generation per helper invocation; it does not claim a single generation spanning RC preflight, PPPD teardown and the subsequent post-teardown launch invocation.
- Previous slice exact-head result: AliyunDrive WebDAV workflow #53058760437 passed on `07e52b9934210005bb2c774971d781e00586c296`, including the bundled MIPSel daemon CLI under QEMU. XY-C1 #53058760384 passed host validation on that test-only SHA but skipped Build/TRX/artifact; production L3 remains supported by `c4024957bcfe23c123b7425f11e4e04896ded3bc`.

## 2026-12-31 — Revalidate AliyunDrive disabled selector before stopping service
- Extended the regression mock to inject empty, invalid-base64 and multi-field replies for the one-key disable snapshot. Both `start_ald` and `restart_ald` must preserve the running daemon for all three malformed responses; the source checker pins that coverage. This test-only follow-up awaits exact-main Actions.

- Based on main `96b720ced0c7ba61c62ace3593560f6df97128da`, the AliyunDrive start/restart disabled branch trusted an earlier checked scalar read and called `ald_kill_unlocked()` without confirming that `aliyundrive_enable` was still disabled. A concurrent re-enable between the read and stop could therefore terminate a service against the current configuration.
- Added a one-field `get_snapshot_checked` revalidation immediately before both disabled stop paths. Malformed, unreadable, undecodable or changed snapshots fail closed and preserve the current daemon.
- Added lifecycle regressions for changed-to-enabled and unreadable disabled snapshots across both start and restart, plus source-contract enforcement. Exact-head Actions for the resulting main commit must validate this change; no local test, current-commit CI or hardware result is assumed.
- Prior production baseline `c4024957bcfe23c123b7425f11e4e04896ded3bc`: AliyunDrive lifecycle run #53056648969 PASS; XY-C1 run #53056648907 passed Build XY-C1, TRX verification and artifact upload. Physical-router L4 remains NOT VERIFIED.

## 2026-12-31 — Align LAN route, bridge and DHCP source contracts with snapshot helper

## 2026-12-31 — ZeroTier route-count generation guard

- Commit: `9d0aa2ac9ea01aec9f580412ff75a7d0bbd6541b` (`test(zerotier): parse shell startup function boundaries safely`).
- Extended the bounded static-route snapshot from three row selectors to four: `zero_staticnum_x`, `zero_enable_xN`, `zero_ip_xN`, and `zero_route_xN`.
- The reader verifies that the row count still matches the count used to enumerate the route loop; otherwise it clears every published output and fails closed. Both preflight and route-state publication pass the expected count.
- Expanded the fake NVRAM snapshot to cover count reads, injected failures for all four fields, malformed field-count/base64 responses, and invalid indexes. Added a changed-count regression and static source-checker requirements.
- Snapshot is per row plus the enumerated count; it does not claim to atomically capture all rows as one table. The NVRAM CLI's bounded snapshot size is respected.
- Exact-SHA Actions at commit time:
- HTTPD Authentication and Security Regression: in_progress (run 53055863119, push)
- ZeroTier lifecycle stability regression: in_progress (run 53055863124, push)
- Firmware build and real-router validation remain open.


## 2026-12-31 — ZeroTier static-route row transaction

- Commit: `a9cc660936d98c76c831ec7efe0dd424ea8ccc51`.
- Added `zerotier_static_route_read_snapshot()`: each route's `zero_enable_xN`, `zero_ip_xN` and `zero_route_xN` are read through one `nvram get_snapshot_checked --` request, validated for exact three-field framing, decoded fully, and only then published to callers.
- Reused the same helper in both static-route preflight and route-state manifest generation; malformed transport, read failures and invalid row indexes fail closed. This is a per-row transaction, not a claim that the entire route table is one global transaction (the CLI's snapshot is bounded).
- Added shell regressions for exact selector ordering, each individual selector read failure, malformed field count/base64, clearing stale outputs on failure, and invalid indexes; extended the source checker to enforce both call sites and the helper contract.
- Prior commits in this session also repaired WAN/LAN source contracts and added checked startup snapshots for WAN and ZeroTier startup/Moon configuration.
- GitHub Actions for this exact SHA at commit time:
- WAN IPv6 static DNS literal validation: completed/success (run 53055539355, push)
- HTTPD Authentication and Security Regression: in_progress (run 53055539388, push)
- WAN DHCP callback state stability regression: in_progress (run 53055539416, push)
- Firmware compilation and router hardware behavior remain unverified locally; use the workflow result rather than treating source-contract coverage as a device-level test.


- Main `7473f180dcaad6592d3c135d66b8a5b24ca852c3` follows the separate checker-format repair `17ab3126d578e5b777fe6e1a837a7788ae70366b`; Manual LAN Resolver Route #53051144307 and HTTPD security #53051144341 passed, while XY-C1 #53051144362 was pending at last observation.
- The 7e2230 run exposed three stale source assertions: WAN route searched for manual route installation inside the wrapper; LAN bridge waits expected gateway-validation handling in the wrapper; WAN DHCP startup checker still expected the old two-argument manual call.
- Updated WAN route to inspect `lan_up_manual_with_snapshot()`; split bridge validation between wrapper-side snapshot/input failures and helper-side gateway validation/final status; updated LAN startup call assertion to require all five passed arguments (interface, domain, gateway, DNS1, DNS2).
- These are checker and handoff updates only. The 7-field production C change and its GNU89 regression remain unchanged. Exact-head replacement Actions are required; no local compiler/test, Build/TRX/artifact or hardware L4 claim is made.

## 2026-12-31 — Align manual LAN resolver checker with snapshot-consuming helper

- Exact main `7e2230b8182cf576916ff443d53834c282d85801` exposed a stale assertion in Manual LAN Resolver Route: the checker still expected the public two-argument `lan_up_manual()` body to contain all gateway/resolver side effects. AP static startup now uses `lan_up_manual_with_snapshot()`; the public function remains as a compatibility wrapper that takes its own checked resolver snapshot and delegates.
- Updated `check_manual_lan_resolver_route.py` to inspect the internal snapshot consumer for gateway parsing, route, resolver, rollback and status ordering, and independently check that the public wrapper snapshots before delegation and that the internal helper performs no second NVRAM read.
- Checker/doc-only correction; no production source or C test changes. Replacement exact-head Actions must validate it. No local tests, firmware build, TRX/artifact or hardware L4 is claimed.

## 2026-12-31 — Keep AP-mode LAN static startup on one NVRAM generation

- The P1 network-state review found that AP `start_lan()` snapshots `lan_ipaddr`, `lan_netmask`, `lan_domain` and `lan_proto_x` transactionally, but static setup then called `lan_up_manual()`, which independently captured `lan_gateway`, `lan_dns1` and `lan_dns2`. A configuration commit between those reads could configure br0 from one generation and its default route/resolver from another.
- Extended the AP startup snapshot with the three resolver fields and pass those owned values to `lan_up_manual_with_snapshot()`. Kept the public two-argument `lan_up_manual()` wrapper; it still takes a checked three-field snapshot for compatibility callers. The startup helper does not re-read NVRAM.
- Added a GNU89 fake-NVRAM regression that captures all seven fields in one begin/read/end transaction and injects a backend read failure at each of seven positions, asserting every destination is cleared rather than leaking a partial tuple. Strengthened `check_lan_dhcp_deconfig.py` to pin field order, count, handoff and the no-second-read contract.
- Prior 009faa WAN DHCP callback regression/source job passed; its XY-C1 and DBDC production builds were in progress at last poll. Replacement exact-head Actions are pending on this source/test commit. No local compiler, firmware/TRX/artifact or hardware L4 claim is made.

## 2026-12-31 — Reconcile missing LAN DHCP default routes on unchanged renewals

- Parent `d376d574dcf125be9b68fd275ce5ecd24194bd94` had 13/13 exact-head push workflows PASS. XY-C1 #53048609636 passed its host-side steps, but its production-input detector found no firmware source changes and skipped Build XY-C1, TRX verification and artifact upload; this was not a firmware L3 result.
- LAN DHCP review found that the callback replays classless route-manifest entries after every BOUND/RENEW, while the unicast default route is intentionally excluded from that manifest and owned by `dhcp_lease_bound_apply()`. The callback previously skipped the bound transaction on an unchanged RENEW, so a vanished default route was not restored despite the existing idempotent `EEXIST` route-add contract.
- Added `lan_dhcp_bound_network_apply_required()`: changed/new leases still apply as before, and an unchanged RENEW re-enters the existing transaction when its selected default gateway is a valid unicast address. The on-link `0.0.0.0` classless /0 sentinel remains on the classless ownership-manifest path.
- Added LAN callback policy regression for changed/initial/unchanged-with-gateway/unchanged-without-gateway and invalid selector values; added DHCP lease transaction regression for missing-route repair, `EEXIST` idempotence and resolver-failure rollback. The WAN DHCP callback workflow now asserts these tests and the source gate.
- Host tests were not run locally. Exact-head Actions, including an XY-C1 run that must detect this `net_lan.c` production input and complete Build/TRX/artifact, are pending on the new commit. Physical-router L4 is NOT VERIFIED.

## 2027-01-01 06:28 CST (UTC+8) — reconcile MAN tuple and static WAN source contracts

- Exact parent SHA `99ea1e8bc3b62fc2ef82d9b892f3321a3d07a381`: WAN route #53048141240 / job #164263682932 failed at inline assertion line 871 because the checker expected the line-wrapped MAN endpoint tuple validator as one line. Updated the checker to compare the whitespace-compacted full assignment.
- WAN DHCP callback #53048141517 / job #164263683489 failed at inline assertion line 2038 because static WAN configuration now uses `dhcp_lease_ipv4_host_is_valid(wan_addr, wan_mask)` instead of separate IPv4 and netmask predicates. Updated the source contract to require the combined host+netmask validation before interface configuration.
- The earlier WAN-down legacy address assertion and MAN helper tuple assertion pass on the parent SHA. HTTPD security #53048141320 and AI handoff docs #53048141318 also passed. Their prior C/policy regression steps passed before the two stale checker assertions.
- Restored the completed-work archive in `SESSION_HANDOFF.md`, which had been accidentally omitted by the previous handoff rewrite. This commit changes workflow contracts plus handoff/log only; no production C or C test implementation changed.
- No local checkout/compiler/host tests, firmware build, TRX/artifact or hardware validation is claimed. Replacement exact-head Actions remain authoritative.

## 2027-01-01 06:24 CST (UTC+8) — align WAN teardown and callback source contracts

- All 10/10 exact-head push Actions on `eedae047d0f5997b55fe643cd1312df865fb4bb4` passed, including HTTPD security and AI handoff documentation checks. The corrected IPTV host+netmask contract now passes on the current exact SHA.
- WAN route #53047877704 failed at line 760 of its inline source contract because the teardown address assertion still required the strict new-input parser. Updated it to require `wan_ipv4_legacy_literal_is_usable_unicast(wan_addr)`, which is scoped to old-state cleanup; fresh WAN-up and DHCP input checks remain strict.
- WAN DHCP callback #53047877742 failed at line 1889 because the checker searched for a single-line MAN endpoint tuple call. The production call remains strict but wraps its arguments across lines; changed the checker to compare its whitespace-compacted statement.
- These are workflow assertion updates only; no production code/test implementation changed. Replacement exact-head WAN route and callback Actions are the validation authority.
- No local compiler/test, firmware build, TRX/artifact or hardware L4 claim is made.

## 2027-01-01 06:22 CST (UTC+8) — correct escaped function delimiter in HTTPD checker

- Review of parent main `ff376cc48d594a7f4f721ff5a26a35e28f63cfa4` caught that the IPTV host-policy source assertion encoded the function terminator as two backslashes before `n`, so Python would look for a literal `\\n}` instead of newline plus brace.
- Corrected the workflow assertion to use Python `"\n}"`, matching the source function's closing delimiter. This is checker/doc-only; production code and C regression tests are unchanged.
- Exact-head Actions on parent `ff376cc48d594a7f4f721ff5a26a35e28f63cfa4` were still in progress at last poll. Replacement-SHA Actions remain the validation authority. No local checker execution, compiler, firmware build, TRX/artifact or hardware validation is claimed.

## 2027-01-01 06:20 CST (UTC+8) — reconcile legacy DHCP teardown contracts

- Exact main `957854878b8a1579bf32796b910f88a293c26648` produced three source-contract failures after the legacy IPv4 cleanup compatibility change. WAN route #53047411363 / job #164261290595 failed because `check_wan_firewall_status.py` still required the strict canonical gateway parser during WAN-down; production correctly uses `wan_ipv4_legacy_gateway_snapshot_cleanup_status()` for persisted route cleanup and keeps strict parsing on WAN-up. WAN DHCP callback #53047411243 / job #164261290047 failed because `check_wan_dhcp_retry_intent.py` similarly expected canonical-only old MAN gateway/address snapshots; the live teardown uses the explicit legacy-safe cleanup validator. HTTPD #53047411339 / job #164261337218 failed at IPTV source assertions that still expected separate IPv4 and netmask checks after the callback moved to `dhcp_lease_ipv4_host_is_valid(ip, nm)`.
- Updated the WAN firewall checker to require the legacy gateway/address parser only in WAN-down cleanup; updated MAN teardown checks to require the old-gateway transition validator and the regression's abbreviated/octal alias cases; updated the IPTV contract to require the shared host+netmask validator and confirm its internal netmask validation. Fresh configuration/lease validators are unchanged and remain strict.
- Removed a stale duplicate `## Exact first action for the next GPT` section from `SESSION_HANDOFF.md`; exactly one current action block remains. This is checker/doc-only; no production source or C test implementation changed.
- AI handoff docs #53047411334 and the listed independent workflows passed on the parent SHA. The parent XY-C1 run #53047276874 and exact checker-descendant run #53047411343 both stopped at the obsolete firewall assertion before Build XY-C1; TRX/artifact steps were skipped. No firmware L3, local compiler/test, or hardware-router L4 claim is made. Replacement exact-head Actions are required.

## 2027-01-01 06:17 CST (UTC+8) — align DHCP host-tuple source contracts

- The live parent main is `3d2c1e31170784338f1427dffc32b7927fce016c`. Its immediately preceding source commit restores safe cleanup/rollback compatibility for legacy `inet_aton()` IPv4 snapshots while keeping new lease/configuration inputs canonical; exact-head regression workflows for that source commit were still queued or running when this checkpoint was written.
- Exact push Actions on `cf4de355631efc4221954b99e7cbecc4cb39fa70` exposed three stale source assertions: WAN route #53046906092 expected the removed standalone MAN address predicate; WAN DHCP callback #53046906332 expected the same predicate; HTTPD security #53046906167 expected a standalone lease-netmask check after production had switched to the combined host/address/netmask validator. The compiled DHCP lease regression and the earlier WAN callback C-policy steps passed before the source-contract failures.
- Updated the route and callback contracts to require `dhcp_wan_manual_endpoint_tuple_is_valid(man_addr, man_mask)`. Updated the HTTPD contract to inspect `dhcp_lease_ipv4_host_is_valid()` and require that it validates the netmask internally; the existing regression also covers subnet network/broadcast rejection and /31-/32 behavior. No production C or test implementation changed in this checker-only repair.
- Replacement exact-head push Actions for this commit are required. Parent-source XY-C1 run #53047276874 on `3d2c1e31170784338f1427dffc32b7927fce016c` was in progress; firmware L3 is not claimed until Build XY-C1, TRX verification and artifact upload all pass on that same source SHA. No local checkout/compiler/build or hardware-router L4 test is claimed.

## 2026-12-31 — reconcile WAN DHCP and firewall source contracts

- Exact-head Actions for `9131eece` isolated two stale source-contract assertions after the earlier static MAN host-tuple validation and AP-mode lease snapshot changes. WAN DHCP callback run `53046194156` passed the compiled interface-name regression, then failed because `check_wan_dhcp_retry_intent.py` still expected the previous `dhcp_lease_ipv4_is_valid(man_addr)` snapshot expression. WAN route-status/teardown run `53046081724` similarly stopped at `check_wan_firewall_status.py`, which still expected the prior standalone MAN address predicate.
- Updated the assertions to match the live production code: the MAN teardown metadata guard uses `dhcp_wan_manual_endpoint_address_is_valid(man_addr)`; global MAN endpoint publication uses the stricter `dhcp_wan_manual_endpoint_tuple_is_valid(man_addr, man_mask)`. No production source changed in this checker-only repair.
- Re-run exact-head WAN callback, route-status, teardown and XY-C1 workflows after this commit. The prior XY-C1 build at `139e5082` passed, but it predates static MAN/IPoE and later checker changes and is not evidence for the current source head.

## 2026-12-31 — align WAN interface-name contract with static MAN tuple validation

- Exact e3880fb Actions exposed two stale source assertions after the static MAN tuple hardening: WAN DHCP callback #53045794328 stopped in `check_wan_ifname_bounds.py` because it still expected the old standalone-address condition; WAN teardown #53045794572 stopped in the older `check_wan_manual_gateway.py` host-route expression. The latter checker has since been reconciled on main by a separate checker-only commit (8fce0b1); its live assertion now matches the retained teardown predicate.
- Updated `check_wan_ifname_bounds.py` to require the new `dhcp_wan_manual_endpoint_tuple_is_valid(man_addr, man_mask)` guard and prove it precedes the static MAN `ifconfig()` call. The dynamic callback-mode address check and teardown behavior are left unchanged.
- This is a checker-only change. Exact replacement-head WAN callback/teardown Actions are required; no local GNU89 compile, full firmware build, or hardware-router test is claimed.

## 2026-12-31 — reject invalid static WAN subnet endpoints and repair CI contract

- Static WAN IPoE still validated only IPv4 syntax and netmask shape before applying `ifconfig()`, allowing a configured subnet network or directed-broadcast address. Replaced that check with the shared host-in-subnet validator; this complements the static MAN host-tuple validation in the preceding commit.
- The exact XY-C1 run for `a9a4945` also exposed a stale source assertion in `check_modem_wan_start_status.py`: it expected the pre-refactor MAN syntax check. Updated the checker for the MAN tuple helper and static IPoE host validator. The failure occurred before `Build XY-C1`, so no image was produced by that run.
- Existing shared DHCP lease policy regressions cover network/broadcast rejection and /31-/32 host semantics. Exact-head Actions are pending; no local firmware build or hardware-router test is claimed.

## 2026-12-31 — validate static MAN address/netmask host tuples

- Static MAN startup and runtime NVRAM publication accepted any canonical unicast address plus a contiguous netmask, including the subnet network and directed-broadcast address. Reused `dhcp_lease_ipv4_host_is_valid()` through a MAN tuple policy helper; invalid tuples are no longer published as the active MAN endpoint or passed to `ifconfig()`, and MAN host/DNS gateway-route preparation requires a valid host tuple.
- Added GNU89 policy regression cases for /24 network/broadcast rejection and valid /31 and /32 endpoint behavior. The teardown path intentionally keeps its legacy syntax checks so old route metadata remains removable.
- Exact-head Actions are pending; no local compiler run or hardware-router test is claimed.

## 2026-12-31 — reject invalid static LAN subnet endpoints

- `lan_dhcp_static_interface_tuple_is_valid()` previously required canonical unicast syntax and a contiguous netmask but did not verify that the configured address was a host in that subnet. A persisted static LAN address equal to the subnet network or directed-broadcast address could therefore reach legacy `ifconfig()` from startup, runtime refresh, or DHCP deconfig restoration paths.
- Reused the existing shared `dhcp_lease_ipv4_host_is_valid()` policy so static LAN tuples now reject subnet network/broadcast addresses while retaining the defined /31 point-to-point and /32 host behavior. Added regression coverage for both /24 boundary addresses and valid /31 endpoints; updated the LAN DHCP source contract accordingly.
- Atomic source/test/checker commit is being published from the live main head. Exact-head Actions are pending; no local firmware compile or hardware-router test is claimed.

## 2026-12-31 — preserve legacy LAN DHCP gateway cleanup compatibility

- Main parent `75a0d5a3fa8586df279f236a15a08c0a093fa1fc` contained a real renew-path compatibility fix: `dhcp_lease_bound_apply()` now uses an `inet_aton()`-compatible, non-zero prior-gateway validator for teardown only, while keeping strict canonical validation for the incoming gateway. This cleans abbreviated/octal legacy routes without deleting `0.0.0.0` on-link defaults.
- Added GNU89 policy regressions for canonical, abbreviated, octal, zero, malformed and empty legacy values, plus route-delete and rollback event ordering. The exact SHA `75a0d5a3fa8586df279f236a15a08c0a093fa1fc` WAN DHCP Actions compiled and passed `dhcp_lease_policy.c`, `lan_dhcp_callback_policy.c`, and `wan_nvram_status_policy.c` under `-Wall -Wextra -Werror` with ASan/UBSan; the run then failed in `check_lan_dhcp_deconfig.py` because its `compact()` helper normalizes whitespace to single spaces, while the two new expressions incorrectly asserted whitespace-free strings.
- Corrected only those two source-checker literals to match the checker's actual normalization. The production policy and test files are unchanged in this follow-up. Exact replacement-SHA WAN DHCP Actions are required; no full firmware or hardware-router validation is claimed.

## 2027-01-01 — exact WAN route pass; update cross-session checkpoint

- Verified main `a1d989c5b2680c0e6b39a0e9d01b1edc26f38f3c`; frozen backup `backup/pre-plugin-overhaul-2026-11-14` remains `72f4f157a084f8184b9597ca5bf334b8080e5807`.
- Exact-head push Actions on main `a1d989c5b2680c0e6b39a0e9d01b1edc26f38f3c`: 10/10 PASS. WAN route #53036526628 / job #164225422998 passed every step, including the network sysctl GNU89/ASan/UBSan policy regression and the multicast source checker with its two obsolete assertions removed.
- The coherent multicast NVRAM snapshot production fix remains in `1c050b7c01299eaf815dd51ef8874e06d59e457f`. XY-C1 #53035982010 is still targeting that production SHA; last poll showed Build XY-C1 in progress and TRX verification/artifact upload pending. Do not mark firmware L3 until all three succeed on that run.
- No local checkout/compiler/test run is claimed. Router hardware L4 remains NOT VERIFIED. Next source backlog slice: focused LAN DHCPv4/Multi-WAN callback integration review, excluding completed MAN/MTU and multicast snapshot tasks.

## 2027-01-01 — fix remaining legacy multicast selector indexes in source checker

- Exact parent main `2689b22bc813a3798d475edde2b5b8883cf8a0a0` carries the coherent `wan0_ifname` + `force_igmp` + conditional `force_mld` transaction and the first checker repair.
- Exact WAN route Action #53036325076 compiled and ran the GNU89/`-Werror`/ASan/UBSan network sysctl policy regression, passed all earlier integration checks, then failed at the final duplicate selector-position assertion. That old assertion still expected `force_igmp` at `fields[0]` and `force_mld` at `fields[1]`; the new snapshot correctly places them at indexes 1 and 2 after `wan0_ifname` at index 0. Updated only those two stale checker indexes; the canonical assertions above already enforce all three ordered fields and destination buffers.
- The first checker-only repair `2689b22bc813a3798d475edde2b5b8883cf8a0a0` therefore remains WAN route FAIL due this second stale assertion; replacement-SHA Actions are required. Product source `net.c` is unchanged. XY-C1 #53035982010 on production SHA `1c050b7c01299eaf815dd51ef8874e06d59e457f` is still building; no TRX/artifact evidence yet.
- No local checkout/compiler/test execution is claimed. Hardware/router L4 remains NOT VERIFIED.

## 2027-01-01 — repair multicast sysctl snapshot checker after production change

- Exact parent main `1c050b7c01299eaf815dd51ef8874e06d59e457f` contains the production fix: `set_igmp_mld_version()` reads `wan0_ifname`, `force_igmp`, and conditional `force_mld` in one checked NVRAM transaction, then validates the interface before sysctl writes.
- Exact WAN route Action #53035982376 compiled and ran the GNU89/`-Werror`/ASan/UBSan network sysctl policy regression successfully, then failed only in `check_network_sysctl_status.py`: a stale assertion still positively required the removed standalone `get_wan_unit_value_copy_status(0,"ifname",...)` call while describing it as an unsafe cache-backed read. Replaced that contradictory assertion with the correct prohibition on any standalone getter; the existing transaction-field assertions verify the coherent snapshot.
- On exact SHA `1c050b7c01299eaf815dd51ef8874e06d59e457f`, AI handoff #53035982290, WAN DHCP #53035981978 (including the DHCP callback suite), WAN teardown #53035981985, Process inventory #53035981928, firewall #53035982360, HTTPD #53035982296, USB modem #53035981982, DNSMasq #53035981963 and multiple MiniUPnP/AP/bridge/storage-related completed Actions PASSed. WAN route #53035982376 is the sole completed FAIL observed; its network-sysctl C regression step itself PASSed before the source-contract step failed. Wireless DBDC #53035981953, Process #53035981990, NVRAM #53035981997, USB storage #53035982475 and XY-C1 #53035982010 were still running at the last poll.
- This is a checker-only repair; product C is unchanged. Exact replacement-SHA Actions remain required. XY-C1 Build, TRX and artifact upload have not run yet on the observed state; firmware L3 is not claimed. No local checkout/compiler/test execution is claimed; physical-router L4 remains NOT VERIFIED.

## 2027-01-01 — snapshot WAN interface identity with multicast selectors

- Base main `66f14641e32497ac5d901227710a1ea9dc127b73`: review of `set_igmp_mld_version()` found a generation-mixing window. It read `wan0_ifname` through a standalone checked getter, then separately transactionally copied `force_igmp` and conditional `force_mld`; concurrent WAN reconfiguration could pair an old interface with newer multicast selectors.
- The implementation now copies `wan0_ifname`, `force_igmp`, and (under `USE_IPV6`) `force_mld` in one checked NVRAM transaction, then validates the owned interface string before resolving values or writing any sysctl. Snapshot/read/close errors still fail closed.
- Extended `check_network_sysctl_status.py` to require that exact three-field/two-or-three-field transaction, post-snapshot interface validation, and absence of the separate getter. Existing GNU89 policy regression covers interface token validation and checked read/transaction failure semantics; WAN route workflow compiles/runs it with ASan/UBSan.
- Atomic code/checker/handoff/log commit is being published from `66f14641e32497ac5d901227710a1ea9dc127b73`; exact-head Actions are pending. No local checkout/compiler execution is claimed. Earlier product source `f89e3be5c77949d4a8874c82a5980168a93c2a0b` has WAN route, WAN DHCP, USB modem, firewall, NVRAM, Process and XY-C1 Build/TRX/artifact PASS; this new production change requires its own exact-source firmware validation. Physical-router L4 remains NOT VERIFIED.

## 2026-12-31 — replace stale MAN MTU getter contract

- Exact main cd348bb18c63f9222581a39d160dca9de8a0c229: WAN route failed in scripts/check_wan_dns_read_status.py:517 at an assertion that MAN MTU still came from a standalone checked getter. The preceding WAN DNS-mode and PPPoE manual-mode/demand contracts passed. The product change on f89e3be5c77949d4a8874c82a5980168a93c2a0b correctly moved MAN MTU into the same five-field transaction as MAN IP/netmask and LAN IP/netmask.
- Replaced the stale getter expectation with source contracts for the five-field transaction, strict integer tuple parser, all-field invalidation, error-cause aggregation and wanx_err=1 publication before return/client startup. Product C unchanged in this checker-only commit.
- Exact product-source WAN DHCP #53033204389, WAN IPv4 #53033204431, USB modem #53033205018, Firewall Startup #53033204600, NVRAM transaction audit #53033204350, Process inventory #53033204613 and AI handoff #53033204374 passed; Process integration #53033204409 later completed success. XY-C1 #53033204689 status is to be rechecked. Exact-head Actions for this checker commit remain required.

## 2026-12-31 — normalize MAN MTU caller assertion

- On exact main 69369fb02454fa2f51f48cf610ea0afc5d077db7, WAN route #53033977025 reached the final physical WAN initial-MTU contract and failed its MAN snapshot call assertion. The test searched for the fifth &man_mtu argument as one contiguous line; the C source wraps that final argument onto the following line. Normalized whitespace on the captured call before validating the five-field tuple.
- Reverted the redundant MAN-specific block in check_wan_dns_read_status.py to its 020bff baseline. The dedicated initial-MTU checker remains the single owner of this MAN startup contract. Production code and the already-passing five-field GNU89 regression were not changed.
 
## 2026-12-31 — align MAN MTU checker with the five-field WAN snapshot

- Exact main 020bff7b6581344960efd1ee520a7e36984be4a1: WAN route #53033479831 FAILed at the stale MAN MTU getter assertion in check_wan_dns_read_status.py. The preceding WAN DNS-mode and PPPoE manual-mode checks PASSed; the failure was only the old expectation for a separate MAN MTU read, removed when MAN MTU joined the MAN/LAN address transaction. Updated the checker to require the five-field snapshot, strict integer-member parsing, tuple invalidation, and one fail-closed wanx_err=1 publication path.
- The other nine exact-head runs on 020bff PASSed, including AI handoff #53033479979. On production source SHA f89e3be5c77949d4a8874c82a5980168a93c2a0b, WAN DHCP #53033204389 and NVRAM transaction boundary audit #53033204350 PASSed. The WAN DHCP composite deconfig step contains the GNU89/-Werror/ASan/UBSan compile and execution of wan_nvram_status_policy.c, including the five-field MAN snapshot regression. XY-C1 #53033204689 and Process integration #53033204409 were still IN_PROGRESS at the last query.
- Corrected the seven most recent development-log headings from the accidental future date 2027-01-01 to the actual session date 2026-12-31. No product C changed in this follow-up; exact-head Actions are required.

## 2026-12-31 — align initial WAN MTU checker with coherent startup snapshot

- Exact source SHA `f89e3be5c77949d4a8874c82a5980168a93c2a0b`: WAN DHCP #53033204389 PASS, WAN IPv4 connectivity #53033204431 PASS, USB modem #53033205018 PASS, Firewall Startup #53033204600 PASS, AI handoff #53033204374 PASS, and Process inventory #53033204613 PASS. WAN route #53033204425 FAILed in `check_wan_initial_mtu_status.py` because it still searched for the removed independent protocol and physical-MTU getters; the production path now reads and parses protocol/interface/MTU from one checked snapshot and uses `startup_snapshot.mtu`. The Process fail-closed integration #53033204409 and NVRAM transaction audit #53033204350 remained in progress at the last query. XY-C1 Build/TRX/artifact were pending.
- Updated the initial-MTU checker to assert snapshot read/parse, error-marker publication, interface-name consumption and MTU ordering, plus the combined MAN MTU/MAN/LAN snapshot failure path. No production C changed in this checker-only follow-up.
 
## 2026-12-31 — include MAN MTU in the coherent WAN underlay snapshot

- Product review found `launch_wanx()` independently read `wanN_man_mtu` before taking a separate NVRAM transaction for MAN IP/netmask and LAN IP/netmask. A concurrent configuration update could therefore apply an MTU from one generation to the addresses and subnet from another.
- Extended `wan_static_ipv4_snapshot()` with an optional fifth `wanN_man_mtu` field. The copied string is decoded by a new all-or-nothing integer snapshot helper; malformed/overflowing MTU invalidates the complete tuple and returns an error. `launch_wanx()` now consumes this five-field tuple, while static IPoE retains the four-field form.
- Added a GNU89 regression covering one five-value transaction, every read-failure position, close failure, valid integer parsing and malformed/overflowing-member invalidation. Updated WAN snapshot and modem/WAN source contracts. Local compilation was unavailable; exact-head Actions must validate this production change.
 
## 2026-12-31 — update WAN firewall startup contract for coherent selectors

- Exact ED386 SHA `ed386489cd31ed96d9222cbdfc22e306d0a77728`: WAN DHCP #53032340315 PASS (including snapshot GNU89/`-Werror`/ASan/UBSan); USB modem #53032340333 PASS; Firewall Startup #53032340332 PASS; AI handoff #53032340477 PASS. WAN route #53032340328 and XY-C1 #53032340285 FAIL at the same stale assertion in `check_wan_firewall_status.py`, which expected protocol and ifname separate reads in `start_wan_internal()`; Process #53032340412 remained IN_PROGRESS at last query.
- Updated the WAN firewall contract to require the reset-failure latch before global setup, then one checked protocol/interface snapshot and parse before per-unit activation. It now explicitly rejects reintroduction of the removed separate ifname getter. XY-C1's Build, TRX and artifact upload were SKIPPED on ED386, so no firmware L3 validation is claimed. No product C changed in this checker-only commit.
 
## 2026-12-31 — align extracted WAN protocol parser and snapshot status checker

- Base main: `0189ab58bfa8b2c1fc91045fc1bf2c92987deeca`. WAN DHCP #53032014251 PASSed, including the new GNU89/`-Werror`/ASan/UBSan WAN startup snapshot regression. The WAN route checker still demanded protocol comparisons directly inside `get_wan_unit_proto_checked_status()`, but the production parser deliberately delegates to the shared `wan_ipv4_startup_protocol_parse()`; updated the checker to verify the checked text read and the five-protocol whitelist plus unknown-value rejection in that shared helper.
- USB modem #53032014248, Firewall #53032014408 and Process #53032014273 exposed only a whitespace-normalization mismatch in the new snapshot-status first-error assertion: the compact body preserves one space following the function's opening parenthesis. Corrected the source-contract string without weakening the expected direct NVRAM error and VLAN error aggregation.
- XY-C1 #53032014414 was still running at the last query, with Build XY-C1, TRX verification and artifact upload IN_PROGRESS. No product code changed in this checker/handoff commit; L3 only after all three exact-source steps PASS, and physical-router L4 remains NOT VERIFIED.
 
## 2026-12-31 — repair remaining WAN snapshot checker contracts

- Base main: `dea7eb6d04df2f2e5e892b9b39e067244ce28fd0`; product-source baseline remains `628acd7b04eec01309a1ff2c7800a550f42b64cc`. Exact WAN DHCP run #53031430242 passed the GNU89/`-Werror`/ASan/UBSan WAN IPv4 startup snapshot regression, then failed at an inline checker still expecting the removed direct physical-MTU NVRAM read. Updated that assertion to require the earlier transaction read/error-abort and the later `wan_mtu = startup_snapshot.mtu` use.
- WAN route #53031430293 failed at an invalid double-escaped raw regex in the manual-mode anti-pattern check; corrected to valid single-escaped regex syntax. Firewall Startup #53031430353, USB modem identity #53031430561 and Process fail-closed #53031430321 failed because the modem checker expected 57 `vlan_result` aggregation sites, while the coherent snapshot contributes `nvram_status` directly and leaves 56 such sites. The test now checks both paths and the observed count.
- XY-C1 #53031430325 failed before firmware build; Build XY-C1, TRX verification and artifact upload were SKIPPED. AI handoff #53031430422 PASS. No product C changed in this checker-only commit. Exact-head replacement Actions remain required; physical-router L4 NOT VERIFIED.
 
## 2026-12-31 — correct secondary WAN startup snapshot checker assumptions

- Base main: `1778f94b4523bd3a0556a239fed007fc9cc0148c`. Exact-head WAN DHCP #53031145244 exposed a malformed whitespace-sensitive snapshot locator plus one remaining assertion expecting the removed loose ifname read; WAN route #53031145238 passed PPP manual-mode validation but failed because its physical MTU contract still expected a separate getter. Firewall Startup #53031145182 and USB modem identity #53031145257 failed because the new modem checker assertion referenced `wan_start` before assignment. Updated these checks to assert the actual tuple read, MTU field use, snapshot-failure abort-before-activation, and PPP assignment/validation ordering.
- AI handoff #53031145255 passed on the parent SHA. XY-C1 #53031145223 and Process fail-closed #53031145322 were IN_PROGRESS at the last query; the XY pre-build checker had not yet established firmware Build/TRX/artifact. The snapshot GNU89/`-Werror`/ASan/UBSan regression was still not reached because WAN DHCP stopped at the source contract.
- No product C changed. No local checkout or compiler/test execution is available/claimed; this atomic checker/handoff commit requires exact-head Actions. Firmware L3 and physical-router L4 remain NOT VERIFIED.
 
## 2026-12-31 — align WAN startup snapshot source contracts and handoff

- Base main: `628acd7b04eec01309a1ff2c7800a550f42b64cc`. Exact-head push Actions exposed stale expectations after the transactional WAN startup snapshot: the WAN interface-name checker still demanded the removed loose `ifname` read; WAN DNS expected two separate PPP manual-mode reads; modem/WAN/firewall/Process checks expected the former read+validation sequence. Updated those contracts to require one startup snapshot, two PPP consumers, retained value-domain validation, restoration on validation failure and validation-before-underlay ordering. No product C changed in this milestone.
- The exact-head AI handoff check also found its required `# Cross-session execution mandate` heading absent. Added the explicit one-atomic-main-commit and before-context-exhaustion continuation rules, and corrected the live handoff to list the failed exact-SHA checks and actual validation boundary.
- Parent SHA `628acd7b04eec01309a1ff2c7800a550f42b64cc`: WAN DHCP callback #53030030032 FAIL (stale ifname checker, before snapshot unit test); WAN route #53030030009 FAIL (stale PPP selector checker); XY-C1 #53030029736, Firewall Startup #53030029711, USB modem identity #53030029734 and Process fail-closed #53030029962 FAIL at the stale modem checker; AI handoff #53030029870 FAIL (missing required handoff heading). Exact-head Actions must be rechecked on THIS COMMIT.
- The snapshot GNU89/`-Werror`/ASan/UBSan test was not reached on the parent SHA. XY-C1 Build, TRX verification and artifact upload were skipped after pre-build checker failure; firmware L3 and router L4 remain NOT VERIFIED. Wireless DBDC #53030029768 was IN_PROGRESS at last inspection. No local checkout/compiler/test execution is claimed.
 
## 2026-12-31 — snapshot WAN IPv4 startup selectors as one NVRAM generation

- Replaced separate `wanN_proto`, `wanN_ifname`, `wanN_mtu` and PPP manual-mode reads in `start_wan_internal()` with one checked transaction. MTU and PPP mode reads are skipped when the interface is unconfigured, preserving the previous no-op path. Failed reads or transaction close invalidate the whole tuple before interface side effects.
- Extracted protocol mapping to a host-testable policy. Added GNU89 regression cases for transaction ordering, empty-interface behavior, PPP selector inclusion, bounded copies, unknown protocol rejection and read/close rollback. WAN callback and XY-C1 workflows include the helper/test; exact-head Actions pending.
- Parent `261b71f2a7f96a99bc8bbf3b145195c8e366ad5c`: seven triggered checks passed; AI handoff #53029379355 failed because the handoff lacked its mandatory accuracy-checkpoint section. Parent e9 XY-C1 was host-only: Build/TRX/artifact were skipped, so it is not L3 evidence. Physical router L4 NOT VERIFIED.

## 2026-12-31 — confirm iperf3 checker correction and exact-head Actions

- Current main at checkpoint: `e9a7f6385a91637a6ff827dcf187cd0e41928dc1`. The iperf3 shell restart checker now distinguishes branch-local early returns: RUNNING returns before the UNKNOWN case, UNKNOWN returns before replacement start, and ABSENT alone proceeds to `func_start`.
- Exact e9a7 run results: USB storage hotplug #53027855563=success; XY-C1 #53027855530=success; AI handoff #53027855582=success. XY-C1 firmware Build/TRX steps were Install build dependencies=success; Verify Firefly configure failures stop the build=success; Build XY-C1=skipped; Verify TRX output=skipped; a green workflow does not by itself establish L3 if those steps were skipped.
- The next pass should select an unresolved P1 from the roadmap and avoid repeating the already corrected WINS/VLMCSD/iperf3 checker work. No local checkout or local Python/C/shell execution is available or claimed.

## 2026-12-31 — fix iperf3 checker return-order false positive

- Exact SHA `98391499c19e90cb46f68fd902bf800e538903a4`: USB storage hotplug #53027189046 passed all compile, C and shell regressions, then failed only in the new iperf3 source contract. The checker sorted two early-return statements from separate RUNNING and UNKNOWN switch cases as if both executed before the shared `func_start`.
- Reworked the contract to check the RUNNING and UNKNOWN case bodies independently for the preserved stop error, while retaining the stop/probe/case/start order checks. Product C, launcher and regression test source unchanged; exact replacement-SHA storage workflow is the acceptance gate.
- AI handoff #53027709513 on `ec6c484dee5a58030971bdce21f88f61f4c64c0f` PASS after reducing the roadmap to below its byte cap. No local Python execution is available or claimed.

## 2026-12-31 — reduce roadmap size after exact-head AI handoff guard

- Exact main `98391499c19e90cb46f68fd902bf800e538903a4`: AI handoff #53027189151 failed only because `REFACTOR_ROADMAP.md` was 131,366 bytes, 294 bytes over its 131,072-byte hard limit.
- First compaction reduced the roadmap to 131,097 UTF-8 bytes, still 25 over the hard limit; this follow-up shortens more redundant prose while retaining SHAs, CI run IDs, artifact hashes and board coverage (estimated 130597 UTF-8 bytes). Exact replacement-SHA AI handoff is required.
- No product source changed. USB storage hotplug #53027189046 and XY-C1 #53027189043 were still pending at the time of this correction; no L3/L4 claims are added.

## 2026-12-31 — align storage hotplug checker with the locked iperf3 launcher

- Exact d164 Actions exposed another stale checker contract: USB storage hotplug #53025450949 failed in `check_storage_safe_remove.py`, which expected `restart_iperf3()` to manually stop, scan, and start in C. The production wrapper intentionally validates the enable selector and protected-listener authorization, then delegates the complete restart to `/usr/bin/iperf3.sh`.
- The launcher already holds `pl_lifecycle_lock_acquire iperf3` across the restart, and after a failed stop it continues only when the fresh process inventory reports ABSENT; RUNNING and UNKNOWN abort. The dedicated process-lifecycle shell regression covers this implementation.
- Updated the source checker to validate C preflight plus shell tri-state/lock/error ordering, and added the script to storage-hotplug workflow path filters. Production C and launcher unchanged; exact replacement-SHA storage workflow will run the updated checker. No local shell/Python execution available or claimed.

## 2026-12-31 — update DNSMasq inline checker for live-nmbd WINS option

- Parent main: `7fd3d7e6289938164d141e4356c639494110968f`. Exact DNSMasq lifecycle #53026219939 failed at inline Python line 498, whose assertion still required `else if (wins_enabled)`; d164's intentional WINS fix replaces that branch with `dnsmasq_wins_option_should_publish_local(wins_enabled, wins_nmbd_running)` after a positive process inventory scan.
- The preceding DNSMasq policy/lifecycle regression tests, including the new WINS GNU89 policy test, passed. Updated the inline checker to assert nmbd scanning, the policy helper, registered test coverage and preservation of an explicit external WINS IPv4.
- Product C code unchanged. Exact replacement-SHA DNSMasq lifecycle is the validation gate; no local workflow/Python runner is available. Firmware L3 and router hardware L4 remain NOT VERIFIED.

## 2026-12-31 — update DNSMasq notification count contract for WINS refresh

- Parent main: `d1642d22ea9932d22c9a7d82aaf087e3e09a9fc4`. Exact DNSMasq lifecycle #53025451274 reached “Verify daemon start postconditions and RC exit status propagation” and failed at the stale assertion expecting five `restart_dhcpd()` notification calls. The WINS fix correctly adds a sixth call after `RCN_RESTART_NMBD`; the new WINS NVRAM policy regression compiled and passed earlier in the same run.
- Updated the inline checker to expect six calls and added a focused assertion that the NMBD notification restarts nmbd before refreshing DNSMasq. Product C code is unchanged in this commit.
- On d164: Firewall Startup #53025451269 PASS; Process lifecycle inventory #53025450838 PASS; Samba share config #53025451333 PASS. DNSMasq #53025451274 FAIL only at the stale call count. Process inventory fail-closed #53025451214 and XY-C1 #53025450947 were IN_PROGRESS; Wireless DBDC #53025451281 and AI handoff #53025451301 were QUEUED. Pending is not PASS. No local C/Python execution is available/claimed; firmware L3/HW L4 remain NOT VERIFIED.

## 2026-12-31 — gate local WINS DHCP option on live nmbd state

- Parent main: `f15ebdff5c4225971e1ecc9e15a12943af5419a7`. DNSMasq lifecycle #53024975776 passed after the earlier checker locator fix. Follow-up review found DNSMasq starts before `start_wins()`, while option 44's local-address fallback depended only on `wins_enable`; a failed WINS config publication or `nmbd` launch could leave DHCP clients pointed at an unavailable WINS server.
- Added a strict local-WINS policy helper and GNU89 regression cases. DNSMasq now scans nmbd process inventory only when no explicit external WINS IPv4 is configured; it emits the local LAN-IP option only for canonical enabled selector + positively RUNNING nmbd. A valid external `dhcp_wins` remains authoritative.
- Added a boot DNSMasq refresh after `start_wins()` and a refresh after `RCN_RESTART_NMBD`; the dedicated `RCN_RESTART_WINS` path already refreshed. Extended the DNSMasq source checker for live nmbd gating and both refresh orderings. Replacement-SHA Actions required; no local compiler/Python execution available or claimed; firmware L3 and hardware L4 remain NOT VERIFIED.

## 2026-12-31 — correct the DNSMasq lifecycle checker function locator

- Exact parent main: `71ac52e2adc109a33fb380ec59119dd5b7d5effd`. DNSMasq lifecycle Action #53024432761 completed FAIL at `check_dnsmasq_integer_options.py` line 165: the checker searched for the generic `start_services_once(` token, and `function_body()` selected an earlier comment/call rather than the actual function declaration. The DNSMasq policy unit binary had compiled and run successfully before the source checker step.
- Corrected the locator to the concrete definition signature `start_services_once(int is_ap_mode,`. No product C change in this commit. Exact replacement-SHA DNSMasq lifecycle is the required regression gate; local Python execution is not available/claimed.
- The runtime firewall-revocation DNSMasq refresh remains implemented in a71f728; its exact-source checks are pending/restarted by this correction. Firmware L3 and physical-router L4 remain NOT VERIFIED.

## 2026-12-31 — refresh KMS DNS discovery after runtime firewall revocation

- Parent main: `71ac52e2adc109a33fb380ec59119dd5b7d5effd`. Follow-up review found `services_refresh_protected_listeners_runtime_policy()` could stop VLMCSD through the centralized listener-revocation registry without invoking the explicit VLMCSD RC handler that refreshes DNSMasq. Its previously generated `_VLMCS._tcp` record could therefore outlive the daemon.
- Added a runtime DNSMasq refresh after denied protected-listener transitions (under `APP_VLMCSD`). The DNS config generator re-checks process inventory and omits the SRV record for absent or unknown daemon state. Refresh failures are logged and returned through the policy result without being misclassified as listener-stop/containment failures.
- Extended `check_dnsmasq_integer_options.py` to enforce that protected-listener revocation precedes the DNSMasq refresh. Local compilation/Python execution is unavailable and not claimed; replacement-SHA DNSMasq/Process/Firewall and target build Actions are required. Firmware L3 and physical-router L4 remain NOT VERIFIED.

## 2026-12-31 — publish KMS DNS discovery only for a live VLMCSD daemon

- Parent main: `fec90050261a341e5d6e0911f6681bb03fc3c2b4`. Review found `init_router()` starts DNSMasq before `start_services_once()`, but DNSMasq emitted `_VLMCS._tcp` whenever `vlmcsd_enable == 1`. The later boot path can intentionally skip `start_vlmcsd()` when protected-listener firewall authorization is denied, or the launch can fail; that left a DNS SRV record advertising an unavailable local KMS service.
- Added a strict policy helper and GNU89 unit cases requiring both the canonical enabled selector and a positive live process-inventory result. DNSMasq now suppresses the optional record for absent/unknown daemon state; after the boot start/containment decision, `start_services_once()` refreshes DNSMasq so the final config reflects whether VLMCSD actually started. Explicit VLMCSD RC restart already refreshes DNSMasq after the service transition.
- Updated the existing DNSMasq source checker to enforce the live-process gate and post-start refresh ordering. Local compile/Python execution is unavailable and not claimed. Exact replacement-SHA DNSMasq and Process Actions are required; runtime firewall-revocation refresh remains the next narrow review. Firmware L3 and physical-router L4 remain NOT VERIFIED.

## 2026-12-31 — bound EINTR retries in the IPv6 sysctl snapshot reader

- Parent main: `e4cb2d9d734f03b53d045614aa785dff8eaab0d9`. Review found `bridge_ipv6_read_disable_state()` used an unbounded `do/while (errno == EINTR)` around the procfs `read()`; a sustained signal stream could trap LAN/WAN bridge setup indefinitely before topology mutation.
- Added an eight-retry policy helper, bounded production read loop, GNU89 regression for the exact retry budget/non-EINTR/null-counter cases, and a source contract preventing the unbounded loop from returning. The WAN route and WAN teardown workflows already watch the production file, policy header and test; no path-filter changes were needed.
- Exact parent e4 Process #53022722816 was IN_PROGRESS at the last check; the other 10 triggered runs completed PASS. No local checkout/C compiler/Python execution is available or claimed. Exact replacement-SHA WAN route/teardown/Process/XY-C1 validation remains required; firmware L3 and hardware L4 are NOT VERIFIED.

## 2026-12-31 — align Process lifecycle checker with WAN bridge selector result API

- Parent main: `31c638cf10cf77372fed82579f7a11e5be83225f`. Exact-head Process lifecycle run #53021012909 failed in its final LAN/WAN integration checker with `ValueError: substring not found`: the assertion still searched for `switch_config_vlan(0)`, while `full_restart_wan_with_start_status()` correctly uses `switch_config_vlan_with_result(0, &switch_bridge_mode)` and forwards the selector to `config_soft_bridge_lan()`.
- Updated the workflow contract to require the result-returning API and verify selector forwarding/order. Product C source is unchanged. Exact replacement-SHA Process validation is required; no local checkout or local Python execution is available/claimed.
- On parent 31c638: WAN route #53021012984, WAN teardown #53021012479 and AI handoff #53021012917 PASS; Process #53021012909 FAIL; XY-C1 #53021012828 and Wireless DBDC #53021012798 were IN_PROGRESS. Firmware artifact/TRX L3 and physical-router L4 remain NOT VERIFIED.

## 2026-12-31 — restore WAN bridge IPv6 sysctl state on rollback

- Exact main parent: a7783208d5c2bef0960e1f047c7c0191ee1cd9b7. WAN route Actions #53020176070 and AI handoff #53020176090 both PASS after the compact LAN rollback locator correction; all 10 push-triggered workflows on a778 completed successfully.
- Source review found `config_soft_bridge_wan_internal()` disabled IPv6 on both WAN members before attachment and, for secondary bridges, on the bridge itself, but rollback restored topology/UP state without restoring prior `disable_ipv6` values. The later multi-bridge batch rollback also removed owned member VLANs without carrying/restoring IPv6 snapshots.
- Added per-bridge ownership snapshots, a restore-mask policy, and GNU89 regression cases. Local rollback restores only members proven detached and not removed; restores an existing bridge only when both memberships are safe; skips deleted VLANs and newly-created bridges; ambiguous members remain IPv6-disabled. Batch rollback carries the state until reverse detach/removal completes and accumulates restore errors while attempting other safe interfaces.
- Updated the WAN VLAN source contract to check snapshot-before-write order, the secondary bridge gate, restore-mask safety, and both local and batch rollback. Exact-SHA WAN route and WAN teardown sanitizer Actions are required; no local checkout/C compile is available or claimed. Firmware artifact/TRX L3 and physical-router L4 remain NOT VERIFIED.

## 2026-12-31 — fix compact LAN bridge rollback locator

- Exact parent: fb618da7a3faf5824fd1c6fce0d2b79793fcc9d2. The updated WAN route run #53019883920 passed all preceding compiled regressions and progressed through the source contract checks, then failed because the new checker removes all whitespace from `soft_lan_compact` but still searched for the spaced token `goto rollback;`. The production source contains the correct rollback jump; this was a checker normalization mismatch.
- Updated the locator to search for `gotorollback;` in the whitespace-free source view. No product source behavior changed. A new exact-SHA WAN route run is required to validate the full checker.
- WAN teardown #53019548535 on parent dde3df completed SUCCESS, including the GNU89 + ASan/UBSan bridge IPv6 snapshot/disable/restore test and the final rollback source contract.
- No local checkout is mounted; local test execution is not claimed. Firmware artifact/TRX L3 and physical-router L4 remain NOT VERIFIED.

## 2026-12-31 — update WAN VLAN checker for IPv6 state rollback coverage

- Exact parent SHA: dde3df374fcc444af6bb4340cc30042a40b35c88. WAN interface teardown run #53019548535 compiled the new bridge IPv6 policy tests under GNU89 + ASan/UBSan and passed all of its source checks, including the new LAN IPv6 snapshot/restore ordering contract.
- WAN route run #53019548076 reached the final `scripts/check_wan_vlan_setup.py` check after all earlier tests passed. It failed only because that older checker still required the old test function names (`test_success_order`, etc.) after the suite was expanded and renamed to cover exact state snapshots and restoration. No production behavior failed.
- Updated the WAN VLAN checker to assert all new disable/snapshot/restore regression cases, validate the snapshot/restore policy callbacks, check the LAN rollback ordering and fail-closed membership guard, and verify the bounded sysctl reader.
- Exact replacement-SHA Actions must confirm the checker update. Current parent's inventory run #53019548046 passed; workflow-size guard #53019548638 passed. Process lifecycle #53019548445 was pending and WAN route #53019548076 was the sole observed completed failure before this correction. a3a6e4d's Process run #53019103742 later completed cancelled, not failed.
- No local checkout is mounted; no local compilation is claimed. Firmware artifact/TRX L3 and physical-router L4 remain NOT VERIFIED.

## 2026-12-31 — restore LAN VLAN IPv6 state after failed bridge transition

- Main parent: a3a6e4d818727b2c8ca3da15d240114172f3d60d. Review of `config_soft_bridge_lan()` found that the bridge-enabled path disables IPv6 on `eth2.1` before port membership changes, but rollback restored bridge membership and the VLAN administrative UP/DOWN state without restoring the previous `disable_ipv6` sysctl. A reused pre-existing VLAN could therefore remain IPv6-disabled after the topology transition had been rolled back.
- Added checked snapshot/restore policy helpers and tests for preserving both prior boolean states, read/write failure short-circuiting, and validation before writes. The production reader validates the interface name and parses the kernel sysctl without treating a missing/unreadable value as a default.
- `config_soft_bridge_lan()` snapshots the VLAN state before disabling it, records that a write was attempted even if the write reports failure, and restores the prior value after topology rollback. It skips restoration if VLAN membership is ambiguous (fail closed), and skips the sysctl write if a newly created VLAN was successfully removed.
- Added GNU89 + ASan/UBSan Actions coverage and source-order assertions in `wan-teardown-stability.yml`. No local checkout is mounted; local C compilation is not claimed. Exact replacement-SHA Actions must validate the tests and source contract. Firmware artifact/TRX L3 and physical-router L4 remain NOT VERIFIED.

## 2026-12-31 — follow switch VLAN implementation behind compatibility wrappers

- Main parent: 412e6ecdbddf2a543af64e58b3d30ac6c4cce803. Its exact-head push had 10/11 workflows PASS; Process lifecycle #53018332602 FAILED in the final LAN/WAN bridge integration checker at its switch VLAN implementation contract. The traceback was `AssertionError` at embedded checker line 857, which maps to the stale assertions expecting VLAN-rule transaction internals inside `switch_config_vlan(int first_call)`.
- Production source deliberately moved the transaction body to `switch_config_vlan_internal(int first_call, int *bridge_mode_out)`, while the old public API and result-returning API are thin compatibility wrappers. The checker now inspects the internal implementation for VLAN rule staging, topology application, and RT3352 isolation-reset error behavior; it separately verifies each public wrapper delegates to the internal function with the correct output pointer.
- This is a source-contract correction only; production firmware code is unchanged. Exact replacement-SHA Process lifecycle Actions must confirm it. Parent SHA 66d325c XY-C1 #53016574028 and Wireless DBDC #53016573961 statuses are recorded separately below; no results from those parent runs are attributed to this checker child.
- No local checkout is mounted; no local Python/C test is claimed. Firmware artifact/TRX L3 and physical-router L4 remain NOT VERIFIED.


## 2026-12-31 — anchor LAN identity snapshot checker to its own failure gate

- Main parent: 74ba4ae2134272590a70e6618d632c9844de3969. Exact-head Process lifecycle run #53017538695 passed the first 133 job steps and failed in the final LAN startup integration contract. The source checker selected the first `if (operation_status != 0)` in `start_lan()`, which belongs to the earlier GMAC2 bridge-mode snapshot preflight rather than the later `rc_wan_nvram_copy_snapshot()` failure path.
- Anchored the error-gate locator after the identity snapshot call. Production `start_lan()` already returns a failed identity snapshot before LAN bridge `ifconfig`; the regression continues to verify identity fields → checked snapshot → fail-closed return → interface activation ordering. No production C behavior changed.
- No local checkout or local Python/C execution is available/claimed. Exact replacement-SHA Process lifecycle Actions must confirm the checker correction. Firmware artifact/TRX L3 and physical-router L4 remain NOT VERIFIED.

## 2026-12-31 — update process lifecycle checker for shared LAN/WAN VLAN snapshot

- Main parent: eeec1da3e280166f212896d9dc903373c7ab9c60. Exact production parent 66d325c98d49bd450616b494064763fd47c8ad34 had Process lifecycle run #53016573959 fail only in the final LAN startup/bridge integration source checker; preceding process, procfs, service and bridge regressions passed. Traceback was ValueError: substring not found at the obsolete lan_wan_bridge_mode_status(&wan_bridge_mode) locator.
- Production init_bridge() already moved to lan_switch_vlan_nvram_snapshot() so WAN bridge member selection and switch VLAN programming use one checked generation. Updated the integration contract to require router-mode guard → snapshot read → snapshot validity/mode publication → rc_bridge_init_wan_port_uses_vlan() fail-closed result → wireless preflight, and confirmed the same snapshot is forwarded into switch_config_vlan().
- This is a checker-only correction; production behavior is unchanged. Exact replacement-SHA Process lifecycle validation is required. No local checkout or local Python run is available/claimed. Firmware artifact/TRX L3 and physical-router L4 remain NOT VERIFIED.

## 2026-12-31 — clear stale WAN bridge-port isolation on mode changes

- Main parent: f8081f72f2c191574e4124ffa48a8882d0b71b0f. Source review found config_soft_bridge_wan_internal() only wrote sysfs brport/isolate_mode=1 for the BETWEEN mode and never wrote 0 for NONE/other modes. The function reuses existing bridge/VLAN interfaces and br_add_del_if_tracked() supports already-attached members, so per-port state can survive a mode change; disabling isolation then left stale inter-port isolation enabled.
- Added bridge_port_isolation_mode_value() and GNU89 regression cases for NONE, another non-BETWEEN mode, BETWEEN, and an unexpected value. The WAN builder now computes the desired 0/1 value and applies it to both the physical WAN port and WAN-side VLAN port on every br_id<2 configuration. Any setter failure enters the existing rollback path before bridge activation. The WAN source checker enforces both setters, error handling, ordering and removal of the BETWEEN-only guard.
- The exact previous SHA f8081f72f2c191574e4124ffa48a8882d0b71b0f had all 12 push-triggered Actions PASS, including WAN route #53015772781, WAN teardown #53015772821, AI handoff #53015772902 and workflow-size #53015772805. Exact SHA 66d325c98d49bd450616b494064763fd47c8ad34: WAN route #53016574063 PASS (all 70 steps), bridge membership/teardown #53016574201 PASS (GNU89 -Wall -Wextra -Werror with ASan/UBSan), and AI handoff #53016574041 PASS. At handoff, 36/40 exact-head workflows were PASS, zero failed, and XY-C1 #53016574028, Process inventory #53016573959, NVRAM transaction audit #53016574060, and Wireless DBDC cross-build #53016573961 remained IN_PROGRESS. No artifact/TRX L3 or hardware L4 claim is made.
- No local checkout is mounted; no local C/Python execution or firmware build is claimed. Firmware artifact/TRX L3 and router hardware L4 remain NOT VERIFIED.

## 2026-12-31 — align WAN rollback source contracts with fail-closed restoration

- Main parent: 1fbd5f179d057c37027cdfef5ac990220c328bfc. Bridge membership C regression #53015413244 PASS; AI handoff #53015413018 PASS. WAN teardown #53015413044 failed in the newly appended inline checker because whitespace was removed from the function body but the keep-down locator still searched for the spaced token `else if`. Production rollback and membership-policy test did not fail.
- WAN route #53015412772 exposed a second obsolete assertion in scripts/check_wan_vlan_setup.py: it required every pre-existing UP bridge to be reactivated after setup failure. That is exactly the unsafe path fixed by 1fbd5f1. Updated the contract to require ownership-confirmed detach for restoration and verify the fail-closed keep-down branch plus the two detach-failure regression cases.
- The exact 1fbd5f1 push had 27 PASS, 2 checker failures (WAN route and WAN teardown), and 12 PENDING/IN_PROGRESS at inspection. XY-C1 Firmware Validation remained IN_PROGRESS; firmware artifact/TRX L3 and hardware L4 are not claimed.
- This slice changes only the two source-contract checkers and continuity records. No local checkout is mounted, so no local Python run is claimed; the two corrected workflows must verify this commit.

## 2026-12-31 — keep pre-existing WAN bridge down when rollback cannot prove port detachment

- Main parent: eaf122aed3e2e031a3a50cf7fe320feb89e7e995. Source audit found a fail-open rollback path in config_soft_bridge_wan_internal(): after it shuts down an existing bridge and adds a port, a later attach/config failure can make br_add_del_if() detach fail or remain ambiguous. The rollback correctly records the port as not safely detached, but the old `else if (bridge_was_up)` unconditionally re-enabled the pre-existing bridge. The new policy only permits restoring UP when both attempted WAN/VLAN member detaches are confirmed safe; otherwise it explicitly keeps the old bridge down and reports that ownership could not be proved.
- Added GNU89 policy regression cases for both member-detach failure directions and a workflow source contract tying the tested policy to the actual WAN rollback branch. The existing bridge-cleanup-hotplug workflow compiles bridge_membership_policy.c with ASan/UBSan; wan-teardown-stability runs the new integration contract.
- Exact eaf122 Actions: AI handoff documentation #53014563016 PASS; MiniUPnP UDP #53014562916, SSDP framing #53014562917, network/lease input #53014562946, NFQUEUE #53014562978, select bounds #53014563042, options parser #53014562980, and 802.1x #53014563024 all PASS. Frozen backup remains 72f4f157a084f8184b9597ca5bf334b8080e5807.
- No local checkout is mounted; local C/Python execution is not claimed. New exact-SHA CI is required to validate the regression. Firmware artifact L3 and router hardware L4 remain NOT VERIFIED.

## 2026-12-31 — satisfy exact end-of-session handoff checkpoint contract

- Main parent: 79fe435215ef6ef68de7c5588158b05c0a9a063d. AI handoff documentation run #53014340280 failed only because SESSION_HANDOFF.md had the mandatory checkpoint heading but omitted the exact required sentence: “The checkpoint is mandatory; a document edit is conditional.” Added the sentence and retained the end-of-session live-state/action accuracy check.
- On exact parent SHA 79fe435215ef6ef68de7c5588158b05c0a9a063d, WAN teardown #53014340429 PASS, workflow-size #53014340277 PASS, HTTPD #53014340290 PASS, 802.1x #53014340291 PASS, and six MiniUPnP runs #53014340458, #53014340406, #53014340380, #53014340386, #53014340436 and #53014340394 PASS. AI handoff #53014340280 was the only failure.
- This is a documentation-contract correction only. The new exact-head AI handoff and workflow-size Actions must confirm it. No local checkout is mounted; local Python validation is not claimed. Firmware L3 and router hardware L4 remain NOT VERIFIED.

## 2026-12-31 — require switch selector success before WAN bridge teardown

- Main parent: a71431558557ae9083f0f0ab75647fc47074c53e. Production selector hand-off from 94b67d48d376821128277780738ca660022a2549 is now explicitly tracked by the WAN teardown source contract: switch_config_vlan_with_result() must succeed before WAN bridge disassembly, and config_soft_bridge_lan() must consume the same switch-applied selector.
- Updated .github/workflows/wan-teardown-stability.yml to check the switch VLAN call, its failure gate/abort, WAN bridge disassembly, and soft-bridge configuration in order. This workflow had not been retriggered after the older #53013260480 failure because later checker-only commits did not touch its path set; this workflow-file change triggers its own exact-head validation.
- The WAN route checker now reflects production ordering in a71431558557ae9083f0f0ab75647fc47074c53e: switch VLAN result → soft-bridge rebuild → WAN PHY restore → WAN start. Parent exact-head runs #53014174088 AI docs, #53014174196 HTTPD, #53014174198 XY-C1, #53014174090 workflow-size, and #53014174175 WAN route were IN_PROGRESS at last inspection; none is recorded as PASS here.
- No local checkout is mounted; no local compile, C/Python test or checker execution is claimed. Firmware Build/TRX/artifact L3 and physical-router L4 remain NOT VERIFIED.

## 2026-12-31 — final live-state handoff checkpoint

- Main parent SHA at checkpoint: `3fed725b65d8053eaf9b22632ba10171d8d9d9af` — docs: refresh WAN bridge handoff checkpoint.
- Backup branch: `72f4f157a084f8184b9597ca5bf334b8080e5807`; PR #1 state=closed, merged=false.
- Selector-consistency commit: not identified in the latest 20 commits; next session must inspect before assuming it landed.
- Exact-head main Actions: #53013577998 MiniUPnP network and lease text input safety=queued; #53013577991 MiniUPnP select descriptor bounds regression=queued; #53013578095 MiniUPnP NFQUEUE SSDP packet framing regression=queued; #53013578024 802.1x event-loop, descriptor and RADIUS safety=queued; #53013578021 MiniUPnP SSDP M-SEARCH header bounds regression=queued; #53013578000 MiniUPnP UDP datagram receive framing regression=queued; #53013577967 MiniUPnP options parser whitespace and pointer safety=queued; #53013578053 AI handoff documentation contract=queued.
- Selector commit Actions: none returned or commit absent.
- Combined statuses: none returned.
- No local build/test, firmware artifact or hardware result is claimed. Next: poll exact-head Actions, confirm switch-to-soft-bridge selector matching, then audit teardown selector generation.

## 2026-12-31 — live state checkpoint and WAN bridge selector audit

- Live main at checkpoint: `f2285e40fa189cdfab7b9acd71e46f94c2e3b392` — fix(wan): retain primary bridge ownership through startup.
- Frozen backup: `72f4f157a084f8184b9597ca5bf334b8080e5807`. PR #1: closed, merged=false.
- Selector consistency commit in recent history: not found in the latest ten commits; do not assume it landed.
- Exact-head workflow results:
- #53013527309 RC LED NVRAM status regression: queued (time n/a)
- #53013527281 WAN DHCP callback state stability regression: queued (time n/a)
- #53013527488 DNSMasq lifecycle stability regression: queued (time n/a)
- #53013527221 LAN authentication NVRAM credential snapshot regression: queued (time n/a)
- #53013527419 Wireless radio state regression: queued (time n/a)
- #53013527318 AP/router mode checked-consumer regression: queued (time n/a)
- #53013527338 watchdog signal lifecycle stability regression: queued (time n/a)
- #53013527269 WAN interface teardown stability regression: queued (time n/a)
- #53013527403 AP-client association status regression: queued (time n/a)
- #53013527286 VPN server lifecycle stability regression: queued (time n/a)
- #53013527317 Wireless DBDC production cross-build: queued (time n/a)
- #53013527235 WAN sysfs byte-counter status regression: queued (time n/a)
- #53013527243 NVRAM transaction boundary audit: queued (time n/a)
- #53013526977 ZeroTier lifecycle stability regression: queued (time n/a)
- #53013527075 XY-C1 Firmware Validation: queued (time n/a)
- #53013527035 miniupnpd atomic configuration publication regression: queued (time n/a)
- #53013527084 Network daemon startup wait EINTR regression: queued (time n/a)
- #53013527026 WAN IPv4 connectivity status regression: queued (time n/a)
- #53013527017 WAN gateway ARP probe socket stability regression: queued (time n/a)
- #53013527099 detect_link signal lifecycle stability regression: queued (time n/a)
- #53013527136 WAN route operation status regression: queued (time n/a)
- #53013527079 IPv6 service-type checked-read regression: queued (time n/a)
- #53013527029 Firewall Startup Stability Regression: queued (time n/a)
- #53013527023 USB modem WDM/NDIS physical identity stability: queued (time n/a)
- #53013527122 detect_internet signal lifecycle stability regression: queued (time n/a)
- #53013527052 Process inventory and lifecycle fail-closed regression: queued (time n/a)
- #53013527055 Process lifecycle inventory - f2285e40fa189cdfab7b9acd71e46f94c2e3b392: queued (time n/a)
- #53013527001 HTTPD Authentication and Security Regression: queued (time n/a)
- #53013527044 Router mode NVRAM update failure regression: queued (time n/a)
- #53013527189 DNSMasq split-DNS reload regression: queued (time n/a)
- Combined statuses:
- No combined status checks were returned.
- No local build/test or router hardware validation is claimed. Next task: inspect exact-head WAN Actions and continue auditing switch/software bridge mode hand-off and teardown consistency.

## 2026-12-31 — add combined IPTV bridge/VLAN snapshot generation regression

- Parent main SHA: `0fe970c87a160bf178c002d394ad1892b5c1bd02`. The GMAC2 `launch_viptv_wan()` path requests `WAN_VLAN_SNAPSHOT_INCLUDE_IPTV | WAN_VLAN_SNAPSHOT_INCLUDE_IPTV_PRIORITY | WAN_VLAN_SNAPSHOT_INCLUDE_BRIDGE`; existing C tests covered bridge isolation and IPTV priority separately but not this exact combination.
- Added `test_iptv_bridge_isolation_shares_vid_generation()`: after the first read, fake NVRAM advances its live generation; the test requires one transaction and verifies exact key order/count plus a coherent `wan_stb_x`, `wan_stb_iso`, CPU/IPTV VID and IPTV-priority tuple.
- Updated `check_wan_vlan_setup.py` to require the new test and its `main()` registration.
- Prior source/checker validation: WAN route #53010917936 PASS and HTTPD #53010918010 PASS on exact SHA `dda0bc9d536baec100801fa610998403013ad0e9`. AI handoff #53011055956 FAIL on `0fe970c87a160bf178c002d394ad1892b5c1bd02` solely because required `## Current repository state` was absent; the current handoff restores that heading and `## Active task`.
- No local C/Python execution was performed because no checkout is mounted. Firmware artifact and router hardware validation are not claimed.

## 2026-12-31 — satisfy the handoff checkpoint validator wording

- Parent main SHA: `dda0bc9d536baec100801fa610998403013ad0e9`. AI handoff run #53010828969 on 88e2246 passed the missing conditional-document-edit sentence after the prior correction, then failed because the handoff did not explicitly say “Before context exhaustion”. The mandatory checkpoint now includes that required phrase.
- WAN route run #53010630428 on 74754c failed in the source checker because its old compatibility-wrapper assertion expected the pre-isolation-override call signature. That checker assertion is corrected in `dda0bc9d536baec100801fa610998403013ad0e9`; exact-head WAN route #53010917936 is queued at last poll.
- No production code changed in this documentation-contract correction. No local C/Python test was run. Current exact-head build and regression results remain subject to the next Actions poll.

## 2026-12-31 — unify IPTV bridge setup with the initial VLAN snapshot

- Parent main SHA: `74754c7b45a569d1efec9f7591eb040324db5dda`. Review found `launch_viptv_wan()` used `bridge_mode` without declaring or populating it in the GMAC2 build, and its initial IPTV/CPU VLAN snapshot omitted both `wan_stb_x` and `wan_stb_iso`. The later bridge setup therefore lacked a coherent selector/isolation generation.
- Updated the initial request to include `WAN_VLAN_SNAPSHOT_INCLUDE_BRIDGE` on GMAC2 builds. The captured bridge mode and isolation are range-validated before PVID-dependent topology work, VLAN interface probing, removal or creation. The IPTV bridge call receives the validated isolation override, avoiding a separate isolation read.
- Added `check_wan_vlan_setup.py` assertions for the initial snapshot flags, selector/isolation validation order, and captured isolation passed to the IPTV bridge. The same commit fixed an earlier checker bug: source-order searches now use a no-whitespace normalized view for no-whitespace tokens.
- Follow-up `74754c7b45a569d1efec9f7591eb040324db5dda` moves the snapshot-flag assignment after all local declarations so the function retains GNU89 declaration ordering.
- WAN route run #53010020495 on the preceding test state failed at the checker whitespace search; the failure is corrected in 9c9867. Exact-head 747 runs at this checkpoint: WAN route #53010630428 IN_PROGRESS, NVRAM transaction audit #53010630358 IN_PROGRESS, XY-C1 #53010630403 IN_PROGRESS, DBDC #53010630444 QUEUED, process inventory #53010630513 QUEUED.
- AI handoff #53010235436 failed because the handoff lacked the exact conditional-update sentence; the handoff is corrected in this commit and the new exact-head run must verify it. No local tests were run because there is no mounted repository checkout; no firmware artifact or router hardware result is claimed.

## 2026-12-31 — align Process lifecycle contract with soft-bridge NVRAM snapshot

- Parent main SHA: `4b4be446a026a08a04691586f9c158bcbe63f756`. The Process integration checker still required `config_soft_bridge_lan()` to call a direct checked `lan_hwaddr` getter. That is obsolete: the function obtains bridge selector, IGMP/M2U and optional MAC in `WAN_VLAN_SNAPSHOT_INCLUDE_SOFT_BRIDGE`, selects `snapshot.lan_hwaddr`, and completes validation before interface probing and VLAN creation.
- Replaced the stale getter assertion with the exact soft-bridge flag, snapshot MAC source, rejection of alternate unchecked getters, and snapshot/validation/probe/VLAN-create ordering.
- Bridge-wait run #53009878116 on 50f912 PASS. WAN route #53009759287 on d8bc96 failed because read-count expectations omitted the new isolation key; main commit 4b4be updates count/order assertions and WAN route #53010020495 was IN_PROGRESS at last poll. Process lifecycle #53010020438 on 4b4 was IN_PROGRESS at last poll; its predecessor #53009088693 failed at this obsolete getter check. WAN teardown #53009758925 on d8bc96 PASS.
- No local test was run because no repository checkout is mounted. No firmware TRX or physical-router result is claimed.

## 2026-12-31 — restore exact atomic-commit handoff contract phrase

- Parent main SHA: `d9886f0a61bd7904220b7115dc1e06b08c428a60`. AI handoff check #53006483398 failed because the continuity text described a complete tree and one commit but omitted the validator's exact required phrase “one atomic main commit”. The handoff now explicitly states that every logical task lands as one atomic main commit.
- WAN route run #53006483375 passed after invalid flag fixture 256 was changed to 512 in `e2bbb09d2e132878bd9084bc3ba120d9c9097641`. This is a documentation-contract correction only.
- The new soft-bridge-only snapshot Action was queued at last poll; exact-head route and AI handoff Actions still need verification. No local tests, firmware L3 or router L4 are claimed.

## 2026-12-31 — isolate soft-bridge snapshots from unrelated VLAN selector reads

- Parent main SHA: `e2bbb09d2e132878bd9084bc3ba120d9c9097641`. Follow-up review found that reusing the WAN VLAN snapshot reader for `config_soft_bridge_lan()` also read `vlan_filter` and, when enabled, `vlan_vid_cpu`, although this bridge operation does not use either. That would introduce a new failure dependency on unrelated VLAN settings.
- The snapshot reader now treats the exact `WAN_VLAN_SNAPSHOT_INCLUDE_SOFT_BRIDGE` request as bridge-only: it captures mode, IGMP/M2U and optional LAN MAC in one transaction, but skips VLAN filter/CPU VID/priority/port values. Mixed-purpose requests retain the existing VLAN read path.
- Strengthened the soft-bridge generation and disabled-mode C regressions with deliberately malformed VLAN filter/CPU VID values and exact read counts; the request must still succeed without touching those keys. Source checker now protects this independence.
- Parent `e2bbb09d2e132878bd9084bc3ba120d9c9097641`: the WAN route run for the previous production/test commit was pending at last poll after correcting the old invalid flag literal; AI handoff was pending. No local C/Python test is available. Current exact-head Actions must confirm.
- Firmware L3 and router L4 remain NOT VERIFIED.

## 2026-12-31 — correct invalid VLAN snapshot flag fixture

- Parent main SHA: `9b8326abe5d18b839c7154167836cbc6693cf86d`. The new soft-bridge snapshot flag reserves bit `0x100`; the existing invalid-argument regression still used decimal 256, which is now a valid option. WAN route #53006125315 failed in the ASan/UBSan executable at `test_vlan_snapshot_invalid_arguments_fail_before_transaction`, line 524.
- Changed the invalid-flag fixture to decimal 512 (`0x200`), which remains outside `WAN_VLAN_SNAPSHOT_VALID_FLAGS`. No production code changes in this correction.
- Parent AI handoff #53006125559 failed because the handoff omitted the exact phrase `Before context exhaustion`; it is inserted in the mandatory checkpoint below. Parent WAN DHCP callback #53006125750 and WAN interface teardown #53006125369 passed. No local test was run; current exact-head Actions must confirm.
- Firmware L3 and router L4 remain NOT VERIFIED.

## 2026-12-31 — capture LAN bridge MAC pointer before interface probe

- Parent main SHA: `88c27cd75dd783d15eb98d105a7546bc1e39e12a`. Structural review found the new `config_soft_bridge_lan()` checker expected the snapshot MAC pointer to be selected before VLAN interface inspection, while the implementation passed `snapshot.lan_hwaddr` directly only at the later VLAN creation call. Moved that selection immediately after bridge-mode validation, before the first interface probe; the actual VLAN creator uses the selected pointer.
- This is a follow-up correctness/contract alignment to the LAN soft-bridge snapshot commit. No Actions had completed for parent WAN route #53006125315 at this point; all other exact-head checks were queued/in progress. No local C/Python test was run.
- Next: inspect this commit's WAN route, WAN teardown, and WAN DHCP callback Actions; resolve exact-head failures. Firmware L3 and router L4 remain NOT VERIFIED.

## 2026-12-31 — snapshot LAN soft-bridge settings before topology changes

- Parent main SHA: `aa23cd6b8ae7343eb439da5cabe7f6729789ec8b`. `config_soft_bridge_lan()` read `ether_igmp`, `ether_m2u`, `wan_stb_x` and `lan_hwaddr` in separate NVRAM operations, then used the tuple for one bridge/VLAN transition. A concurrent UI update could combine values from different configuration generations.
- Added `WAN_VLAN_SNAPSHOT_INCLUDE_SOFT_BRIDGE` to the checked VLAN snapshot policy. It now reads the bridge selector, IGMP and M2U switches, and (when bridging is enabled) the bounded LAN MAC override under one transaction; any read/close error invalidates the entire snapshot. `config_soft_bridge_lan()` validates the captured selector and consumes only snapshot values before probing the VLAN interface.
- Added regressions for generation consistency across concurrent mutation, skipped MAC read when bridge mode is disabled, and read-failure close/output invalidation. Updated `check_wan_vlan_setup.py` to forbid returning to split reads.
- Parent `aa23cd6b8ae7343eb439da5cabe7f6729789ec8b`: all 11 exact-head Actions PASS, including WAN DHCP callback #53005627917, HTTPD #53005627958, MiniUPnP/802.1x suites, workflow-size #53005627889 and AI handoff #53005627865. No local C/Python execution was run; current-head WAN route Actions must execute the added VLAN policy regression.
- This is an isolated bridge-configuration consistency correction; firmware Build/TRX/artifact L3 and physical-router L4 remain NOT VERIFIED.

## 2026-12-31 — fix WAN callback workflow IPTV test-file assertion scope

- Parent main SHA: `bec8dbe133c4eb85ef7c28db88aedcc589cd177c`. Exact callback run #53005384586 failed at Python line 1512 with `NameError: name 'static_test' is not defined`: the new mode-regression assertion ran before the workflow assigned `static_test` at line 1540. Updated the early assertion to read the test file directly; the later shared `static_test` variable remains used by the original checks.
- All preceding compile/regression steps in #53005384586 passed, including `Compile and run static IPTV startup status regression`. The failure was in the checker variable reference, not in the C mode-guard regression.
- Parent `bec8dbe133c4eb85ef7c28db88aedcc589cd177c` exact WAN route #53005384948 and WAN teardown #53005384619 were still in progress at last poll; Process inventory #53005384722 and the workflow-size/AI-handoff checks were also pending. Recheck the new commit's exact-head Actions rather than reusing parent results.
- No local C/Python tests were run. Firmware L3 and physical-router L4 remain NOT VERIFIED.

## 2026-12-31 — reject unsupported IPTV startup modes and align callback snapshot contracts

- Parent main SHA: `1a7c0ae0035ce3a2c8caf26b15359dfdf1304131`. UI-supported modes are DHCP (0), ZeroConf (1) and Static IP (2); the transactional reader accepted arbitrary integers, allowing corrupted -1/3 values to fall through to the dynamic DHCP branch. It now rejects values outside 0..2 immediately after the selector read and before dependent settings or WAN MAC.
- Added C regression for negative and above-range modes: exactly one selector read, exactly one transaction close, and no partial snapshot. Updated the shared WAN checker and callback workflow to require the range guard and test. The callback workflow's earlier compact/raw source offset assertion was corrected in `1a7c0ae0035ce3a2c8caf26b15359dfdf1304131`.
- On `b6ceb2c07716f3e4e6b895c75978f1996a731e81`, callback #53004604750 failed only at the source-contract assertion caused by that offset mismatch; `1a7c0ae0035ce3a2c8caf26b15359dfdf1304131` queued callback #53004971529 after fixing it. AI handoff #53004604719 and workflow-size #53004604706 passed.
- Rotated the oldest 100 root records verbatim into `docs/dev-log/2026/12/part-099.md`; retained 19 old entries plus this one. No local C/Python test was run; exact-head Actions must confirm. Firmware L3 and router L4 remain NOT VERIFIED.

## 2026-12-31 — repair WAN DHCP callback workflow for transactional IPTV snapshot

- Parent main SHA: 2c222917fa3ed1343014d36e18060d6713a77f59. WAN DHCP callback run #53003415126 failed only at the tail of its large source-contract step: assertions at lines 1462–1491 still required the pre-snapshot `viptv_mode`, `viptv_*_setting` locals and three independent reads. The checked production path now reads mode, static tuple and WAN MAC in one `wan_viptv_config_snapshot_read()` transaction and validates/copies before interface inspection; existing C regressions passed earlier in that run.
- Updated the workflow contract to assert the coherent snapshot, fail-closed read, validation/copy ordering before VLAN probe and old-VLAN cleanup, and the snapshot helper's requested keys. Existing callback and static IPTV policy checks remain.
- Parent `f3d42849e01e17230bd5630eae640a1204fd75fd`: WAN route #53003754657 and WAN teardown #53003754613 PASS; handoff documentation cap failure was corrected by `2c222917fa3ed1343014d36e18060d6713a77f59`, whose AI handoff and all triggered push workflows PASS.
- No local test execution is available. Re-run exact-head WAN DHCP callback, WAN route and WAN teardown Actions; firmware L3 and physical-router L4 remain NOT VERIFIED.

## 2026-12-31 — compact handoff after exact-head CI size failure

- WAN route, WAN teardown, HTTPD, 802.1x and all MiniUPnP regressions passed on `f3d42849e01e17230bd5630eae640a1204fd75fd`. AI handoff validation failed solely because `SESSION_HANDOFF.md` was 65,647 bytes (111 bytes over the 65,536-byte cap); compacted the newest handoff entry without deleting historical records.
- The same code lineage adds a coherent NVRAM snapshot for bridge-selected LAN VID/priority fields and removes the post-mutation per-port reads. Exact-head validation is recorded above; firmware build and physical router remain unverified until their specific checks finish.

## 2026-12-31 — align static IPTV gateway checker with transactional configuration snapshot

- Parent main SHA: `b3acc36b53cd78a086453ffdb10eef20e05d07b5`. WAN route run #53003145844 on prior checker SHA `9e5dd891f84185af1b377af1d621b13c91e63354` and WAN teardown run #53003414879 on this parent both reached the same stale assertion in `scripts/check_wan_manual_gateway.py`: it still searched for removed `viptv_addr_setting` / `viptv_gate_setting` locals after the transactional IPTV snapshot refactor.
- Updated the semantic contract to check the snapshot read and fail-closed gate, address/netmask plus optional-gateway validation before VLAN probe/teardown, callback validation before ifconfig/NVRAM publication/route add, lifecycle operation ordering, and existing snapshot/startup regressions. Production source is unchanged.
- Earlier WAN route run #53002721069 on `fa621b5e94b1881b3f89946c95b3139fd57cef54` first exposed stale `check_wan_vlan_setup.py` assumptions; `9e5dd891f84185af1b377af1d621b13c91e63354` corrected that separate contract. The static IPTV ASan/UBSan regression passed there before the checker failed.
- No local checkout or local C/Python test execution is available. Validate this correction through exact-head WAN-route and WAN-teardown push Actions; target firmware L3 and router L4 remain NOT VERIFIED.

## 2026-12-31 — align Process integration checks with atomic VLMCSd/iperf3 restart

- Updated the integration checker to keep the direct C stop/re-probe contract for Shadowsocks, while requiring VLMCSd/iperf3 to use checked enable, disabled stop, listener preflight and one locked script restart action. Their shell tests cover ABSENT-only recovery and cross-process serialization.

## 2026-12-31 — refresh Process PPP rollback contract

- Updated Process inline source checks for the new two-phase rollback: stop PPPD, normalize detector route/firewall cleanup, then attempt interface cleanup and preserve the first error. Parent failure was only a stale assertion; callback state C regression passed.

## 2026-12-31 — fix PPPoE rollback checker substring collision

- PPPoE regression passed. WAN-route source checker matched `cleanup_status = eval(` inside `route_cleanup_status = eval(`; start the second search after the detector cleanup argument. Production code unchanged; exact-SHA Actions will revalidate.

## 2026-12-31 — clean stale PPPoE-MWAN policy on failed multi-WAN startup

- After rollback fences callback generations, old ip-down hooks are rejected; prior rollback stopped PPPD and removed macvlans/credentials but missed owner-tagged routes/firewall installed by a fast partial peer. Added locked `detect.sh --cleanup-only` and invoke it after successful PPPD stop, before interface cleanup, bypassing NVRAM/br0 reads and preserving unrelated routes/rules.
- Added state-isolation regression and source order contract. No local test/C build is claimed; exact-SHA Actions are the validation gate.

## 2026-12-31 — align HTTPD Samba header source contract with WINS renderer split

- Exact-head HTTPD security run #52979397871 failed in an inline source assertion because it anchored workgroup/NetBIOS safety checks at the public wrapper after WINS renderer extraction. Updated the contract to anchor at `write_smb_conf_header_with_wins_enabled()` and independently require the ABI wrapper to follow it. Production behavior unchanged.
- On parent `8b7236aa8275201879b727c09082f4fd078a1d73`, AI handoff and MiniUPnP/802.1X/LLTD checks passed; Process fail-closed was still running.

## 2026-12-31 — make VLMCSd restart log assertion case-insensitive

- Exact-SHA fail-closed Process run #52978914980 reached the final optional-daemon checker after all preceding regressions passed. It failed only because the new production message starts with `Restart aborted` while an older source contract searched lowercase text. Updated the log check to normalize case; runtime behavior unchanged.
- Iperf3 process lifecycle #52978914792, Process lifecycle inventory #52978914804 and AI handoff #52978914763 passed on parent `06fd1a351fbccdd55fce090eb5acf4c53215ce83`.

## 2026-12-31 — align restart source contracts and export Iperf3 test root

- Exact-SHA Process run on `be5bab27c5b3b6f1de133cf1f940f42eec40275b` exposed stale source assertions expecting split VLMCSd/iperf3 stop/start. Updated the checker to require the new single-script restart action for both.
- Exact-SHA Iperf3 run on `379fa7810d1a17b570f347bfc421be6a341c755d` passed the new failed-stop ABSENT/RUNNING/UNKNOWN cases, but the cross-process helper could not resolve `$TMP_DIR/functions.sh`; exported the fixture root to child shells.
- No local test/compile claim; revalidate both fixes on the next exact SHA.

## 2026-12-31 — serialize iperf3 restart as one lifecycle transaction

- Reworked `restart_iperf3()` to use the script's single locked `restart` action instead of separate stop/start invocations. A competing RC stop/start can no longer interleave between daemon teardown and replacement launch.
- Preserved ABSENT-only stop-error compensation; RUNNING/UNKNOWN abort. Added shell state and cross-process locking regressions plus source contracts.
- No local shell execution or compile is claimed; exact-SHA Process and iperf3 workflows are the acceptance gate.

## 2026-12-31 — serialize VLMCSd restart as one lifecycle transaction

- `restart_vlmcsd()` previously called separately locked stop/start paths. It now invokes one `vlmcsd.sh restart` action; the script holds its per-daemon lock across both phases. Disabled mode keeps the existing checked stop path.
- Added ABSENT-only compensation after a stop error, RUNNING/UNKNOWN rejection, cross-process stop-vs-restart coverage and Process source contracts.
- No local shell execution or compile is claimed; exact-SHA Process Actions are the acceptance gate.

## 2026-12-31 — validate WINS snapshot and smb.conf/daemon generation

- Commit `fc0438cf82f464a51dea9983e561f61451b28b53` fixed the WINS enable TOCTOU between startup's early check, smb.conf generation, and nmbd start/reload by revalidating after account/config serialization and passing one captured value to the renderer.
- Exact-SHA CI: Samba share configuration stability #52977041458 PASS; Actions workflow-size guard #52977041488 PASS; AI handoff #52977041509 PASS; Process lifecycle inventory #52977041522 PASS. Process inventory/lifecycle fail-closed #52977041390 and XY-C1 firmware workflow #52977041435 were IN_PROGRESS at the time of recording.
- No local compile, firmware/TRX build, or router hardware validation is claimed.

## 2026-12-31 — bind WINS daemon transition to its locked configuration snapshot

- Parent main SHA: `dd3e47949d4e089812c74274ddd9fa1103c28c1b`. `start_wins()` keeps its initial disabled fast path, then revalidates `wins_enable` after acquiring both the account and Samba configuration locks. A failed locked read aborts closed; a value that became disabled exits without publishing or starting/reloading nmbd.
- Extracted the smb.conf header renderer into `write_smb_conf_header_with_wins_enabled()`. The existing exported `write_smb_conf_header(FILE *)` ABI remains as a checked-read wrapper; WINS startup passes its post-lock value directly to the renderer, so smb.conf and the nmbd transition cannot consume different generations of the enable flag.
- Extended Samba Actions source-contract checks to enforce the locked re-read ordering, disabled/error gates, and shared renderer/daemon decision. No local compile or test execution is claimed; exact-SHA Samba Actions are the acceptance gate. Firmware/TRX and physical-router L3/L4 are not claimed.

## 2026-12-31 — align Process lifecycle checker with ttyd lock-release regression output

- Parent main SHA: `5e84f74ed8ab26e87cecd9dd063a4fc27e575f0f`. Exact-head Process inventory/lifecycle run #52976242592 failed only after the ttyd shell regression completed successfully: `scripts/check_optional_app_start_status.py::check_ttyd` still expected the old success marker from before the new lock-release fault-injection cases.
- Updated the checker to require the new marker emitted by `trunk/user/ttyd/tests/ttyd_lifecycle.sh`. The shell syntax and lock-release/primary-error precedence cases themselves passed in that run; no production code change was needed.
- No local shell execution is claimed. Verify this fix with the exact-SHA Process inventory/lifecycle Actions before relying on it.

## 2026-12-31 — propagate ttyd lifecycle-lock release failures

- Parent main SHA: `1eac41b3e5a7381dd617f1d7d6527bd891c15da0`. Process lifecycle run #52975377059 for that exact SHA completed SUCCESS (job #164021236763); this included the ttyd checked-NVRAM regression and the broader Process lifecycle source-contract checks.
- Fixed a concrete exit-status loss in `trunk/user/ttyd/ttyd.sh`: the final `pl_lifecycle_lock_release` result was ignored, so a successful start/stop/restart could return zero despite failing to close its lifecycle lock descriptor. The script now logs and returns the release error when the requested action succeeded, while preserving the original operation error if both fail.
- Extended `ttyd_lifecycle.sh` with an injected release-failure case after successful start and a dual-failure case proving an NVRAM read error remains primary. The test mock still closes fd 8 before returning the injected status, so child descriptor-leak checks retain their real behavior.
- Workflow already path-filters both ttyd production script and regression test. No local shell execution was available; validate with exact-head Process lifecycle Actions. Firmware/TRX and physical-router L4 are not claimed.

## 2026-12-31 — normalize Process source contract consistently

- Fixed the test-only Process workflow assertions to remove all whitespace before matching C function calls, option assignments, and the XUPnPD Lua branch selector. This eliminates false negatives caused by spaces after commas/parentheses. Production code was not modified.

## 2026-12-31 — refresh Process workflow snapshot assertions for UDPXY and XUPnPD

- Earlier Process lifecycle regression failed at the embedded Python startup contract because it still required old XUPnPD locals and direct reads of `lan_ipaddr_t`, `udpxy_enable_x`, and `xupnpd_udpxy` inside the daemon body. It also expected UDPXY to read `udpxy_clients` and `udpxy_renew_period` independently. These checks no longer matched the transaction snapshot helpers.
- Replaced those assertions with callback/key ownership checks, two-phase snapshot ordering, disabled-service behavior, preflight-before-full-snapshot ordering, and proof that the Lua URL rendering segment performs no NVRAM reads. Included the new snapshot unit-test markers.
- Parent SHA `2e5f1d0b3c818e415c867d91398d5491da63123d`: Process inventory #52974724901 PASS; Wireless DBDC #52974726009, XY-C1 firmware validation #52974724804, and NVRAM transaction audit #52974724780 were still PENDING. No hardware L4 claim.

## 2026-12-31 — align DNSMasq WINS DHCP advertisement with Samba service default

- Parent main SHA: `cb013f8ec642dad086d70d30d24a27b340181b0f`. On that exact SHA the Samba share stability run #52974364423 passed, including GNU89 policy tests and the updated source contract. Process inventory/lifecycle #52974200895 remained in progress at the last poll after its mixed-offset checker correction.
- Found a second consumer of the same WINS fallback: DNSMasq's coherent DHCP snapshot used missing-value default 0 for `wins_enable`, while `start_wins()` and `smb.conf` now consistently use `SAMBA_WINS_ENABLE_DEFAULT == 1`. When `dhcp_wins_x` was unset/invalid and `wins_enable` absent, nmbd was enabled but dnsmasq omitted its WINS DHCP option. The DNSMasq policy now imports the shared Samba default and uses it for the same transactional snapshot.
- Added a regression with both `dhcp_wins_x` and `wins_enable` absent, strengthened the Python checker and workflow source contract, and added the shared policy header to DNSMasq push/PR path filters.
- No local compile is claimed. Exact-SHA DNSMasq lifecycle Actions must verify the regression; firmware/TRX and physical-router L4 are not claimed.

