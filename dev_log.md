## 2026-12-30 — Align lifecycle source contracts with the expanded boot rollback API

- The new `start_services_once()` contract now has both `fatal_rollback_status` and `fatal_rollback_errno` outputs. Exact 4fc Actions exposed stale two-argument function-body markers in unrelated host source contracts; their production tests had reached those source checks without reporting C runtime regressions.
- Update the old function marker in AdGuardHome, Shadowsocks, networkmap, MiniUPnP, SQM, LLTD, DNS forwarder, SkipDBv2, VPN server, bridge wait, firewall revocation, IPTV teardown, and process lifecycle checkers; also update the embedded PID 1 notification and watchdog workflow source contracts. Preserve the existing behavioral assertions and let the dedicated wireless rollback checker validate the new errno path.
- Exact failing source-contract steps on 4fc: AdGuardHome #52836701487, Shadowsocks #52836701454, notification #52836701417, networkmap #52836701399, MiniUPnP #52836701380, SQM #52836701285, LLTD #52836698370, DNS Forwarder #52836698362, SkipDBv2 #52836698339, VPN server #52836698256, bridge waits #52836698245, process lifecycle #52836698233, firewall revocation #52836698217, WAN teardown #52836698158, watchdog #52836698016. These are compatibility assertion updates, not production changes.
- Parent main SHA: `02115b8593417f4b33e65717e7db540c8c3408d0`; exact-head reruns pending.

## 2026-12-30 — Preserve the selected radio-stop errno across retry diagnostics

- Follow-up inspection found that capturing errno around `wireless_restart_stop_band_with_retry()` was insufficient: the helper logs after the individual stop attempts, and `logmessage()` can overwrite errno. When both full-band stop attempts fail, the retry policy deliberately returns the first status; the helper must therefore restore the first attempt's errno after logging, rather than expose a diagnostic or second-attempt errno.
- Capture errno immediately around both attempts, add `wireless_restart_stop_retry_errno()` alongside the existing status selector, and restore errno selected by the same policy before returning. A successful retry clears errno. Add GNU89 policy regression cases for first-failure selection, successful retry and retry-only fallback, and extend the 802.1X boot checker plus wireless restart workflow contract for the new out-parameter signature.
- Production follow-up is on top of `4fcff551104595d6761800b858e8c8f13cf1a4c5`; exact Actions pending. Parent main SHA: `782f3ad7a80ec006edd49810022e56587fad7f75`.

## 2026-12-30 — Scope HTTPD DNSMasq snapshot assertion to the internal stop helper

- Exact HTTPD run #52836453051 on `6d871cc25f37a750c98d1400cee1eabe640b92ca` passed all preceding DNSMasq file safety, restart policy, lock and WAN resolver checks, then failed at the assertion that searched for `arpbind_ethers_snapshot_read()` inside the public stop wrapper slice. Snapshot acquisition lives in `stop_dns_dhcpd_locked_internal()`, before the public wrapper, so that slice intentionally excludes it.
- Point the assertion directly at the internal helper body. The separate lifecycle checker already verifies that public stop enables compensation and rollback/restart disable duplicate compensation. Workflow-only fix; no production source change.
- HTTPD workflow remains below the 486400-byte guard: 486400 UTF-8 bytes (was 486360). Parent main SHA: `4fcff551104595d6761800b858e8c8f13cf1a4c5`; exact-head rerun pending.

## 2026-12-30 — Preserve the primary wireless rollback errno through PID 1

- Traced the 802.1X boot rollback from `services.c:start_services_once()` through `rc.c:init_router()` into PID 1. The out-parameter propagated rollback status but not its associated errno. The fatal caller logged the status and returned `INIT_ROUTER_RESULT_FATAL` without restoring errno; radio/authenticator stop helpers and diagnostics can overwrite errno, so callers could observe an unrelated or stale cause. Other fatal boot gates already restore their captured errno.
- Add a second validated output for fatal rollback errno. Capture errno immediately around each radio-stop retry and authenticator-stop hook; select the errno belonging to the policy's primary failure (radio shutdown takes precedence over skipped authenticator cleanup), normalize with `rc_service_start_status_errno()`, and retain the first incomplete rollback. PID 1 now logs and restores that errno before returning fatal.
- Add a policy decision-table regression for radio-vs-auth errno selection and extend the dedicated GNU89/ASan/UBSan workflow/source contract to cover both outputs and caller errno restoration. Parent main SHA: `6d871cc25f37a750c98d1400cee1eabe640b92ca`.
- No local compiler, firmware cross-build or router-hardware test was run; exact-head Actions pending.

## 2026-12-30 — Align Dnsmasq restart source contracts with three-argument stop helper

- Exact current-main DNSMasq run #52835708114 and HTTPD run #52835708046 both reached their source-contract checks and failed only because assertions still expected the pre-refactor two-argument call `stop_dns_dhcpd_locked_with_snapshot(&previous_ethers, 0)`.
- The production helper now takes the explicit `restore_arp_on_cleanup_failure` policy flag, and restart correctly calls `stop_dns_dhcpd_locked_with_snapshot(&previous_ethers, 0, 0)` so its wider generated-state rollback remains the sole compensation path. Update both workflows' direct-call and ordering assertions to match the actual three-argument call; no production behavior changes.
- Exact-head DNSMasq, HTTPD and workflow-size verification pending. Parent main SHA: `10115b09f104e12c2b6f88d8dd18de532e2fb54d`.

## 2026-12-30 — Align both broad source contracts with the internal DNSMasq stop helper

- Exact DNSMasq run #52835318654 on `d517f885ff0ea0296f91c8ca7a365de6533a600c` passed the updated caller-status checks and then failed later in the same embedded contract at line 604: it still expected the ARP ownership snapshot to be inside the public stop wrapper. Correct that second extraction to inspect `stop_dns_dhcpd_locked_internal()`.
- The HTTPD security job on `c8e662483ec55c9f55fb30f4ac8b674674fd098f` had the same stale assumption at line 90. Point its snapshot assertions at the internal helper as well; the focused DNSMasq checker continues to verify that the public wrapper enables compensation and the rollback adapter disables duplicate compensation.
- Compact the HTTPD workflow edit back below its 486400-byte guard (UTF-8 size 486354 bytes). Workflow-only correction; production source/tests unchanged. Parent main SHA: `c8e662483ec55c9f55fb30f4ac8b674674fd098f`.

## 2026-12-30 — Align HTTPD workflow DNSMasq caller contract with stop wrapper

- The HTTPD authentication/security run #52835014972 (and prior #52834614872) stops in its embedded DNSMasq generated-file contract at line 90. The assertion still looked for the ARP ownership snapshot inside public `stop_dns_dhcpd_locked()`.
- The implementation intentionally extracted snapshot acquisition into `stop_dns_dhcpd_locked_internal()`, with the public wrapper selecting compensation and the rollback adapter disabling duplicate compensation. Update the workflow contract to assert the public wrapper's selector and check snapshot read/selection on the internal helper.
- No HTTPD or DNSMasq production behavior changes. This is the second workflow that held the pre-refactor stop-function shape. Exact current-head HTTPD and DNSMasq checks will be re-run. Parent main SHA: `d517f885ff0ea0296f91c8ca7a365de6533a600c`.

## 2026-12-30 — Follow DNSMasq stop snapshot ownership through the internal wrapper

- The corrected DNSMasq run #52835015033 on `12c6dd4220ef72ab8b597c718e25de800aec6d00` passed its dedicated rollback source checker, then failed in the workflow's larger embedded RC caller contract at line 318.
- Production refactor intentionally moved `arpbind_ethers_snapshot_read()` and the trusted-snapshot pointer selection into `stop_dns_dhcpd_locked_internal()`; the public `stop_dns_dhcpd_locked()` is now only a policy wrapper. The old workflow assertion still extracted the public wrapper while expecting internal snapshot operations.
- Correct the embedded contract to inspect the internal helper. This is workflow-only; the production direct-stop, rollback-adapter and restart behavior are unchanged. Exact-head DNSMasq rerun pending. Parent main SHA: `12c6dd4220ef72ab8b597c718e25de800aec6d00`.

## 2026-12-30 — Scope DNSMasq stop-signature contract to the full source

- Exact source SHA `75eb681bb230f9fa6e8947250decce9eb7e5c9d9` passed the GNU89 DNSMasq restart policy regression and the earlier 8 lifecycle/rollback host steps, then failed the Python source contract at line 79.
- The new checker incorrectly searched for the helper's parameter declaration inside `body()`, which intentionally returns only the function body. Move the signature assertion to the whitespace-normalized complete `SERVICES` source; keep body-scoped ordering assertions for clear → compensation → result aggregation unchanged.
- This is a checker-only correction. Exact corrected-head DNSMasq lifecycle and documentation Actions are pending; production source was not altered. Parent main SHA: `75eb681bb230f9fa6e8947250decce9eb7e5c9d9`.

## 2026-12-30 — Restore static ARP generation after partial DNSMasq stop cleanup

- Found a direct-stop rollback gap: `arpbind_clear()` deletes matching owned rows while scanning `/proc/net/arp`, so a later malformed row, read error, or failed delete can return an error after earlier entries were already removed. `stop_dns_dhcpd_locked()` previously propagated that failure without restoring the captured pre-stop ARP generation.
- Add a checked compensation gate requiring a successful daemon stop, a complete `/etc/ethers` ownership snapshot, and a nonzero ARP cleanup result. The public direct-stop path restores the captured set on partial cleanup and preserves the original cleanup error; restart and failed-start rollback paths keep their existing broader transaction and disable the duplicate local compensation.
- Add a GNU89 decision-table regression and extend the DNSMasq lifecycle source contract to verify the direct-stop compensation wiring and the separate no-duplicate-rollback callers.
- Exact-head Actions pending publication; no local compiler or firmware build was run. Parent main SHA: `2a1f224044372844a7910ca204ec6958158e573a`.
- Paths: `trunk/user/rc/src/services_ex.c`, `trunk/user/rc/src/dnsmasq_restart_policy.h`, `trunk/user/rc/src/tests/dnsmasq_restart_policy.c`, `scripts/check_dnsmasq_start_rollback.py`.

## 2026-12-30 — Read legacy pppd sources using their repository encoding

- Exact PPP option-value run #52833946171 compiled and passed all GNU89/ASan/UBSan token regressions, including the new RC-owned callback and environment tests, but the Python source-contract step failed while decoding bundled `ipv6cp.c`: byte 0xe9 is legacy Latin-1, not valid UTF-8.
- Change only the source-contract reader to decode these legacy pppd C files as Latin-1 before checking option-table entries. The assertion logic and production C are unchanged.
- Exact corrected-head PPP workflow is pending publication. Parent main SHA: `7fd83e7cf6bb7985f710e0a25b35e3f47513c617`.

## 2026-12-30 — Protect RC-owned PPP hook paths and callback environment

- Follow-up review found two further pppd override paths in the root-owned generated options file. Protocol options `ip-up-script`, `ip-down-script`, `ip-pre-up-script`, `ipv6-up-script` and `ipv6-down-script` are all accepted as privileged options and can redirect the RC's required lifecycle callbacks. In addition, pppd's `set`/`unset` options are applied by `update_script_environment()` immediately before script execution, after pppd has published `IFNAME` and `LINKNAME`; a custom `set LINKNAME=wan7` or `unset IFNAME` can therefore misroute or suppress RC callback handling. The same mechanism can forge `IPLOCAL`, `IPREMOTE`, `DNS1` and `DNS2` consumed by the WAN ip-up callback.
- Extend the user-option token denylist to cover all five RC-owned IP/IPv6 script path options plus pppd `set`/`unset`. These directives are intentionally unavailable in the custom `ppp_pppd` string so callback paths and environment remain RC-owned; ordinary PPP transport/authentication options remain supported.
- Add GNU89/ASan/UBSan regressions for each script override and environment mutation, plus exact source contracts tying the protected names to pppd's option tables and the environment variables actually consumed by RC callbacks. Trigger the PPP regression when `ipcp.c` or `ipv6cp.c` changes.
- Exact-head Actions and target builds are pending publication. No local compiler or firmware build was run; no physical-router test result is claimed.
- Paths: `trunk/user/rc/src/ppp_option_value_policy.h`, `trunk/user/rc/src/tests/ppp_option_value_policy.c`, `.github/workflows/ppp-option-value-policy.yml`. Parent main SHA: `1b97a9e56e74f26a3a2abe9381fc3942a9658d8f`.

## 2026-12-30 — Restore HTTPD workflow size guard headroom

- Exact workflow-size guard #52832775086 failed because the broad HTTPD workflow reached 486,622 bytes, 222 bytes over its 486,400-byte safety budget. This was caused by the expanded PPP protected-option assertions, not by production source or host regressions.
- Compact the repeated option-name and test-name assertions into short loops while retaining checks for all six protected directives and all three PPP regressions. No behavior or assertion coverage was removed.
- Exact-head workflow-size and HTTPD Actions are pending publication. Parent main SHA: `47c1c6ca9892ade1af8aa786332d58fbf39310fa`.

## 2026-12-30 — Close PPP custom nested-option-file unit override

- Follow-up source review found a bypass of the new PPP `unit/minunit` scanner: pppd's `file` and `call` directives recursively parse another options file at the point the directive is processed. A custom `ppp_pppd` value could therefore include a separate file containing `unit N`, which is not visible to the outer text scanner and overrides the generated `minunit <wan-index>` because Linux pppd prefers `req_unit`.
- Reject `file` and `call` directives in user-supplied PPP option text, including equals and quote-fragment spellings. The RC-generated options file remains unaffected; unrelated custom options continue to be accepted. This deliberately closes recursive file inclusion at the untrusted custom-text boundary because all protected PPP selectors must remain auditable.
- Added GNU89/ASan/UBSan token regression cases and extended the focused PPP and broad HTTPD security contracts to verify pppd's recursive directive table entries and the new deny rules.
- Exact-head Actions and target builds are pending publication. No local compiler or firmware build was run; no router hardware result is claimed.
- Paths: `trunk/user/rc/src/ppp_option_value_policy.h`, `trunk/user/rc/src/tests/ppp_option_value_policy.c`, `.github/workflows/ppp-option-value-policy.yml`, `.github/workflows/httpd-security.yml`. Parent main SHA: `ae7c7ff86f162788415ddca9e76ff75366f07bf1`.

## 2026-12-30 — Correct PPP unit-floor regression C string escaping

- During post-commit source review of `ee43bf43422269e2e06ba31ef1b6eec7f447b598`, caught malformed C quote escaping in the newly added quoted-fragment test before accepting its Actions result. The test is rewritten with the exact pppd token spelling `u\"nit` / `min\"unit`, and the comment fixture now contains a real newline escape so the second option line is parsed.
- Production policy, workflow contracts and generated config remain unchanged; this is a test-source correction. The original exact-head workflow was queued but is superseded by the corrected head.
- Paths: `trunk/user/rc/src/tests/ppp_option_value_policy.c`. Parent SHA: `ee43bf43422269e2e06ba31ef1b6eec7f447b598`.

## 2026-12-30 — Protect RC-owned PPP interface-unit allocation from custom options

- Found an additional single-WAN PPP option-order bypass: generated `minunit <wan-index>` was written before user-controlled `ppp_pppd` text, but custom text could set `unit N`. Bundled Linux pppd's allocator uses `req_unit` whenever nonnegative and only consults `req_minunit` otherwise, so `unit` bypasses the RC-generated minimum completely. That can force the wrong `pppN` interface or make a WAN fail when the requested unit is occupied.
- Extend the existing pppd-token scanner to reject both `unit` and `minunit` from custom text, including `key=value` and quoted-fragment spellings. This preserves the generated WAN unit floor while retaining all unrelated user options.
- Add GNU89/ASan/UBSan token regressions and make the focused source contract read `sys-linux.c`, verify the `req_unit > req_minunit` precedence, and ensure generated `minunit` precedes custom options. Extend HTTPD's broad PPP source contract too.
- Exact-head Actions are pending publication. No local compile or firmware build was run; the prior source SHA 985 remains pending XY-C1 #52829856415 and both DBDC board jobs #52829856508. No firmware L3 or router L4 claim.
- Paths: `trunk/user/rc/src/ppp_option_value_policy.h`, `trunk/user/rc/src/tests/ppp_option_value_policy.c`, `.github/workflows/ppp-option-value-policy.yml`, `.github/workflows/httpd-security.yml`. Parent main SHA: `43953549d539e990cbfbb22121cdc78236e65b5a`.

## 2026-12-30 — Refresh PPP policy checkpoint with exact-head Actions

- Current `main` is `1923756b9d393aa23e37479c61475bb232f66b3e`; latest production source remains `985235d2ea926ffbc0ae8de53e10a0ad283e03e7`. The e252 PPP IPv6CP policy regression #52829123358 and PPP options file regression #52829123332 PASS.
- On source SHA 985: IPv6 service type #52829856302, PPP options file #52829856360, process inventory #52829856693 and #52829856991, and NVRAM transaction audit #52829856374 PASS. XY-C1 #52829856415 is still at Build XY-C1; both DBDC jobs #52829856508 are still cross-building.
- PPP protected-option token regression and focused source contract PASS on exact corrected run #52830079605. The preceding failed source-contract check was fixed by `1d4b4b9656d9442b081db092929e54b7c026fc59`. Broad HTTPD PPP contract now passes on current main #52830297926 after updating its old helper-name assertion. Current-main AI docs #52830297940, workflow-size guard #52830297904, 802.1x and all triggered MiniUPnP checks PASS.
- Earlier PPPoE-MWAN orphan-route cleanup SHA `0c18150731cf2af3e609943fa987d40320aa8be4` now has exact XY-C1 #52825454867 SUCCESS, including `Build XY-C1`, `Verify TRX output` and artifact upload. L3 is verified for that earlier source chain.
- No local compiler or board build was run. Latest PPP source SHA 985 is not L3 verified until its XY-C1 and both DBDC runs pass; physical-router L4 remains NOT VERIFIED.

## 2026-12-30 — Align HTTPD security contract with generalized PPP protected-option scanner

- Exact `985235d2ea926ffbc0ae8de53e10a0ad283e03e7` and checker-only `1d4b4b9656d9442b081db092929e54b7c026fc59` HTTPD security run #52829856204 / #52830079900 failed in the existing PPP credential-file source contract at the stale assertion `ppp_option_text_reject_ipparam`; the production helper was intentionally generalized to `ppp_option_text_reject_option` when RC-owned `linkname` protection was added. The preceding C PPP options, tokenization, callback identity and generation tests passed in #52830079900.
- Update the broad HTTPD contract to require the generic parser and both protected names (`ipparam`, `linkname`), and pin the new linkname token regression. No production source changes in this checker-only repair.
- Exact-head HTTPD and remaining affected Actions pending publication; no local compile or firmware build was run. Firmware L3 and physical-router L4 remain NOT VERIFIED.
- Paths: `.github/workflows/httpd-security.yml`, `dev_log.md`. Parent main SHA: `1d4b4b9656d9442b081db092929e54b7c026fc59`.

## 2026-12-30 — Correct PPP link-identity checker source boundary

