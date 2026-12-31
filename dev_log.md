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

## 2026-12-31 — remove stale literal WINS default assertion from Samba CI

- Parent main SHA: `97672ebe22a5adbe7ba84eeea10793e353a02edd`. Exact-head Samba share stability run #52974061717 compiled and passed both C regression binaries, then failed in the Python source contract: a second, older assertion at workflow line 368 still required literal `wins_enable=1` in `start_wins()`. The earlier source-contract update had changed the smb.conf assertion and added a named-constant check, but had missed this duplicate literal assertion.
- Updated the remaining start gate assertion to require `SAMBA_WINS_ENABLE_DEFAULT`, matching the production call and the shared policy test. No production source change was needed for this follow-up.
- Process lifecycle checker correction `97672ebe22a5adbe7ba84eeea10793e353a02edd` is awaiting its exact-SHA rerun; its parent failure was a mixed-offset assertion (raw versus whitespace-compacted indices), now corrected to use one coordinate system.
- No local compile is claimed. Re-run Samba share stability and Process lifecycle at their exact SHAs; firmware/TRX and physical-router L4 are not claimed.

## 2026-12-31 — fix mixed-offset false failure in Process lifecycle checker

- Parent main SHA: `f50abb694f5307e4861b8f36dc015d44ef9355d4`. Process inventory/lifecycle run #52974061192 failed only at the XUPnPD order assertion in `scripts/check_process_lifecycle_integration.py`; all preceding process inventory, scanner, wait-policy, PID-file, PPPoE, firewall, firmware-update snapshot and detached-exec regression steps passed. The failing assertion compared compacted-source offsets for the two NVRAM snapshot calls against raw-source offsets for the intermediate preflight gates.
- Corrected the checker to calculate every XUPnPD ordering index from the same whitespace-normalized function body. The production order was already correct: port-only snapshot → listener/interface/process/binary preflights → full config snapshot.
- The WINS missing-key default fix is also on parent SHA `f50abb694f5307e4861b8f36dc015d44ef9355d4`; its Samba share regression #52974061717 was queued at last observation. This checker-only commit does not claim that queued run as PASS.
- No local checkout/compiler was available. Exact-SHA Process lifecycle and Samba Actions remain the verification path; firmware/TRX and physical-router L4 are not claimed.

## 2026-12-31 — unify WINS missing-key default across daemon and smb.conf

- Parent main SHA: `55e3178a5c66f3e865e3d43fa27404c6ff4dacbd`. Exact-head Actions for the parent: DNSMasq lifecycle #52973391612, AI handoff #52973391717, NVRAM transaction boundary audit #52973391524 and the other completed checks were PASS; Process inventory/lifecycle #52973391549 was still in progress at the last poll.
- Fixed a real configuration split: `start_wins()` treated a missing `wins_enable` key as enabled (default 1), while `write_smb_conf_header()` treated the same missing key as disabled (default 0). The daemon could therefore start/reload while the published `smb.conf` omitted `wins support = yes`. Both consumers now use `SAMBA_WINS_ENABLE_DEFAULT` (1), preserving the established startup default.
- Added a policy regression assertion and strengthened the Samba CI source contract to require that both the startup gate and smb.conf writer use the same constant. The existing Samba workflow compiles the policy test and checks the production call sites.
- No local checkout/compiler was available for this pass; no local compile is claimed. Validate this commit on its exact Actions SHA. Firmware/TRX and physical-router L4 are not claimed.

## 2026-12-31 — correct cleanup regression publisher call signature

- DNSMasq lifecycle on the cleanup implementation first failed under `-Werror` because the test call to `dnsmasq_file_publish_pair_with_cleanup_status()` omitted the second destination argument. Added the missing second destination path. The previous fixture-path correction is retained; next commit must be verified by the DNSMasq lifecycle job.

## 2026-12-31 — correct rollback cleanup regression fixture paths

- Corrected the new pair-publication cleanup test to place backup templates and the mock failure-prefix under the actual temporary directory (not under the common.lua / xupnpd.lua files). This was caught by direct test-source review before treating the prior commit's queued CI as a pass.

## 2026-12-31 — expose committed XUPnPD backup-cleanup failures

- `dnsmasq_file_publish_set_with_cleanup_status_ops()` previously ignored the result of every `dnsmasq_file_backup_discard()` after all members had committed. A persistent unlink failure left an old-config hard-link on disk while returning success and leaving `cleanup_status=0`; the XUPnD caller consequently had nothing to log.
- Replaced the blind discard loop with the existing two-pass snapshot-set discard retry. A failed cleanup keeps the backup pathname intact, returns successful publication status, and sets the cleanup errno independently of the committed result. XUPnD now logs each retained rollback-link path after commit.
- Added an injectable publisher cleanup seam and a regression for persistent EACCES: return remains successful, newly published files remain committed, old config backup stays readable at its preserved path, cleanup_status reports EACCES, and all other backup members are discarded. Extended the paired-config source contract.

## 2026-12-31 — align Process lifecycle contract with two-phase XUPnPD snapshot

- Parent main SHA: `3081e72d5ac34f51fa1a1132e5cfadec6c882657`. For that exact commit, DNSMasq lifecycle #52972590546, WAN teardown #52972590491, UDP datagram #52972590874, select bounds #52972590556, daemon EINTR #52972590603, SSDP bounds #52972590616, AP/router mode #52972590576, MiniUPnP text safety #52972590755, Firewall startup #52972590955, AI handoff #52972590661 and MiniUPnP parser #52972590621 were PASS. Process lifecycle #52972590916 and Process inventory #52972590852 were still running at last check; several unrelated validation jobs also remained pending.
- Process lifecycle integration checker still expected the former one-call XUPnPD reader and raw NVRAM key strings inside `start_xupnpd_locked()`. Updated it to require the two-phase port-only then full snapshot after listener/interface/process/binary preflights, verify the fields are consumed only after the full capture, and recognize the new generation-rollover/port-only regressions. Removed obsolete assumptions that raw keys and validation helpers remain inside the service function.
- Local shallow clone was attempted for GNU89 sanitizer validation but this environment cannot resolve `github.com`; no local compile or test result is claimed. Exact-head Actions are the available verification path.
- Next: inspect Process lifecycle runs for THIS checker commit and confirm DNSMasq/XUPnPD source contracts remain PASS; then continue with the next independent concrete lifecycle defect. Firmware/TRX, XY-C1 L3 and physical-router L4 remain NOT VERIFIED.

## 2026-12-31 — defer XUPnPD option snapshot until all service preflights pass

- Parent main SHA: `6210a96ea1d78ac53af12594f174952c5613abeb`. On preceding source SHA `552c7f9c33c8342505fc1ee495a148b88116aa8c`, focused XUPnPD storage/security #52971788672 and WAN teardown #52971788604 passed; WAN-route #52971788572 later passed. DNSMasq lifecycle #52971788575 failed only because `scripts/check_xupnpd_config_pair.py` retained pre-snapshot key-location assertions. A following Process-checker-only commit aligned stale UDPXY/XUPnPD integration assertions; its exact-head Actions were in progress at this checkpoint.
- Review found the one-transaction XUPnPD implementation parsed LAN/UDPXY options before firewall authorization, interface validation, process inventory and binary availability. Converted the helper to a two-pass interface: the early transaction captures only the enable port (disabled services still return immediately); after all listener/interface/process/binary preflights a second transaction revalidates the port and atomically snapshots LAN address, UDPXY listener port and integration switch. The complete snapshot remains before any directory/config staging.
- Added tests for port-only key skipping and a concurrent settings-generation change between the preflight and full capture. Corrected startup and pair-publication source contracts to assert the two-stage ordering and policy ownership rather than expecting raw NVRAM keys in the service function. Added the policy/test files to DNSMasq and XUPnPD CI triggers; added a dedicated ASan/UBSan GNU89 test step.
- No local compiler/build is claimed. Exact-head Actions for THIS COMMIT must run the focused snapshot regression, source contracts and DNSMasq pair checks. No firmware/TRX, XY-C1 L3 or physical-router L4 claim.

## 2026-12-31 — update Process lifecycle contracts for transactional proxy settings

- The Process lifecycle job on `4db222d33aa34aeb0a6a1e72a1374a237968886a` failed in `scripts/check_process_lifecycle_integration.py` because its UDPXY assertions still required direct `udpxy_enable_x` reads in `start_udpxy_locked()`. The XUPnPD block likewise expected direct `xupnpd_enable_x`, `lan_ipaddr_t`, `udpxy_enable_x`, and `xupnpd_udpxy` reads in `start_xupnpd_locked()` and the Lua writer.
- Updated those contracts to verify the new transaction wrappers and policy helper ownership, key sets, preflight/launch ordering, legacy disabled behavior, and absence of NVRAM calls during Lua rendering. Added `xupnpd_nvram_settings_policy.h` and its test to Process lifecycle workflow push/PR filters.
- On `552c7f9c33c8342505fc1ee495a148b88116aa8c`: WAN route #52971788572 PASS, XUPnPD trusted storage #52971788672 PASS, WAN teardown #52971788604 PASS; Process #52971788588 was still running at last observation. Exact-head Actions for the checker change are required; do not infer PASS.

## 2026-12-31 — capture XUPnPD's generated Lua inputs in one NVRAM transaction

- Parent main SHA: `4db222d33aa34aeb0a6a1e72a1374a237968886a`. `start_xupnpd_locked()` read `xupnpd_enable_x`, `lan_ipaddr_t`, `udpxy_enable_x`, and `xupnpd_udpxy` through separate NVRAM transactions, with the latter two read while generating `cfg.udpxy_url`. A concurrent UI save could mix generations inside a pair of generated configuration files.
- Added `xupnpd_nvram_settings_policy.h` to read the enabled HTTP port, LAN IPv4 address, UDPXY port and integration boolean under one transaction. Disabled XUPnPD still exits after reading only its own port. Validated values are stored before config staging and reused by the whole writer. Added fake NVRAM transaction tests for generation pinning, disabled-key skipping, missing legacy defaults, backend failures, invalid IP/ports/boolean, duplicate listeners and transaction errors.
- Updated `scripts/check_xupnpd_startup.py` and WAN-route workflow source filters/compiler steps. Hardware build/router test is not yet verified; exact-head Actions must report the host tests.

## 2026-12-31 — correct snapshot-aware CI source contracts

- UDPXY snapshot production code and its new ASan/UBSan unit test were added in `e82ef8b6e635d21996de0fda9754a78cb0b25094`. Exact-head WAN-route #52971006976 failed at `scripts/check_udpxy_startup.py` because its compact-source assertion omitted the space after the snapshot call's opening parenthesis. WAN teardown #52971006455 then failed because `check_iptv_proxy_lifecycle_lock.py` still searched for `udpxy_clients` and `udpxy_renew_period` in the daemon function after those keys moved into the policy helper. The Process lifecycle workflow was still in progress at last check.
- Updated both checkers to assert initial and full snapshot ordering, source key ownership in the helper, and the final pre-launch gate. Added the new policy and regression test to Process lifecycle push/PR filters.
- Exact-head Actions to inspect for this correction: WAN-route, WAN teardown, Process lifecycle, and Workflow File Size Guard. No test or CI pass is inferred from static editing alone.

## 2026-12-31 — snapshot UDPXY enable/launch NVRAM values atomically