- Exact SHA `985235d2ea926ffbc0ae8de53e10a0ad283e03e7` PPP option-value workflow #52829856539 compiled and ran the GNU89 ASan/UBSan token regression successfully, then failed only in the new Python source contract. The trace was `ValueError: substring not found` in the brittle C-function slicing delimiter, before the ordering assertions ran.
- Replace the escaped-newline function boundary with the stable production `ppp_options_file_finish(fp, options)` boundary and construct the C backslash-newline tokens with `chr(92)` to avoid Python/YAML double-escaping errors. This is a checker-only correction; the production implementation and sanitizer-tested C policy are unchanged.
- Corrected exact-head checker validation is pending publication. No local compiler run or firmware build was performed; XY-C1/DBDC L3 and physical-router L4 remain unverified.
- Paths: `.github/workflows/ppp-option-value-policy.yml`, `dev_log.md`. Parent main SHA: `985235d2ea926ffbc0ae8de53e10a0ad283e03e7`.

## 2026-12-30 — Keep PPP callback link identity RC-owned

- Found another custom-option override in the single-WAN PPP path: `ppp_pppd` was serialized after the generated `linkname wanN`. pppd exports that value as `LINKNAME` and uses it for link PID-file identity; RC's ip-up/down and IPv6 callbacks parse `LINKNAME` back into the logical WAN unit. A custom `linkname wanM` could therefore redirect a PPP interface's callbacks and PID identity to another WAN.
- Generalize the PPP custom-text token scanner to reject RC-owned `linkname` alongside `ipparam`, including pppd quote-fragment tokenization. Also write the canonical `linkname wanN` after custom text so a nested `call`/file cannot replace it.
- Add GNU89/ASan/UBSan token regressions and a production source contract tying the RC-owned line to pppd's LINKNAME export and RC callback consumers. Exact Actions pending at publication; no local compile or firmware build was run.
- Paths: `trunk/user/rc/src/ppp_option_value_policy.h`, `trunk/user/rc/src/tests/ppp_option_value_policy.c`, `trunk/user/rc/src/net_ppp.c`, `.github/workflows/ppp-option-value-policy.yml`. Parent main SHA: `e25249e838509d183f277b4eb98d14a0a8cecbd9`.

## 2026-12-30 — Keep checked WAN IPv6CP policy authoritative over custom PPP options

- Found a single-WAN policy bypass: generated PPP options previously wrote the checked IPv6CP decision before the user-controlled `ppp_pppd` text. That text accepts both `+ipv6` and `noipv6`; bundled pppd processes equal-priority options in file order, so the later custom option could override the checked WAN service/interface decision in either direction.
- Move the authoritative IPv6CP setting after custom option serialization and explicitly emit `+ipv6` or `noipv6` for every checked result. Invalid selector values fail closed. Multi-WAN already validates the selector and emits only the selected option in its private files.
- Add GNU89 policy tests for the final option mapping and extend the IPv6 source contract to require custom options before the final checked setting and callback `ipparam` after it.
- Exact source commit Actions are pending at publication. No local compiler/test run or firmware build was performed in this environment; do not claim firmware L3 or physical-router L4.
- Paths: `trunk/user/rc/src/net_ppp.c`, `trunk/user/rc/src/ppp_wan_option_policy.h`, `trunk/user/rc/src/tests/ppp_wan_option_policy.c`, `scripts/check_ipv6_service_type_status.py`. Parent main SHA: `b051540708c651a699d69a64dce939d57c44a855`.

## 2026-12-30 — Repair handoff guard after roadmap-size failure

- The docs-only checkpoint 4d465208211e8ddcf3479d53b90eea07f597de8a failed AI handoff workflow #52825895884: REFACTOR_ROADMAP.md measured 131405 bytes against its 131072-byte hard limit. The log showed no other failure.
- Removed the duplicate historical PPPoE-MWAN top entry and compressed the new active summary while retaining commit chain, host Action status and pending XY-C1 validation. Require the next exact-head AI handoff run to PASS.
- Product code is unchanged from source SHA 03f79a35334cac92e7a742ba5b86addf4b9433d8. Exact 03f WAN route #52825669549 and HTTPD #52825669651 PASS; XY-C1 #52825669484 remains IN_PROGRESS at Build. No firmware L3 or physical L4 claim.

## 2026-12-30 — Harden PPPoE-MWAN orphan cleanup against named route-table aliases

- Follow-up source inspection of bundled iproute2 5.12 found that route and rule listings can print symbolic rt_tables names unless numeric mode is requested; rule listing defaults to IPv4 and route flush of a selected table is IPv4. The inventory now explicitly uses "ip -4 -N route show table all" and selector enumeration uses "ip -4 -N rule show".
- Source commits: 071050683167d9d4673d1ed08ec4b0e4b07eec9f discovers/cleans orphan reserved PPPoE-MWAN tables after a failed rule-add/rollback flush; 9e60b50d7082fb38deac802aaeb61c9f00d3c1f5 forces numeric route output; d0a9a4525f385703c0510497a663bfbe08cae3b1 scopes route inventory to IPv4; 0c18150731cf2af3e609943fa987d40320aa8be4 forces numeric IPv4 policy-rule output and adds a fixture that simulates symbolic aliases. Checker-only 03f79a35334cac92e7a742ba5b86addf4b9433d8 enforces presence of the alias regression marker.
- Exact 0c host Actions PASS: PPPoE-MWAN #52825454952, WAN route/source contract #52825454951, HTTPD #52825454829, WAN DHCP callback #52825454812 and Process inventory #52825454825. d0 host Actions also PASS: PPPoE-MWAN #52825033997, WAN route #52825034048, HTTPD #52825033934, WAN DHCP #52825034111 and Process #52825033888. The latest exact 0c XY-C1 run #52825454867 remains IN_PROGRESS in ccache setup; firmware Build/TRX/artifact pending. Checker-only 03f Actions: WAN route/source contract #52825669549 PASS, HTTPD #52825669651 PASS; XY-C1 #52825669484 remains IN_PROGRESS at Build. Docs-only #52825895884 failed because REFACTOR_ROADMAP.md was 131405 bytes against the 131072-byte limit; this checkpoint trims redundant history.
- Tests cover orphan retention after injected rollback failures, next-event recovery ordering, inventory failure fail-closed behavior, and numeric alias-independent policy-rule cleanup. No local tests/compiler/MIPS build were run; firmware L3 and physical-router L4 remain NOT VERIFIED.
- Paths: trunk/user/pppoe/detect.sh, trunk/user/pppoe/tests/detect_status.sh, scripts/check_pppoe_mwan_status.py. Current main at this documentation checkpoint: 03f79a35334cac92e7a742ba5b86addf4b9433d8.

## 2026-12-30 — Recover orphaned PPPoE-MWAN private route tables

- Fixed the rollback gap where a private route table could survive after `ip rule add` and the rollback table flush both failed. Later cleanup previously enumerated only fwmark rules, so a table without a selector became undiscoverable.
- Added strict recognition of the reserved PPPoE-MWAN table IDs and inventory via `ip route show table all` before rule cleanup on both rollback and normal reconciliation. Route inventory or table-flush errors fail closed.
- Added injected rule-add + rollback-flush failure coverage, next-event orphan discovery/recovery ordering, and route-inventory failure coverage; updated the Python source contract.
- Exact SHA `071050683167d9d4673d1ed08ec4b0e4b07eec9f`: PPPoE-MWAN lifecycle #52824064258, WAN route/source contract #52824064329, WAN DHCP callback #52824064294, HTTPD #52824064405 and Process inventory #52824064315 PASS. XY-C1 #52824068828 remains IN_PROGRESS at Build XY-C1; TRX/artifact not yet reached. No local compile/build, firmware L3 or physical-router L4 claim.
- Paths: `trunk/user/pppoe/detect.sh`, `trunk/user/pppoe/tests/detect_status.sh`, `scripts/check_pppoe_mwan_status.py`. Parent SHA: `be5ada98ed362c6c9e8d8cfc8730576007f96eb4`.

## 2026-12-31 02:56 UTC+8 — Verify Dogcom read-error regression and update checkpoint

- Exact source SHA `f7a0ae739c14c51fa98e7756864013acbc72ceff` Dogcom workflow #52816534145 completed SUCCESS. Job steps confirm the package patch applied and built, CLI path rejection passed, and the ASan/UBSan parser harness executed the newly added directory-stream tests for both DHCP and PPPoE modes without failure.
- Exact f7 Process inventory #52816534176, workflow-size guard #52816534171, HTTPD #52816534177, 802.1x #52816534198, AI docs #52816534175 and all five triggered MiniUPnP workflows PASS. XY-C1 #52816534105 and Wireless DBDC #52816534157 remain IN_PROGRESS at this poll; no L3 claim until firmware TRX/artifact and both board jobs are verified.
- USB MBIM/reset checker SHA `a48a7bf46a55d45d9750022ec57897acfefe62c4` exact USB #52815718172 PASS; AI docs #52815718300, HTTPD #52815718126, 802.1x #52815718185 and triggered MiniUPnP regressions PASS. No physical-router L4 claim.
- Paths: `SESSION_HANDOFF.md`, `REFACTOR_ROADMAP.md`, `dev_log.md`. Parent main SHA: `f7a0ae739c14c51fa98e7756864013acbc72ceff`.

## 2026-12-31 02:51 UTC+8 — Reject Dogcom configuration stream read errors

- Review of the patched Dogcom `config_parse()` found that its loop terminated on `fgets() == NULL` and returned success without checking `ferror(ptr_file)`. A filesystem read error could be mistaken for normal EOF and a truncated DHCP/PPPoE configuration accepted.
- The package patch now clears `errno` before the read loop, checks the stream error indicator after it, preserves the read errno (using `EIO` if the stream reports an error without errno) across `fclose()`, and returns `-1`. Existing recognized-key parser-error handling remains unchanged.
- Extended the Dogcom ASan/UBSan workflow: create a directory and pass it as a config path. On Linux, `fopen(directory, "r")` succeeds but stream reading fails with `EISDIR`; both DHCP and PPPoE harness modes must reject it. Updated the Makefile already-patched sentinel so older extracted source cannot skip the new errno/ferror guard.
- Exact USB/MBIM checker SHA `a48a7bf46a55d45d9750022ec57897acfefe62c4` passed USB #52815718172, AI docs #52815718300, HTTPD #52815718126, 802.1x #52815718185 and all triggered MiniUPnP regressions. New Dogcom source-patch workflow requires exact-head Actions; no local package build, firmware L3 or router L4 claim.
- Paths: `trunk/user/dogcom/dogcom-cli-argument-safety.patch`, `trunk/user/dogcom/Makefile`, `.github/workflows/dogcom-cli-argument-safety.yml`, `SESSION_HANDOFF.md`, `REFACTOR_ROADMAP.md`, `dev_log.md`. Parent main SHA: `a48a7bf46a55d45d9750022ec57897acfefe62c4`.

## 2026-12-31 02:44 UTC+8 — Align MBIM source checker with resetUSB return type

- Exact USB run #52815304672 on `d41dcfbf35266205aa411a6a3ba8dbdfccebc7ab` reached the final Python source-contract step after dispatcher compilation, production GNU89/libusb syntax, the full C ASan/UBSan decision-table harness and POSIX wrapper syntax all passed.
- The checker failed at line 723: its MBIM source slice still used `source.index("void resetUSB", mbim_start)`, a stale boundary after the reset implementation was intentionally changed to `int resetUSB(void)`. Update only this source-boundary assertion to the actual definition; the public declaration and main reset failure-order assertions are already synchronized.
- Exact d41 AI docs #52815304691, 802.1x #52815304685 and HTTPD #52815304682 PASS, as did the triggered MiniUPnP regressions. This was a checker-only SHA, not a firmware source change; no new XY-C1 L3 or router L4 claim.
- Paths: `scripts/check_usb_modeswitch_arguments.py`, `SESSION_HANDOFF.md`, `REFACTOR_ROADMAP.md`, `dev_log.md`. Parent main SHA: `d41dcfbf35266205aa411a6a3ba8dbdfccebc7ab`.

## 2026-12-31 02:42 UTC+8 — Update reset failure-gate source contract

- Exact USB run #52815012034 on `84942db5edc3de83d849e811c6cc327537bfae09` compiled the production usb_modeswitch program against libusb successfully. The C ASan/UBSan regression passed every decision table, including reset terminal-error and reset outcome policy, and the POSIX udev wrapper syntax check passed.
- The only failure was the final Python source contract at line 577: the old assertion still called `main_body.index("if (ResetUSB)")`, while the correct status-returning gate is now `if (ResetUSB && resetUSB() != 0)`. Update the contract to require the subsequent `return EXIT_FAILURE;` before the final `if (CheckSuccess)` check.
- The same SHA's AI handoff workflow #52815012382 PASS; Process #52815011999, XY-C1 #52815012144, NVRAM #52815011967 and 802.1x #52815012051 were IN_PROGRESS at last poll. The checker-only correction has not yet run at an exact new SHA. No firmware L3 or router L4 claim.
- Path: `scripts/check_usb_modeswitch_arguments.py`, `SESSION_HANDOFF.md`, `REFACTOR_ROADMAP.md`, `dev_log.md`. Parent main SHA: `84942db5edc3de83d849e811c6cc327537bfae09`.

## 2026-12-31 02:40 UTC+8 — Synchronize resetUSB public declaration with return status

- Exact USB run #52814530657 on `76d516c8f6b2187e3e3e0ae26c859638b331a15c` FAILED at the GNU89 production compile. The compiler reported both `void value not ignored` at the new `resetUSB() != 0` main guard and conflicting types: the C definition returned `int`, while `usb_modeswitch.h:67` still declared `void resetUSB()`. Dispatcher compile passed; C sanitizer, POSIX shell and source-contract steps were skipped.
- Correct the interface contract in `usb_modeswitch.h` and the definition to explicit `int resetUSB(void)`. Extend the Python source checker to require the shared declaration and implementation signatures to match so this integration regression cannot recur.
- On exact SHA 76d, Process #52814530730, AI docs #52814530667, 802.1x #52814530607, HTTPD #52814530612 and six triggered MiniUPnP workflows PASS. XY-C1 #52814530595 and NVRAM #52814530718 were IN_PROGRESS at last poll. No sanitizer result exists for the reset implementation on 76d; no L3/L4 claim.
- Paths: `trunk/user/usb-modeswitch/usb_modeswitch.h`, `trunk/user/usb-modeswitch/usb_modeswitch.c`, `scripts/check_usb_modeswitch_arguments.py`, `SESSION_HANDOFF.md`, `REFACTOR_ROADMAP.md`, `dev_log.md`. Parent main SHA: `76d516c8f6b2187e3e3e0ae26c859638b331a15c`.

## 2026-12-31 02:34 UTC+8 — Propagate USB reset failure to the caller

- Review found `resetUSB()` returned `void`: `LIBUSB_ERROR_NOT_SUPPORTED` stopped retries and closed the handle without failing the command, and retry exhaustion replaced the last negative error with positive 1 before leaving the loop. `main()` therefore continued through success handling after a requested reset had not occurred.
- Change `resetUSB()` to return status. Only `LIBUSB_SUCCESS`, `LIBUSB_ERROR_NOT_FOUND` (device re-enumeration) and `LIBUSB_ERROR_NO_DEVICE` (device disappearance) are acceptable outcomes. Unsupported reset and other errors, including exhaustion of the retry budget, return failure after the handle is closed exactly once.
- `main()` now prints the sysmode failure token, calls `close_all()` and returns `EXIT_FAILURE` before success detection when a requested reset fails.
- Added a shared policy function plus GNU89 C decision-table cases for success, re-enumeration, disconnect, unsupported reset, timeout and generic errors; Python source contract verifies the result gate precedes `checkSuccess()`.
- Parent SHA `bd189ae1cfb983ea4c5922d9a8f1b25ef7c5452c`: USB #52813736152 PASS, AI docs #52813735817 PASS, HTTPD #52813735738 PASS, 802.1x #52813735933 PASS, and all seven triggered MiniUPnP workflows PASS. Parent source SHA `3ad51d4...` Process/NVRAM/AI docs PASS; XY-C1 #52813321773 still IN_PROGRESS at last poll. Current reset change is uncommitted at entry to Actions; no local compiler or hardware result.
- Paths: `trunk/user/usb-modeswitch/usb_modeswitch.c`, `trunk/user/usb-modeswitch/usb_modeswitch_reset_policy.h`, `trunk/user/usb-modeswitch/tests/argument_bounds.c`, `scripts/check_usb_modeswitch_arguments.py`, `SESSION_HANDOFF.md`, `REFACTOR_ROADMAP.md`, `dev_log.md`. Parent main SHA: `bd189ae1cfb983ea4c5922d9a8f1b25ef7c5452c`.

## 2026-12-31 02:21 UTC+8 — Fix whitespace matching in USB already-active source contract

- Exact USB modeswitch run #52813321805 on `3ad51d4049e9d67880d7efe2530b914eff092ecb` FAILED only at the final Python source-contract step. GNU89/libusb production syntax, the ASan/UBSan policy harness (including the new already-active decision table) and POSIX wrapper syntax all PASS.
- The source-contract failure was in the new checker itself: its raw Python regex contained double-escaped whitespace tokens and therefore looked for literal backslashes. Replace it with an assertion against a whitespace-normalized source slice; no production C behavior is changed by this correction.
- On the same parent SHA, Process #52813321725 and AI docs #52813321740 PASS; XY-C1 #52813321773 and NVRAM #52813321849 remained IN_PROGRESS at last poll. The checker-only correction needs fresh exact-SHA Actions. No local Python/compiler run, firmware L3 or physical-router L4 claim.
- Paths: `scripts/check_usb_modeswitch_arguments.py`, `SESSION_HANDOFF.md`, `REFACTOR_ROADMAP.md`, `dev_log.md`. Parent main SHA: `3ad51d4049e9d67880d7efe2530b914eff092ecb`.

## 2026-12-31 02:19 UTC+8 — Preserve requested USB actions when configuration is already active

- Caller-order review found that `main()` exited immediately when `currentConfigVal == Configuration`. That skipped AltSetting, ResetUSB and CheckSuccess even when those options were requested in the same invocation; the configuration no-op was incorrectly treated as a whole-operation no-op.
- Added `usb_modeswitch_configuration_already_active_is_terminal()` to the success policy. The early exit now occurs only when AltSetting, ResetUSB and CheckSuccess are all absent; otherwise main continues into the requested secondary action path.
- Added a C decision-table regression covering the pure no-follow-up case and each independently requested secondary action, plus Python source-contract checks that the gate surrounds the early exit and precedes the AltSetting path.
- Parent SHA `724d620479ae9c5f6e5b0ea6211bf41867b42df7`: USB #52812940699 PASS and Process inventory #52812940889 PASS; XY-C1 #52812940748 and NVRAM #52812940840 were IN_PROGRESS at last poll. Earlier message-failure SHA `424c753...`: USB #52812583805 PASS, Process #52812583334 PASS, NVRAM #52812583425 CANCELLED and XY-C1 #52812583344 IN_PROGRESS.
- This follow-up has not yet been compiled or tested by Actions; no local compiler, firmware L3 or physical-router L4 claim.
- Paths: `trunk/user/usb-modeswitch/usb_modeswitch.c`, `trunk/user/usb-modeswitch/usb_modeswitch_success_policy.h`, `trunk/user/usb-modeswitch/tests/argument_bounds.c`, `scripts/check_usb_modeswitch_arguments.py`, `SESSION_HANDOFF.md`, `REFACTOR_ROADMAP.md`, `dev_log.md`. Parent main SHA: `724d620479ae9c5f6e5b0ea6211bf41867b42df7`.

## 2026-12-31 02:26 UTC+8 — Propagate configuration and alternate-setting failures

- Further review found another false-success path: main ignored the 0/1 result from `switchConfiguration()` and `switchAltSetting()`. A failed `libusb_set_configuration()`, failed post-change verification or failed `libusb_set_interface_alt_setting()` could still proceed to `checkSuccess()`; the later configuration cleanup closes the device handle, and the no-target-ID success heuristic can treat the NULL handle as successful detach.
- `switchAltSetting()` also discarded the result of `libusb_release_interface()`, reporting success even if it could not release the claimed interface.
- Add a separate post-switch status accumulator. Main now verifies the active configuration equals the requested value, marks failed/mismatched config changes, propagates AltSetting failures and exits through the system-mode failure result before USB reset or success detection. AltSetting now checks both set-alt and interface-release results.
- Added Python source-contract checks for the accumulator, requested-config recheck, ordering of config/alt failure gate before ResetUSB, and required release handling. Existing ASan/UBSan transfer-policy harness remains unchanged.
- Parent failure-propagation SHA `424c753...`: USB #52812583805, XY-C1 #52812583344 and NVRAM #52812583425 were IN_PROGRESS at last poll; Process inventory #52812583334 and triggered MiniUPnP/HTTPD/802.1x/AI handoff jobs PASS. No local compiler/router test or L3/L4 claim.
- Paths: `trunk/user/usb-modeswitch/usb_modeswitch.c`, `scripts/check_usb_modeswitch_arguments.py`, `SESSION_HANDOFF.md`, `REFACTOR_ROADMAP.md`, `dev_log.md`. Parent main SHA: `424c753f49edc43a2358bc8f14c4b269c0e1eac3`.

## 2026-12-31 02:24 UTC+8 — Propagate USB message failures without false switch success

- Review found that `switchSendMessage()` used one return code/cleanup path for generic message-exchange failures and physical device disappearance; its five callers in `main()` ignored the return value. `checkSuccess()` intentionally treats `devh == NULL` as an expected detach when no explicit target ID is configured, so malformed hex, short writes, failed interface claims, failed halt recovery or short CSW reads could be mistaken for a successful switch.
- Another failure-path hazard: after `switchSendMessage()` closes `devh`, the main flow could continue into configuration/alternate-setting and an unconditional `libusb_close(devh)`, despite the handle being NULL.
- Change `sendMessage()` to return 1 only for `LIBUSB_ERROR_NO_DEVICE`, -1 for malformed payloads and failed/short writes, and 0 only for complete writes. `switchSendMessage()` now returns 2 for actual device disappearance, -1 for generic errors, and 1 on completed message exchange. All five main call sites capture the status; generic failure prints the system-mode failure result, closes resources, and exits before configuration or success detection. Configuration/AltSetting refuse a missing handle; main cleanup checks for non-NULL before closing.
- Extended the Python source contract to require status distinction, all five captured call sites, the early main failure gate, and NULL-handle guards. Existing ASan/UBSan policy tests continue to cover write/read transfer-length logic. No local compiler run.
- Parent `3221776...` exact USB #52811481078 PASS, Process #52811481127 PASS and NVRAM #52811481098 PASS; XY-C1 #52811481341 still IN_PROGRESS before this change. New exact-SHA Actions pending. No firmware L3 or physical router L4 claim.
- Paths: `trunk/user/usb-modeswitch/usb_modeswitch.c`, `scripts/check_usb_modeswitch_arguments.py`, `SESSION_HANDOFF.md`, `REFACTOR_ROADMAP.md`, `dev_log.md`. Parent main SHA: `3221776b23b4752623ce7c8086c56fbcb4c18274`.

## 2026-12-31 02:18 UTC+8 — Reject short UFI command-status responses

- The UFI CSW read requests 13 bytes, but switchSendMessage() previously accessed ByteString[12] after any nonnegative return. usb_bulk_io() reports actual byte counts for completed/timeout-with-data transfers, so a short response could leave the status byte stale from earlier message contents and be mistaken for a valid CSW.
- Keep synchronous PIPE recovery first, then require the response result to equal 13 before logging ByteString[12]. Any short/empty/oversized/negative non-retried result aborts through common device-handle cleanup.
- Add usb_modeswitch_bulk_read_is_complete(), ASan/UBSan tests for exact, zero, short, oversized, negative and invalid request values, and a Python source contract requiring the length guard before status-byte access.
- Parent complete-write commit a7caefb: exact USB #52811088511, XY-C1 #52811088652, Process #52811088774 and NVRAM #52811088803 were in progress at last poll. Response-only retry host workflow #52810539229 PASS on prior SHA 43868f2. No local compiler/router test or L3/L4 claim.
- Paths: trunk/user/usb-modeswitch/usb_modeswitch.c, trunk/user/usb-modeswitch/usb_modeswitch_transfer_policy.h, trunk/user/usb-modeswitch/tests/argument_bounds.c, scripts/check_usb_modeswitch_arguments.py, SESSION_HANDOFF.md, REFACTOR_ROADMAP.md, dev_log.md. Parent main SHA: a7caefb0d7c6e6af311164077e2d94c376bb9aee.

## 2026-12-31 02:16 UTC+8 — Require complete USB bulk-message writes

- `write_bulk()` previously considered all nonnegative byte counts successful, while `sendMessage()` only rejected `LIBUSB_ERROR_NO_DEVICE`. A short bulk write or other negative libusb result could be treated as a transmitted command, followed by a response read or later message.
- Added a shared exact-length policy: the transferred byte count must equal the requested message length. `write_bulk()` reports short transfers distinctly; `sendMessage()` aborts the sequence on every negative or incomplete result before returning success. The shared cleanup text no longer claims all failures mean the device is gone.
- Added ASan/UBSan policy cases for exact, zero, short, oversized, negative, zero-request and invalid-request results, plus Python source-contract checks for both call sites.
- Parent commit `43868f2...` exact USB modeswitch #52810539229 PASS (all 11 steps); Process inventory #52810539121 and AI docs #52810539167 PASS. XY-C1 #52810539110 and NVRAM #52810539104 were still IN_PROGRESS before this follow-up. No local compiler/router test or L3/L4 claim.
- Paths: `trunk/user/usb-modeswitch/usb_modeswitch.c`, `trunk/user/usb-modeswitch/usb_modeswitch_transfer_policy.h`, `trunk/user/usb-modeswitch/tests/argument_bounds.c`, `scripts/check_usb_modeswitch_arguments.py`, `SESSION_HANDOFF.md`, `REFACTOR_ROADMAP.md`, `dev_log.md`. Parent main SHA: `43868f2fcccd8924c372c9faeceadbce86dc1468`.

## 2026-12-31 02:16 UTC+8 — CI checkpoint: NFS/storage and Dogcom follow-ups pass

- Exact NFS start/reload #52809635196 PASS and embedded storage-hotplug #52809635309 PASS on the corrected NFS fixture tree; AI handoff docs #52809635236 PASS.
- Dogcom CLI/parser #52809468272 PASS, including bounded parser/package build and malformed DHCP/PPPoE cases under ASan/UBSan.
- XY-C1 #52808866623 and both Wireless DBDC jobs #52808866481 were still pending on an earlier source SHA, before the response-only USB modeswitch correction. They cannot be used to claim target build validation for the new source change.
- The exact response-only retry change remains uncommitted at this checkpoint; its GNU89/libusb, source-checker and sanitizer Actions must be inspected after the atomic commit. No L3/L4 claim.

## 2026-12-31 02:11 UTC+8 — Retry only the stalled USB response read

- Review of `switchSendMessage()` found that the response PIPE recovery branch cleared `ResponseEndpoint` correctly but then jumped to the outer `retry:` label before the full message loop. If a later UFI response stalled, all earlier UFI commands were sent again, potentially repeating device-side operations. The stall test also sat outside the UFI response branch and could interpret a stale `ret` for a non-UFI message.
- Replace whole-sequence restart with a bounded retry label immediately before the current `read_bulk(ResponseEndpoint, ...)`. A successful halt clear retries that read only; a failed clear, exhausted retry budget or any other negative read status uses the existing cleanup path. Recovery status is no longer evaluated for messages without a response read.
- Added `usb_modeswitch_bulk_read_retry_available()` and expanded the GNU89 ASan/UBSan policy test to prove one PIPE retry is consumed exactly once and other errors do not consume it. The Python source checker now requires the retry label to be inside the response branch and rejects any outer-loop retry jump.
- Exact USB modeswitch Actions are pending on publication. NFS start/reload #52809635196 and AI docs #52809635236 PASS after the NFS fixture cleanup; USB storage #52809635309 completed PASS; NFS #52809635196 and AI docs #52809635236 also PASS. Dogcom #52809468272 PASS including package build, valid parser fixtures and malformed-input ASan/UBSan cases. XY-C1 #52808866623 and both DBDC target builds #52808866481 remain IN_PROGRESS on the pre-hardening production SHA. No local compiler/router validation and no current firmware L3 / physical L4 claim.
- Paths: `trunk/user/usb-modeswitch/usb_modeswitch.c`, `trunk/user/usb-modeswitch/usb_modeswitch_transfer_policy.h`, `trunk/user/usb-modeswitch/tests/argument_bounds.c`, `scripts/check_usb_modeswitch_arguments.py`, `SESSION_HANDOFF.md`, `REFACTOR_ROADMAP.md`, `dev_log.md`. Parent main SHA: `05c3523439ce4a150bc9b66d23abf696dde23e77`.

## 2026-12-31 02:07 UTC+8 — Restore NFS procfs fixture after injected read error

- Exact NFS #52809361637 and embedded storage #52809361535 passed all process-identity, unsafe state-leaf and atomic-publication cases, then emitted `grep: .../proc/filesystems: Is a directory` as expected for the injected read error. The service returned; the next `reset_fixture()` failed at line 213 because the directory created for the fault injection remained on disk.
- The previous test correction injected the directory after setup but omitted cleanup. This follow-up removes the directory and restores a normal `nodev nfsd` proc-filesystems file after collecting the service status, before the caller continues assertions or later scenarios. The service should still see grep status 2 and fail closed; subsequent test cases get an ordinary resettable fixture.
- Dogcom dispatch correction is commit `f4028c3...`; exact workflow #52809468272 is IN_PROGRESS. No local shell/compiler run. Current XY-C1 firmware L3 and physical-router L4 are not verified.
- Paths: `trunk/user/nfs-utils/tests/nfsd_start_lifecycle.sh`, `SESSION_HANDOFF.md`, `REFACTOR_ROADMAP.md`, `dev_log.md`. Parent main SHA: `f4028c3399e19a3a2b5fa6be7246bb59292e0b30`.

## 2026-12-31 02:06 UTC+8 — Dispatch Dogcom parser rejection regression modes

- Dogcom #52808866520 built the patched package and successfully compiled the ASan/UBSan parser harness. Its final parser step returned 64 because `expect_config_rejection()` existed but `main()` dispatched only `dhcp` and `pppoe`; the harness therefore rejected `reject-dhcp` before parsing malformed inputs.
- Add explicit `reject-dhcp` and `reject-pppoe` branches that call the already-present helper, preserving the valid-mode paths and the harness's argc guard. Exact-head Dogcom rerun is required to validate the four malformed inputs under ASan/UBSan.
- NFS test fixture follow-up `67c671e...` moves the synthetic procfs directory injection into `run_command()` after reset_fixture completes; exact NFS/storage reruns pending. No local compiler execution or firmware L3/router L4 claim.
- Paths: `trunk/user/dogcom/tests/configparse_empty_lines.c`, `SESSION_HANDOFF.md`, `REFACTOR_ROADMAP.md`, `dev_log.md`. Parent main SHA: `67c671e512ecf44571646f71a1414e30a0be2aea`.

## 2026-12-31 02:06 UTC+8 — Inject NFS procfs read failure after fixture setup

- Exact parent NFS #52808325224 and USB storage #52808325314 passed the recovery-sentinel newline check after `99a2bec...`, then failed before `nfsd.sh` ran: the test created `proc/filesystems` as a directory before calling `run_command()`, but `run_command()` fixture setup rewrote that path as a regular file at line 213.
- Move the directory fault injection into `run_command()` behind its 11th optional argument. The fixture now completes its normal reset/write first, then installs the unreadable inventory immediately before invoking the service. This retains the intended grep I/O-error/status-2 case without interrupting test setup.
- Dogcom #52808866520 independently built the package and compiled the sanitizer harness, but its parser executable returned 64 because the new rejection helper was not connected to `main()` dispatch. A separate test-harness correction follows.
- Exact NFS/storage reruns are pending. AI docs #52808866562 and Process inventory #52808866639 PASS. XY-C1 #52808866623 and Wireless DBDC #52808866481 were still IN_PROGRESS at last poll. No local shell/compiler run; no L3/L4 claim.
- Paths: `trunk/user/nfs-utils/tests/nfsd_start_lifecycle.sh`, `SESSION_HANDOFF.md`, `REFACTOR_ROADMAP.md`, `dev_log.md`. Parent main SHA: `824e55d922589355d564f3fe3cde9f6bbb972f08`.

## 2026-12-31 02:03 UTC+8 — Harden Dogcom DHCP/PPPoE config parser bounds and tokens

- Source review found that the previous null-key/value guard did not cover remaining unsafe parser operations: string fields in `struct config` still used unbounded `strcpy`; malformed scalar/pair hex values and `mac` records could pass a NULL token to `sscanf`; the parser ignored return values from DHCP/PPPoE readers.
- Extended `dogcom-cli-argument-safety.patch` with capacity-checked copies for all string fields, strict one-/two-byte hex decoding, exact `0x` + 12-hex-digit MAC parsing, and error propagation for malformed recognized values. Blank/key-only lines and sample DHCP/PPPoE syntax remain supported.
- Extended the C harness and Dogcom Actions to cover truncated AUTH_VERSION, missing MAC prefix, oversized server value and empty PPPoE hex under ASan/UBSan. The Makefile patch sentinel now checks every new helper before skipping patch application.
- Exact-head Dogcom Actions are pending at publication. No local compiler execution was available; no firmware L3 or router L4 claim. NFS fixture reruns #52808325224 and storage #52808325314 are concurrently IN_PROGRESS on parent `99a2bec...`.
- Paths: `trunk/user/dogcom/dogcom-cli-argument-safety.patch`, `trunk/user/dogcom/Makefile`, `trunk/user/dogcom/tests/configparse_empty_lines.c`, `.github/workflows/dogcom-cli-argument-safety.yml`, `SESSION_HANDOFF.md`, `REFACTOR_ROADMAP.md`, `dev_log.md`. Parent main SHA: `99a2bec2955757d9e03bfd35b2b6b138789c5f28`.

## 2026-12-31 02:00 UTC+8 — Correct NFS recovery-state sentinel fixture escaping

- Exact parent main SHA `1ea57e35e931abbf29615ee7f6f33e0b7a0edeb9` exposed a regression-fixture defect, not a failure of the production preflight ordering: NFS start/reload #52807790865 and the embedded NFS check in storage hotplug #52807790939 both stopped at `failed NFS kernel preflight changed etab`. The preceding NFS process, state-reset hard-link/symlink and atomic-publication checks passed; AI docs #52807790706 and Process inventory #52807790782 passed. Later storage steps were skipped after the shared NFS failure.
- The new sentinel seed helper used a double-escaped shell printf format (`%s\\\\n`), writing literal backslash-`n` characters. Its comparison expected the newline-stripped value. Corrected all three formats to a single printf newline escape (`%s\\n`); the production `nfsd.sh:func_start()` kernel check remains before `/etc/exports` and NFS recovery-table mutation.
- No local shell execution was available. Exact-head NFS and storage Actions must rerun this fixture correction. XY-C1 #52807790800 is still in progress on the source parent; no firmware L3 claim. Physical-router L4 remains NOT VERIFIED.
- Paths: `trunk/user/nfs-utils/tests/nfsd_start_lifecycle.sh`, `SESSION_HANDOFF.md`, `REFACTOR_ROADMAP.md`, `dev_log.md`. Parent main SHA: `1ea57e35e931abbf29615ee7f6f33e0b7a0edeb9`.

## 2026-12-30 — Check NFS kernel prerequisites before resetting persistent recovery state

- Caller/lifecycle review found a destructive ordering defect in `trunk/user/nfs-utils/nfsd.sh:func_start()`: it created `/etc/exports` and reset `/var/lib/nfs/etab`, `rmtab` and `xtab` before reading `/proc/filesystems` and loading `nfsd`. If procfs inspection returned an error or `modprobe -q nfsd` failed, the service aborted after the persistent export/client recovery tables had already been cleared.
- Moved the kernel filesystem/module prerequisite check immediately after the initial mount-inventory guard and before the first exports or NFS state mutation. Existing guards before each individual state-table reset remain in place; mount and export publication order is unchanged.
- Extended `nfsd_start_lifecycle.sh` to seed sentinel contents in etab/rmtab/xtab and prove they survive both injected modprobe failure and an unreadable `/proc/filesystems` inventory. Both cases also assert no touch of `/etc/exports`, no mount and no exportfs. Exact-head storage Actions are pending; no local router test was run.
- Parent exact main SHA: `c2869c68703d04ac5c09415d3356b5ab65b12be6`. On that parent, USB storage #52805986190 and Process fail-closed #52805986407 PASS; AI docs #52805986185 PASS. XY-C1 #52805986286 and Wireless DBDC #52805986254 were still building, so no firmware L3 claim. Physical-router L4 remains NOT VERIFIED.
- Paths: `trunk/user/nfs-utils/nfsd.sh`, `trunk/user/nfs-utils/tests/nfsd_start_lifecycle.sh`, `SESSION_HANDOFF.md`, `dev_log.md`.

## 2026-12-30 — Fix duplicate return-type token in USB printer rollback helper

- Exact production XY-C1 run #52804270278 for source SHA `642545b547a13aace14018bfec1c7b04a1a905f5` FAILED while compiling the RC component. The causal diagnostic was `services_usb.c:1343:8: error: two or more data types in declaration specifiers` at the new helper's `static int`.
- Inspection showed the earlier source replacement began at the old function name, leaving its preceding standalone `int` in place before the new comment and `static int` declaration. The resulting `int /* comment */ static int` is invalid C. Removed only that stale return-type token; the helper and public wrapper retain their intended signatures.
- Extended `check_usb_printer_firmware_stop.py` to assert the complete documented `static int usb_printer_stop_spoolers_with_rollback_unlocked(void)` declaration and reject a preceding standalone `int`, preventing a source-only contract from overlooking this compile-time boundary error.
- The preceding checker/docs SHA `84aadcd7e44f6d577a90487c62b0d349f42fe617` had USB storage #52804857777 PASS; AI docs #52804857883, HTTPD #52804857717, 802.1x #52804857791 and six MiniUPnP workflows PASS. Its XY-C1 workflow #52804857840 was host-only and skipped Build/TRX/artifact because no production firmware input changed. This source fix requires a fresh exact-head target build. No local checkout or cross-toolchain was available; no firmware L3 or router L4 claim.
- Paths: `trunk/user/rc/src/services_usb.c`, `scripts/check_usb_printer_firmware_stop.py`, `SESSION_HANDOFF.md`, `dev_log.md`. Parent main SHA: `84aadcd7e44f6d577a90487c62b0d349f42fe617`.

## 2026-12-30 — Align safe-remove source contract with USB printer rollback