- Parent main SHA: `c7cf5e649defc1d6442b08697167e55147cb619e`; the DNSMasq combined-startup-snapshot checker fix passed all 11 exact-head push workflows (#52968706969 DNSMasq lifecycle, #52968706824 AI handoff among them). Parent XY-C1 #52968418013 and Wireless DBDC #52968417990 were still running when last checked; they are unrelated to this slice.
- Review found `start_udpxy_locked()` read `udpxy_enable_x`, `udpxy_clients`, and `udpxy_renew_period` separately, allowing a concurrent UI save to produce a mixed-generation launch configuration. Added a transaction-backed snapshot: first read the enable port only so disabled services retain their no-op path and process/interface checks remain before optional option parsing; once the daemon is confirmed absent, enabled UDPXY captures the port, client limit, and refresh interval together. MSD Lite continues to skip UDPXY-only options.
- Added injected GNU89 snapshot tests for generation pinning, disabled and MSD Lite key skipping, legacy missing defaults, per-field read/parse errors, and begin/end failures. Updated the startup source checker and WAN-route workflow to compile/run the regression with ASan/UBSan.
- Local clone/compiler unavailable; no local compile claim. Exact-head Actions for the new commit are required, especially WAN route and XY-C1. Physical-router L4 NOT VERIFIED.

## 2026-12-31 21:31 UTC+8 — align DNSMasq rollback checks with combined startup snapshot

- Parent main SHA: `5c4541bcfebf048ab43c69be80ce60cc911dbf4d`. The combined IPv4/IPv6 snapshot C regression compiled and ran successfully in DNSMasq lifecycle run `52968418005` through step 10; exact failure was only stale checker step 11 in `scripts/check_dnsmasq_start_rollback.py` (line 463 looked for removed `dnsmasq_dhcp6_startup_nvram_snapshot_read()`, producing `ValueError: substring not found`). This is a checker contract mismatch, not a C regression.
- Updated rollback and workflow source contracts to require `dnsmasq_startup_nvram_snapshot_read()`, its error gate before config staging, DHCPv6 snapshot field consumption, and absence of the old separate IPv6 transaction. Preserved the IPv4-only fallback check.
- This checker-only repair is `THIS COMMIT`; verify exact-head DNSMasq lifecycle, WAN-route, NVRAM boundary, AI handoff and XY-C1 runs. At the last poll, WAN-route and NVRAM boundary were still in progress. Physical router L4 NOT VERIFIED.

## 2026-12-31 21:20 UTC+8 — unify IPv4/IPv6 DNSMasq startup NVRAM snapshot

- Parent main SHA: `7fe9b424460ff6ea68775e608d10b6b26cf68cb6`. WINS/VLMCSD selector capture commit `91684d85af6b1f8541ae35c7d315d03b73d7dc3c` passed DNSMasq lifecycle and AI-handoff checks; WAN-route and its route checker passed on `7fe9b424460ff6ea68775e608d10b6b26cf68cb6`. XY-C1 and NVRAM transaction boundary results were still pending at last poll.
- Review confirmed IPv4 DHCP/LAN selectors and IPv6 RA/DHCPv6 selectors were each internally coherent but read in two separate NVRAM transactions. A concurrent settings write between them could mix config generations.
- Added an outer DNSMasq startup snapshot transaction. The existing IPv4 and IPv6 readers support a caller-owned transaction and skip nested begin/end operations; both outputs are cleared together if either read or the final close fails. IPv4-only builds retain the standalone IPv4 path; AP mode retains the previous no-IPv6 behavior.
- Added combined-snapshot host regressions for exactly one begin/end, cross-family field capture, and fail-closed cleanup if the IPv6 half is invalid. Updated the WAN-route source contract. Local compiler/tests unavailable; exact-head GitHub Actions will provide verification. Router hardware L4 NOT VERIFIED.

## 2026-12-31 20:55 UTC+8 — remove obsolete DNSMasq per-key integer readers

- Parent main SHA: `91684d85af6b1f8541ae35c7d315d03b73d7dc3c`. The WINS/VLMCSD transactional selector snapshot is committed as `91684d85af6b1f8541ae35c7d315d03b73d7dc3c`; its exact-head DNSMasq lifecycle, NVRAM boundary, XY-C1 and AI handoff runs were still pending/in progress at last check. WAN-route run `52967198977` passed.
- Source review found the old static `dnsmasq_read_integer_range_option()` and feature-guarded `dnsmasq_read_integer_boolean_option()` now had definition-only references after the DHCP lease, VLMCSD and WINS values moved into the snapshot. Removed those unused wrappers to avoid stale code and unused-static-function warnings; the checked integer policies remain used inside the snapshot helper.
- Updated `check_dnsmasq_integer_options.py` to require the obsolete wrappers to remain absent. This is a small cleanup follow-up; it does not alter snapshot parsing or defaults. Exact-head Actions for this cleanup SHA must be checked. Local compiler unavailable; no local test result. Router hardware L4 NOT VERIFIED.

## 2026-12-31 20:48 UTC+8 — snapshot feature-gated DNSMasq DHCP selectors

- Parent main SHA: `6777b9c5e39d5a201b172474b2e1738ddce77b7d`. The preceding WAN-route checker repair (`6777b9c5e39d5a201b172474b2e1738ddce77b7d`) passed exact-head WAN-route run `52965848652` and AI handoff run `52965848691`. XY-C1 run `52965848757` remained in progress at the last observed status; no final result is claimed.
- Review found `wins_enable` and `vlmcsd_enable` were read separately after the unified LAN/DHCP snapshot transaction closed. A concurrent config update could therefore mix the DHCP/LAN generation with the WINS/VLMCSD directives emitted by DNSMasq.
- Moved both selectors into the existing snapshot transaction. WINS remains lazy when a valid snapshotted IPv4 WINS address makes the flag unused; VLMCSD remains DHCP-gated and keeps the previous default/range. Feature presence is controlled by compile-time macros at the call site.
- Added host regression coverage for same-transaction reads, valid-WINS skip, disabled DHCP, malformed selectors, snapshot clearing and transaction closure. Updated the integer option checker, rollback contract and lifecycle workflow's inline source assertions. This complete slice is `THIS COMMIT`.
- The exact-head Actions results for the new commit must be checked. Local checkout/compiler unavailable; local tests NOT RUN. Physical-router L4 NOT VERIFIED.

## 2026-12-31 20:35 UTC+8 — align WAN-route checker with unified DNSMasq DHCPv6 snapshot

- Parent main SHA: `5a61738887c19db787832c421104ce2533f531f5`. Its production change added a single checked DNSMasq IPv6 startup snapshot covering `ip6_service`, RA enablement, DHCPv6 mode, the LAN auto/address/prefix inputs used to derive IRT, DNS server and stateful range options.
- Exact-head push Actions for `5a61738887c19db787832c421104ce2533f531f5`: 23/24 completed workflows PASS. WAN route run `52963428981` failed only in its final source-contract step (job `163981617501`, step 72); all 71 preceding steps passed. The inline checker still looked for an obsolete comment and the former independent `get_lan_dhcp6s_mode_status()` / `get_lan_dhcp6s_irt_status()` calls, although `prepare_dns_dhcpd()` now consumes `dnsmasq_dhcp6_startup_nvram_snapshot_read()`.
- Updated `.github/workflows/wan-route-status.yml` to verify the actual snapshot call, NVRAM access callbacks/context, ordered snapshot field publication, and absence of the old independent readers. This is a stale-checker repair; no product C code changed. Change is `THIS COMMIT`.
- On the same source SHA, DNSMasq lifecycle run `52963429012` PASS; Process inventory/lifecycle, NVRAM boundary, WAN DHCP callback and other triggered regression runs passed. XY-C1 run `52963429171` PASS including Build XY-C1, TRX verification and artifact upload (L3 evidence for `5a61738887c19db787832c421104ce2533f531f5`). Physical router L4 NOT VERIFIED.
- Local checkout/compiler unavailable; local tests NOT RUN. Verify the corrected WAN-route workflow and AI handoff checks on this commit's exact push SHA. Then continue the DNSMasq review at the feature-gated WINS/VLMCSD selectors; do not repeat the completed IPv6 snapshot work.

## 2026-12-31 — update DNSMasq rollback checker for atomic IPv4 policy snapshot

- Parent main SHA: `609b63709bc48f26fb8e35eea360ce4a35742888`.
- Exact-head DNSMasq run `52962219443` passed the C host regression, integer checker, file/durability and rollback-policy tests, then failed in `check_dnsmasq_start_rollback.py` because it still expected five standalone `dnsmasq_read_boolean_option()` calls that were deliberately moved into `dnsmasq_dhcp_config_nvram_snapshot_read()`.
- Checker now requires each of the five fields to be assigned from `dhcp_nvram_snapshot`, prohibits independent readers for those keys, and asserts the unified snapshot precedes configuration side effects.
- Only the stale source-contract checker failed; C compile/unit checks passed. Exact-head Actions for this update must be verified. Local tests NOT RUN; router L4 NOT VERIFIED.

## 2026-12-31 — repair DNSMasq checker regex compilation failure

- Parent main SHA: `74df8c64b705db6b9882357f2b62efe57368431b`.
- Exact-head DNSMasq run `52961856369` compiled and passed `dnsmasq_nvram_option_policy.c`, then the key-aware checker crashed while compiling its regex: over-escaped grouping/whitespace tokens produced `re.PatternError: missing ), unterminated subpattern`.
- Removed the fragile regex and now compare the whitespace-compacted function against explicit helper/key pairs. The checks still cover all seven snapshot-owned DHCP inputs while excluding WINS/VLMCSD.
- This was solely a Python checker failure; no C regression failed. Exact-head Actions for this repair must be checked. Local execution unavailable; router L4 NOT VERIFIED.

## 2026-12-31 — make DNSMasq snapshot checker key-aware

- Parent main SHA: `c85f6ffcc37adc1e0e03ce622e388bb51459f466`.
- The first checker repair still assumed a single helper spelling for DHCP policy booleans. The actual generated reader names include `dnsmasq_read_integer_boolean_option`; use a key-aware regex over all `dnsmasq_read_*option` helpers instead.
- The contract now prohibits independent reads only for the seven DHCP fields owned by the snapshot and deliberately excludes unrelated WINS/VLMCSD feature-gated settings. No firmware C changed in this checker-only correction.
- Previous exact-head DNSMasq run `52961386440` compiled and passed the updated C test, then failed at the original over-broad assertion. This correction itself has no exact-head Actions yet (script-only commit must be checked). Local tests NOT RUN; hardware L4 NOT VERIFIED.

## 2026-12-31 — narrow DNSMasq snapshot checker to owned DHCP fields

- Parent main SHA: `19d1cd13d5880930da8d650166976a3d1b158c80`.
- Exact-head DNSMasq run `52961386440` compiled and passed the updated `dnsmasq_nvram_option_policy.c` host regression, then failed at `check_dnsmasq_integer_options.py:47`. The new assertion banned every `dnsmasq_read_integer_range_option()` call from `prepare_dns_dhcpd()`, unintentionally including the unrelated feature-gated `vlmcsd_enable` selector.
- Narrowed the source contract to prohibit independent reads only for DHCP lease/verbosity and the five DHCP policy booleans owned by the new unified snapshot. Feature-gated WINS/VLMCSD remain explicitly outside this snapshot slice and are queued for separate review.
- This is a regression-checker false positive; no C failure. The DNSMasq run's preceding host compile/test passed. Exact-head Actions for this fix must be checked. Local tests NOT RUN; router L4 NOT VERIFIED.

## 2026-12-31 — snapshot DNSMasq policy flags and lease timing atomically

- Parent main SHA: `d229a2f3ad5b5b4ead39ccae6b1626e4c0883238`.
- Follow-up review found the LAN/DHCP tuple was coherent, but `prepare_dns_dhcpd()` still fetched router policy flags (`dhcp_filter_aaaa`, `dhcp_all_servers`, `dhcp_strict_order`, `dhcp_stop_dns_rebind`, `dhcp_proxy_dnssec`), `dhcp_lease`, and `dhcp_verbose` in separate NVRAM reads. A concurrent UI commit could therefore combine one generation's selector/range with another generation's security directives or lease/verbosity.
- Moved those seven reads into the existing mode-aware snapshot transaction. AP mode keeps skipping router-only flags; lease remains conditional on DHCP being enabled; missing-key defaults remain zero; present integer values retain strict ranges (lease 120..604800, verbose 0..3).
- Expanded host coverage for coherent router values, AP verbosity/lease, and malformed integer values invalidating/closing the snapshot. Updated source checker to reject independent readers.
- Local checkout/compiler unavailable; local tests NOT RUN. Exact-head DNSMasq Actions pending. Router hardware L4 NOT VERIFIED.

## 2026-12-31 — update DNSMasq rollback guard for unified selector snapshot

- Parent main SHA: `430a78748d17c81a6d61f9b19025c3f1adec4c50`.
- The exact-head DNSMasq run for `f910e87f90fbc7b58b0eca993d39f8cb9cde9186` passed the new DHCP snapshot C unit test and `check_dnsmasq_integer_options.py`, then failed in `check_dnsmasq_start_rollback.py` because it still required `prepare_dns_dhcpd()` to call the old independent `is_dhcpd_enabled_status()`.
- Updated the rollback checker to require `dhcp_nvram_snapshot.dhcp_enabled` and enforce that the unified snapshot precedes static-host publication. Other consumers' status checks remain covered separately.
- Failure was a stale Python source assertion; no C compile/test failure. Exact-head DNSMasq Actions must verify this repair. Local tests NOT RUN; router L4 NOT VERIFIED.

## 2026-12-31 — align LAN and WAN regression guards with transactional snapshots

- Parent main SHA: `f910e87f90fbc7b58b0eca993d39f8cb9cde9186`.
- Exact-head CI exposed two stale source contracts after the NVRAM snapshot refactors: `check_lan_dhcp_deconfig.py` still required a standalone `lan_nvram_get_match_status("lan_proto_x")` call, and `wan-route-status.yml` still sliced DHCPv6 preflight using the old DNSMasq snapshot comment.
- Updated the LAN checker to require the AP protocol selector inside `identity_fields[3]`, before the single `rc_wan_nvram_copy_snapshot()`, and require resolution only from the copied value. Updated the route workflow to use the new DNSMasq snapshot boundary marker.
- The first checker failure was in Python static assertions, not C compilation; WAN route regression failed at a missing comment marker, not a runtime test. Exact-head reruns pending after this atomic commit. Local build NOT RUN; router L4 NOT VERIFIED.

## 2026-12-31 — fix DNSMasq source checker whitespace assumption

- Parent main SHA: `9b274f1aa917792871cdc1c7f177c01a99ffe8d4`.
- Exact-head DNSMasq Actions run `52960284911` failed in `scripts/check_dnsmasq_integer_options.py`, not in C compilation or the new host regression. The checker compared a whitespace-sensitive call spelling against `prepare_dns_dhcpd()`, whose valid multiline formatting split the function name and the `"dhcp_lease"` argument.
- Updated the checker to use its existing whitespace-compacted function body consistently for snapshot/lease/file-publication ordering offsets. No firmware source behavior changed in this CI repair.
- DNSMasq host C regression and earlier steps passed; the failed source checker is now scheduled for exact-head rerun after this atomic commit. Local tests NOT RUN (no local clone/compiler); firmware L4 NOT VERIFIED.

## 2026-12-31 — make DNSMasq DHCP selector part of its LAN snapshot

- Parent main SHA: `39eb30136710fec532e2bff5dee83f9870c5c4cb`.
- `prepare_dns_dhcpd()` resolved router/AP DHCP enable state before opening a second transaction for LAN address/domain and DHCP pool values. In AP mode the enable decision itself used separate reads of `lan_dhcpd_x` and `lan_proto_x`, permitting mixed configuration generations.
- Moved DHCP selector resolution into `dnsmasq_dhcp_config_nvram_snapshot_read()`: router `dhcp_enable_x`, or AP `lan_dhcpd_x` plus conditional `lan_proto_x`, and all LAN/DHCP tuple values are now read under one transaction. Legacy missing-key semantics are preserved, and an unused AP protocol selector is not read when the AP DHCP server is disabled.
- Added host regression cases for AP enabled/disabled, absent protocol key, rotating cache, and selector-read failure; updated the DNSMasq workflow's source-contract checks.
- Local checkout/compiler unavailable; local tests NOT RUN. Exact-head DNSMasq + AI handoff + Process Actions pending after commit. Router hardware L4 NOT VERIFIED.

## 2026-12-31 — snapshot AP DHCP selector with LAN identity

- Parent main SHA: `d600961fdc1e66e7bbb977de52479a3c3c4b3eb5`.
- `start_lan()` previously read `lan_ipaddr`/`lan_netmask`/AP `lan_domain` in one NVRAM transaction, then read `lan_proto_x` separately. A concurrent settings commit could pair one LAN identity generation with the other generation's DHCP/manual selector.
- Added AP `lan_proto_x` to the existing identity snapshot and resolve DHCP mode from the copied value. The Process workflow's source-integration regression now requires the selector to be part of the same snapshot and rejects the old separate read.
- Local checkout/compiler unavailable (GitHub DNS resolution failed); local tests NOT RUN. Exact-head Process/AI handoff Actions pending after commit. Physical router L4 NOT VERIFIED.

## 2026-12-31 — repair YAML indentation in process lifecycle workflow contract

- Parent: `bb9e2144548a28678a82c6170f1edd9cb663f422`. The exact Process workflow run #52955361468 for the prior checker-contract correction failed before creating any jobs. The workflow file's Python continuation lines had lost the required YAML `run: |` indentation.
- Restored the ten-space workflow block indentation throughout the new VLAN preflight assertion. A programmatic line-level check confirmed every inserted line remains within the YAML block. The stronger contract still checks rule validation and fail-fast before WAN quiesce, with hardware rule programming afterward, and requires the no-side-effect regression.
- This is a follow-up to a real workflow parse failure revealed by exact-head CI. Product C/test source is unchanged; no Process regression ran on the failed SHA.
- Parent `4c432049f83459f358fdb8a84cffc6c8937c2de3` exact push Actions were 10/10 PASS. New exact-head Process and AI handoff checks are required.
- Local checkout/tests NOT RUN; physical router L4 NOT VERIFIED.

## 2026-12-31 — align process lifecycle source contract with VLAN preflight

- Parent: `4c432049f83459f358fdb8a84cffc6c8937c2de3`. Process lifecycle run #52954506928 failed at the Python contract in “Verify LAN startup error propagation through PID 1 and LAN restart” (job #163952111643); the only failed job step was this assertion.
- Root cause: its old contract required WAN PHY quiesce before the first VLAN-rule loop. Production now preflights every rule with `rc_bridge_init_vlan_rule_status()`, returns before callbacks for malformed later rules, then quiesces WAN and applies the validated rules. The GNU89/ASan/UBSan regression `test_vlan_topology_rejects_invalid_rules_before_wan_quiesce()` verifies invalid second rules trigger zero switch actions.
- Updated the workflow to verify validate → fail-fast → WAN quiesce → programming order and require the no-side-effect regression. Product C/test source is unchanged; this is a real stale CI contract repair.
- Parent exact Actions: 10/10 workflows triggered by `4c432049f83459f358fdb8a84cffc6c8937c2de3` PASS, including WAN route #52954887395 and AI handoff #52954887414. Earlier source SHA `48fcef...` had Process run #52954506928 fail only at this stale assertion; LAN bridge #52954507118, RTL8367 VLAN #52954507030 and NVRAM audit #52954507036 PASS. DBDC #52954507177 and XY-C1 #52954507128 remain pending on that older SHA.
- New exact-head Process lifecycle and AI handoff runs are required. Local checkout/compiler tests NOT RUN; physical router L4 NOT VERIFIED.

## 2026-12-31 — repair WAN-route source contract for boolean switch snapshot

- Parent: `48fcefbe30d834cb2719a1f01206a93b8bf0efe3`; the exact WAN-route run #52954506981 failed at `scripts/check_wan_vlan_setup.py` after all preceding GNU89/ASan/UBSan policy executables, including bridge-init VLAN topology, passed.
- Production now correctly reads `ether_jumbo`, `ether_green`, and `ether_eee` through `lan_nvram_snapshot_boolean_before_switch_apply()`; that wrapper delegates to the checked transaction-backed integer reader and rejects values outside 0/1. The stale checker incorrectly required the integer helper to appear directly inside the snapshot.
- Updated the contract to require exactly three boolean-wrapper calls, delegation to the checked integer reader, strict 0/1 validation, and absence of the old unchecked reads. No production runtime source changed in this follow-up.
- Parent exact-head LAN bridge #52954507118 and AI handoff #52954507027 PASS; WAN route #52954506981 FAILED only at the stale assertion. New exact-head WAN route/AI checks pending.
- Local tests NOT RUN (no checkout/compiler runtime); physical router L4 NOT VERIFIED.

## 2026-12-31 — reject invalid switch base boolean selectors before hardware setup

- Parent `731dc8ec57ff01777e02a3a6c97104ba0b2444fe`; `lan_switch_base_nvram_snapshot()` previously parsed `ether_jumbo`, `ether_green`, and `ether_eee` as arbitrary integers. Backend controls are binary on/off selectors, but malformed values were not validated until later PHY calls after the best-effort LED update and potentially partial base configuration.
- Added a shared 0/1 policy and a strict NVRAM snapshot reader; all three settings must validate before the transaction closes and before any LED/PHY side effect.
- Added GNU89 policy cases for 0, 1, -1, 2, 256, INT_MIN and INT_MAX. Updated the bridge source checker to assert all three keys, preflight ordering and absence of unchecked direct reads in the base snapshot.
- Parent 731dc8e preflighted all VLAN rules before WAN quiesce; its exact Actions were queued/in progress at the last poll. Related earlier LAN/WAN/RTL VLAN regressions passed on prior exact SHAs.
- Local tests NOT RUN (no repository checkout/compiler runtime); physical router L4 NOT VERIFIED.

## 2026-12-31 — preflight the complete VLAN rule array before switch side effects

- Parent: `edec3e015d1d0c4966a5a2bc197e0be70402ce5f`.
- Fixed `rc_bridge_vlan_topology_apply()` quiescing WAN before validating later VLAN entries. Backend-only validation could reject malformed VID/PCP/tag values after WAN was down and earlier rules had already been applied.
- Added `rc_bridge_init_vlan_rule_status()` (VID 0..4094, PCP 0..7, tag 0/1) and validate every rule before the first callback.
- Added regression cases with invalid second entries (VID -1/4095, PCP -1/8, tag -1/2); every case requires EINVAL and zero switch actions. Updated WAN source checker ordering and test contracts.
- Parent edec3e exact Actions: RTL8367 VLAN, MiniUPnP NFQUEUE/network/select/UDP/options/M-SEARCH, AI handoff, HTTPD security, and 802.1x all PASS. WAN route #52953489424 and Process inventory #52953359803 passed on 08df69d. New exact-SHA Actions pending after commit.
- Local GNU89 C/Python tests NOT RUN (no checkout/runtime); no router hardware validation.

## 2026-12-31 — update RTL8367C VLAN integration checker for strict filter selector

- Parent `08df69d9ba06ed0356aa7d7e10efcc808829857a`; exact run #52953359674 failed in job #163948164128, step 4 `Check VLAN, PVID and mode ioctl status propagation`. Its three C sanitizer policy binaries all passed. The Python integration checker still searched for `lan_nvram_snapshot_match_status(... "vlan_filter" ...)`, which the strict selector fix intentionally removed.
- Updated the checker to require the checked same-generation string copy, `rc_bridge_init_vlan_filter_value_status()` before the snapshot closes, and policy/unit-test coverage for canonical/malformed selector values.
- WAN checker follow-up `08df69d...` changes the PCP regression assertion to `bridge_init_test`; exact-head WAN run pending.
- Local shell/Python checks NOT RUN; exact Actions are the validation source.

## 2026-12-31 — correct WAN PCP checker regression source

- Parent `df41eafbfbbe14093f34f66482f6d889bfe173f1`; WAN route run #52953050436 failed at the newly added invalid-PCP regression marker assertion. The script had used `bridge_test` (bridge membership suite) instead of `bridge_init_test` (bridge initialization policy suite).
- Corrected only the test source variable. PCP boundary coverage remains asserted against the correct C test file; VLAN filter selector tests already use that variable.
- Parent df41 runs are in progress/queued. Exact-head Actions required; no local compile/test or router hardware claim.

## 2026-12-31 — reject malformed persisted VLAN filter selectors before switch setup

- Parent `3f79241e2385e7819f728fc9fb7009793b0442db`; confirmed WAN UI radios store only `0` or `1`, but LAN switch snapshot previously compared to `1` and silently treated any other readable string as disabled.
- Added same-transaction checked copy and `rc_bridge_init_vlan_filter_value_status()`: empty/missing and exact `0` preserve disabled default, exact `1` enables, all other values return EINVAL. Read errors propagate and the snapshot fails before per-port VLAN reads or switch/PHY operations.
- Added policy tests for canonical values, malformed text, read failure and null cases; updated `check_bridge_init_waits.py` and `check_wan_vlan_setup.py` contracts.
- Prior WAN route run #52952661807 failed because its checker still expected legacy PCP masking; checker was corrected in commit `3f79241...`. Its exact-head run set returned three queued companion runs; no pass claimed for the WAN route checker. Process run #52952888728 on parent a122 was still in progress at last poll.
- Local compile/checks NOT RUN; exact-head Actions and physical hardware validation remain required.

## 2026-12-31 — update WAN VLAN checker for strict PCP validation

- Parent `a122455dd074f8269e4bfdc69075d3f30c829ac1`; WAN route operation run #52952661807 failed at job #163945867323 step 50, `Verify WAN VLAN and bridge error propagation`.
- Diagnosis from the exact job log: `scripts/check_wan_vlan_setup.py` still asserted that each VLAN priority was masked with `& 0x07`. Production no longer truncates invalid persisted PCP values; it calls `rc_bridge_init_vlan_priority_status()` after each checked read and rejects values outside 0..7 before switch/PHY side effects.
- Updated the checker to assert the checked-read → validation order, absence of masking, fail-closed diagnostic and existence of boundary regression coverage. Production source is unchanged in this slice.
- Local checks NOT RUN (no checkout/runtime); exact-head WAN route and process workflow reruns required.

## 2026-12-31 — repair MentoHUST lifecycle test fixture scope

- Parent: `7112628e331bb269845128f2a515c545c513b49f`; Process regression #52952304678 failed at job #163944786141 in `check_scutclient()`.
- Root cause: the prior test-fixture edit inserted MentoHUST binary/path logic into the SCUT test function, whose `source` is SCUT's wrapper; `test_script` was consequently never initialized in `check_mentohust()`.
- Moved fixture creation/substitution to `check_mentohust()`, kept production `/usr/bin/bin_mentohust` pinned, removed MentoHUST launch assertion from SCUT, and assert absolute `-x` target in MentoHUST successful-start test. Temporary binary gets valid newline-separated shell content.
- Exact-head Actions for parent 7112628: bridge #52952661871, AP/router #52952661848, XY-C1 #52952662124 running; Wireless radio #52952662105 and DBDC build #52952661975 queued. New commit will rerun process workflow.
- Local tests NOT RUN; no physical hardware claim.

## 2026-12-31 — validate bridge wireless mode selectors before interface changes

- Parent: `41413581fb013c21fd3fa84c3aaa6156178cff1f`.
- Fixed bridge startup reading `rt_mode_x`/`wl_mode_x` without the shared 0..4 selector validator. Invalid values could pass checked-read and be treated as default modes by AP-client/WDS cleanup decisions.
- Both requested selectors now pass through `wireless_radio_mode_x_resolve()`; any invalid mode yields EINVAL and clears all snapshot fields before bridge setup. Added -1, 5, INT_MIN, INT_MAX tests per radio and checker assertions.
- Parent Process fail-closed #52952304678 was in progress; ten companion Actions passed. Previous VLAN PCP commit b5a3496 had LAN bridge, Wireless radio, RTL VLAN, Firewall, process lifecycle inventory, NVRAM audit, DNSMasq, detect_link, detect_internet and 802.1x PASS; process fail-closed cancelled, XY-C1 still pending.
- Local tests NOT RUN; no physical router validation claimed.

## 2026-12-31 — Repair MentoHUST lifecycle checker after executable/process identity split

- Parent `b5a3496d820e1f6871c94b5a9851c28f3c20aef7`; Process fail-closed run on ancestor `5619fc1d462f4cf9d6c8c9d36687ba39ebd6616d` failed in the static `check_mentohust()` contract because it still expected `mentohust_exec`. The preceding auth-client checked-NVRAM shell regression passed, including the status-47 failure path.
- Updated the source contract to assert `mentohust_process_name=bin_mentohust` for procfs identity, hard-pinned `mentohust_binary=/usr/bin/bin_mentohust` for exec, no environment override, and the `start-stop-daemon -x` argument.
- The checker’s lifecycle test now creates a temporary executable and runs a private copy of the production wrapper with only the absolute binary path redirected. Eleven start/stop/restart scenarios use this copy; successful launch verifies the mock received the temporary absolute `-x` path.
- Exact-head `b5a3496d820e1f6871c94b5a9851c28f3c20aef7` CI runs were still in progress at last poll, including Process #52952184604 and XY-C1 #52952184704. No local Python/shell or hardware validation is claimed.
- Next: exact-SHA CI; then continue the separate init_bridge/VLAN/WAN-PHY review.

## 2026-12-31 — reject truncated persisted VLAN priorities before switch programming

- Parent: `5619fc1d462f4cf9d6c8c9d36687ba39ebd6616d`.
- Fixed `lan_switch_vlan_nvram_snapshot()` silently masking persisted `vlan_pri_*` values with `& 0x07`. This accepted out-of-range values as different valid hardware priorities and bypassed the backend's 0..7 argument guards.
- Added `rc_bridge_init_vlan_priority_status()`, applied it to each snapshot priority before any PHY/VLAN operation, and added boundary/overflow regression tests plus source-checker assertions. Invalid selectors return EINVAL before hardware configuration.
- Parent exact-head: MentoHUST, Legacy wrapper, HTTPD, 802.1x, AI handoff, workflow-size guard and six MiniUPnP checks PASS; process fail-closed, USB hotplug and XY-C1 remained running at last poll. New source commit requires exact-SHA Actions.
- Local shell/Python tests NOT RUN (no local checkout/runtime). No physical router claim.

## 2026-12-31 — Keep MentoHUST executable selection pinned in production

- Parent `c18efc969e24edc75e2a1addee530e9956f5fbf1`; restored the hard-coded ROMFS path `/usr/bin/bin_mentohust` in the production wrapper and removed the general `MENTOHUST_BINARY` environment override. This prevents a caller's inherited environment from selecting an alternate daemon executable.
- Retained the missing/directory/non-executable preflight regression by generating test-only wrapper copies with the absolute path rewritten to each temporary fixture; no runtime configuration knob was added.
- Updated `trunk/user/scripts/tests/auth_client_nvram_read_failure.sh` with a temporary executable and source copy, allowing its checked-NVRAM status assertions to run past executable preflight. The start-stop mock accepts path-qualified test executables.
- Updated the legacy wrapper harness similarly, both source checkers, and the MentoHUST workflow path filter. The parent `c18efc...` had MentoHUST #52951421046 PASS and Legacy wrapper #52951420956 PASS; process inventory, process lifecycle, USB hotplug and XY-C1 were still running at last poll.
- Local shell/Python checks NOT RUN (no local checkout/runtime). Exact-head Actions for this hardening commit are required. No firmware/hardware claim.
- Next: inspect exact-head Actions; then continue the pending `init_bridge()` / switch VLAN + WAN PHY readiness review.

## 2026-12-31 — repair MentoHUST legacy-wrapper test fixture for absolute binary path

- Parent: `100848ad362c15464fd9a62a3f8f6c9ce7379551`.
- Exact-head legacy-wrapper run #52950850016 failed at the stale-pidfile/credential shell harness with exit 127. The production preflight was working as intended; the existing harness had no `/usr/bin/bin_mentohust` fixture and exited before reaching credential assertions.
- Kept the production default pinned to `/usr/bin/bin_mentohust`; introduced a test-injectable `MENTOHUST_BINARY` fallback and temporary executable fixture. Added negative cases for missing, directory and non-executable paths, requiring status 127 with no config publication or daemon launch.
- Extended the MentoHUST source checker to assert the fixture and negative cases; its workflow now triggers when the shell harness changes. The legacy-wrapper workflow already covers that test path.
- Local shell/Python tests NOT RUN (no local checkout/runtime). Exact-head Actions pending for the repair commit; no firmware or hardware claim.

## 2026-12-31 — Make MentoHUST use the ROMFS absolute executable path

- Parent fce9da9f1a3547dba895ae2ff20600b3cd128330; updated trunk/user/mentohust/scripts/mentohust.sh.
- The Makefile installs /usr/bin/bin_mentohust, but the old start-stop-daemon -x argument was the relative name bin_mentohust. BusyBox assigns startas=execname and invokes execvp(), which made launch dependent on inherited PATH. Split process basename from the absolute executable path; retain the basename for process state/readiness/stop helpers.
- Added executable preflight after already-running detection and before config generation, avoiding credential/config writes when the ROMFS binary is absent or not executable.
- Added scripts/check_mentohust_binary_path.py and .github/workflows/mentohust-binary-path.yml. Local checks NOT RUN (no local checkout/runtime); exact-head Actions pending. No firmware/hardware claim.
- Next: check exact-head workflow, then inspect OpenSSH start idempotence/concurrency.

## 2026-12-31 — PPPoE-MWAN ownership hardening and XY-C1 validation complete

- Main parent: 36a98961d8f049994fae10322a2064603c9ecd88; handoff/log checkpoint only, no production runtime source changes in this commit.
- Exact-head Actions for 36a98961d8f049994fae10322a2064603c9ecd88: 17/17 workflow runs PASS. Explicitly checked PPPoE lifecycle #52947947556, WAN route #52947947555, WAN teardown #52947947508, WAN DHCP #52947947495, process inventory #52947947519, VPN lifecycle #52947947467, 802.1x #52947947493, IPv6 checked-read #52947947593, MiniUPnP suites, HTTPD security #52947947507, AI handoff #52947947490, and XY-C1 #52947947567.
- XY-C1 #52947947567 completed successfully. Its host regressions passed, Build XY-C1 passed, Verify TRX output passed, and artifact upload passed. Artifact XY-C1-firmware-36a98961d8f049994fae10322a2064603c9ecd88, id 18323437387, size 13,083,258 bytes, was retained and is not expired. This does not establish physical router/hardware functionality.
- Completed a failure-path review of PPPoE-MWAN after interface tagging through MAC/up, staged private options-file publication, PPPD launch, callback/process fencing, and cleanup. Existing RC rollback policy and CI coverage were consistent; no extra code change was warranted.
- Inspected selected service/process areas (including LAN/IPTV readiness gates, service-start rollback, NFS, SCUTClient watchdog, MentoHUST, OpenSSH reload, and storage/startup scripts); no confirmed actionable defect emerged from that pass. No speculative edits made.
- Local tests NOT RUN (no local checkout/runtime). GitHub Actions results are exact-head evidence only; no hardware testing claimed.
- Next: verify the MentoHUST executable launch contract (bin_mentohust is currently configured as a relative executable name) against its production invoker, PATH, and BusyBox start-stop-daemon semantics; add test/fix only if a reproducible cwd/PATH failure is established. Then inspect OpenSSH start idempotence/concurrency.

## 2026-12-31 — Repair PPPoE-MWAN source-contract drift found in exact-SHA Actions

- Parent `24f5d5b080e629604fe58bca13548253799f7dcf`; this atomic change fixes two CI contract mismatches without changing runtime behavior.
- `scripts/check_pppoe_mwan_status.py` previously searched for the old required-applet loop ending in `rm; do`, while source preflight correctly includes `stat` for safe legacy options-file metadata validation. Updated the checker anchor to the exact `...rm stat; do` loop.
- Restored the exact `count reductions cannot orphan` source marker beside the full `macvlan1..macvlan255` cleanup scan. The existing WAN teardown source contract uses it to guard count-reduction cleanup.
- Parent exact-SHA Actions: PPPoE #52947350139 PASS; WAN DHCP #52947350093 PASS; AI handoff #52947350066 PASS; IPv6 checked-read #52947350163 PASS. WAN route #52947350086 and XY-C1 #52947350338 failed at the stale applet checker anchor; WAN teardown #52947350210 failed at the missing cleanup comment marker. The PPPoE lifecycle step inside the teardown workflow passed before its static contract failed. XY-C1 host checks passed before its source checker failed; cross-build/TRX was skipped.
- Local tests NOT RUN (no local checkout/runtime). Fresh exact-head Actions are required for this commit. No firmware image/TRX or hardware validation is claimed.
- Next: inspect exact-head workflows, then complete the partial-start rollback audit and add regression coverage only if existing RC rollback does not cover all post-tag failures.

## 2026-12-31 — Fix lifecycle mock heredoc separator before CI completion

- Parent 35db3a4734ed18dcb736fe16277a9d704000512b; the immediately preceding source commit is 35db3a4734ed18dcb736fe16277a9d704000512b. Diff review caught a missing newline between the mock ip heredoc terminator and the following mock ifconfig heredoc (MOCKcat). Corrected the separator in trunk/user/pppoe/tests/mwan_lifecycle.sh; no production logic changed.
- The source commit's exact-head PPPoE/WAN-route/XY-C1 workflows were still pending when inspected. This correction creates a new SHA, so check Actions for the correction commit rather than relying on its parent. No local shell run or target firmware/hardware result is claimed.
- Next: inspect exact-head workflow results and continue the PPPoE-MWAN partial-start rollback audit.

## 2026-12-31 — PPPoE-MWAN reserved-name ownership and collision gates

- Parent 39f64126c39813693671927e8e3f1f0f411c392e; result SHA: THIS COMMIT. Updated trunk/user/pppoe/mwan.sh, trunk/user/pppoe/tests/mwan_lifecycle.sh, scripts/check_pppoe_mwan_status.py, SESSION_HANDOFF.md and dev_log.md.
- Removed name-only deletion. Cleanup now confirms Linux link kind with ip -d link show, then accepts only an exact versioned ifalias or an untagged legacy macvlan with a bounded, effective-UID-owned, non-symlink, single-link PPP options file, private mode, and exactly one matching nic-macvlanN line. Foreign aliases, non-macvlan links and unproven names remain untouched.
- Added read-only reserved-name ownership preflight before RC stops existing PPPD sessions, plus a second configured-slot-empty check after cleanup and immediately before any new link creation. New links receive and read back the ownership alias before ifconfig or PPPD; failed tagging rolls back only the link just created.
- Added lifecycle coverage for tagged/legacy ownership, foreign/mismatched/insecure/unrelated devices, read-only preflight, post-cleanup name recreation, and failed alias readback. Existing no-active-PPP-peer regression remains required by the source checker; no route-policy source was changed.
- Local shell tests: NOT RUN (no local checkout/runtime). Exact-head PPPoE, WAN route and XY-C1 Actions are the next validation boundary. No target firmware/TRX build or hardware result is claimed.
- Next: inspect exact-SHA Actions; fix any failure based on job logs. Then audit partial-start rollback when a tagged link later encounters MAC/up, options publication, or PPPD launch failure, ensuring PPPD is fenced/stopped before owned links and credential files are removed.

## 2026-12-31 (UTC) — continuation status

PPPoE-MWAN ownership patch is NOT present on main at fcdd8d10594dc51216d076399f71c31bf2aee2f0; no source/test commit is claimed. Resume with the bounded macvlan ownership change: ifalias parent marker, secure legacy options-file proof, reserved-name preflight, post-cleanup empty-slot gate, foreign-device preservation, and no-usable-PPP-peer route regression.

Local shell tests not run; hardware/TRX validation not performed. Next: inspect exact-SHA Actions, then address any failure; implement the macvlan ownership slice first if absent.

## 2026-12-31 — Fix remote VPN revocation checker initialization order

- Parent `3c6671c1e5a5fa06c4de995588ab8921d0ddff5e`; `Firewall Startup Stability Regression` #52943910362 failed at `Verify remote VPN listener runtime authorization and revocation` with Python `NameError: name 'RC_HEADER' is not defined`. The script assigned `HEADER = RC_HEADER.read_text()` before assigning `RC_HEADER`. Replaced it with a direct `(RC / "rc.h").read_text()` and reused `HEADER` for the later prototype check. No production source changed.
- On the parent SHA, 802.1X #52943910337, MiniUPnP #52943910326 and DDNSTO #52943910310 passed; XY-C1 #52943910351 and DBDC #52943910340 were pending. Exact-head Actions for this correction must verify the checker and firmware source.
## 2026-12-31 — Gate NFS export reload on verified firewall authorization; reconcile CI

- Current production NFS change introduced by owner commit `53f744fbf72bf7b6c7fd2b096a2ee0ab10c35c39`: `reload_nfsd_enabled_locked()` now checks `services_protected_listener_start_status("NFS")` before rewriting exports and invoking `nfsd.sh reload`; a denied/unverified listener returns the authorization errno without widening the kernel export table. Owner follow-up `45737a8743cffff2a6b412e578c93749772ac0bb` corrected the workflow's failure-errno source assertion to search after the export-failure log rather than matching the earlier authorization log.
- Exact-head `45737a8743cffff2a6b412e578c93749772ac0bb` Actions: NFS #52942489064 PASS; AI handoff #52942489126 PASS; HTTPD auth/security #52942489036 PASS; workflow size #52942489098 PASS. On parent `53f744f...`, all triggered non-firmware regression workflows passed except the first NFS workflow source-checker expression; it was a test assertion issue, not a C/runtime test failure. That NFS run's shell syntax, start/reload failure, IPv4/IPv6 ACL, EINTR-safe wait and best-effort module-unload steps had passed before the checker.
- On exact production source SHA `53f744fbf72bf7b6c7fd2b096a2ee0ab10c35c39`, XY-C1 #52942325500 and Wireless DBDC #52942325538 were still running at last poll. XY Build was in progress; both DBDC board cross-builds were in progress. TRX verification and artifact upload had not started. Poll both exact runs and require the complete Build/verification/upload stages before recording target-build PASS. The current head `45737a8743cffff2a6b412e578c93749772ac0bb` changes only the test workflow expression after `53f744f...`, not production sources.
- Prior production slices: `2402b8f...` checked-NVRAM helper external linkage; `38a54bf...` PID1 sync child-wait queued-work liveness; `e50b3de...` asynchronous Optware stop/containment barrier. Owner firewall follow-ups `f3e5cf...` and `8a25f6e...` prevent an allowed refresh from promoting protected-listener runtime state while revocation is pending and avoid treating normal Optware startup as revocation.
- No local tests, firmware/TRX file, or hardware check was performed here. All statuses above are GitHub Actions results only.
- Next source task is the remaining PPPoE-MWAN no-active-peer / interface-cleanup ownership audit recorded in `SESSION_HANDOFF.md`.


## 2026-12-31 — Require completed Optware process-group revocation before firewall containment succeeds

- Parent `38a54bfce03b35870cff45fb7d7dddb77d10bbcd`; focused C lifecycle change plus sanitizer policy regression and source-contract integration.
- Both `request_rwfs_optware_firewall_revoke()` and `request_storage_optware_firewall_revoke()` only queued PID1 work but returned zero. The firewall policy treats zero from every stop hook as proof that protected listeners are contained, so a refresh could leave `UNVERIFIED` and mark the router/AP runtime state contained before `opt-revoke.sh` finished or its process group was gone.
- Both callbacks now return `EBUSY` until stop hooks have succeeded and the private worker group is fully retired. Completion latches prevent duplicate revocation while an authorized deferred restart is pending; latches clear only when the authorization gate allows restart. PID1 retry/completion paths re-run protected-listener reconciliation so the runtime state can leave `UNVERIFIED` only after all containment groups finish.
- Added `storage_optware_revoke_listener_stop_status()` with sanitizer assertions for inactive, queued/incomplete and completed work. The firewall-startup workflow now checks both callback implementations, their completion latches and the reconciliation edges. Exact-head Actions for this commit are pending; no local test run is claimed.
- Also restored the full `dev_log.md` archive from parent `d4ba780da07dfa62c49dc5e01a055619dcb9fb5a` after exact-head AI handoff #52938631634 failed on `38a54bf...`: the previous commit's handoff write accidentally omitted the previous log contents. Restored 48 historical records and added the two newest continuation records; exact-head AI handoff must pass.

## 2026-12-31 — Yield PID 1 synchronous recovery-shell wait to queued work

- Parent `d4ba780da07dfa62c49dc5e01a055619dcb9fb5a`; commit `38a54bfce03b35870cff45fb7d7dddb77d10bbcd` added queued-work awareness to the synchronous PID1 child-wait fallback, with regressions for events during backoff and interrupted blocking waitpid. PID1 emergency-wait #52938631594, mdev security #52938631682, notification queue #52938631840, process lifecycle #52938631591 and USB storage #52938631665 passed on that SHA.
- AI handoff #52938631634 failed because that commit's `dev_log.md` update accidentally overwrote the 376-line historic log archive with one new record. This correction restores the parent archive and explicitly preserves all previous entries.
- XY-C1 #52938631686 and Wireless DBDC #52938631527 were still in progress on `38a54bf...`; verify both complete Build/TRX/artifact paths before claiming target firmware validation.

## 2026-12-31 — Correct checked-NVRAM linkage checker newline escapes

- Parent `2402b8fbeb69e5977b280a65dbd11b24c4f67dee`; atomic validation/handoff/log correction: THIS COMMIT.
- WAN route #52937047599 failed only at the newly added cross-translation-unit linkage source contract. The checker had `\\n` Python escapes, which search for a literal backslash followed by `n` rather than the source's actual newline. Changed them to `\n` escapes. Earlier C policy tests and the complete PPPoE-MWAN shell lifecycle regression passed before the checker failed.
- No production source behavior changed. Exact-parent WAN DHCP callback #52937047106 and AI handoff #52937047286 passed; XY-C1 #52937047735 and Wireless DBDC #52937046956 remained in progress. Exact-head WAN-route and documentation Actions must rerun this correction; the parent target builds must be polled separately.
## 2026-12-31 — Export checked NVRAM matcher for PPP WAN route restore

- Parent `1be428c3272d38c66cd371eb8a0a0bb30cc84194`; atomic C linkage/header/source-contract/handoff/log commit: THIS COMMIT.
- The PPPoE-MWAN teardown guard added in `6121976fc103d2660ebd6e8f71f692237c505e95` called `get_nvram_match_checked_status()` from `net_ppp.c`, but the sole implementation in `net_wan.c` had internal `static` linkage and no declaration in `rc.h`. Exact-source MIPS link failed in XY-C1 #52934048603 and both Wireless DBDC board jobs in #52934048648 with an undefined reference.
- Removed `static` from the one implementation and published its prototype in `rc.h`; the PPPoE-MWAN source checker now enforces the cross-translation-unit declaration/linkage contract. No runtime policy semantics changed.
- The parent WAN-route test #52934323759 passed; parent XY-C1 #52934323747 was host-only because Build/TRX/artifact steps were skipped. Exact-head Actions for THIS COMMIT must prove the exported symbol links in XY-C1 and both DBDC builds. No local tests, firmware/TRX artifacts, or hardware results are claimed.
## 2026-12-31 — Make PPPoE-MWAN caller checker phase-aware

- Parent `a8246e00a5ea6b70aabe6c433af4201c120f12ad`; atomic Python source-contract + handoff/log correction.
- Exact-head `a8246e00a5ea6b70aabe6c433af4201c120f12ad`: PPPoE lifecycle and WAN DHCP callback both passed. WAN-route failed only because `scripts/check_pppoe_mwan_status.py::check_caller()` still searched for `else if (pppoemwan_enabled)` in WAN-down after the route-safety fix had intentionally changed that branch to `if (pppoemwan_status == 0 && pppoemwan_enabled)`.
- Updated the shared checker helper to accept the exact branch form for each phase. WAN-up still requires `else if (pppoemwan_enabled)`; WAN-down requires the status-gated checked snapshot. No production C or shell behavior changed.
- XY-C1 firmware run #52933661013 remained in progress at last poll. Validate exact-head Actions for this commit; no local tests or firmware/router output are claimed.
## 2026-12-31 — Capture all logger diagnostics in a separate test transcript

- Parent `3271f26802a176f67b75ad6361e80db7586104d7`; atomic regression-test correction.
- The prior `$LOGGER_LOG` change filtered logger calls to only the recovery-guard failure message. CI then reached the independent foreign-lock timeout regression and failed because that test still searched `$LOG` for the logger message `timed out after 30s waiting for active or unverifiable lock`.
- Updated the fake logger to capture all logger messages in `$LOGGER_LOG`; moved the lock-timeout diagnostic assertion there as well. `$LOG` now contains only fake network command invocations, so the no-network-command assertion remains precise while both logger diagnostics are testable.
- No production source changed. Exact-head Actions for this commit must run the full detector suite and WAN-route/DHCP source checks.
## 2026-12-31 — Isolate stale-lock EXIT diagnostics and remove duplicate WAN-down checker assertion

- Parent `fa2beb8f6d346029d52aa564814e2fbb99fae773`; atomic shell-test + Python-checker + handoff/log correction.
- PPPoE lifecycle test logs on the previous head showed the interrupted stale-lock recovery assertion itself passed, but the following foreign-lock contention test failed with `commands ran without acquiring the shared lock`. Root cause: a new logger mock appended all logger messages to `$LOG`, which is the fake `ip`/`iptables` command transcript. Added `$LOGGER_LOG`; logger mock records only the recovery-guard cleanup diagnostic there, and the test checks that file. Existing command assertions continue to use an uncontaminated `$LOG`.
- WAN-route CI failed at a second, redundant `require()` in `check_wan_detect_wan_status.py`. Removed that stale duplicate block; the earlier post-down hook-order contract and the preceding MWAN snapshot/order contract remain intact.
- No production source changed. No local test execution is claimed; exact-head PPPoE lifecycle and WAN-route Actions must validate this commit.
## 2026-12-31 — Correct stale-lock signal fixture newline

- Parent `1431cfe60d2ab63c187b67763f0bf24e5027af66`; test fixture correction only.
- Fixed the stale owner record's `printf` format to contain one backslash-newline escape. The earlier double-escaped format would have written a literal `\n` token as an extra owner-record field, so the lock parser would classify the record as unverifiable and never enter stale-owner reclamation.
- The EXIT-trap test now creates a genuine dead-owner record before injecting SIGTERM and the simulated recovery-guard `rmdir` failure. Exact-head Actions must execute it.
## 2026-12-31 — Report stale-lock recovery guard cleanup failure from EXIT trap

- Parent `4d142487047796007edbf98f23e296f504a0921a`; atomic detect.sh/test/checker/handoff change.
- `mwan_exit()` attempted to remove an owned `$LOCKFILE.recovery` directory but silently ignored `rmdir` failure. If a signal interrupts `mwan_lock_reap_stale()` after the stale owner record is removed but before the normal guard release, the EXIT trap can leave the recovery directory behind and future stale-lock recovery will be blocked without a diagnostic.
- EXIT cleanup now logs the failed guard path and converts a zero exit status to failure. Added a signal-injection test with mocked `rm`/`rmdir` and captured logger output, plus a source-checker assertion. The test deliberately leaves the simulated failed guard in place until fixture reset.
- No local shell run was possible through the GitHub connector. Exact-head Actions for THIS COMMIT must execute the regression.
## 2026-12-31 — Fix stale WAN-down checker variable references

- Parent `729d4a98efaa6cb0490565371401f634a7118230`; atomic Python checker/handoff follow-up.
- WAN-route run #52932094042 got past the revised early checked-read assertion but then raised `NameError` in the subsequent post-down ordering contract, which still referenced the removed `later_mwan_*` identifiers. Updated the assertion to use `mwan_read`, `mwan_error`, `mwan_error_merge`, `mwan_enabled`, and `mwan_eval` and to preserve post-down hook → detector → return ordering.
- No production C change. Re-run exact-head WAN-route Actions for this commit.
## 2026-12-31 — Align WAN-down status checker with pre-teardown PPPoE-MWAN snapshot

- Parent `816847fa5af54e3c57c3288e1ebf518a4398ccee`; atomic checker/workflow/handoff update.
- Exact-head WAN route #52931793879 failed at `scripts/check_wan_detect_wan_status.py`: the checker expected a second checked `pppoemwan_enable` read after the WAN post-down hook. The production fix deliberately moved the sole checked read earlier, before legacy default-route deletion, to prevent teardown from removing a shared PPPoE-MWAN multipath route. The checker now asserts checked-read/error handling before route deletion while retaining detector reconciliation after the post-down hook.
- Corrected the embedded kernel source literal to match actual Linux 4.4 `fib_nh_match()` (`cfg->fc_gw == fi->fib_nh->nh_gw`). The old double-space assertion was a test-contract typo. No production runtime code changed.
- Exact-head current Actions must confirm the checker sequence and the newly corrected kernel source assertion.
## 2026-12-31 — Update WAN PPPoE-MWAN checked-read source contract

- Parent `919dc4b0d21605512baafb02467984757c8dc3e3`; atomic checker/handoff correction.
- Exact-head WAN-route workflow #52931566475 failed at `scripts/check_wan_dns_read_status.py`: it asserted the old `else if (pppoemwan_enabled)` branch for both WAN-up and WAN-down. The production change intentionally uses `if (pppoemwan_status == 0 && pppoemwan_enabled)` for WAN-down after moving the one checked read ahead of the legacy route-delete decision. WAN-up remains unchanged.
- Split the expected branch form by event phase and preserved assertions for checked read, status propagation, detector invocation and ordering. The failure was a stale source contract; it was not a C build/test failure. Exact-head Actions for THIS COMMIT must validate the updated checker and multipath kernel contract.
## 2026-12-31 — Initialize PPPoE-MWAN read output before fail-closed route decision

- Parent `45e3b23d1f10af00f21d7fec09cb68132fe8c794`; atomic C declaration/source-contract/handoff follow-up.
- The multipath-safe policy gates `pppoemwan_enabled` on the checked read status. Initialized the output variable anyway so the inline policy helper never evaluates an indeterminate C value on an NVRAM read error.
- Added a workflow source assertion for the initialization. Exact-head WAN route run #52931566475 was still in progress on the parent commit; check both that run and this follow-up commit's Actions. No local test or firmware/router result is claimed.
## 2026-12-31 — Preserve PPPoE-MWAN multipath default during peer teardown

- Parent `d028af720d204188a043d8e81e0ff31eba1706ea`; atomic net_wan/policy/unit-test/CI-contract/handoff commit: THIS COMMIT.
- Confirmed a destructive interaction with this repository's Linux 4.4 kernel: `route_del()` uses `SIOCDELRT` with gateway and output device. The ioctl fills `fc_oif/fc_gw`; `fib_nh_match()` tests only the first nexthop in a multipath `fib_info`; `fib_table_delete()` removes the entire route alias. A down callback for the first PPP peer can delete the shared default for every peer before PPPoE-MWAN reconciliation.
- Guarded the legacy per-interface delete in `wan_down_internal()`: take one checked `pppoemwan_enable` snapshot before route teardown; skip the ioctl for PPP links when PPPoE-MWAN is enabled or its mode is unknown. `detect.sh` subsequently replaces the default with the remaining active PPP peers. Non-PPP and ordinary non-MWAN PPP cleanup retain the old path.
- Added a GNU89 host policy regression for the decision matrix and expanded WAN-route Actions to pin the ioctl/nexthop/fib-alias semantics, NETDEV_DOWN dead-hop handling and detector replace operation.
- No local compile/runtime or router result is claimed. Exact-head Actions for THIS COMMIT must validate the policy and embedded source contract.
## 2026-12-31 — Remove second set of duplicated PPPoE-MWAN detector cases

- Parent `ab0d9ebb2c80eb266346e9c5d0c09f86420a71b3`; atomic test/handoff/log cleanup: THIS COMMIT.
- After removing the exact duplicate 140-line tail in the prior commit, the detector test still contained a 71-line repeated region (original lines 535–605). Its three exact test sequences duplicated earlier ranges: 36 lines of idempotence/peer-down and cleanup snapshot cases, 26 lines of rule/table cleanup-retry cases, and 6 lines of generic route/firewall failure cases.
- Removed that repeated region; the retained sparse-peer regression, normal idempotence/peer-down tests and all cleanup failure/retry cases remain once. Verified the PPPoE lifecycle workflow includes and executes `detect_status.sh`; the existing checker still enforces one static-client missing-peer fixture and correct grep assertion.
- Parent `ab0d9ebb2c80eb266346e9c5d0c09f86420a71b3` Actions were mostly queued/in progress; see handoff. No local shell or firmware/router result is claimed.

## 2026-12-31 — Remove exact duplicate PPPoE-MWAN detector regression block

- Parent `442d642ac195777e4e52471ebcd1ae3a25c2f601`; atomic test/checker/handoff cleanup: THIS COMMIT.
- Detected two copies of the same 140-line region in `trunk/user/pppoe/tests/detect_status.sh`: lines 606–745 were byte-for-byte identical to lines 390–529. The duplicate repeated the same lock recovery, policy rollback, peer-down and static-client-unavailable cases, including the same output marker.
- Removed only the second exact copy. Tightened `scripts/check_pppoe_mwan_status.py` to require exactly one retained static-client-unavailable case and one correctly quoted negative grep assertion.
- Parent exact-head PPPoE #52930210285, WAN route #52930210282, WAN DHCP #52930210329, WAN interface teardown #52930210322, Process #52930210351, IPv6 #52930210345, HTTPD #52930210321, AI handoff #52930210296, 802.1x #52930210443 and all triggered MiniUPnP suites passed. XY-C1 #52930210357 was still in progress at last poll; verify current commit's Actions independently.
- No production source changed; no local shell or firmware/router result is claimed.

## 2026-12-30 — Cover password line injection in PPPoE-MWAN preflight

- Parent `4908988119828d02c859ac78d78df54d3eb6994d`; atomic lifecycle-test/checker/log/handoff commit: THIS COMMIT.
- The helper already applies the same safe-quoting validation to PPP username and password before the preflight-only return. Existing regression coverage explicitly injected a newline into the username but did not independently exercise the password input.
- Added a separate password newline-injection case with a pre-existing macvlan and `options.wan7` file. Read-only preflight must return the configuration error while preserving both. The source checker requires the new PASS marker.
- No production runtime behavior changed. Exact-head PPPoE, WAN-route, WAN teardown, IPv6, HTTPD, VPN and XY-C1 Actions must validate the added case; no full firmware/TRX or hardware result is claimed.

## 2026-12-31 — Reject exhausted PPP callback generation before stopping WAN sessions

- Parent `ac711eae8fe75c763335c0544525e2e6d677b40f`; atomic production/test/source-checker/workflow/handoff commit: THIS COMMIT.
- Found an overflow edge in the previous callback-state preflight: a valid state file at `ULONG_MAX` passed directory/lock/read checks, but `ppp_wan_session_generation_change()` cannot increment it. The overflow was therefore discovered only after the old PPPD/L2TP session had been stopped.
- Extended preflight to call `ppp_callback_generation_next()` while holding the callback-state lock. If generation is exhausted, it preserves `ERANGE`, releases the lock and returns before teardown; successful preflight still only reads and unlocks, with no publish.
- Added a `ULONG_MAX` / `ERANGE` regression to the existing callback-state C fixture, a source-contract assertion in `check_pppoe_mwan_status.py`, and the corresponding assertion in the WAN DHCP workflow's embedded checker. The workflow already compiles and executes the C fixture.
- Parent exact-head PPPoE lifecycle #52929721548, WAN route #52929721546, WAN DHCP #52929721629, Process inventory #52929721754, AI handoff #52929721617, HTTPD #52929721522, all listed MiniUPnP and 802.1x runs passed. XY-C1 #52929721619 was still in progress at last poll. This commit requires exact-head Actions verification; no local test or firmware result is claimed.

## 2026-12-31 — Fix false-positive PPPoE-MWAN static-client regression assertion

- Parent `ba2bd4195ea624c3c4f8c2819f6c11019ec5c627`; atomic test + source-contract + handoff/log commit: THIS COMMIT.
- Investigation of recurring `grep: client: No such file or directory` warnings found a malformed second static-client negative grep in `trunk/user/pppoe/tests/detect_status.sh`. Shell quoting split the human-readable failure message into grep path arguments; `! grep-error` then passed the assertion, creating a false negative.
- Repaired the post-all-peers-down fixture to use the exact valid fixed-string tab-delimited check as the first fixture. Kept both fixtures. Tightened `scripts/check_pppoe_mwan_status.py` to require two PASS markers and two identical valid grep commands. Confirmed WAN-route workflow already path-filters and executes this script.
- Parent exact-head WAN route #52929352887 and the listed PPP/IPv6/Process/HTTPD/VPN/MiniUPnP/802.1x suites passed. NVRAM transaction, Process inventory sub-run, XY-C1 and Wireless DBDC were still running at last poll; verify the final state for this commit. No production code changed and no local test or firmware result is claimed.

## 2026-12-31 — Preflight PPP callback-state access before stopping WAN sessions

- Parent `958287593544a3e1bc80da1af4f847f66ac5e185`; atomic production/test/checker/workflow/handoff commit: THIS COMMIT.
- Review found that `launch_wan_pppd_locked()` stopped the existing L2TP transport or the multi-WAN PPPD set before trying to acquire/read the PPP callback-state lock and generation file. The lock helper also creates/validates `/tmp/ppp`; a malformed or inaccessible directory/lock/state file could therefore cause startup failure after the working WAN had already been stopped.
- Added `ppp_wan_session_state_preflight()`, which acquires and releases the same state lock and reads the existing generation without incrementing/publishing it. The launcher now requires this preflight before either L2TP or PPPD stop.
- Extended the PPP options-file unit regression for regular-file and symlink directory rejection; added the test to WAN-route Actions and source contract ordering assertions. The exact-head source checker ensures the preflight does not publish a generation and precedes both teardown branches.
- No local compile/runtime result is claimed; exact-head Actions for THIS COMMIT must validate GNU89/ASan/UBSan helper coverage and source ordering. Firmware L3 and router L4 remain unverified.

## 2026-12-30 — Cover VLAN and parent-MAC preflight preservation

- Parent `8577dd04902639533f80a8996eca372e1431bd5b`; atomic PPPoE test/source-contract/log/handoff commit: THIS COMMIT.
- The read-only helper already validates the VLAN selector range and reads/formats the selected parent-interface MAC before returning to RC, but regression coverage only asserted peer-count and credential failures. Added explicit preflight cases for malformed VLAN ID and a missing parent MAC while a prior macvlan and options file are present; both must fail without network commands or deleting the old state.
- Extended `check_pppoe_mwan_status.py` to require both test markers, ensuring the preflight preservation checks cannot silently disappear.
- Parent exact-head `8577dd04902639533f80a8996eca372e1431bd5b`: PPPoE lifecycle PASS, while WAN route and XY-C1 had failed only because the detector expected the superseded checked-NVRAM test label. That label contract was corrected in `8577dd04902639533f80a8996eca372e1431bd5b`; this test commit triggers the PPPoE, WAN-route and XY-C1 validation paths again.
- No production runtime behavior changed in this slice; firmware/TRX and hardware results are not claimed.

## 2026-12-30 — Align WAN-route detector with expanded PPPoE preflight regression

- Parent `c1213ca82228676fc805a0c42cf6c107db42f503`; atomic source-checker/log/handoff commit: THIS COMMIT.
- Exact-head PPPoE multi-WAN lifecycle, WAN DHCP callback, WAN interface teardown, IPv6 service-type, Process lifecycle, AI handoff, and triggered MiniUPnP/802.1x workflows passed on `c1213ca82228676fc805a0c42cf6c107db42f503`. WAN route failed only in `scripts/check_pppoe_mwan_status.py`: it still required the old test output label from before the NVRAM-failure helper was expanded to exercise both preflight and normal startup while preserving prior sessions.
- Updated that source-contract assertion to require the current test label, `PPPoE-MWAN preflight and startup checked NVRAM failures preserve prior sessions and fail closed: PASS`. The shell suite itself completed all test cases successfully on the parent.
- XY-C1 firmware validation `52928714201` was still in progress at last poll; no TRX/build success is claimed until its final conclusion is checked.
- No production C or shell runtime behavior changed.

## 2026-12-31 — Remove orphaned duplicate PPPoE-MWAN lifecycle test tail

- Parent `bb007d8df9895bdfa0121dee479097e1d5eab42c`; atomic shell-test + handoff/log correction: THIS COMMIT.
- Exact-head push Actions for parent `bb007d8df9895bdfa0121dee479097e1d5eab42c` had six failing jobs, all blocked by the same malformed trailing duplicate in `trunk/user/pppoe/tests/mwan_lifecycle.sh`: Bash reported an unmatched single quote at EOF (line 498). The earlier repaired username-preflight case already existed correctly at lines 378–386; the entire duplicate tail from its orphaned `invalid\\nplugin bad'` fragment through EOF was redundant.
- Removed only that duplicate tail. This leaves one copy of the invalid-count, unsafe-credential, VLAN, sync identity, symlink and non-regular credential cleanup cases; no production code changed.
- Parent AI handoff #52928185595, Process inventory #52928185497, 802.1x and all triggered MiniUPnP jobs passed. WAN teardown #52928185576, WAN DHCP #52928185551, PPPoE #52928185465, IPv6 #52928185479, WAN route #52928185440 and XY-C1 #52928185475 all failed at the shared shell EOF; XY-C1 Build/TRX/artifact remained skipped. Run exact-head Actions for THIS COMMIT. No local shell suite, firmware/TRX or router test is claimed.

## 2026-12-31 — Repair malformed preflight regression insertion

- Parent `673a8c8237cad70108beab8f985a968f04e7c1ce`; atomic shell-test and handoff correction: THIS COMMIT.
- Exact-head WAN interface teardown run `52928020303` executed all eight checked-NVRAM preflight failure cases successfully and passed the new invalid peer-count preflight case. It then failed because the preceding test-edit operation had spliced the line-injected-username case into the middle of the existing normal invalid-count test, leaving `export TEST_USER=[ ...` and causing Bash to report invalid identifiers.
- Rebuilt that test section as three independent cases: invalid peer count in read-only preflight with old session preservation, line-injected username in read-only preflight with old session preservation, and the original normal-start invalid peer-count regression. No production source changed.
- Other exact-head `673a8c8` workflows were queued/in progress at last poll; recheck PPPoE, WAN route, IPv6, HTTPD, VPN and XY-C1 after this test-only correction. No firmware/TRX or router validation is claimed.

## 2026-12-31 — Validate PPPoE-MWAN configuration before stopping old sessions

- Parent `3d1cec0da93eb0b0164101481f7203d881369e38`; atomic shell/C-contract/test/log/handoff commit: THIS COMMIT.
- End-to-end review found the read-only `--preflight` mode validated only command presence and PPPD. The eight checked multi-WAN NVRAM settings (sync, peer count, VLAN selectors, credentials, MTU/MRU), credential quoting, and parent-interface MAC validation still occurred only in the normal helper invocation after RC had stopped old PPPD and advanced callback generation. Those failures could strand a working WAN.
- Moved the preflight-only exit after all eight checked reads, value validation, username/password quoting checks, MTU/MRU normalization and parent MAC read/format validation. It remains before the deferred `/tmp/ppp` requirement and before interface/options cleanup, interface creation, file publication or PPPD launch.
- Each of the eight injected checked-read failures is tested through preflight while preserving an existing macvlan and PPP options file, then again through normal startup. Added invalid peer-count and line-injected username preservation cases; clean-boot still proves `/tmp/ppp` need not exist. Source checker enforces config validation < early exit < directory check < cleanup.
- Parent `3d1cec0da93eb0b0164101481f7203d881369e38`: PPPoE multi-WAN lifecycle and WAN route passed; XY-C1 cross-build had passed the PPPoE-MWAN lifecycle step and remained in progress at last poll. Recheck exact-head runs. No full TRX or router hardware result is claimed.

## 2026-12-31 — Make PPPoE test reset recreate its private fixture directory

- Parent `913251b54d1b0dadcc3788ed655350bc7b2d2511`; atomic lifecycle-test/log/handoff commit: THIS COMMIT.
- The XY-C1 cross-build Actions log on `df7e5de` reported a later fixture write to `$OPTIONS/options.wan7` while the directory was absent. The test reset helper removed files but assumed the directory still existed; clean-boot preflight intentionally removes it. Every `reset` now recreates the ordinary fixture directory before clearing files. The clean-boot case still removes it after reset and verifies the read-only preflight neither requires nor creates it.
- No production source changed. Parent `913251b54d1b0dadcc3788ed655350bc7b2d2511`: HTTPD Authentication/Security PASS and AI handoff PASS; WAN route and XY-C1 were in progress at last poll; the completed MiniUPnP jobs and workflow-size guard passed.
- No firmware/TRX or router hardware success is claimed; the XY-C1 failure was in the host lifecycle test fixture before firmware cross-build completion.

## 2026-12-31 — Anchor HTTPD's WAN/L2TP contract after options publication

- Parent `main`: `df3ca93c81bc394d83992aef46590e75a64e04c0`; atomic workflow-checker correction: THIS COMMIT.
- Exact-head HTTPD security run `52926857262` failed in its embedded Python source-contract step. It selected `launch_phase` from the first `errno = 0;` inside the newly added read-only PPPoE dependency preflight, causing its `l2tp_start` parser to inspect the earlier L2TP stop branch instead of the later daemon launch branch.
- Anchor `launch_phase` after `ppp_options_file_finish(fp, options)`, then select the following L2TP branch. This retains assertions that ownership markers are published before xl2tpd launch and remains stable when new preflight guards add earlier errno resets.
- No production C behavior changed. The exact-head WAN route contract correction from `df3ca93c81bc394d83992aef46590e75a64e04c0` is still in progress; AI handoff on this parent is PASS. No firmware/TRX/hardware result is claimed.

## 2026-12-31 — Anchor multi-WAN rollback contract to the actual launch result

- Parent `main`: `c5ebcbd259222a15b40c30fea7622d7071b3841a`; atomic source-checker correction: THIS COMMIT.
- Exact-head WAN route run `52926431608` passed the shell lifecycle regressions and all earlier C policy tests, then failed in `check_pppoe_mwan_status.py`: its first `if (launch_status != 0)` is now the new read-only dependency-preflight guard, not the later multi-WAN daemon launch failure branch.
- Anchor the rollback-order contract at the actual `mwan.sh` invocation carrying `callback_generation_text`, and search for the subsequent launch-result branch. This keeps the checker focused on partial daemon-start rollback and avoids confusing the pre-teardown guard with launch rollback.
- The clean-boot regression and missing-applet preservation tests both passed in the WAN route log; the PPPoE-MWAN and IPv6 service-type workflows on `df7e5de` also passed. The exact-head AI handoff run on `c5ebcbd` passed after the part-098 rolling log archive.
- No production C/shell behavior changed. Full firmware/TRX and router hardware validation remain unclaimed.

## 2026-12-31 — Rotate the development log (part-098)

- The AI handoff Actions check on `df7e5de97028af4cd1096d66860defe7a9c2e5ab` caught root `dev_log.md` at 121 dated records; the repository contract requires archiving batches of 100 and keeping the newest records in the root.
- Preserved the oldest 100 complete records without editing their content in `docs/dev-log/2026/12/part-098.md`, chronological order; Git blob `6a623f5e6bed6593b2ce24646472fbcecf0a46fc` (119039 UTF-8 bytes). The 21 newest existing records remain in `dev_log.md`.
- This maintenance commit restores the root-window invariant; it does not change product code. Backup `backup/pre-plugin-overhaul-2026-11-14` remains frozen.

## 2026-12-31 — Restore shell test fixture after clean-boot case

- Parent `main`: `a2c7a2aa2f3582caf635a8c34a5f0cc887644a81`; atomic test-fixture correction: THIS COMMIT.
- Exact-head PPPoE-MWAN and WAN-interface-teardown runs showed the new clean-boot preflight case itself passed, but the test harness then attempted to write the next case's options fixture after the intentionally removed `$OPTIONS` directory had not been restored. Restore the directory only after all clean-boot assertions have confirmed preflight did not create it.
- No production source changed. The separate PPPoE and WAN-teardown Actions should be rechecked on this commit.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14` remains `72f4f157a084f8184b9597ca5bf334b8080e5807`; untouched.

## 2026-12-31 — Keep clean-boot dependency preflight independent of /tmp/ppp

- Parent `main`: `229f9f87dc0cd4604d0e1c905344f38353b4c261`; atomic shell/C/test/source-checker/handoff correction: THIS COMMIT.
- Lifecycle ordering review found `ppp_options_directory_ready("/tmp/ppp")` is called by RC only after the old-session stop and callback-generation update. The preceding shell preflight therefore must not require this directory, which may not exist on a clean boot.
- Moved the private-directory guard behind the `--preflight` early exit. Dependency-only mode checks required PATH applets and absolute PPPD only; ordinary startup still validates the private directory before NVRAM/reconciliation. Added a clean-boot regression that removes the test PPP directory and requires preflight to succeed without recreating it or causing side effects.
- Moved C's shell dependency invocation after both regular-executable checks (`/usr/sbin/pppd` and `/usr/bin/mwan.sh`) while keeping it before process stop and callback fencing. Updated source contracts for this complete order.
- Parent `229f9f87dc0cd4604d0e1c905344f38353b4c261` CI exposed the over-escaped printf fixture and a stale VPN source-order offset; both were corrected in `229f9f87dc0cd4604d0e1c905344f38353b4c261`. This clean-boot case still requires exact-head Actions verification.
- No local full shell harness, firmware build, TRX artifact or router validation is claimed.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14` remains `72f4f157a084f8184b9597ca5bf334b8080e5807`; untouched.

## 2026-12-31 — Correct CI regressions for read-only PPPoE-MWAN preflight

- Parent `main`: `df091c8d0cc2949ec44d0f62f4af7c26da2a6aa1`; atomic test/source-checker correction: THIS COMMIT.
- Exact-head Actions exposed two related integration issues. The new shell test wrote literal `\\n` because its fixture format string was over-escaped, so the test falsely reported the preserved options file changed. Corrected both fixture format strings to emit ordinary newlines.
- The new RC preflight inserted an earlier `if (launch_status != 0)` in `launch_wan_pppd_locked`; `check_vpn_server_lifecycle.py` still selected the first such condition when checking the later xl2tpd launch rollback. Its source-order lookup now starts after `safe_start_xl2tpd_locked()`, so it validates the actual daemon-launch failure path instead of the earlier PPPoE dependency preflight.
- Parent `df091c8d0cc2949ec44d0f62f4af7c26da2a6aa1` Actions failures: PPPoE multi-WAN lifecycle (#52925917822) and IPv6 service-type checked-read (#52925917896) both stopped at the same shell regression assertion; VPN server lifecycle (#52925917826) failed the stale source-order checker. No production compile/runtime failure was reported in those logs. This correction's exact-head runs are still pending.
- No local execution of the full test harness is claimed. The correction is limited to the two test format strings and the source-checker search anchor.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14` remains `72f4f157a084f8184b9597ca5bf334b8080e5807`; untouched.

## 2026-12-31 — Preflight PPPoE-MWAN applets before stopping the active WAN

- Parent `main`: `4fe919fe17e24606acc7c802e1b215cb29507dc3`; atomic shell/C/test/checker/log/handoff commit: THIS COMMIT.
- The C caller validates both executable paths, but the shell orchestrator itself discovered missing PATH applets only after RC had stopped the old PPPD set. A damaged image missing `nvram`, `ip`, `ifconfig`, `awk`, or another required command could still strand the WAN.
- Added RC-only `--preflight` mode to `mwan.sh`. It checks the required applet set, absolute PPPD path and private `/tmp/ppp` directory, then exits without checked NVRAM reads, interface changes, launches, or credential cleanup. RC runs it before stopping PPPD or advancing callback generation; ordinary launch repeats full validation.
- Shell regressions assert successful preflight has no side effects and missing `nvram` returns 127 while preserving an old macvlan and its options file. Source checker enforces shell preflight < first NVRAM read and RC preflight < PPPD stop < generation update.
- Parent exact-head `4fe919fe17e24606acc7c802e1b215cb29507dc3`: WAN route #52925379354 PASS, WAN DHCP #52925379369 PASS, Process lifecycle #52925379427 PASS, AI handoff #52925379395 PASS and workflow-size #52925379520 PASS. XY-C1 #52925379335 remained in progress at last poll. Poll this commit's exact-head PPPoE, WAN route, WAN DHCP, Process, AI handoff, XY-C1 and workflow-size runs.
- No local run of this new shell/C integration or full firmware/hardware validation is claimed. Prior generic executable C policy test passed in parent WAN-route Actions.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14` remains `72f4f157a084f8184b9597ca5bf334b8080e5807`; not modified.

## 2026-12-31 — Preflight the PPPoE-MWAN launcher before replacing WAN sessions

- Parent `main`: `2e9742b13c3e25d2652141b181f98f911399d82d`; atomic source/test/checker/workflow/handoff commit: THIS COMMIT.
- Follow-on call-path review found a second destructive gap: the PPPoE-MWAN branch executes the packaged `/usr/bin/mwan.sh`, installed by `trunk/user/pppoe/Makefile`, only after the old PPPD set is stopped and its callback generation is fenced. A missing, non-regular or non-executable helper would therefore still strand the WAN even though PPPD itself is valid.
- Generalized the regular-executable policy and now preflight both `/usr/sbin/pppd` for non-L2TP launches and `/usr/bin/mwan.sh` for PPPoE-MWAN launches before either stop or generation change. The launcher check is conditional on non-L2TP multi-WAN mode; L2TP and single-WAN paths do not gain a new dependency.
- Renamed the policy/test to describe generic WAN PPP executable validation; its GNU89/ASan/UBSan regression exercises executable, non-executable, directory, missing, symlink, NULL and empty paths. The WAN route source contract verifies both checks and their guards precede teardown.
- Previous exact-head `2e9742b13c3e25d2652141b181f98f911399d82d`: WAN DHCP callback #52925121571 PASS; Process lifecycle #52925121556 PASS; WAN route #52925121858 and XY-C1 #52925121800 were still in progress at last poll. This SHA's Actions must be checked independently.
- Full repository checkout/firmware build/hardware test is not available in this connector environment; no such result is claimed. The prior generic-equivalent C policy regression was compiled/run in a temporary host scratch directory with GNU89, Werror, ASan and UBSan.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14` remains `72f4f157a084f8184b9597ca5bf334b8080e5807`; it was not modified.

## 2026-12-31 — Preflight PPPD before replacing an existing WAN session

- Parent `main`: `2910848e1c9117eea405839cada7db3ec85d4e37`; atomic source/test/checker/workflow/handoff commit: THIS COMMIT.
- End-to-end lifecycle review found the absolute PPPD guard in `mwan.sh` was only local to the shell helper: RC had already stopped the current PPPD set and advanced its callback generation before executing that helper. A missing binary or an executable directory therefore still destroyed the old working WAN session before returning a launch error.
- Added a shared C preflight policy matching the helper's `-f` plus `-x` contract (including normal symlink dereference). Every non-L2TP WAN PPP start now validates `/usr/sbin/pppd` after read-only option snapshot validation but before any prior-session stop or callback-generation change. The shell helper keeps its own last-moment check; cleanup-only still does not require PPPD.
- Added GNU89/ASan/UBSan regression coverage for executable, non-executable, directory, missing, symlink, NULL and empty paths. The WAN route workflow compiles/runs it; the PPPoE-MWAN source checker verifies RC preflight ordering against stop/fence and requires the regression label.
- No local checkout/test execution was available in this connector session. Exact-head Actions for THIS COMMIT are PENDING until queried; no compiler, firmware/TRX or hardware result is claimed.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14` remains `72f4f157a084f8184b9597ca5bf334b8080e5807`; it was not modified. Continue with another independent PPPoE-MWAN lifecycle edge after exact-head CI.

## 2026-12-31 — Repair PPPD checker condition syntax before exact-head validation

- Parent `main`: `849b8022f21921dcc34e9aefe68096c26f4f205a`; checker/docs repair commit: THIS COMMIT.
- Final source inspection caught a malformed comma in the new `scripts/check_pppoe_mwan_status.py` `require(...)` condition: the non-regular-path test assertion had been placed after the argument separator instead of inside the boolean condition. Corrected the condition so all three PPPD regression labels are checked in one expression.
- The production `-f` plus `-x` preflight and both new shell scenarios are unchanged. Exact-head Actions for THIS COMMIT must verify checker syntax and all PPPoE paths. Parent `849b802...` runs were queued at last poll, so no failure is attributed to an observed CI result; this repair is made before their final result is known.
- Exact parent `2a2b45087791eed3740fe52c36707062bf79e764` passed PPPoE #52922148773, WAN DHCP #52922148850, WAN route #52922148744, Process #52922148908 and AI handoff #52922148819. XY-C1 #52922148788 remained `in_progress` at last poll.

## 2026-12-31 — Require PPPD path to be a regular executable file

- Parent `main`: `2a2b45087791eed3740fe52c36707062bf79e764`; atomic source/test/checker/checkpoint commit: THIS COMMIT.
- Tightened the normal-start preflight from `-x` alone to `-f && -x`. POSIX `test -x` also returns true for an executable directory, which is not a runnable PPPD program; that corrupted path could otherwise pass preflight and fail only after old PPP state was removed.
- Added a regression with an executable directory at the substituted PPPD path. It requires status 127 and preservation of old macvlan/options state with no NVRAM or launch/network operations. The existing absent-file regression and cleanup-only-without-PPPD regression remain.
- Updated the source-contract checker to require both regular-file and executable checks plus the new test. Exact-head PPPoE, WAN DHCP, WAN route, Process, XY-C1 and documentation Actions for THIS COMMIT must be checked.
- Parent `2a2b45087791eed3740fe52c36707062bf79e764` exact-head results: PPPoE multi-WAN #52922148773 PASS (includes both missing-PPPD and cleanup-only-without-PPPD tests); WAN DHCP #52922148850 PASS; WAN route #52922148744 PASS; Process inventory #52922148908 PASS; AI handoff #52922148819 PASS. XY-C1 #52922148788 was still `in_progress`; other non-PPPoE workflows were still running. On parent `c92cb0a...`, PPPoE/WAN DHCP/WAN route failed only on the malformed test fixture newline (the source preflight itself was not implicated); corrected fixture SHA `2a2b450...` passed all three.
- No local shell test or firmware build is claimed.

## 2026-12-31 — Correct PPPD preflight test fixture and cover cleanup-only without PPPD

- Parent `main`: `c92cb0aed8619aac389f4ce658aeaba3f71e697e`; test/checker/docs commit: THIS COMMIT.
- Review of the newly added fixture caught an escaped-format typo: its `printf` format contained two literal backslashes, so the preserved options-file content comparison would fail even though the production preflight was correct. Corrected the fixture to write a real newline.
- Extended the same regression to prove cleanup-only mode continues to work while the PPPD executable is absent: it removes the already-stopped session's managed macvlan and credential file, performs no NVRAM read and does not try to launch PPPD. The executable is restored before later test cases.
- Strengthened the source-contract checker to require both normal-start preflight and cleanup-only independence assertions.
- Exact-head Actions for prior SHA `c92cb0a...` were queued at last poll: PPPoE multi-WAN #52922015206, WAN DHCP #52922015248, WAN route #52922015383, XY-C1 #52922015285, Process #52922015284, AI handoff #52922015260. Recheck those exact runs for their outcome; this fixture correction will be exercised on the next main SHA. No local test/build or hardware result is claimed.

## 2026-12-31 — Preflight the absolute PPPD executable before PPPoE-MWAN state cleanup

- Parent `main`: `8beec75e1c11f5de2a8229ba9bb444472c884c55`; atomic source/test/checker/checkpoint commit: THIS COMMIT.
- The normal multi-WAN startup path checked PATH applets but did not validate its actual absolute launch target `/usr/sbin/pppd` until after old macvlan interfaces and credential-bearing options files had already been removed and replacements created. If the firmware image lacked an executable PPPD, the first launch returned 127 only after destructive reconciliation.
- Added an explicit `-x /usr/sbin/pppd` preflight after the cleanup-only early return and required-applet validation, but before NVRAM reads and old-state cleanup. Cleanup-only mode intentionally remains independent of PPPD because its contract is to run after PPPD has already been stopped.
- Regression renames the fixture's substituted absolute PPPD target, verifies status 127, no command/NVRAM operations, and preservation of an existing macvlan plus credential file; the executable is restored before subsequent cases.
- Added a source-contract check proving normal startup order and preserving cleanup-only independence. The exact-head Actions for THIS COMMIT must be checked; no local shell test/build or hardware result is claimed.

## 2026-12-31 — Update PPPoE-MWAN lifecycle checker for fail-closed peer probe regression

- Parent `main`: `6f32c20c14dd916628ab61b5586be75112dafa29`; checker-only commit: THIS COMMIT.
- Exact-head WAN route operation run #52921607215 failed at `scripts/check_pppoe_mwan_status.py`, after the updated consolidated PPPoE peer-probe regression itself passed. The checker still demanded the previous test label `PPPoE-MWAN reports ifconfig errors ...`, which belonged to the removed duplicate case. The retained regression now has a stronger name and asserts independent ppp1 probing, first-error propagation and zero route/rule/firewall publication.
- Updated the source-contract checker to require the new regression label and explicitly assert that the `MWAN_STATUS` inventory guard follows the full probe loop and precedes the first private route publication, refreshes the route cache and exits with the first probe status.
- No production behavior changed. The exact-head WAN route Actions for THIS COMMIT and the pending XY-C1 firmware validation on the previous SHA must be checked. No local test or firmware result is claimed.

## 2026-12-31 — Remove duplicate PPPoE-MWAN assertion that expected partial policy after probe failure

- Parent main: `787f0a905c54883ab1f1f17414b445cdb42b2416`; resulting test/checkpoint commit: THIS COMMIT.
- Exact-head PPPoE multi-WAN lifecycle run #52921333389 and WAN DHCP callback run #52921333261 both reached the new regression and all preceding checks passed, then failed in a second, older duplicate `FAIL_PPP0` scenario at the bottom of `detect_status.sh`. That duplicate still expected PPP1's address to appear in route-policy logs when PPP0's interface probe failed, contradicting the newly-required fail-closed behavior.
- The earlier consolidated `FAIL_PPP0` regression in the same test file passed on both runs: PPP1 was probed independently, error 44 was preserved, and no private tables, selectors, routes or firewall rules were published. Removed only the obsolete duplicate failure-case and duplicate absent-PPP1 case; no production code changed.
- The separate PPP callback identity C regression, PPPoE-MWAN lifecycle shell tests, and preceding detect-status cases passed on the failed run. Re-run exact-head Actions for THIS COMMIT; do not treat the parent failures as a production-source regression.
- Process inventory/lifecycle #52921333260 was still in progress on `787f0a905c54883ab1f1f17414b445cdb42b2416`; predecessor checker fix #52921123950 was also pending. XY-C1 #52921333204 remained in progress on current main. No local shell test/build or hardware result is claimed.

## 2026-12-31 — Correct VIPTV stop-helper definition anchor in Process lifecycle checker

- Parent `main`: `ada32085d5f402a435a9b1e801084b94ba54184b`; checker-only commit: `6e9b3967af3d13a37a9aab2fd482561c8c9a05fd`.
- Exact-head Process inventory/lifecycle run #52920605822 on the parent failed at the final source-contract assertion after C regression/build steps had passed. The definition signature matched the forward declaration as a substring; the checker now requires the function-opening brace in the definition anchor, distinguishing the real definition from the prototype.
- This commit changed only `scripts/check_process_lifecycle_integration.py`; the subsequent exact-head Process run #52921123950 and HTTPD #52921123900 were `in_progress` at last poll. LLTD #52921123936 and Service lifecycle ESRCH #52921123941 passed.
- No production C change. No local checkout or test runtime was available; exact-head Actions remain the validation source.

## 2026-12-31 — Fail closed on incomplete PPPoE-MWAN peer inventory

- Parent `main`: `6e9b3967af3d13a37a9aab2fd482561c8c9a05fd`; resulting atomic source/test/checkpoint commit: THIS COMMIT.
- Root cause: while collecting PPP local addresses, `mwan_get_ppp_ipv4()` records an error if a PPP interface still exists in sysfs but `ifconfig` fails. The loop deliberately probes later peers, but the script previously proceeded to install all discovered private tables, fwmark rules and firewall classifiers/NAT before a final `MWAN_STATUS` check rolled the newly published policy back. This briefly exposed a partial policy from an incomplete peer snapshot.
- Fix: keep probing independent peers, then check `MWAN_STATUS` immediately after the inventory loop. If any still-present peer was unreadable, refresh the route cache and exit with the first error before publishing any new route, selector, classifier or NAT rule.
- Regression: the `FAIL_PPP0` fixture now proves PPP1 is still probed, the original ifconfig error is returned, no private route table/fwmark selector is written, and no route/iptables policy-add command is issued.
- The existing WAN DHCP callback workflow path filters already include `detect.sh` and `tests/detect_status.sh`, and its job runs `bash trunk/user/pppoe/tests/detect_status.sh`; no workflow file change was needed.
- The exact-head Actions for THIS COMMIT must be checked. At the last poll, Process checker repair #52921123950 and HTTPD #52921123900 for parent `6e9b3967...` were pending; DBEF source's XY-C1 #52920519113 and DBDC #52920519099 were also pending. No local shell test, firmware build, TRX/artifact, or hardware test is claimed.

## 2026-12-31 — Continue PPPoE-MWAN audit and reconcile NVRAM Actions

- Continuity parent `main`: `cdce75fcdb4eca4cd2bf42c9140d491e65bfb3f1`; production source remains `a9e8c71fe15a44ed92b7652332ba5fd1ceaf5df7`.
- Rechecked exact-source Actions: NVRAM transaction boundary audit #52919387238 is now completed SUCCESS (24/24 steps, including legacy migration preflight, checked-get CLI, ioctl/close/errno, descriptor CLOEXEC, value-cache erasure, concurrent commit snapshot order, unlocked snapshot and flash rehash/rollback). Earlier exact-source WAN DHCP callback #52919387239, Process inventory #52919387180, HTTPD #52919387173, AP/router #52919387188, workflow-size #52919387226 and AI handoff #52919387248 are PASS.
- XY-C1 Firmware Validation #52919387179 and Wireless DBDC production cross-build #52919387121 remain `in_progress` at this checkpoint on the same source SHA. No failure observed; recheck before making firmware/DBDC claims.
- Read-only continuation through PPPoE-MWAN `detect.sh`, `mwan.sh` and RC `net_ppp.c`: verified owner-tagged lock identity/reclamation, bounded wait, exact iptables comment ownership, safe iptables-save tokenization, reserved policy route-table discovery and flush-before-selector-delete, failure-preserving cleanup/retry, staging/permission checks for options.wanN, callback generation fence before partial PPPD termination, PID-file/argv[2] process identity. Existing tests already exercise many rollback and error cases. No new source defect was established; no product code or tests were changed.
- No local checkout was available, so no standalone shell/C tests or local build were run. Do not conflate Actions jobs with local build or hardware validation. Backup branch remained untouched.
- Next: poll the two still-running exact-source Actions, then continue the PPPoE-MWAN callback/lifecycle and remaining launch/cleanup failure-boundary review. Change code only for a concrete defect with a focused regression.

## 2026-12-31 — Reject non-unicast PPP IPCP WAN endpoints

- Production parent: `c7eeb05926f126eb1073b329cf5309f68241c372`.
- Source commit: `a9e8c71fe15a44ed92b7652332ba5fd1ceaf5df7` (`fix(ppp): reject non-unicast IPCP WAN endpoints`).
- Root cause: `ppp_wan_ipup_apply_address()` previously accepted any canonical nonzero IPv4 literal for local and peer IPCP endpoints. Because these values are installed on the WAN interface and published to NVRAM before route setup, class-zero, loopback, multicast and class-E addresses could become live WAN endpoints.
- Fix: require `wan_ipv4_literal_is_usable_unicast()` for both local and remote IPCP addresses. This reuses the existing shared WAN endpoint contract and preserves private/link-local unicast.
- Regression: test both local and peer positions for `0.1.2.3`, `127.0.0.1`, `224.0.0.1`, `240.0.0.1`, and `255.255.255.255`; each must return `EINVAL` without applying or publishing. Add a positive link-local case.
- Workflow contract updated to require the unicast guard and all regression vectors. Exact-source WAN DHCP callback run #52919387239 PASS; the PPP IPv4 callback publication compile/run step passed. The whole WAN DHCP callback job succeeded.
- Additional exact-source Actions: HTTPD #52919387173, Process inventory #52919387180, workflow-size #52919387226, AP/router #52919387188, and AI handoff #52919387248 PASS. XY-C1 #52919387179, Wireless DBDC #52919387121, and NVRAM audit #52919387238 remained IN_PROGRESS at log time.
- No local build, XY-C1 Build/TRX/artifact result, MIPS runtime or hardware/router test is claimed. No change to the frozen backup branch.
- Next source task: continue PPPoE-MWAN/multi-WAN review from this committed baseline, without reopening the now-fixed IPCP validation slice.

## 2026-12-31 — Reconcile Process Actions and continue Firewall/NAT source audit

- Parent `main` SHA: `b449a6c82704f5d6653349dce502726d2c9d003c`; resulting commit: THIS COMMIT (continuity-only).
- Exact push-triggered Actions for the parent SHA: 12 runs; 12/12 completed SUCCESS. Process inventory/lifecycle #52917306206 completed SUCCESS. Per-run states:
- MiniUPnP options parser whitespace and pointer safety #52917306241: completed/success
- Service lifecycle ESRCH race regression #52917306277: completed/success
- MiniUPnP UDP datagram receive framing regression #52917306294: completed/success
- MiniUPnP SSDP M-SEARCH header bounds regression #52917306198: completed/success
- LLTD daemon lifecycle stability regression #52917306231: completed/success
- MiniUPnP select descriptor bounds regression #52917306295: completed/success
- AI handoff documentation contract #52917306209: completed/success
- MiniUPnP NFQUEUE SSDP packet framing regression #52917306244: completed/success
- 802.1x event-loop, descriptor and RADIUS safety #52917306329: completed/success
- MiniUPnP network and lease text input safety #52917306341: completed/success
- HTTPD Authentication and Security Regression #52917306228: completed/success
- Process inventory and lifecycle fail-closed regression #52917306206: completed/success
- The prior handoff described the Process checker as pending and referenced the earlier 11 PASS / 1 FAIL state on `05271a1015ab44d2748a5fcf08e4ca02d6f5cd2d`. The checker correction was already committed as `b449a6c82704f5d6653349dce502726d2c9d003c`; its exact-head Actions are now fully reconciled.
- Reviewed the firewall restore transaction state machine, table snapshot fd helpers, private rule-file lifecycle, staged privileged hook copy/cleanup registry, lifecycle lock and rp_filter compare/restore boundary. Files inspected include `firewall_ex.c`, `firewall_restore_transaction.h`, `firewall_snapshot_file.h`, `firewall_rule_file.h`, `firewall_hook_file.h`, `firewall_lifecycle_lock.h`, and the rp_filter policy/test/checker. No new production defect was confirmed. No production source or regression file was changed.
- No local C tests or build were run in this session because no checkout/runtime is available. Do not infer local host, MIPS, TRX, artifact, or router/hardware validation from Actions on this parent SHA.
- Backup `backup/pre-plugin-overhaul-2026-11-14` remains frozen at `72f4f157a084f8184b9597ca5bf334b8080e5807`; no backup or PR changes.
- Next: continue the Firewall/NAT/Netfilter review by validating the actual sequencing and callers for boot-time standalone default table restores versus the locked full rebuild path; only change code if a concrete concurrency or lifecycle defect is established. Then proceed to other independent partial source-backed work.

## 2026-12-31 — Align process integration guard with interface-scoped DHCP teardown

- Parent `main` SHA: `05271a1015ab44d2748a5fcf08e4ca02d6f5cd2d`; resulting commit: THIS COMMIT.
- Exact-head Actions for `05271a1015ab44d2748a5fcf08e4ca02d6f5cd2d`: 11 PASS, 1 FAIL. Process inventory/lifecycle #52916663759 completed 131 preceding steps, including shared PID-file regression builds/tests and process lifecycle fail-closed checks, then failed at `scripts/check_process_lifecycle_integration.py:2793`.
- The sole failure was a stale integration assertion for legacy name-only DHCP signal/stop calls. Current `stop_wan_locked()` correctly scopes WAN and IPTV DHCP clients separately to `man_ifname` and `viptv_ifname`, waits 300 ms for deconfig cleanup, then performs argv[2]-scoped stops before stopping ordinary WAN daemons. The helper `stop_udhcpc_pidfile(path, expected_ifname)` applies the same interface identity to RELEASE and termination.
- Ported the already passing WAN teardown contract from `scripts/check_lan_dhcp_deconfig.py` into the Process integration checker, retaining strict call ordering and explicit rejection of generic name-only calls. No product source changed.
- All other 11 exact-head workflows on `05271a1015ab44d2748a5fcf08e4ca02d6f5cd2d` passed. This new checker-only commit must be validated on its own exact-head Actions. No local checkout/compile is available; no local firmware build, TRX artifact or hardware/router test is claimed.
- Next: inspect exact-head Process inventory/lifecycle and all related Actions for THIS commit; fix any further log-backed assertion mismatch without weakening interface/PID identity requirements.

## 2026-12-31 — Update shared PID batch source integration for separate argv2 revalidation

- Parent main SHA: a2d5ce46a4c0ac9efe4323bbed8917e841dbe9ef; resulting commit: THIS COMMIT.
- Exact-head results for 0a0ff2b5a82b07aa93021c22119cccda0e61f14b: 10 PASS, 2 FAIL, no pending. VPN lifecycle #52916146529 failed its final source assertion because the extracted C function body excludes the signature; fixed and exact SHA a2d5ce46a4c0ac9efe4323bbed8917e841dbe9ef VPN lifecycle #52916348926 PASS. HTTPD #52916146235 PASS.
- Process lifecycle #52916146429 compiled and passed every C regression, then failed scripts/check_process_lifecycle_integration.py:1397: the integration checker still expected exactly two substring occurrences of state=ops?. The new argv[2] revalidation assignment adds a third occurrence while the two procfs inventory scan assignments are unchanged.
- Updated the integration checker to count only raw source lines whose left-trimmed text begins with state = ops ?, requiring exactly two, and independently require one validation_state = ops ?. All existing inventory scan, ENOENT refresh, PID-file recheck and absence-confirmation ordering constraints remain in place.
- This is checker-only; no production behavior changes. The new exact-head Process lifecycle run for THIS commit must validate the source integration contract. No local checkout or compilation is available; no firmware/TRX or hardware test is claimed.
- Next: inspect exact-head Process lifecycle and related workflows for THIS commit. If another assertion fails, use the job log and preserve the lifecycle invariants.

## 2026-12-31 — Check VPN batch API declaration in the complete source file

- Parent `main` SHA: `0a0ff2b5a82b07aa93021c22119cccda0e61f14b`; resulting commit: THIS COMMIT.
- Exact-head Actions for `0a0ff2b5a82b07aa93021c22119cccda0e61f14b` at last poll: 9 PASS, 1 FAIL, 2 PENDING. VPN server lifecycle #52916146529 failed only at the final Multi-WAN batch validator assertion; its OpenVPN/PPTP and direct WAN PPP identity/rollback tests all passed. Process lifecycle #52916146429 and HTTPD authentication #52916146235 were still IN_PROGRESS.
- Root cause is in the checker, not production: `body()` deliberately returns only the contents inside a C function's braces, excluding its signature. The checker looked for the `expected_argv2[]` parameter declaration inside `pidfile_batch`, so it could never match. Changed that one declaration-presence check to search the complete `process_pidfile` source file, while all implementation checks remain against the extracted batch body.
- No product code changed. The earlier Multi-WAN fake-proc regression remains PASS on exact production SHA `83fd5f7`; this source-contract correction needs its own exact-head Actions validation.
- Next: inspect exact-head VPN and Process lifecycle runs for THIS commit; then repair only further log-backed assertion mismatches.

## 2026-12-31 — Distinguish batch scan assignment from argv2 revalidation in source guards

- Parent `main` SHA: `be34f74cbce6981c782df31e1cf1255392dbdab1`; resulting commit: THIS COMMIT.
- Exact-head Actions for `f1fe9171fb834d016f3b1867f511e59d9a376587` completed 13/13 workflows: 11 PASS and 2 FAIL. WAN DHCP callback #52915856792 PASS; unrelated 802.1X, HTTPD, MiniUPnP, docs and workflow-size checks also passed.
- Process lifecycle fail-closed #52915856831 compiled and passed its preceding C regressions, then failed the workflow assertion for `batch.count("state = ops ?") == 3`. The source checker’s raw substring accounting is ambiguous because `validation_state = ops ?` contains the suffix `state = ops ?`; the intended invariant is two actual scan assignments and one separate argv[2] identity revalidation.
- VPN server lifecycle #52915856915 passed its OpenVPN, PPTP and WAN PPP identity/rollback checks, then failed a related compacted-string assertion expecting only two occurrences of `state=ops?`. The validation assignment is a third substring occurrence, not a third scan.
- Replaced both fragile substring counts with line-based checks requiring exactly two lines whose left-trimmed text begins with `state = ops ?`, and separately require exactly one `validation_state = ops ?`. Existing assertions for two initial ordinary scans, three instrumented inventory scans, one ENOENT refresh, and scan/recheck ordering remain intact.
- This is checker-only; production C is unchanged. Exact-head Actions for THIS commit must validate it. No local checkout or compilation is available; no firmware build, artifact or router test is claimed.
- Next: inspect exact-head Process lifecycle and VPN lifecycle runs for THIS commit; then address any further concrete log-backed failures without weakening the inventory/identity invariants.