- Exact parent SHA `d4cc2e5daaa66116951cea5048eab89482331ec5`: Process fail-closed #52803846029 PASS; USB storage hotplug #52803846090 failed at the final `scripts/check_storage_safe_remove.py` check. The log shows the preceding embedded full caller graph printed PASS, including printer reconfigure transaction ordering. The failing assertion still required `stop_usb_printer_spoolers_unlocked()` inside `usb_printer_spoolers_start_transaction()`, while production correctly calls `usb_printer_stop_spoolers_with_rollback_unlocked()`.
- Updated the last stale assertion to require lifecycle-lock acquisition, protected-listener authorization, the shared rollback helper and lock-held failure/launch order; it explicitly rejects the plain unlocked group stop in the restart transaction. The public stop wrapper keeps its plain stop under its own lock, and physical unplug remains unchanged.
- Concurrent USB modeswitch fix on exact SHA `642545b547a13aace14018bfec1c7b04a1a905f5` has USB modeswitch arguments #52804270092 PASS for GNU89/libusb compile, C boundary regression, Python checker and shell syntax. NVRAM transaction #52804270263 and XY-C1 #52804270278 were still running at last poll.
- Paths: `scripts/check_storage_safe_remove.py`, `SESSION_HANDOFF.md`, `dev_log.md`. Parent main SHA: `642545b547a13aace14018bfec1c7b04a1a905f5`. No local checkout/build or physical-router test was performed.

## 2026-12-30 — Recover synchronous USB bulk endpoint stalls on the response pipe

- `usb_bulk_io()` uses synchronous `libusb_bulk_transfer()`; a halted bulk pipe reports `LIBUSB_ERROR_PIPE` (-9), not asynchronous `LIBUSB_TRANSFER_STALL` (4). `switchSendMessage()` checked the wrong error value and attempted to clear `MessageEndpoint` although the failing read used `ResponseEndpoint`.
- The retry branch now detects synchronous PIPE, clears `ResponseEndpoint`, and retries once only after a successful clear. Failed halt recovery aborts through the existing `skip` cleanup path.
- Added GNU89 policy regression distinguishing PIPE from async STALL, no-device, timeout and success; the Python checker enforces response endpoint selection and clear-failure abort. Files: `trunk/user/usb-modeswitch/usb_modeswitch.c`, `trunk/user/usb-modeswitch/usb_modeswitch_transfer_policy.h`, `trunk/user/usb-modeswitch/tests/argument_bounds.c`, `scripts/check_usb_modeswitch_arguments.py`, `REFACTOR_ROADMAP.md`, `SESSION_HANDOFF.md`.
- Parent main SHA: `d4cc2e5daaa66116951cea5048eab89482331ec5`. Local toolchain/router testing is not claimed. Exact-head Actions must pass before treating the patch as verified.

## 2026-12-30 — Synchronize Process and storage caller contracts with USB printer rollback

- Exact production SHA `7ce34409c4eb052917bfb575c57179c4f48e5f14` completed USB printer rollback policy C and `check_usb_printer_firmware_stop.py` successfully. The Process fail-closed workflow #52802954509 progressed through all 131 preceding checks (including the Aria2 30-second fixture) and failed at `check_process_lifecycle_integration.py` line 7190 because it still expected the old stop diagnostic and `stop_usb_printer_spoolers_unlocked()` call inside the reconfigure transaction. The production transaction now invokes the shared rollback helper and reports “prior group restored where possible”.
- The USB storage workflow #52802954306 also completed its preceding 65 steps, including the printer rollback regression and source contract, then failed in the final embedded whole-storage caller graph because it expected the old plain stop call in `usb_printer_spoolers_start_transaction`. Public physical-unplug stop remains intentionally plain; only the locked reconfigure/start transaction uses the new rollback helper.
- Updated the Process integration source checker to match the new diagnostic and require the shared helper after protected-listener authorization, while rejecting a direct plain group-stop call. Updated the workflow's embedded caller graph with the same helper and lock/authorization order. The earlier NVRAM checker correction was already verified: USB modem WDM/NDIS #52803407351 PASS on exact SHA `6c1dae0ca430f7013844154dfb1e6c855df53d29`; AI handoff #52803407264 PASS and all six triggered MiniUPnP workflows PASS on that SHA.
- On production SHA 7ce, XY-C1 #52802954411 and Wireless DBDC #52802954402 were still in progress at last poll; require same-SHA Build/TRX/artifact success before claiming firmware L3. No local MIPS build or physical-router L4 test.
- Paths: `scripts/check_process_lifecycle_integration.py`, `.github/workflows/storage-hotplug-stability.yml`, `SESSION_HANDOFF.md`, `dev_log.md`. Parent main SHA: `6c1dae0ca430f7013844154dfb1e6c855df53d29`. No local checkout or test was available.

## 2026-12-30 — Align USB printer NVRAM source contract with shared rollback

- On exact source SHA `7ce34409c4eb052917bfb575c57179c4f48e5f14`, USB storage rollback policy C regression and `check_usb_printer_firmware_stop.py` source contract passed. USB modem WDM/NDIS workflow #52802954444 then failed only at `scripts/check_usb_printer_nvram.py`: its legacy assertion searched for `stop_usb_printer_spoolers_unlocked()` in `usb_printer_spoolers_start_transaction()`, while the intentional source refactor calls `usb_printer_stop_spoolers_with_rollback_unlocked()`.
- The checker now verifies lifecycle-lock acquisition → protected-listener authorization → shared rollback helper → failure abort → new group start, and rejects the old plain stop call in that transaction. No production behavior changed in this follow-up.
- On parent SHA 7ce, AI docs #52802954331, Process inventory #52802954449, HTTPD #52802954526, AP/router mode #52802954502, 802.1x #52802954580, the MiniUPnP workflow set and ESRCH race #52802954286 passed. USB modem #52802954444 failed on the checker mismatch; USB storage #52802954306, Process fail-closed #52802954509, XY-C1 #52802954411 and DBDC #52802954402 were in progress at last poll. Exact-head reruns required. No firmware L3 or router L4 claim.
- Paths: `scripts/check_usb_printer_nvram.py`, `SESSION_HANDOFF.md`, `dev_log.md`. Parent main SHA: `7ce34409c4eb052917bfb575c57179c4f48e5f14`. No local checkout/build was available.

## 2026-12-30 — Restore the prior USB printer group when a locked reconfigure stop fails

- Caller review confirmed a rollback gap. Firmware update already snapshots all enabled printer members using executable-bound tri-state inventory, stops the group under the lifecycle lock, and restores only the pre-stop RUNNING set on any stop error. Hotplug/explicit reconfigure took the same lock but used the plain group stop; that helper attempts every daemon and preserves the first failure, so a partial stop could strand other previously-running members while the queued event retried.
- Verified semantics before changing callers: physical unplug still uses its separate plain stop and marker-ack retry path; successful replug is a full stop/re-enumerate/start. The fix shares one lock-held snapshot/stop/restore helper between firmware shutdown and reconfigure/restart only. It does not change unplug or marker ordering. Existing start helpers perform process-identity preflight, so a member whose failed stop left it RUNNING is not launched twice.
- Added a policy predicate and GNU89 regression proving rollback is required only after a complete snapshot and a nonzero stop result. Extended `check_usb_printer_firmware_stop.py` to assert the shared helper's snapshot → stop → conditional restore sequence and both lock-held callers.
- On parent `fffa63a...`, Aria2 identity #52801749216 and USB storage #52801749241 PASS. Process fail-closed #52801749355 exposed the checker's 10-second timeout for the full Aria2 fixture; `c68890b...` extends only that invocation to 30 seconds, but no exact-head run had appeared at this slice's publication. Aria2 path build #52801749191 was still IN_PROGRESS; XY-C1 #52801749346 skipped Build/TRX/artifact because no production input changed. New rollback Actions pending.
- Paths: `trunk/user/rc/src/usb_printer_stop_rollback_policy.h`, `trunk/user/rc/src/tests/usb_printer_stop_rollback_policy.c`, `trunk/user/rc/src/services_usb.c`, `scripts/check_usb_printer_firmware_stop.py`, `SESSION_HANDOFF.md`, `REFACTOR_ROADMAP.md`, `dev_log.md`. Parent main SHA: `c68890bb40d9d8bb984750f1a986c2cc0db71ac6`. No local build or router L4 claim.

## 2026-12-30 — Give the shared Aria2 lifecycle fixture an adequate CI timeout

- Exact-head Process lifecycle fail-closed workflow #52801749355 on `fffa63ab278d89fe6fc526b756c7911b69758f7c` completed its preceding 55 inventory, source-contract and host-regression steps, then failed in `check_aria2_reload()`: the checker launched the complete `aria2_process_identity.sh` regression using its generic 10-second subprocess timeout and received `subprocess.TimeoutExpired`.
- The identical full fixture passed the dedicated Aria2 executable-identity workflow #52801749216 on the same SHA, including the source contract, Optware lifecycle lock, procfs/PID-reuse and DHT-path override matrix. The defect is the shared checker's too-short timeout under the larger process workflow, not a runtime or Aria2 regression failure.
- Extended the shared `run()` helper with an optional timeout and set only this full Aria2 lifecycle invocation to 30 seconds. All other checker invocations retain the 10-second default. Exact-head Process fail-closed rerun is required.
- On `fffa63a...`, AI docs #52801749219, Process inventory #52801749158, HTTPD #52801749224, 802.1x #52801749123, seven MiniUPnP workflows and dedicated Aria2 #52801749216 PASS. USB storage #52801749241 and Aria2 path build #52801749191 were still IN_PROGRESS. XY-C1 #52801749346 skipped Build/TRX/artifact because the commit contained only tests/docs; no firmware L3 is claimed.
- Paths: `scripts/check_optional_app_start_status.py`, `SESSION_HANDOFF.md`, `dev_log.md`. Parent main SHA: `fffa63ab278d89fe6fc526b756c7911b69758f7c`. No local checkout/test or router L4 claim.

## 2026-12-30 — Align the storage-caller Aria2 fixture with the DHT identity contract

- On source SHA `5200e7ab4fc8f4ad499839c83289eaef1f10addb`, Aria2 process-identity #52801047047 initially failed only because the checker scoped the counter assertions to the wrong source region; this was fixed by `82dabc8a99e77cbc0039ed5f975536e8ad3d0a72`. The corrected exact-head Aria2 workflow #52801296902 passed syntax, source contract, shared Optware lifecycle-lock and the full procfs/PID-reuse/DHT override suite.
- USB storage workflow #52801047376 on `5200e7a...` then ran the dedicated Aria2 suite successfully but failed its shared `storage_app_start_status.sh` launcher fixture: that second synthetic procfs `cmdline` still omitted both newly required DHT path arguments, so readiness correctly classified the fake daemon as unmanaged and rolled it back. This is a stale test fixture, not a production launcher failure.
- Added the exact IPv4/IPv6 fd-7 DHT arguments to that fixture, plus a positive two-token / one-IPv6 token assertion for the byte-aligned option counter. The Aria2 source checker now enforces both integration-fixture argv strings and the positive count assertion. Exact-head USB storage and Process fail-closed Actions are pending after this commit.
- XY-C1 #52801047026 and Aria2 path-confinement build #52801047154 on `5200e7a...` were still IN_PROGRESS at last inspection; they do not validate this test-only follow-up. No MIPS build or router L4 claim.
- Paths: `trunk/user/scripts/tests/storage_app_start_status.sh`, `trunk/user/aria2/tests/aria2_process_identity.sh`, `scripts/check_aria2_process_identity.py`, `REFACTOR_ROADMAP.md`, `SESSION_HANDOFF.md`, `dev_log.md`. Parent main SHA: `82dabc8a99e77cbc0039ed5f975536e8ad3d0a72`.

## 2026-12-30 — Correct Aria2 argv scanner source-checker scope

- Exact-head workflow #52801047047 for `5200e7ab4fc8f4ad499839c83289eaef1f10addb` passed all shell syntax checks but failed the Python source-contract step. The new byte-aligned `aria_cmdline_count_option_prefix()` helper is defined before `aria_process_cmdline_matches()`, while the checker had looked for its implementation lines inside the narrower `cmdline_reader` slice (which intentionally begins at the latter function).
- The checker now extracts and validates the helper's actual source region. This is a checker scope correction only; production and regression code are unchanged.
- Paths: `scripts/check_aria2_process_identity.py`, `REFACTOR_ROADMAP.md`, `SESSION_HANDOFF.md`, `dev_log.md`. Base SHA `5200e7ab4fc8f4ad499839c83289eaef1f10addb`.
- No local test or build is claimed. Exact-head Actions must confirm the checker and then reach the full Aria2 regression.

## 2026-12-30 — Count NUL-delimited Aria2 argv options on byte boundaries

- Exact-head Aria2 workflow #52800262272 on `b70f3491a785e1f381d74a5db05f5903c784ce3e` passed shell syntax, source-contract checks and the shared Optware lifecycle-lock regression, then failed its process identity suite at the pre-existing baseline `installed aria2c executable was not inventoried (1)` before reaching the new DHT cases.
- Root cause: `aria_cmdline_count_option_prefix()` searched the raw hex string for text `00`. A byte whose low hex nibble is zero overlaps the following NUL delimiter, so shell substring removal could leave half a byte and misalign subsequent argv-token scans. That made required options/counts dependent on adjacent byte values.
- The counter now walks exactly two hex characters at a time, closes a token only on the complete byte `00`, and counts option prefixes per complete argument. The source checker enforces byte alignment; this also hardens existing duplicate checks for `--dir`, `--input-file`, and config/session arguments.
- Paths: `trunk/user/aria2/aria.sh`, `scripts/check_aria2_process_identity.py`, `REFACTOR_ROADMAP.md`, `SESSION_HANDOFF.md`, `dev_log.md`. Base SHA `b70f3491a785e1f381d74a5db05f5903c784ce3e`; this is a focused correction to the immediately preceding Aria2 DHT identity slice.
- No local shell test, MIPS build or hardware test is claimed. Exact-head Aria2 Actions must rerun the complete regression suite on this correction SHA.

## 2026-12-30 — Bind Aria2 DHT state paths into managed process identity

- The launcher always supplies `--dht-file-path` and `--dht-file-path6` below the fd-7-pinned config root, but `aria_process_cmdline_matches()` did not validate either option. Its fake-procfs fixture also omitted them, so a process with the correct executable, fd 7/fd 9 and core session argv could pass identity matching while redirecting DHT state outside the managed config tree.
- The matcher now requires exactly one option of each kind and exact NUL-delimited values `/proc/self/fd/7/./.cache/aria2/dht.dat` and `/proc/self/fd/7/./.cache/aria2/dht6.dat`. The fixture mirrors production argv; regressions reject duplicate redirected IPv4/IPv6 paths and a missing IPv6 path. The source checker enforces the same argument-count and exact-value contract.
- Paths: `trunk/user/aria2/aria.sh`, `trunk/user/aria2/tests/aria2_process_identity.sh`, `scripts/check_aria2_process_identity.py`, `REFACTOR_ROADMAP.md`, `SESSION_HANDOFF.md` and `dev_log.md`. Base main SHA `07db6a50ae28cd20e635a513cc6cb1185fe3c89b`; resulting commit is this atomic source/test slice.
- No local checkout/toolchain was available for shell execution. Exact-head Aria2 process-identity, process-inventory, AI-docs and XY-C1/DBDC Actions must be checked after publication; no firmware L3 or router L4 claim is made.

## 2026-12-30 — Match PPPD quote-segment tokenization in the RC-owned ipparam guard

- Source review found a security bypass in the final-serialized custom PPP option scanner. The serializer leaves double quotes active, but the scanner assumed quotes only start at a word boundary and treated a closing quote as the end of a token. PPPD 2.4.7 getword() instead enters quote mode anywhere in a word, removes quote delimiters, and concatenates adjacent quoted/unquoted fragments before option lookup. Thus `ip"param"` reaches PPPD as the protected `ipparam` option while the old scanner accepted it.
- The scanner now mirrors that token boundary behavior: quotes can begin mid-word, closing quotes resume the same token, and whitespace/comment/equal separators terminate only outside quotes. Regression cases reject `ip"param"`, `i"pparam"`, and `"ip"param`; they accept `"ipparam"attacker` because the actual token is `ipparamattacker`, not the protected option name. Existing escaped-single-quote/backslash and octal/hex tests remain intact.
- Added a dedicated GitHub Actions workflow compiling the policy regression as GNU89 with `-Wall -Wextra -Werror` and ASan/UBSan. Files: `trunk/user/rc/src/ppp_option_value_policy.h`, `trunk/user/rc/src/tests/ppp_option_value_policy.c`, `.github/workflows/ppp-option-value-policy.yml`, `SESSION_HANDOFF.md`, `REFACTOR_ROADMAP.md`, and `dev_log.md`. Base main SHA `c07ce08fad8da404989df69b4e0d30692fc1aa13`.
- No repository checkout/toolchain is available for a local compile in this session. The new focused Actions run and XY-C1 exact-head validation are pending publication; no firmware L3 or router L4 claim is made.

## 2026-12-30 — Use token compaction for the fresh USB event marker contract

- The first checker follow-up still failed: `compact()` normalizes whitespace to single spaces, so neither a no-space declaration nor `intmarker_status` can match its output. The correct helper for exact C token-order assertions is the already-defined `compact_tokens()`, which removes formatting whitespace. The marker-writer contract now uses it consistently and checks the full declared assignment before the fresh-event latch reset.
- Exact `eb776d7...` USB modem identity #52795959129 and Firewall Startup #52795959187 still failed only at this matcher; XY-C1 #52795959154 and Process inventory #52795959056 were still running at last poll. Earlier `608e0bc...` queue #52795048772, storage #52795049326 and AI docs #52795048715 passed; the identity, XY and firewall failures on that parent were also the same source-check assertion. This correction must be verified on its own exact SHA.
- Files: `scripts/check_modem_wan_start_status.py`, `dev_log.md`, `SESSION_HANDOFF.md`. Parent `eb776d700635934e5bfb87f2f2604bdbff57cf48`. No production C change, no local compilation, and no firmware L3/L4 claim.
## 2026-12-30 — Repair fresh USB event latch source-contract matcher

- Exact-head USB modem identity #52795049602 and XY-C1 #52795049543 both reached the new fresh-event assertions and failed at the same source-checker string: `compact()` strips whitespace, but the expected statement omitted the declaration token `int`. The production code was `int marker_status = nvram_set_int_temp(...)`; the correct compact form is `intmarker_status=...`.
- Corrected only the source-contract matcher. On the exact `608e0bc...` source SHA, USB storage hotplug #52795049326 PASS and PID 1 notification queue #52795048772 PASS; AI docs #52795048715 PASS. Identity and XY failures were checker-only and must be rerun on this correction SHA. The independent retry-count correction SHA `360604e...` still had XY-C1 #52794869119 IN_PROGRESS; its storage run #52794869189 was CANCELLED after newer main activity; identity #52794869236 PASS.
- Queue audit found no queue-generation defect: the producer and consumer serialize through the incomplete-directory flock. A duplicate before dequeue coalesces into the current state-reconciliation event; an enqueue after dequeue waits and publishes a fresh queue marker, which consumer completion preserves. The existing GNU89 `test_serialized_dequeue_preserves_concurrent_enqueue` and exact queue workflow #52795048772 PASS cover this ordering. No speculative queue counter was added.
- Files: `scripts/check_modem_wan_start_status.py`, `dev_log.md`, `SESSION_HANDOFF.md`. Base main SHA `608e0bc7be1d12d71b6d07ff76575c70bd647bc2`; current commit is this atomic checker/doc follow-up. Local compile remains unavailable; exact-head Actions pending. No new firmware L3 or device L4 claim.
## 2026-12-30 — Reopen deferred USB actions when a fresh same-type event is accepted

- A second printer/modem hotplug notification can be processed while the prior event's side effect succeeded but clearing its boolean NVRAM marker failed. The per-event action_done latch then treated the still-set marker as an ack-only retry, suppressing the side effect for the newer device state.
- The marker writer now calls a storage-owned event hook only after successfully persisting a fresh notification. The hook resets only the corresponding printer/modem plug or unplug action-ack latch; the other event types retain their state. The latches are file-scoped within PID 1's storage service, with a GNU89 policy regression and a Python source-contract check covering the notification-to-latch call path.
- This slice also fixes the three stale retry-count assertions exposed on e1610ac: the superseded-unplug ack-failure branch added the 11th earliest-alarm retry. Both workflow-inline checks and scripts/check_modem_wan_start_status.py now expect 11. The original failures were assertions only, after the C marker-policy regression had passed.
- Files: services_stor.c, rc.c, rc.h, usb_hotplug_event_policy.h, tests/usb_hotplug_event_policy.c, check_modem_wan_start_status.py, usb-modem-identity-stability.yml, storage-hotplug-stability.yml, SESSION_HANDOFF.md, REFACTOR_ROADMAP.md and dev_log.md. Base main SHA 360604e01b1d9edc8942c7dddf0b72b0266cfd45. No local checkout/toolchain was available; GNU89 sanitizer and source-contract Actions are the required verification. No physical printer/router L4 claim.
## 2026-12-30 — Repair deferred-hotplug retry-count CI expectations

- The prior printer marker-ack safety change adds one bounded retry schedule when acknowledging a superseded unplug marker fails. The resulting deferred handler therefore contains 11 calls to init_schedule_alarm_earliest(5U), not the older expected 10.
- Exact-head CI for e1610ac97165db821ce06b1aa7244ff22781eb00 exposed only stale source-contract constants: USB modem identity #52793909603 failed at its inline assertion (workflow line 1007), XY-C1 firmware #52793909635 failed at scripts/check_modem_wan_start_status.py:2234, and USB storage hotplug #52793909672 failed at its inline assertion (workflow line 4054). All three are being updated from 10 to 11; the relevant C policy test steps had passed before the source-contract failure. AI handoff docs #52793909524 passed. The earlier AdGuardHome XY-C1 run #52792265357 for source SHA 2fb35a7... completed SUCCESS.
- This is a test-contract correction, not a runtime source change. Exact-head Actions for this correction commit must rerun the affected checks; no new firmware or hardware claim is made.
## 2026-12-30 — Supersede a failed coalesced printer unplug with a successful replug restart

- Tracing `on_deferred_hotplug_dev()` showed that when both `usb_unplug_lp` and `usb_hotplug_lp` were pending, an unplug stop could fail, but the subsequent full replug transaction could successfully stop the partial old daemon group and rebuild it from the current `/dev/usb/lp*` inventory. The code then cleared only the plug marker; the stale unplug marker retried five seconds later and could stop the newly-started group.
- The handler now snapshots the unplug action result separately from its marker-clear result. Only when the unplug action itself failed, both markers were coalesced, and a full replug transaction actually succeeds in this dispatch does it acknowledge the now-superseded unplug marker. A marker-clear retry after an already-successful unplug is deliberately not treated as superseded. The GNU89 policy regression covers the decision matrix and the Python source contract enforces production ordering.
- Paths: `trunk/user/rc/src/services_stor.c`, `trunk/user/rc/src/usb_hotplug_event_policy.h`, `trunk/user/rc/src/tests/usb_hotplug_event_policy.c`, `scripts/check_modem_wan_start_status.py`, `SESSION_HANDOFF.md`, `REFACTOR_ROADMAP.md`, and `dev_log.md`. Base main SHA `2fb35a7cb4c34dbcab3876d14ada853588e16353`; resulting commit is this source slice's commit.
- The USB modem identity workflow compiles/runs the event-marker policy test and runs the full printer/modem source contract. No local checkout/toolchain was available here, so local compilation was not claimed. Exact-SHA Actions are pending publication; no physical printer or router L4 claim is made.

## 2026-12-31 00:25 UTC+8 — Fail closed on AdGuardHome lifecycle-lock backoff failure

- Source review found that `adg_lifecycle_lock_execute()` ignored the return from its one-second contention backoff. A failed sleep could spin through the bounded lock loop and be misreported as a generic lock timeout instead of preserving the wait error.
- The launcher now captures the failed sleep status, closes reserved FD 9 before logging, and returns the original status immediately. The lifecycle host regression holds the lock in another process, injects backoff status 73, and asserts one wait attempt, no protected action, exact status propagation, and FD 9 closure. The source contract requires the same cleanup and status path.
- Paths: `trunk/user/adguardhome/adguardhome.sh`, `trunk/user/adguardhome/tests/adguardhome_config_security.sh`, `scripts/check_adguardhome_config.py`, `SESSION_HANDOFF.md`, `REFACTOR_ROADMAP.md`, and `dev_log.md`. Base main SHA `9d0a1dfc1fc6cfecb3b956597b8374be01caa042`; resulting commit is THIS COMMIT.
- Local shell/host execution was not available because this environment has no repository checkout and cannot resolve GitHub. The existing AdGuardHome config-security workflow runs shell syntax, the complete lifecycle/config regression, GNU89 sanitizer checks and Python source contracts; exact-head push Actions are PENDING until this commit is published. No L3 or L4 firmware claim is made.

## 2026-12-30 — AliDDNS retry and keeper-grace contracts green on exact SHA

- Commit `36fef8379458f97999c75f84456aae1783c8f2d6` fixes only the AliDDNS source-checker mismatch: the assertion now matches the real quoted TERM-grace guards, confirms the grace-count guard precedes SIGKILL, and requires exact propagation of the startup-wait status.
- On exact SHA `36fef837...`, AliDDNS workflow #52790799572 PASS and AI handoff documentation workflow #52790799555 PASS. The other eight workflows on this SHA also PASS: 802.1x event-loop, MiniUPnP NFQUEUE/select/network-and-lease/M-SEARCH/options/UDP, and HTTPD security regressions.
- Process fail-closed #52790174851 on source SHA `83f4177...` subsequently completed PASS. XY-C1 firmware workflow #52790174975 for the same source SHA remained IN_PROGRESS at the latest poll; do not claim L3 for the new AliDDNS retry/keeper changes until that exact build result and artifact are verified.
- USB printer deferred plug/unplug and group restart handling is the next independent P1 review target. The reviewed usb_printer_spoolers_start_transaction() currently aborts after a stop failure; no rollback change is justified without confirming hotplug/unplug semantics and a reproducible inconsistent-state case.

## 2026-12-30 — Repair AliDDNS keeper TERM-grace source contract

- Exact source SHA `83f4177ef69a2461e7e85bad704b085936df506d` completed every AliDDNS shell regression successfully, including the new query-retry backoff case. The AliDDNS workflow #52790174918 failed only in `scripts/check_aliddns_api_transport.py`; syntax, API transport, lifecycle, cooldown, process identity, cleanup, CA, HMAC and GNU89 service-status steps all passed.
- The checker looked for the unquoted substring `aliddns_start_grace_status -eq 0`, while the valid shell guard is `[ "$aliddns_start_grace_status" -eq 0 ]`. The source guard itself is correct. This follow-up checks the exact quoted status and grace-count predicates, verifies both occur before the KILL command, and also requires exact propagation of the startup-wait failure. It does not weaken or remove the TERM/KILL regression.
- Other exact-SHA status at the last poll: AI handoff #52790174895 PASS; HTTPD #52790174785 PASS; MiniUPnP tests #52790174739/#52790174795/#52790174827/#52790174880/#52790174955/#52790174988 PASS; 802.1x #52790175008 PASS; Process inventory #52790174949 PASS. Process fail-closed #52790174851 and XY-C1 #52790174975 were still IN_PROGRESS. No firmware L3 claim is made.

## 2026-12-30 — Fail closed on AliDDNS provider-query retry backoff failure

- The AliDDNS retry loop in `arDdnsUpdate()` made up to three `query_recordid` attempts, but ignored failure of the one-second backoff. A failed sleep therefore proceeded immediately to another provider request, bypassing the intended request pacing.
- The retry loop now records the original sleep status, logs the failed pacing wait, records the ordinary update-failure state, and returns before any subsequent provider request. A focused lifecycle regression injects status 73 and asserts exactly one API query, exactly one failed sleep, one failure-state update, and exact status propagation. The Python source contract requires the same fail-closed behavior.
- No network call is made by the test; Actions for the resulting exact commit SHA must validate the shell and source contracts.

## 2026-12-30 — Repair roadmap size overflow; retain concurrent AliDDNS cooldown fix

- Exact checker follow-up `1e9dcac71ccf93e9af22499521356b895d16986e`: FRP #52788475069 PASS and all eight other non-documentation workflows PASS. AI handoff contract #52788475060 FAILED only because `REFACTOR_ROADMAP.md` measured 132,092 bytes, exceeding the 131,072-byte limit by 1,020 bytes.
- The extra FRP roadmap subsection duplicated newer handoff/dev-log records. This checkpoint removes that subsection and retains one concise P1 summary; calculated UTF-8 roadmap size is 130818 bytes (under the 131,072-byte hard limit). No source or regression behavior changes are made in this repair.
- While the doc correction was being prepared, main advanced to `d3c3f8cce0744c11d110d9ed2e8371ddff85a255` with the independent AliDDNS cooldown-wait fix: a failed 60-second retry sleep now preserves the retry lock and exact status rather than restarting early. Its AliDDNS #52788986681, Process #52788986669/#52788986620, HTTPD #52788986938 and XY-C1 #52788986608 runs were IN_PROGRESS/QUEUED at this checkpoint.
- FRP #52788475069 remains PASS on `1e9dcac...`; its AI docs failure is addressed here. XY-C1 #52787754325 on source SHA `8626052...` was still IN_PROGRESS at the last poll; no L3 firmware claim is made. Frozen backup remains `72f4f157a084f8184b9597ca5bf334b8080e5807`.

## 2026-12-30 — Fail closed on FRP startup-wait errors; repair stale source checker

- Commit `22f9a76026b3d1e1d06e0d913a0ed480dc8af7bf` makes `frp_lifecycle_lock_execute()` stop waiting if its one-second contention backoff fails: FD 9 is closed and the exact sleep status is returned. The lock fixture injects status 73 and verifies one attempt, no protected action and no leaked FD 9. Exact FRP run #52786896207 and Process lifecycle #52786895904 PASS; XY-C1 #52786896175 was still IN_PROGRESS at the last poll.
- Follow-up source commit `86260528f0764383c0d7d704af2ad75f2027652e` applies the same fail-closed rule to the bounded daemon-readiness wait: a failed sleep status is preserved and partially launched roles are rolled back before watchdog publication. Its FRP shell regressions, including the injected readiness-backoff failure, all PASS. Process lifecycle #52787754328 and HTTPD #52787754310 PASS.
- FRP run #52787754256 on exact SHA `8626052...` failed only in `scripts/check_frp_lifecycle.py`: its launch-failure slice still searched for the old `if ! frp_wait_started; then` form after the production branch was deliberately rewritten as `if frp_wait_started; then ... else`. The checker now slices the launch failure block up to the new readiness branch; production source and runtime regressions are unchanged by this checker repair.
- XY-C1 #52787754325 was IN_PROGRESS at the last poll. Re-run the exact FRP/Process/HTTPD and firmware workflows on the checker-follow-up SHA; do not count #52787754256 as PASS. Frozen backup remains `72f4f157a084f8184b9597ca5bf334b8080e5807`.

## 2026-12-30 — Harden FRP lock backoff and close full-stop regression failures

- Main commit `a167b8324affc2d5a12a6ad46794ebbe9c063d98` fixed explicit FRP stop being blocked by unreadable `frpc_enable`/`frps_enable` NVRAM selectors. The stop path reads only the username needed for watchdog removal, then still attempts exact-identity daemon shutdown; a failed username read remains a reported cleanup failure.
- The first exact-source FRP run on `a167b832...`, #52785900197, failed at the new lifecycle regression's shell syntax check (line 477): two TERM-log assertions were accidentally split across lines. Commit `312a484e9d2f514bbd37309546c3a26ea8e80f4d` repaired both assertions. Commit `a9a38f9b6658ba9f26436b388e5cb4f3927b61b5` corrected the stop-path log to report the saved NVRAM status variable. On exact SHA `a9a38f9...`, FRP #52786383442 and Process lifecycle #52786383446 both PASS; XY-C1 #52786383460 was IN_PROGRESS at this checkpoint.
- A separate lock-wait defect was found: `frp_lifecycle_lock_execute()` ignored failure from its one-second backoff `sleep`, so a failed wait could spin through retries and report a contention timeout instead of the pacing error. This change closes reserved FD 9, propagates the original sleep status and adds a regression proving one failed wait cannot spin or execute the protected action. The source checker now requires that contract.
- Exact Actions for this follow-up SHA must be checked after commit; no result for the new regression is claimed yet. Backup remains frozen at `72f4f157a084f8184b9597ca5bf334b8080e5807`.

## 2026-12-30 — Exact-source XY-C1 and DBDC validation completed; FRP review started

- Follow-up to source fix `3e6074e83d41649f91c2826cdaa26cf3843b9a2e`: all 29 GitHub Actions push runs attached to the exact source SHA completed successfully. WAN DHCP callback #52782235485, WAN route/sanitizer #52782236297, USB modem #52782235334, firewall #52782236314, VPN server #52782235627, WAN IPv4 #52782235344, HTTPD #52782235913, process inventory #52782236177/#52782236197 and network daemon startup-wait #52782235493 all PASS.
- XY-C1 #52782236367 passed firmware Build, TRX verification and artifact upload on that same source SHA. Artifact #18255161405 (`XY-C1-firmware-3e6074e83d41649f91c2826cdaa26cf3843b9a2e`) is 13,072,494 bytes, SHA-256 `98b6f8e868178ecb08cf1ba9dc24c69d89bbefb02a31f22e40714f305cb45d17`. Wireless DBDC #52782235361 passed both JCG-Q10Pro/MT7915 and JCG-836PRO/MT7615 board jobs. XY-C1 firmware L3 VERIFIED; physical-router L4 NOT VERIFIED.
- Began a distinct FRP start/stop/watchdog caller review after the PID 1 and DHCP slices. Existing code reviewed so far is consistent and has broad regressions; no new FRP defect has been proven. Continue from caller/state-transition boundaries and do not duplicate existing process-identity, lock, config-pair or cron transaction audits.
- Handoff/roadmap status reconciled because the prior checkpoint had recorded these builds as pending. Documentation checkpoint commit `9ab79439a003f8fe3d413c2a35e6178e401f2e1f` had AI docs #52783400192 PASS and seven additional docs-triggered workflows PASS.
- Backup remains frozen at `72f4f157a084f8184b9597ca5bf334b8080e5807`. No local manual MIPS/uClibc cross-build, target runtime or physical-router test is claimed.

## 2026-12-30 — Fix dynamic DHCP WAN remote-listener readiness (source + CI checkpoint)

- Proven defect: dynamic IPoE intentionally starts `udhcpc` in the background before the first lease. Its startup path left `remote_service_status_ready` unset, so the final fallback reused aggregate WAN startup status. That aggregate includes best-effort IPTV/NAT/resolver/conntrack/IGMP/monitor diagnostics; an unrelated optional failure could therefore suppress VPN/UPnP boot authorization despite a configured interface and successful DHCP-client launch.
- Source commit `3e6074e83d41649f91c2826cdaa26cf3843b9a2e` adds a dedicated dynamic readiness policy using only configured-interface state, the WAN error marker and the DHCP launch result. It is applied after firewall/EAPOL/interface prerequisites and the DHCP launch result are known, before optional IPv6 work. Missing interface, marked WAN error and DHCP failure remain fail closed. Added C regression coverage and source-contract assertions in `check_modem_wan_start_status.py`.
- Validation: a local GNU89 `-Wall -Wextra -Werror` ASan/UBSan helper harness passed. Exact-source WAN DHCP callback #52782235485 PASS; WAN route status #52782236297 PASS (including sanitized `route_status_policy.c`); USB modem source checker #52782235334 PASS; firewall startup #52782236314 PASS; VPN server lifecycle #52782235627 PASS; WAN IPv4 #52782235344 PASS; HTTPD #52782235913 PASS; process lifecycle inventory #52782236177 PASS; process-inventory fail-closed #52782236197 PASS; network daemon startup-wait #52782235493 PASS.
- Exact-source XY-C1 firmware validation #52782236367 and Wireless DBDC cross-build #52782235361 remained IN_PROGRESS at the last poll. No Build/TRX/artifact or dual-board DBDC success is claimed until those runs finish.
- Follow-on P1 pass rechecked PID 1 session identity, signal-mask recovery, child-reap/console-shell polling and process PID-file inventory/revalidation. The existing code and regression contracts were coherent; no speculative edit was made. Next source slice is a distinct caller-backed startup status/rollback path under `rc.c:init_router()` / `services.c:start_services_once()`.
- Frozen backup remains read-only at `72f4f157a084f8184b9597ca5bf334b8080e5807`. No local MIPS/uClibc cross-build, target router runtime or physical L4 validation is claimed.

## 2026-12-30 — Close SSH lifecycle audit; trace DHCP remote-listener readiness

- Completed the SSH lifecycle/rollback trace across services.c, daemon/lifecycle policies, detached-start grace policy, C regressions, source checker, OpenSSH launcher and the dedicated workflow. Start/stop/restart serialization, tri-state process inventory, primary errno preservation and bounded late-child rollback were coherent; no source change was justified.
- Exact SSH-tested source SHA 687373d1775fe1118c4bf7ac96063a279fc9f4f0: SSH rollback #52746977041 PASS, Process lifecycle #52746976892 PASS, XY-C1 #52746976581 Build/TRX/artifact PASS. The current services.c blob is still f7ac924f2dec00e8b2b97a385551657286c80fdc, unchanged since that source test. DNSMasq #52746977159 exposed only a compact-string spacing assertion; checker-only fix 811a11b5c09e01ce505a32a7bf25e5c0c6c9a168 passed exact DNSMasq #52747037292. HTTPD #52746977119 on the SSH SHA was cancelled; later HTTPD #52773192051 on production SHA dd07563... passed.
- Reviewed rc.c:init_router(), PID 1 wait/reap and console paths in init.c, services.c:start_services_once(), and WAN start/callback status propagation. A targeted readiness question remains: DHCP IPoE starts udhcpc with -d; the post-launch check confirms process identity but not lease/address/route, while dynamic remote-service authorization falls back to configured-interface plus aggregate startup status. Static IPoE has an explicit route-readiness gate.
- This is not yet a proven defect. Next trace the producer of /tmp/udhcpc.script and deconfig/bound/renew dispatch, including WAN route setup, queued firewall/UPnP reconciliation and VPN-server restart. Determine whether remote listeners are intentionally enabled before lease and whether successful bound callbacks later reconcile them. Do not change the gate until the lifecycle is established.
- Documentation SHA 6b1263809da68e6d0442d43501e205956aa7b0bb AI handoff contract #52776816317 failed because the mandatory handoff checkpoint sentence was absent; the current checkpoint repairs that exact contract and updates the next task. Latest production SHA dd07563... retains five exact-SHA PASS workflows (Networkmap #52773192035, Process #52773192066, HTTPD #52773192051, NVRAM #52773192045, XY-C1 #52773192122).
- No local MIPS/uClibc build, target runtime or physical-router L4 test was performed. Frozen backup remains read-only at 72f4f157a084f8184b9597ca5bf334b8080e5807.
## 2026-12-30 — Close NFS and Optware retry audits; verify exact production firmware SHA

- Completed the prior handoff's NFS stop-status lead. `stop_nfsd_locked()` preserves raw nonzero `eval()` child status; public stop/restart, storage-removal aggregation and callers all treat nonzero as failure before continuing. PID 1 normalizes the result at the action boundary. No status-polarity defect was found, so no speculative source edit was made.
- Audited deferred Optware retry scheduling in `common_ex.c`: the five-second result poll is rearmed on RUNNING/UNKNOWN, backoff, unretired group, protected-listener denial and relaunch outcomes; it uses PID 1's earliest-deadline scheduler. The worker SIGALRM is only a hint; exponential delay controls relaunches. Existing policy/tests/source checker cover this contract.
- The related Optware fixes are already committed: `8796efbbf8d3e7dcb45d1eacef8deb39732c645e`, `725939e76d4c9a3b05830e59b3367a8aea516281`, and `d8046e6713b62c9db1f0b157f04f7308cc55fa09`. No further Optware edit was justified.
- Exact production SHA `dd07563fb85546e0b6980fc74aa4f07e8add1f91`: Networkmap #52773192035, Process inventory #52773192066, HTTPD security #52773192051, NVRAM audit #52773192045 and XY-C1 #52773192122 all PASS. XY-C1 Build, TRX verification and artifact upload passed; artifact #18251251004 is 13,072,319 bytes and not expired at last check.
- Watchdog startup-wait errno fix: watchdog workflow #52470137658 and XY-C1 #52470137792 passed on `dea6c0f1272a99676c6b68e40be3cbb30ca38e27`; checker follow-up #52748244072 passed on `0a0c5ee703a0f26211a6048a208b7e736d2f56ca`. Current production descendant `dd07563...` passed XY-C1.
- Documentation checkpoint `ca2b834bffac84fcfd732d721170a26040de9073`: AI handoff contract #52773621744 PASS, and all eight push workflows on that SHA completed successfully. Frozen backup remains `72f4f157a084f8184b9597ca5bf334b8080e5807`.
- Next source task: finish the SSH daemon lifecycle/rollback trace in `services.c` against `sshd_daemon_policy.h`, `sshd_lifecycle_lock.h`, the C regressions and `sshd-start-rollback.yml`. Change only if the trace proves a defect. No physical-router L4 or local MIPS/uClibc build is claimed.

## 2026-12-30 — Make large-subnet ARP inventory fail closed; checkpoint Networkmap and XY-C1

- Concurrent source commit `dd07563fb85546e0b6980fc74aa4f07e8add1f91` closes a large-subnet Networkmap gap: `arp_proc_fetch()` now reports `/proc/net/arp` open, header, read and close failures instead of silently accepting an empty or partial inventory. The pure `networkmap_arp_proc_table_result()` policy is covered for open failure, absent header, read failure, close failure and success; the Networkmap checker verifies the failure path returns before snapshot reset/publication.
- Earlier Networkmap fixes in `40111328395381b41c074a4dfc058d8bf9c36c42`, `cd34ab6c8564f6e2d1a28adddb0c33fcc6e684b4`, `7db759f8eea858acb279e7da6fd35261348ba32e`, and `6dcad100cd9535ee3032779c43e957a966039590` respectively prevent unlocked snapshot writes, stop fullscan progress after failed ARP sends, retry failed snapshot publication, and add regression-tested dirty-state/timeout policies.
- Exact SHA `dd07563...`: Networkmap #52773192035, Process lifecycle #52773192066 and HTTPD auth/security #52773192051 PASS. NVRAM audit #52773192045 (audit step 23) and XY-C1 #52773192122 (Build XY-C1 step 58) were still IN_PROGRESS at the last poll.
- Exact SHA `6dcad100...`: XY-C1 #52771079982 SUCCESS; build step 58, TRX verification step 59 and artifact upload step 60 all passed. Artifact #18250067495 is 13,072,415 bytes. Process lifecycle #52771079892, NVRAM #52771079966 and HTTPD #52771079864 PASS.
- Exact SHA `35cd213...`: Networkmap #52771711570 and HTTPD #52771711467 PASS. The earlier Networkmap run #52771079946 failed only because the checker retained two obsolete source assertions; commits `da7dd200...` and `35cd213...` aligned those assertions and the exact current checker passed.
- Exact SHA `7db759f8...`: Networkmap #52770159611, Process lifecycle #52770159537, NVRAM #52770159531, HTTPD #52770159549 and XY-C1 #52770159494 PASS, including Build/TRX/artifact.
- Checker-only WAN6/SIT alignment landed in `e6be289...`, `cabee788...` and `e7c753a...`. These changes align assertions to existing errno wrappers; no new WAN6 production behavior is claimed.
- The earlier intermediate commit `7c7d6e6...` truncated `networkmap.c`; the failed run exposed it and `7db759f8...` restored the full source before subsequent source validation.
- Startup/recovery and frozen-backup inspection were performed once. Frozen backup remains `72f4f157...`. No local MIPS/uClibc build, target runtime or physical-router test was performed.
- Next source task: trace the raw `eval()` wait status and errno contract of `stop_nfsd_locked()` through public stop, restart and storage-removal callers; verify status polarity against PID 1 before making any change.

## 2026-12-30 — Preserve selected DHCP callback errno precedence and checkpoint LAN rollback work

- Source commit `147c2154f6e4f0a240769885b97d778dbdbd228a` splits the DHCP bound callback errno side channel by result class. The selected callback status orders route setup before MTU before retry-marker publication; the saved errno now follows that same precedence, fixing an earlier MTU `-1/EACCES` masking a later route `-1/ENETUNREACH`.
- Added `dhcp_bound_callback_errno()` to `dhcp_wan_route_transition_policy.h`, wired both WAN/IPTV callbacks to route/MTU/publish errno snapshots, expanded the C policy regression for precedence, and updated `check_wan_dhcp_retry_intent.py` to enforce staged captures and final restore order.
- LAN DHCP route-manifest cleanup in `c27c5c2c60ed4bd14c3dd7757c5ccc0ae6d0f680` preserves the original cleanup errno across diagnostics and rollback. Follow-up checker fixes `b8ed9dad19128a8f6df5b00723d695b5fa5f49e5` and `6875ded11889b9c0960f939977ddf82ef9c0f165` corrected whitespace normalization and avoided shadowing the spaced source snapshot.
- WAN manual-gateway checker commits `94cfa3b8dd6ddfd5406441d3156224ac3167b19c` and `a82c83404f6b99ec8c2f223d2988159e2ba0922d` recognize the route errno-capture contract. Bridge INT_MIN overflow protection and regression are in `b0bd0608f6d916bc872333807a4387fdc20de19b`.
- Exact SHA `6875ded11889b9c0960f939977ddf82ef9c0f165`: WAN DHCP callback #52762623168 PASS; HTTPD authentication/disclosure #52762623173 PASS. XY-C1 host-only workflow #52762623207 completed successfully but skipped its firmware build and TRX steps because the detector found no production firmware inputs changed in that checker-only descendant.
- Exact SHA `a82c83404f6b99ec8c2f223d2988159e2ba0922d`: WAN route status #52762436337 PASS and WAN interface teardown #52762436448 PASS. Exact SHA `c27c5c2c60ed4bd14c3dd7757c5ccc0ae6d0f680`: manual LAN resolver route-failure regression #52761324411 PASS.
- Exact source SHA `147c2154f6e4f0a240769885b97d778dbdbd228a`: XY-C1 #52762037953 still building; Wireless DBDC #52762038056 has both JCG-836PRO and JCG-Q10Pro cross-builds in progress. Do not report firmware PASS until those exact jobs and TRX checks finish.
- Startup/recovery audit remains completed once. Frozen backup remains read-only. No local firmware build, MIPS runtime or physical-router test was performed.
- Next first action: poll #52762037953 and #52762038056 on source SHA `147c2154f6e4f0a240769885b97d778dbdbd228a`, inspect exact failure logs or TRX outputs, and continue independent fixes while either job remains PENDING.

## 2026-12-30 — Restore exact verification-boundary heading required by validator

- AI handoff contract #52749260132 on exact SHA `917dc3f2b95f964cc9d2cf48576a230d1a15972a` found one remaining exact-heading mismatch: the handoff used `## Exact-SHA verification boundary`, while `scripts/check_ai_handoff_docs.py` requires literal `## Verification boundary`.
- Renamed the heading without changing the underlying verified CI facts. The prior failure was documentation structure only; the seven sibling MiniUPnP/802.1x workflows on `917dc3f...` passed, and the new exact-head handoff validation must be polled.
- This follows the prior fix for the same checker’s exact `## Active task` requirement; both required headings are now present alongside `## Current repository state` and `## Exact first action for the next GPT`.
## 2026-12-30 — Restore required Active task handoff section

- The AI handoff documentation contract failed on exact SHAs `88bcfd834af594804d1b3b69f51191cc86bd0228` (#52748875767) and `7178eee04a6cbfcf71b68ff0aa8fce39a6ee0616` (#52748991148). Both failed the same step 4 assertion: the live handoff lacked exact required heading `## Active task`; no archive-integrity or source test failure was reported.
- Restored `## Active task` with the pending XY-C1/DBDC build checks and the independent net_wan6 teardown review, retaining completed work under its own section. This is a validator-driven correction, not routine handoff churn.
- On exact `7178eee...`, seven sibling workflow checks PASS: MiniUPnP NFQUEUE #52748991354, UDP datagram #52748991244, 802.1x #52748991376, network/lease #52748991146, select bounds #52748991130, M-SEARCH bounds #52748991242, and options parser #52748991213. The repaired handoff validator for this new commit is still pending.
- Firmware runs #52747938855 (XY-C1) and #52747938863 (Wireless DBDC) remain pending on product/source SHA `7164f862...`.
## 2026-12-30 — Correct the handoff head reference and add documentation-run queue

- The first handoff refresh commit `88bcfd834af594804d1b3b69f51191cc86bd0228` was correctly created as a direct child of `0a0c5ee703a0f26211a6048a208b7e736d2f56ca`, but the handoff text itself still described the parent as current main. Corrected the wording to identify `88bcfd8...` as the preceding docs commit and explicitly require reading the live ref for the new head.
- The documentation commit triggered five MiniUPnP regression workflows on exact SHA `88bcfd8...`: #52748875816, #52748875834, #52748875799, #52748875859 and #52748875798. They were IN_PROGRESS at the time of this correction; re-poll their terminal states.
- XY-C1 #52747938855 and Wireless DBDC #52747938863 remain separate firmware-build checks on source SHA `7164f862...`; keep their scope distinct from documentation-only commits.
## 2026-12-30 — Fix one-shot NTP stale errno and verify the checker

- Source commit `7164f862edaa9cbfed3ef10baca2f53a7c1a9df5` clears errno immediately before `refresh_ntp()` launches one-shot ntpd, so the captured errno cannot leak from NVRAM transaction teardown or the previous ntpd stop operation. The checker asserts reset-before-eval and capture-after-eval.
- Watchdog run #52747938903 initially failed because the new Python checker used `str.rfind(sub, launch)`; the second argument is the starting offset, so it searched after launch and missed the preceding reset. This was a test-checker defect.
- Checker correction commit `0a0c5ee703a0f26211a6048a208b7e736d2f56ca` changes this to `refresh.rfind("errno = 0;", 0, launch)`. Exact current-SHA runs Watchdog #52748244072 and HTTPD Authentication/Security #52748244006 both PASS.
- On exact source SHA `7164f862...`, Process inventory #52747938788 (158/158 steps), NVRAM boundary #52747938860, DNSMasq #52747938946, process lifecycle #52747939095, HTTPD Authentication #52747938792, HTTPD daemon lifecycle #52747938952, timezone NVRAM #52747938895 and AP/router mode #52747938854 all PASS.
- Exact source SHA `7164f862...` firmware validation remained in progress at checkpoint: XY-C1 #52747938855 was building (TRX check pending); Wireless DBDC #52747938863 was building both JCG-836PRO/MT7615 and JCG-Q10Pro/MT7915 images (TRX checks/artifacts pending). Poll these before claiming firmware validation.
- Added regression coverage on separate checker commits: WAN up/down hook/detect status boundaries `1321dd88d700d6c7bdbad968f247406507d7fddb` (WAN route run #52747159887 PASS; HTTPD auth #52747160041 PASS) and DNSMasq rollback checker whitespace contract `811a11b5c09e01ce505a32a7bf25e5c0c6c9a168` (DNSMasq #52747037292 PASS).
- Reviewed WAN IPv4, WAN IPv6, PPPoE/MWAN, detect_link and VPN server status/rollback boundaries; no further production change was justified. WAN IPv6 eval uses the errno-resetting `WAN6_EVAL_STATUS` wrapper.
- No local firmware build, MIPS/uClibc runtime test or physical-router test was performed. `dev_log.md` remains well below the 120-record / 384-KiB rotation guard.
## 2026-12-30 — Exact-SHA optional daemon and handoff validation completed

- Confirmed all three exact push workflows for `4c3fd6383645d5a8f77849a254e43ad103a8686d` PASS: Process inventory/lifecycle #52744291046, HTTPD Authentication/Security #52744291244, and LLTD lifecycle #52744291025. The Process job's optional-daemon policy compile/run step 86 and combined vlmcsd/iperf3 status-propagation source check step 91 passed; the complete job finished successfully.
- Confirmed the exact documentation commit `b19f25b1cc07ad8a77217ff05a402cc9c8664d63` has 8/8 push workflows PASS, including AI handoff documentation contract #52744976089.
- On parent production source SHA `b931e82dce57577f511be2d007091c2d0eaa9478`, 42/46 Actions completed successfully; two overlapping jobs were cancelled and revalidated by the passing `4c3fd638...` child workflows. XY-C1 #52744198145 and Wireless DBDC #52744198148 remain IN_PROGRESS; no firmware-build completion claim.
- Reviewed VPN server callback command-status propagation and found callers convert command failures to -1 with preserved errno; no additional change justified. Targeted follow-up is the `net_wan.c` post-up/post-down hook and `detect.sh` result boundary.
- No local MIPS/uClibc firmware build, target runtime test or physical-router L4 validation was performed.

## 2026-12-30 — Normalize optional daemon stop wait statuses; refresh cross-session handoff

- Source commit `b931e82dce57577f511be2d007091c2d0eaa9478` fixes `stop_vlmcsd()` and `stop_iperf3()`: capture the errno from `eval()`, convert child wait/exit status to the common errno-style result, restore errno, then apply the fail-closed process-absence postcondition. Regression coverage exercises child exit values 1/37/127/255, real launcher error ENOENT and stale-errno success.
- Checker-only follow-up `4c3fd6383645d5a8f77849a254e43ad103a8686d` aligns the static source contract with the regression's array/loop form; it does not alter production source or test semantics.
- Exact SHA `4c3fd638...`: LLTD daemon lifecycle #52744291025 PASS; HTTPD Authentication and Security #52744291244 PASS; Process inventory and lifecycle fail-closed #52744291046 IN_PROGRESS. In that process job, optional-daemon policy compile/run step 86 and the source status-propagation check step 91 PASS; steps 1–119 were successful at the last poll. Re-poll to completion.
- Parent source SHA `b931e82...` had 40/46 workflows completed successfully, four still in progress (XY-C1 #52744198145, Wireless DBDC #52744198148, NVRAM transaction audit #52744198635, USB storage #52744198319), and two overlapping jobs cancelled after the checker follow-up.
- Handoff validator failures were diagnosed by their exact logs: #52743696197 flagged missing mandatory end-of-session checkpoint text; #52744103060 flagged missing cross-session mandate/structured state headings. The refreshed handoff now contains those contracts; the exact validator result on this docs commit remains to be checked.
- Reviewed `router_runtime_nvram_reset_apply()` and its tests: entire-batch validation, per-operation errno capture, attempt-all semantics and first-error restoration are already correct; no source change made. No local firmware build, MIPS/uClibc runtime or physical-router test was performed.

## 2026-12-30 — Bridge marker errno source-contract correction and handoff checkpoint

- Main source/test slice `f4e1ffd2ba56404cb7b5aa8bf7627614d13d2481` normalizes both final LAN bridge reload-marker NVRAM write errors before recording them. Its first exact-SHA callback workflow failure was the stale source assertion in `check_lan_dhcp_deconfig.py`, not a production or bridge regression binary failure.
- Child `ede7b5ae6e7ee6ec03e114d2873cc8ac1a95e78c` updates that checker to assert the actual capture macro at both call sites and strengthens the GNU89 regression's later `EIO` simulation. Its Actions snapshot at this checkpoint: 18 push runs; 18 success, 0 failure, 0 in progress, 0 queued/waiting.
- Continued boot-path inspection through `init_router()`, loopback, DNSMasq, SMP affinity, detector startup, bridge initialization and RWFS mount setup. No second concrete defect was established in those inspected paths. The first focused next lead is to inspect the actual `router_runtime_nvram_reset_apply()` policy and verify first-error errno behavior across multiple callbacks; do not change it until the policy proves a mismatch.
- No local MIPS firmware build or physical-router test was performed. Hardware L4 remains NOT VERIFIED.

## 2026-12-30 — Repair the remaining LAN bridge marker source contract

- Exact-SHA push run #52741648954 (`WAN DHCP callback state stability regression`) failed only at `scripts/check_lan_dhcp_deconfig.py:1385`: its source contract still required the two old raw `operation_status = nvram_set_int_temp(...)` assignments. The preceding DHCP, LAN callback and bridge C policy binaries passed; the failure was a stale textual contract after the intentional errno-capture macro conversion.
- Updated that checker to require both `RC_BRIDGE_CAPTURE_STATUS(operation_status, nvram_set_int_temp(...))` call sites in `init_bridge()` and reject raw assignments. Corrected the bridge unit regression's second simulated failure to pass the actual `errno` value (`EIO`) through `rc_bridge_init_operation_status()`, then assert the first `ENOSPC` remains recorded.
- The immutable #52741648954 result remains FAIL for parent SHA `f4e1ffd2ba56404cb7b5aa8bf7627614d13d2481`; this follow-up commit triggers fresh exact-SHA checks. No production source changed in this checker/test correction.
## 2026-12-30 — Verify current InfoSVR stop-errno follow-up and refresh handoff

- Current live `main` is `2736f74ccca330b063dd0090d3f8a10fc7411515` (parent `cab0f83567412f670335b1332bb798da12d0ffbe`), with frozen backup `72f4f157a084f8184b9597ca5bf334b8080e5807` unchanged.
- The InfoSVR restart stop-errno follow-up is validated on this exact production SHA: InfoSVR packet/signal lifecycle #52738167205 PASS; Process inventory/lifecycle umbrella #52738167191 PASS; repository process inventory audit #52738167361 PASS. The current source sequence clears errno before stop, captures the normalized stop error before inventory/logging, and retains the fail-closed process-absence gate.
- Exact-head Actions snapshot: 46 runs, 44 PASS, 0 FAIL, 2 IN_PROGRESS. XY-C1 #52738167058 remains at Build XY-C1; DBDC #52738167282 has JCG-Q10Pro/MT7915 Build+TRX+artifact PASS while JCG-836PRO/MT7615 is still cross-building. Do not claim same-SHA L3 until XY-C1 completes Build, TRX verification and artifact upload.
- Refreshed the InfoSVR roadmap row and session handoff to the current exact SHA and exact Actions boundary. The prior IPv6 first-status/errno follow-up and related checker repairs remain closed unless new reproducible evidence appears.
- This pass did not run a local firmware build or physical-router test; MIPS/uClibc runtime and physical L4 are NOT VERIFIED.

## 2026-12-30 — Update XY-C1 IPv6 reset-result source contract

- XY-C1 validation on `4877df0dd023f467cbfb2317208967040855eff8` exposed one more stale assertion in the inline `Verify WAN IPv6 runtime metadata reset errors propagate` step: it expected `rc_first_service_start_status()` in the disabled-mode branch of `full_restart_ipv6()`. That branch now uses the same first-status/errno recorder as the rest of the restart path.
- Updated the XY-C1 assertion to require the recorded `reset_wan6_vars()` result and its immediately captured errno, without weakening the existing wrapper/header and metadata-clear regression checks. No firmware production source changed.
- The corrected XY-C1 workflow must be checked on its exact successor SHA for source-contract, cross-build, TRX verification, and artifact results. No physical router L4 validation is implied.
## 2026-12-30 — Align remaining IPv6 restart callers with errno recorder

- On parent `4877df0dd023f467cbfb2317208967040855eff8`, exact-SHA push Actions reported 15 PASS, 2 FAIL, and one pending XY-C1 firmware validation. The two failures were stale source contracts, not failed product-code regressions: WAN route run #52736950492 still expected the previous `rc_first_service_start_status` aggregation; Process lifecycle run #52736950767 still counted the old aggregation in `scripts/check_dev_init_boot.py`.
- Both failing steps reached their final source assertions after the preceding C policy/regression steps passed. Updated the inline WAN-route contract and all four repeated PID 1 boot-checker assertions to require `rc_service_start_record_first_failure()`, retained errno restoration, and absence of the obsolete aggregation.
- No firmware product source changed in this correction. The production `full_restart_ipv6()` implementation was checked against the revised assertions: 33 first-failure recorder call sites, saved-errno restoration, status return, and no old first-status fold.
- The corrected WAN-route and Process workflows will be triggered again on the new exact commit. No local firmware build or physical-router L4 validation was performed; XY-C1 on parent `4877df0dd023f467cbfb2317208967040855eff8` was still pending at this checkpoint.

## 2026-12-30 — Preserve first errno across IPv6 restart diagnostics

- Fixed an error-provenance gap in `full_restart_ipv6()`: later stop, cleanup, restart, or lock failures were folded into `restart_status`, but their first errno side channel was not retained beyond the early DHCPv6-stop branch. Logging and subsequent operations could therefore overwrite the caller-visible cause.
- Each operation now starts with a clean errno channel and captures errno immediately after returning. The first nonzero status and normalized errno are retained through `rc_service_start_record_first_failure()`, then restored before return. Early service-type, LLTD preflight, and DNSMasq lock-acquisition errors are also restored after diagnostics; lock-release/acquisition status conventions are normalized.
- Added GNU89-compatible regression coverage for a first `-1/ENOSPC` failure surviving a later `EIO` result and errno clobber, and extended the IPv6 source-contract checker to require immediate captures and first-failure recording across the full restart path. A follow-up review also removed an unnecessary errno reset between the LLTD checked read and its pure policy mapping, preserving any read-side errno through the final preflight decision.
- The first exact-SHA push run compiled and passed the new IPv6 restart errno regression binary, then exposed a checker ordering `NameError` plus pre-existing cross-workflow source assertions that still encoded the old `rc_first_service_start_status` aggregation and declaration. The subsequent contract-only correction updates those consumers to the new first-status/errno recorder; that corrected revision still requires its own Actions result.
- No local firmware build or router hardware run was performed in this connector-only pass. Exact-commit GitHub Actions are the verification gate; physical L4 remains unverified.

## 2026-12-30 — Correct VPN lifecycle checker for wrapped errno capture

- VPN Server Stability run #52733653821 on `ce47d6df7e71e29e3ed973f8ffbd44eaceeedbf0` compiled and ran the expanded `vpn_server_restart_policy.c` regression successfully (step 29), then failed at the final source checker. The implementation deliberately wraps `vpn_server_restart_failure_errno(` across lines, while the new checker searched for an unwrapped one-line expression.
- Corrected the checker to assert the wrapped call prefix and its continuation separately, retaining the full ordering requirement: reset errno → restore attempt → capture failure errno → diagnostic → restore errno → dependency error precedence → return. No production source or regression test changed in this checker-only correction.

## 2026-12-30 — Preserve shared xl2tpd restore errno across diagnostics

- Fixed a caller-backed VPN-server lifecycle defect in `restore_shared_xl2tpd_locked()`: a failed shared-daemon restart was logged before returning, but the logger could overwrite `errno`; `vpn_server_stop_restore_restore()` then copied that clobbered value into `state->restore_errno`. Also prevented a successful dependency read from leaving stale errno to be mistaken for the restore failure.
- The restore result is now normalized by `vpn_server_restart_restore_failure_errno()`, captured before the diagnostic, and restored with `rc_service_lifecycle_restore_errno()` after logging. A dependency-read failure remains higher priority and continues to restore its separately saved errno. Positive process-presence success statuses remain successful.
- Added GNU89-compatible policy regression coverage for saved errno, errno-less failure fallback, and nonnegative success statuses. Extended `scripts/check_vpn_server_lifecycle.py` to assert reset → restore → capture → diagnostic → errno restore → dependency handling → return ordering.
- Local firmware build/hardware tests were not run in this connector-only environment; exact-SHA VPN Server Stability and other triggered Actions are the authoritative verification.

## 2026-12-30 — Repair handoff governance wording against documentation validator

- AI handoff documentation run #52729499938 on `6ce4098b410937977d34be8853f8df4d91a5bf88` failed at the live handoff contract: it requires the literal rule `one atomic main commit`. The handoff described atomic commits but did not include that exact cross-session rule, and used `## Active implementation state` instead of the required `## Active task` heading.
- Restated the existing policy with the explicit atomic-main-commit phrase and normalized the section heading. No repository behavior or production source changed; the AI documentation workflow will revalidate the complete handoff/roadmap/archive contract.

## 2026-12-30 — Align IPv6 checked-read integration with LAN first-errno startup

- Exact-head IPv6 service-type run #52725826445 on `05c75080aeaef076152588b897f3b93432d2e46b` passed the compiled IPv6 service-type and LAN IPv6 snapshot regressions, then failed only in `scripts/check_ipv6_service_type_status.py:737`: it still searched for the removed status-only `rc_first_service_start_status()` aggregation inside `start_lan()`.
- Updated the source contract to verify checked IPv6 type read → first-failure capture on read error → IPv6 reload → first-failure capture before diagnostics → bridge startup capture → final saved-errno restoration, and to reject the old aggregator. No production source changed.
- The exact-head workflow for this checker correction will be the test gate; no hardware validation is inferred.

## 2026-12-30 — Verify LAN first-errno propagation and close the XY-C1 L3 gate

- Latest production-source fix in this sequence is `05c75080aeaef076152588b897f3b93432d2e46b`: `start_lan()` captures the first failure's status/errno before later diagnostics and restores errno on return; `service_start_status.c` adds `test_lan_start_first_errno_survives_later_diagnostics`.
- Checker-only follow-ups on main are `49242f9c2e4cd00c95ea07f00b8d3bfdec763f6f`, `24f994f42d18c22c3ac9a5f6f32de4b07a753027`, and `4ed07d2ec9957490fc0432d53654dc9a7b8cc28a`. The last corrected stale `start_lan()` assertions in the Process workflow; Process run #52728014025 on 4ed is **PASS**.
- All 11 Actions triggered on exact parent SHA `4ed07d2ec9957490fc0432d53654dc9a7b8cc28a` completed **PASS** with no failures or pending runs.
- XY-C1 run #52727338985 on `24f994f42d18c22c3ac9a5f6f32de4b07a753027` completed **PASS**: Build XY-C1 (step 58), TRX verification (step 59), and artifact upload (step 60) all passed. Artifact ID `18231673204` is 13,071,734 bytes and expires 2027-01-06T10:16:30Z. The only delta from 24f to 4ed is the Process regression workflow plus this log, so firmware product inputs are unchanged.
- L3 firmware validation is complete for this production-source tree. Physical-router L4 testing is still outstanding. No local firmware build or hardware validation is claimed.

## 2026-12-30 — Refresh process-lifecycle LAN startup source contracts

- Process inventory and lifecycle run #52727338927 on `24f994f42d18c22c3ac9a5f6f32de4b07a753027` passed its compiled regression cases through the final source-contract step, then failed at the stale `start_lan()` assertions in `.github/workflows/process-lifecycle-regression.yml`: it still counted five status-only aggregators and required the old `config_bridge()` aggregator.
- Updated both assertions to verify the current first-failure recorder count, saved-errno restoration, and `config_bridge()` → recorder → errno restore ordering. The LAN production implementation and C regressions were not changed.
- Re-run Process and XY-C1 on the checker-fix SHA. The checker step had not completed successfully on `24f994f`; this follow-up is a source-contract repair, not a production fix.

## 2026-12-30 — Align modem/WAN checker with LAN first-error recording

- Exact-head XY-C1 run #52726722171 on 49242f9c2e4cd00c95ea07f00b8d3bfdec763f6f stopped before the firmware build at `scripts/check_modem_wan_start_status.py:1586`: its LAN IPv6 reload assertion still required the removed status-only aggregator. The same run's `service_start_status.c` regression had already compiled and executed successfully.
- Updated the checker to require `reload_lan_addr6()` → first-failure errno recording → diagnostic ordering, explicitly reject the old aggregator, and tie the source check to the first-errno regression. The source already follows this order; no production code changed.
- Re-run the exact-head XY-C1 workflow after this checker correction. Until Build XY-C1, TRX verification and artifact upload all pass on one SHA, firmware L3 remains unverified.

## 2026-12-30 — Align LAN first-error checker ordering

- Exact-head WAN DHCP callback run #52726263184 on 95471ffce7b7a1be499db92e86ea9e9bce1153ad failed because the AP protocol selector's errno recorder is intentionally before the fail-closed branch, while the source checker incorrectly required the recorder inside that branch. Updated the contract to verify resolve → record → branch ordering.
- The same production change also invalidated three remaining status-only aggregation expectations in bridge-init, Internet-monitor and WAN-route source checks. Updated them to require the first-failure recorder at each operation and the final saved-errno restoration, preserving the existing wait-before-DHCP and first-error test expectations.
- Checker-only change; no production code changed. Exact-SHA Actions will validate these contracts.

## 2026-12-30 — Match compact LAN startup diagnostic strings

- Exact-head WAN DHCP run #52725826404 on `05c75080aeaef076152588b897f3b93432d2e46b` failed in the new source-order checker because it compared whitespace-compacted source against diagnostic strings that still contained spaces. Independently rechecked the four call/record/log sequences in the current `start_lan()`; all have first-failure capture between the failing operation and its log.
- Updated the checker needles to the whitespace-compacted strings. This is checker-only; no production behavior changed.

## 2026-12-30 — Align LAN DHCP checker with first-errno policy

- The 05c750 source commit replaced `start_lan()`'s status-only aggregation with the shared first-failure recorder, but the older LAN DHCP checker still required the previous `rc_first_service_start_status()` call in the AP protocol-failure branch. Updated that one source-contract expectation to require the errno-aware recorder. Existing assertions already require no legacy aggregation and capture-before-diagnostic ordering for DHCP, monitor, manual and static-route failures.
- This checker-only follow-up is required because `start_lan()` now preserves errno alongside its first status; no production behavior changed in this commit.

## 2026-12-30 — Preserve first errno across LAN startup aggregation

- `start_lan()` accumulated only the first nonzero status with `rc_first_service_start_status()`. The PID1 caller snapshots errno after return, but later startup diagnostics/operations could overwrite the errno belonging to the first LAN failure. A raw `-1` from DHCP launch, monitor notification, manual setup or static-route installation could therefore be reported with the wrong cause.
- Replaced status-only aggregation with `rc_service_start_record_first_failure()` at each required operation boundary, before its diagnostic log. Cleared errno before raw errno-capable operations, retained first status and normalized errno independently, and restore that errno immediately before returning. Existing shared policy handles negative `-errno`, raw `-1`, positive statuses, missing errno and `INT_MIN`.
- Added a GNU89 regression proving a later ETIMEDOUT/EBUSY result and diagnostic errno cannot replace the first raw `-1/ENOSPC` cause. Extended the LAN DHCP source checker to require first-failure capture before logging and final errno restoration.
- No local compiler, full firmware build or physical-router test was available. The WAN DHCP workflow runs the updated source checker; the storage errno workflow runs `service_start_status.c` with GNU89, `-Werror`, ASan and UBSan.

## 2026-12-30 — Guard service-start errno normalization against INT_MIN

- Reviewed the shared RC startup-error contract after DHCP/bridge error propagation. `rc_service_start_status_errno()` decodes negative errno-style statuses with `-status` but did not guard `INT_MIN`; negating it is signed-overflow undefined behavior. The helper is used by first-failure recorders, and the adjacent wireless-module probe helper already guards the same edge.
- Added an `INT_MIN` guard that returns EIO because no positive errno can be represented. Added direct-normalizer and first-failure-recorder regressions while retaining the original status for diagnosis.
- Wired `tests/service_start_status.c` into the storage errno workflow with GNU89, `-Werror`, ASan and UBSan so the INT_MIN case executes under `UBSAN_OPTIONS=halt_on_error=1`.
- No local compiler was available. Exact-head Actions on the resulting commit are the automated gate; no firmware or physical-router result is inferred.

## 2026-12-30 — Match mandatory handoff checkpoint heading exactly

- Exact-head AI handoff run #52723905181 on `9a73be6e304b5c64aa62ead6f4069b10281b21a1` still failed the checkpoint contract. The updated section contained the correct sentence, but its heading said `Mandatory end-of-session handoff checkpoint`; the validator requires the exact contiguous heading text `Mandatory handoff checkpoint`.
- Corrected the heading without changing the accuracy-checkpoint rule or any source code.

## 2026-12-30 — Restore mandatory handoff accuracy checkpoint contract

- Exact-head AI handoff run #52723581245 on `20a214ae0547f00050423a3b6daf4eeba77b7d27` rejected the refreshed handoff because it did not explicitly state the end-of-session accuracy checkpoint and conditional-document-edit rule. The prior handoff validator requires both `Mandatory handoff checkpoint` and the exact sentence `The checkpoint is mandatory; a document edit is conditional.`.
- Restored that checkpoint language in `SESSION_HANDOFF.md`: every session rechecks live refs and exact-SHA Actions, while an unchanged accurate handoff must be left untouched without a no-op commit. No production code changed.

## 2026-12-30 — Refresh cross-session handoff after LAN DHCP and bridge errno fixes

- Replaced the stale BOUND-only handoff with the current exact state: BOUND/deconfig errno fixes and guest-isolation bridge status normalization are implemented; WAN DHCP, LAN bridge, Wireless radio state and Process inventory gates are PASS on their recorded SHAs.
- Recorded the dev-log part-096 rolling rotation and the exact pending follow-ups: AI handoff docs on 7f30, XY-C1 and Wireless DBDC on c5abc. These remain pending at the time of this checkpoint; no firmware L3 or physical-router L4 result is inferred.
- First action for the next GPT is to recheck these exact run IDs, inspect failed job logs, then continue the first still-open source-backed roadmap item.

## 2026-12-30 — Rotate development log after exact-head checker threshold

- The exact-head AI handoff documentation run #52722776291 on `96ea89a8905e9b7005fab92e4232979aba490533` failed only because root `dev_log.md` had grown to 123 dated entries. Applied the repository's rolling-window policy: preserved the oldest 103 complete records verbatim in chronological order in `docs/dev-log/2026/12/part-096.md`, retained the newest 20 complete records at root, and updated the archive index. The pre-rotation source blob was `150fe8b6264ba9f6037e9ef09cefb6bcd9651d68`; archive blob is `3c94b0a07cc5e66f4a3d6ceaec48d49fc2ab3dbd`.
- Exact-head Actions on 96ea: Wireless radio state #52722776219 **PASS**; Process inventory #52722776287 **PASS**; AI handoff docs #52722776291 **FAIL** only at the log threshold. WAN DHCP callback #52722570251 on 82823 **PASS**; LAN bridge/wireless settle #52722419788 on c5abc **PASS**. XY-C1 #52722419763 and Wireless DBDC #52722419949 on c5abc were still in progress at the last check; no final firmware result inferred.
- No production code changed in this rotation. Physical-router L4 remains unverified.

## 2026-12-30 — Align guest-isolation checker with errno normalization

- Exact-head LAN bridge and wireless settle workflow #52722419788 on `c5abc18b3cd73fb931ff46f34a74f36403be4c93`: **PASS**, including GNU89/Werror/ASan/UBSan bridge-init policy regression and its source checker.
- Exact-head Wireless radio state run #52722419770 on c5 **FAIL**ed only in `check_guest_lan_isolation_status.py`: the C guest-isolation policy regression passed, but the checker still asserted that `init_bridge()` recorded raw `guest_isolation_status`. Updated it to require the shared normalizer, positive errno recording and helper regression instead.
- Exact-head WAN DHCP run #52722419772 on c5 separately failed in the whitespace-formatted compact-source checker; commit 828 corrects those expectations. The new exact-head WAN DHCP run for 828 is #52722570251 (queued at last inspection). No C source changes in this checker-only correction.

## 2026-12-30 — Fix whitespace expectations in LAN DHCP BOUND errno checker

- Exact-head WAN DHCP run #52722257217 on parent 0e105 `0e105bcb2af124e00592f4aaa69135dbb555a48e` compiled and ran the three DHCP/NVRAM GNU89 regression binaries successfully, then failed at the callback-reset source assertion.
- Root cause: `compact()` collapses whitespace to a single space, but the checker still expected `status=`, `errno=0;`, and compressed return/assert expressions without spaces. Updated all expectations to the function's actual compact representation and made the immediate errno-reset contract explicit as `errno = 0; status = <callback>`.
- This is checker-only; no C source or test behavior changed. The c5 parent bridge errno change has exact-head LAN bridge run #52722419788 queued and WAN DHCP run #52722419772 queued at last query.

## 2026-12-30 — Preserve guest isolation errno in bridge startup aggregation

- `restart_guest_lan_isolation()` returns aggregate sentinel `-EIO` on failure while preserving the original first errno (for example EACCES or ENODEV) in `errno`. `init_bridge()` previously recorded that raw sentinel directly, so bridge startup exposed generic EIO rather than the actual guest-isolation failure.
- Normalize the aggregate immediately after return, use its errno side channel for `-EIO`, keep positive status authoritative, and record the positive result. Preserve the original nonzero callback result for the existing fail-closed guest AP rollback decision.
- Added GNU89 regression cases for `-EIO/EACCES`, missing-errno fallback, positive status precedence and negative errno status. Extended `check_bridge_init_waits.py` to require normalization before bridge-status recording and rollback.
- Exact-head WAN DHCP callback #52721579827 on a458 `a4581bc037bf5c96293bfa2ca89cd9c28cdd7116`: **PASS**. The fa096 BOUND hardening commit's exact-head WAN DHCP run #52721920957 **FAIL**ed only at a whitespace-compacted checker lookup; its three C regression binaries passed. Checker-only correction 0e105 `0e105bcb2af124e00592f4aaa69135dbb555a48e` has new exact-head WAN DHCP #52722257217 and XY-C1 #52722257194 **IN_PROGRESS** at review. No local compiler/firmware build or physical-router L4 test was performed here.

## 2026-12-30 — Fix compact-source callback names in LAN DHCP checker

- Exact-head WAN DHCP callback #52721920957 on `fa0969db89c51e64f6d3e92345237a9f32ebb36e` compiled and ran the DHCP lease policy, LAN DHCP callback policy and WAN NVRAM status policy binaries successfully under GNU89/Werror/ASan/UBSan.
- The final source checker failed at `bound_apply.index("status=" + callback)` because `bound_apply` is whitespace-compacted while expected callback names still contained spaces after commas. Changed those expected names to the compact form. No C source/test behavior changed in this correction.
- Process inventory #52721921101 completed **PASS**. XY-C1 #52721920981 and Wireless DBDC #52721920986 were still in progress at last check.
- The corrected checker and all regressions must be re-run on this child SHA. No local compile, firmware build or physical-router test was performed.
## 2026-12-30 — Isolate errno for every LAN DHCP BOUND callback

- The first-failure errno handling also needs to distinguish callback errno from stale ambient errno. A raw `-1` callback that leaves errno untouched must fall back to EIO, not inherit the caller's previous errno or a preceding successful callback's side effect.
- Clear errno immediately before each forward callback (old route deletion, address clear/set, new route addition and resolver publication). Preserve the first failure across compensating rollback. Restore the caller's entry errno on overall success so the internal resets do not leak out as a success-side errno mutation.
- Added regressions for clear-address `-1/EHOSTUNREACH` followed by rollback that leaves `EBUSY`, raw set-address `-1` with stale caller `EACCES` but no fresh errno (expect EIO), and a successful transaction that preserves caller `EACCES`. Existing positive `ENOSPC` precedence and original set-address rollback coverage remain.
- Extended `check_lan_dhcp_deconfig.py` to require an immediate errno reset before all five forward callbacks and to pin both failure fallback and success restoration. The existing WAN DHCP callback workflow watches all changed paths and runs GNU89/Werror/ASan/UBSan.
- Parent a458 WAN DHCP callback run #52721579827 was IN_PROGRESS at last query. Parent 69bf #52721312747 failed in its source checker at a stale BOUND caller assertion; a458 corrected it. No local compile, firmware build or physical-router test was performed.
## 2026-12-30 — Align BOUND checker with shared errno normalizer

- Exact-head WAN DHCP workflow #52721312747 on `69bf6ddc43c0d6212fb3d278506c9da6490f92f2` successfully compiled and ran the DHCP lease policy test, LAN callback policy test and NVRAM policy test. The source checker progressed past the earlier comment/function lookup false positive, then failed because its BOUND caller-order assertion still expected the old inline ternary after commit `3c255b37a5c1499842ca78abc3850c18baaa59e3` replaced it with `dhcp_lease_status_errno(status, errno)`.
- Updated the checker to assert the actual shared normalizer call. This is a second checker-only correction; the production regression binaries passed on the preceding Actions runs.
- Next exact-head WAN DHCP run must validate this change together with the deconfig errno assertions.

## 2026-12-30 — Fix the LAN DHCP errno checker function lookup

- Exact-head WAN DHCP callback run #52720857033 on `b13765b3b10f8afd51ec35477771525fe80e64dd` compiled and ran both C regression binaries successfully, then failed in `scripts/check_lan_dhcp_deconfig.py` at the new BOUND policy assertion. The checker helper matched an earlier comment mentioning `dhcp_lease_bound_apply()` and extracted the next unrelated function body.
- Changed that lookup to anchor on the full `static inline int` function signature, so the helper skips the comment and extracts the actual transaction implementation. This is a checker-only correction; no production code change is involved.
- The deconfig/errno source and test slice `3c255b37a5c1499842ca78abc3850c18baaa59e3` still needs exact-head WAN DHCP Actions; its run #52721167234 was queued at last query.

## 2026-12-30 — Preserve LAN DHCP deconfig errno through diagnostics

- Continued the same API-backed review into `lan_down_auto()`. Its static-address restore can fail through `ifconfig()` with raw `-1` plus errno, then log and return that negative status; `udhcpc_lan_deconfig()` adds a second diagnostic before returning. Without snapshots/restores, both layers can discard the original cause.
- Added `dhcp_lease_status_errno()`: positive status codes outrank stale errno, raw negative failures use the captured errno, and missing errno falls back to EIO. Applied it to the BOUND callback return boundary as well, so early positive validation results cannot inherit unrelated errno.
- Captured/restored the ifconfig failure errno in `lan_down_auto()` and preserved the resulting side channel across the outer deconfig log. Added direct precedence/fallback regression cases and extended the existing LAN deconfig source-contract checker. The WAN DHCP workflow already compiles the policy test and runs that checker.
- Parent commit `b13765b3b10f8afd51ec35477771525fe80e64dd`: WAN DHCP callback workflow #52720857033 was queued at last inspection; exact-head Process inventory #52720856906 was in progress; XY-C1 #52720856953 was in progress. No results for this child SHA exist yet. No local compile/firmware build or physical-router test was performed.

## 2026-12-30 — Preserve the primary LAN DHCP BOUND failure errno

- Traced the LAN callback path through the actual APIs. `ifconfig()` can return raw `-1` with errno when socket creation or interface-name copying fails, while ioctl failures are normalized to positive errno; route helpers also return positive errno values. `dhcp_lease_bound_apply()` returned its first failure status but then ran compensating callbacks without preserving that first errno, and `udhcpc_lan_bound()` logged before returning without restoring it.
- Capture the first failed operation's errno before rollback, treat a positive status as the authoritative errno, restore the first cause after all compensating actions, and preserve it again across callback diagnostics.
- Added GNU89 regression cases for raw `-1/EHOSTUNREACH` and a conflicting positive `ENOSPC`/errno pair, both followed by successful rollback that changes errno. Extended the LAN DHCP source-contract checker to pin the policy and caller ordering. The existing WAN DHCP workflow already compiles/runs this test with GNU89, `-Werror`, ASan/UBSan and executes the deconfig checker; no workflow trigger expansion was needed.
- No local compiler or firmware build was available in this environment. Exact-head Actions on the source/test SHA are the required automated gate; no physical-router L4 test was performed.

## 2026-12-30 — Correct the loopback route errno review; revert unsupported change

- Rechecked the actual route API implementation after the previous commit. `route_add()` delegates to `route_manip()`, which returns `errno` directly when socket creation fails, returns a saved positive errno for validation/ioctl failures, and returns zero on success. It does not return raw `-1` on those paths.
- Therefore the original `init_loopback()` handling (`errno = status` after a nonzero route status) was already correct. The immediately preceding commit's extra normalizer call, duplicate helper regression, and second CI compile/structural step were unsupported and are removed. No production bug fix is claimed for that hypothesis.
- The existing Manual LAN resolver route policy test/workflow remains unchanged; it covers a more general helper contract but does not establish that `route_add()` itself returns `-1`.
- Next review continues caller-backed through LAN DHCP bound/deconfig status and errno aggregation. Do not normalize a status until the exact producing API's return convention is established.
- No local compile, firmware build or physical-router test was performed for the reverted speculative slice.

## 2026-12-30 — Preserve loopback route errno through PID 1 startup status

- Review found that `init_loopback()` captured and normalized errno from `ifconfig()`, but its subsequent `route_add("lo", ...)` branch assigned raw `status` to errno. For route APIs returning `-1` with `errno=EHOSTUNREACH`, this replaced the real cause with invalid errno `-1` before PID 1's boot-status aggregation.
- Capture errno immediately after `route_add()`, normalize the operation result with the existing `manual_lan_resolver_route_failure_errno()` helper, and restore the normalized errno across logging. Positive route status remains authoritative; a missing errno on a negative result fails closed as EIO.
- Added a named regression for the loopback route's `-1/EHOSTUNREACH` call pattern and retained positive-status and missing-errno assertions. Added a GNU89/Werror/ASan/UBSan workflow step plus a structural assertion that the production callsite captures errno before normalization.
- Parent FB89 exact-head Actions all completed: Network daemon wait #52717387921, Process lifecycle #52717387612 (157-step job), Process inventory #52717387632 and AI handoff #52717387642 **PASS**. XY-C1 #52717387718 was workflow-success but skipped product Build/TRX/artifact because FB89 was tests/docs only. This source change requires new exact-head Process and XY-C1 validation.
- No local compilation, firmware build or physical-router test was performed.

## 2026-12-30 — Cover zero-remainder and zero-duration nanosleep success paths

- The nanosleep errno preservation fix is on parent 8212; source inspection confirms its common success tail restores the saved errno when an EINTR callback reports no remaining time, and also for a zero-duration request.
- Added deterministic GNU89 regressions for both distinct paths. The interrupted callback returns -1/EINTR with a zero remainder, which must complete the requested wait and restore entry EACCES; the zero-duration call must preserve EACCES without invoking the callback.
- Parent 8212 Network daemon startup wait #52716915408 **PASS** under GNU89/Werror/ASan/UBSan. Process lifecycle #52716915646 was in progress, Process inventory #52716915550 and AI handoff #52716915503 **PASS**, and XY-C1 #52716915473 remained in progress. The new test-only child requires fresh exact-head Actions.
- No local compile, firmware build or physical-router validation was performed.

## 2026-12-30 — Preserve errno across successful nanosleep retries

- Follow-up review found the same errno preservation contract was incomplete in `service_wait_timespec_with()`. It intentionally sets errno to zero before each nanosleep callback so a callback that fails without setting errno maps to EIO, but it returned success without restoring the caller's pre-wait errno. Consequently successful timespec waits, including the `service_wait_microseconds_with()` wrapper, overwrote the caller's errno with zero.
- Added an entry-errno snapshot after input validation and restore it on successful callback completion and on the zero-duration success path. Error paths retain their existing EINVAL/EIO/EINTR errno behavior.
- Added direct GNU89 regression coverage for an EINTR partial timespec wait followed by successful completion, including the delegated microseconds API. Both paths must preserve a preexisting EACCES.
- Exact a621 Actions at the last query: Network wait #52716422117, AI handoff #52716422121, PID1 grace wait #52716422124, WAN route #52716422062, process inventory #52716422089, NVRAM audit #52716422186, detect_internet #52716422181, wireless radio #52716422102 and Crond #52716422133 **PASS**. Process #52716422110, XY-C1 #52716422126, Wireless DBDC #52716422211 and USB storage #52716422294 remained in progress without failures.
- No local compiler or physical-router test was run. The existing exact-head Actions are required for this child commit.

## 2026-12-30 — Preserve errno across successful interrupted service waits

- Audited `service_wait_seconds_with()`: when `sleep()` returns a nonzero unslept remainder, the helper retries correctly, but a sleep implementation built on `nanosleep()` may leave `errno=EINTR` set. If a later retry completes, the helper returned success while leaking that internal interruption into the caller's errno side channel.
- Changed successful completion to restore the errno value present on entry. Failure behavior is unchanged: invalid callbacks return EINVAL, impossible remainders return EIO, and repeated interruptions remain bounded and return EINTR.
- Added a deterministic fixture regression: the first partial sleep sets EINTR, the next completes without clearing it, and successful completion must restore the caller's original EACCES. The existing Process workflow compiles/runs this test under GNU89, -Wall/-Wextra/-Werror and ASan/UBSan.
- Parent 3962 exact-head Process #52715342109, AI docs #52715342286, workflow-size guard #52715342207, HTTPD #52715342152, 802.1x #52715342153 and all listed MiniUPnP jobs completed **PASS**.
- Firmware verification also closed on source SHA ca447: XY-C1 #52711521771 **PASS** with artifact #18225495500 (13,071,606 bytes, SHA-256 `4e56f0736e1886cbcc70bbf97a461788a19323d9bc3cd7ff69ab2e0eb65c51ae`); Wireless DBDC #52711521851 **PASS** for both Q10Pro/MT7915 and 836PRO/MT7615.
- No local compiler/test or physical-router validation was performed; the exact-head Process workflow is the required regression gate for this change.

## 2026-12-30 — Bound USB printer source assertions to actual test functions

- Exact Process lifecycle run #52714645076 on parent `4cb179698eaf450a41a0f103027545e135f3f315` completed **PASS** across all 157 steps, validating the p910nd optional-hook source contract and existing USB printer lifecycle regressions.
- While reviewing the child test-strengthening commit `a130f0b36517540c263a637c2c6b7c92c697407c`, found its Python test-body matcher used `split("\\n}", 1)`, which searches for a literal backslash followed by n rather than the function's newline/closing brace. It therefore failed to constrain the helper-call assertions to the named test bodies.
- Corrected both delimiters to Python's newline string `"\n}"`. This is a checker-only correction; the direct first-status/errno C tests remain unchanged.
- All exact-head a130 Actions had been queued at the time of this review; the new commit requires its own Process run. ca447 XY-C1 L3 remains PASS; Wireless DBDC's 836PRO board build was pending.
- No product C changed; no physical-router validation.

## 2026-12-30 — Exercise USB printer first-status and errno aggregation

- Review of the USB printer status tests found a coverage gap: the two tests named for printer first-failure/optional-hook behavior only called `rc_first_service_start_status()`; they did not exercise the production `rc_service_start_record_first_failure()` helper or verify the saved errno side channel.
- Reworked both tests to call the actual helper. Coverage now proves first positive per-device status wins over later errors, positive status remains authoritative over a stale errno, a shared-spooler-only error is returned with its errno, and a failing `system()` child wait status is normalized to EIO before later core daemon starts are allowed to continue.
- Strengthened the USB printer source-contract step to inspect these test bodies and require real helper calls plus shell-status normalization. The existing workflow compiles/runs `service_start_status.c` under the configured GNU89/ASan/UBSan gate.
- Parent 4cb Process run #52714645076 had completed 94/157 steps with no failures at the last query; its p910nd source-contract failure was resolved. This new test commit requires a fresh exact-head run.
- Exact 4cb AI handoff, HTTPD, MiniUPnP and 802.1x workflows had passed. ca447 exact XY-C1 firmware L3 remains PASS; DBDC's 836PRO board build remained in progress.
- No product C changed. No local MIPS build or physical-router validation was performed.

## 2026-12-30 — Align USB printer optional-hook first-error checker

- Process lifecycle #52713562338 on exact parent `a92019005a5900775e0525497ad0a758fbca8ff0` failed at `Verify USB printer daemons require confirmed post-exec readiness`, after the Aliddns and PPPoE-MWAN source assertions passed.
- The workflow compacted `exec_printer_daemons()` but expected `rc_first_service_start_status()`. The actual implementation uses `rc_service_start_record_first_failure(&first_status, &first_errno, start_status, errno)`, preserving both the first nonzero result and its errno across subsequent daemon launches.
- Updated the source contract to match the production helper and explicitly pin the existing service-status regressions for per-device failure continuation and optional-hook error propagation. The same helper definition and test markers were verified against the fetched parent tree before commit. Production C is unchanged.
- Exact current parent 9025 USB storage #52713725897 and AI handoff #52713725823 **PASS**. XY-C1 #52713725876 completed host-only with Build/TRX/artifact steps skipped.
- Production-source L3 advanced: ca447 XY-C1 #52711521771 **PASS** through Build/TRX/artifact upload; artifact #18225495500 is 13,071,606 bytes, SHA-256 `4e56f0736e1886cbcc70bbf97a461788a19323d9bc3cd7ff69ab2e0eb65c51ae`. Wireless DBDC #52711521851 on the same exact SHA remained in progress for both board targets.
- No local full test suite, standalone MIPS/uClibc build or physical-router L4 validation was performed.

## 2026-12-30 — Correct WireGuard and SmartDNS storage-checker restart contracts

- USB storage hotplug #52713068403 on exact SHA `e470a33e909cf371313397b5acb8196ff6ee7448` failed at step 67 after 66 earlier checks passed. The first failure expected `restart_wireguard()` to call `eval("/usr/bin/wireguard.sh", "restart")` directly.
- Production validates the WireGuard enable selector, performs remote-listener authorization/rollback, and delegates to `wireguard_run_action("restart")`. That helper clears/captures errno, normalizes child wait status via `rc_service_eval_failure_errno()`, restores errno and returns the normalized error. The WireGuard checker now asserts this path and helper order.
- The final SmartDNS checker also expected direct `eval()`; production checks the `sdns_enable` selector and protected-listener permission, then calls `services_eval_script_action_status()`. Updated it to assert this actual helper-owned transaction.
- Both are checker-only changes. Pre-write compact-source assertions against live `services.c` verified selector, listener and normalized dispatch paths. No production C change was necessary.
- On parent a920, exact Process run #52713562338 was in progress; the next commit will trigger an exact-head USB storage run. On parent e470, AI docs #52713068438 passed; XY-C1 #52713068340 was host-only with Build/TRX/artifact skipped.
- No local full tests, MIPS/uClibc firmware build or router hardware test were performed.

## 2026-12-30 — Fix compact-source assertion for PPPoE-MWAN errno propagation

- Process lifecycle #52712821582 on exact SHA `a5f1490e90436e0907d2e77a843b165ab2526c7b` now passes the previously failing Aliddns multiline helper assertion, then fails at the PPPoE-MWAN checker assertion.
- `mwan_cleanup_compact` is produced by removing all whitespace, but the next assertion still searched for the spaced token `return saved_errno;`. The production `stop_pppoe_mwan_interfaces()` body correctly does `saved_errno = rc_service_eval_failure_errno(cleanup_status, errno)`, restores `errno = saved_errno`, and returns `saved_errno`.
- Changed only the checker token to its compact form `returnsaved_errno;`. A fetched-source pre-write regression confirmed the normalized wait-status/error path and absence of the obsolete raw-status return. No product C changed.
- On parent e470, USB storage #52713068403 was in progress and AI handoff #52713068438 passed; XY-C1 #52713068340 completed successfully. Exact e470 firmware relevance is not inferred from the workflow's overall conclusion.
- No local full test suite, MIPS/uClibc firmware build or router hardware test was performed.

## 2026-12-30 — Correct AliyunDrive storage checker dispatch assertion

- USB storage hotplug #52712178119 on exact parent `a1e8be20d977735945eea6b3dc4b6c4c03bbfe00` failed at step 67, `Verify checked storage eject and firmware persistence gates`, after the first 66 steps passed.
- The final assertion expected `restart_aldriver()` to call `eval("/usr/bin/aliyundrive-webdav.sh", "restart")` directly. Production first checks the NVRAM enable selector, authorizes the protected listener when enabled, then delegates through `services_eval_script_action_status()`, which clears/captures errno and maps child wait status via `rc_service_eval_failure_errno()`.
- Updated the storage checker to pin the actual whitespace-normalized selector, protected-listener and shared-normalizer helper path, rather than the obsolete direct-`eval()` implementation. Production C remains unchanged.
- Process checker correction #a5f1490 exact Process run #52712821582 was still in progress; the storage assertion correction is committed separately and will be checked on its own exact SHA.
- No local full test suite, MIPS/uClibc firmware build or router hardware test was performed.

