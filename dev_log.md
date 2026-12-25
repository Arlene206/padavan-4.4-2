## 2026-12-25 — Extract the 802.1X reload implementation instead of its prototype

- Exact Actions on main `86c8c40c829325572c72a5a32ecddb143dc06100`: the RADIUS transaction regression and deferred-signal/FD-set regressions passed; the source checker failed at `AUTH_RELOAD_WRAPPER` because it selected the earlier forward declaration of `auth_reload_configuration()` and then extracted the wrong brace block. The actual definition is later in `rtdot1x.c` and invokes `auth_config_reload_with_rollback()`.
- Replaced first-occurrence extraction with `RTO.rindex()` so the contract inspects the implementation body. This is checker-only; runtime RADIUS reload logic and tests are unchanged.
- The XY-C1 source build on `244b7d285e1412d4962629e69b74206be1e05688` remains IN_PROGRESS at Build XY-C1; TRX verification and artifact upload are pending. This build SHA includes both transactional reload entry points. L3 remains unverified until all three steps pass on that exact SHA; L4 remains NOT VERIFIED.

## 2026-12-26 — Remove obsolete global RADIUS teardown call-count assertion

- Exact Actions for checker follow-up `863d3e88699943b26e80e3e6ad7605e6cc2ef275`: all GNU89/Werror/ASan/UBSan tests passed, and the source checker passed its deferred-signal/FD_SET and RADIUS UDP prefix contracts. It then failed only on a leftover global count assertion requiring exactly three direct `Radius_client_clear(rtapd)` occurrences.
- The second live reload path is now transactional too: direct RADIUS teardown in both handlers is delegated to the typed callback; on current source there is one unrelated direct legacy call plus one adapter call using `Radius_client_clear((rtapd *)context)`. The checker already inspects both reload bodies to prohibit direct lifecycle calls, and verifies the adapter itself contains the RADIUS clear. The global count has no additional coverage value and is brittle to call-site refactors, so removed it rather than replacing it with another magic count.
- Exact XY-C1 run for source commit `244b7d285e1412d4962629e69b74206be1e05688`, `51863924028`, remained in Build XY-C1 at the last poll; TRX and artifact upload pending. That source includes both transactional reload entry points and requires a fresh full build. L3 remains NOT VERIFIED for this RADIUS source; L4 remains NOT VERIFIED.

## 2026-12-26 — Anchor 802.1X reload contract to the function definition, not its prototype

- Exact 802.1X Actions on source/checker commit `244b7d285e1412d4962629e69b74206be1e05688` passed the complete GNU89/Werror/ASan/UBSan regression suite, including the new transactional RADIUS reload test, then failed in the source checker at `auth_config_reload_with_rollback(` not found in `reload_wrapper`.
- The source change correctly added a forward declaration before the earlier driver-triggered handler. The checker helper `body(source, marker)` uses the first marker occurrence and then searches forward for the next opening brace, so it matched the prototype rather than the later function definition. Updated the checker to slice from the last exact function marker (`RTO.rindex`) before extracting the wrapper body. Production source and runtime semantics are unchanged by this checker-only follow-up.
- The new source commit `244b7d2` now routes both signal and driver internal-command reloads through the common rollback transaction; the exact-head XY-C1 build for that source SHA was in dependency setup at the last poll, with Build/TRX/artifact still pending. Exact-head 802.1X contract must pass on this checker follow-up. L3 for the RADIUS fixes remains NOT VERIFIED; L4 remains NOT VERIFIED.

## 2026-12-26 — Route driver-triggered 802.1X reload through transactional RADIUS rollback

- Exact-head Actions for checker commit `13d01514e2c12fb2530e6dc86fbdb818b0f464e2` ran all RADIUS and event-loop GNU89/Werror/ASan/UBSan regressions successfully, then failed in the source checker at the old `Handle_reload_config()` ordering assertion.
- Inspection established this was not dead code: `Handle_read()` dispatches the driver's `DOT1X_RELOAD_CONFIG` internal command to `Handle_reload_config(rtapd)`. Unlike signal-driven `Handle_usr1()`, that second live reload path still cleared RADIUS, freed the active `rtapd->conf`, and installed the candidate before checking whether `Radius_client_init()` succeeded. A candidate initialization failure therefore left the driver-triggered path with no active RADIUS configuration and no rollback.
- Reworked `Handle_reload_config()` to call the shared `auth_reload_configuration()` transaction. It releases a candidate only on pre-adoption INVALID, returns safely when the previous config was restored or rollback failed, and logs the active socket set only after the candidate is fully initialized. The checker now verifies the internal-command dispatch and enforces that both signal- and driver-triggered reload entry points delegate lifecycle ownership to the same rollback-safe helper.
- The `13d0151` source checker run had no C test failures; this is a second-path runtime source correction and requires exact-head Actions plus a fresh XY-C1 firmware build. The older PPP-only source commit `64b75c1` is already fully built/TRX-verified/artifacted; that result does not validate these RADIUS changes. L3 for the RADIUS reload remains NOT VERIFIED; L4 remains NOT VERIFIED.

## 2026-12-26 — Update 802.1X RADIUS clear-count contract for adapter refactor

- Exact `cf8b6837c1ac1042a2bd8c1eb681dd24c58a58b7` umbrella Actions run `51863409588` re-ran every GNU89/Werror/ASan/UBSan test successfully, including the transactional RADIUS reload, event-loop signal/FD safety, retry timer, RADIUS bounds, MPPE and frame tests. The source contract then stopped at the old hardcoded `RTO.count("Radius_client_clear(rtapd);") == 5` assertion.
- The transaction moved two direct signal-handler teardown calls behind the typed `auth_reload_clear_radius(void *context)` adapter, where the call is deliberately cast as `Radius_client_clear((rtapd *)context)`; the remaining direct production call sites now correctly total three. Updated the source contract from five to three; adapter wiring is separately asserted. No C source/runtime behavior changed.
- The exact XY-C1 build for RADIUS source SHA `ad2236087c3ca00826348c713d420df9917cce22` remains in progress at the last poll (`51863064248`, job `160342319839`, Build XY-C1 running; TRX/artifact pending). The previous independent PPP C-source SHA `64b75c1` already has a full XY-C1 Build/TRX/artifact PASS. Do not transfer that result to the newer RADIUS source.
- This checker-only fix requires exact-head 802.1X Actions. L3 for `ad223` remains NOT VERIFIED until its production build, TRX and artifact pass on that exact SHA; L4 remains NOT VERIFIED.

## 2026-12-26 — Allow freeing an unadopted 802.1X reload candidate

- The callback-aware checker correction on `e25aeaa16bf26cfaecc3c72f5a7239b73cce1838` re-ran the transactional RADIUS unit test successfully, then stopped at the new negative assertion for direct `Config_free()` calls inside `Handle_usr1()`.
- Inspection of the exact handler showed the remaining call is only `Config_free(newconf)` on the `AUTH_CONFIG_RELOAD_INVALID` path, where the candidate was rejected before adoption. That free is required to avoid leaking the unadopted candidate; it does not free the active `rtapd->conf` and does not bypass rollback. Narrowed the contract to forbid direct active-config free and direct RADIUS/station lifecycle operations, while explicitly requiring release of this rejected candidate. Production C code remains unchanged.
- The ad223 transactional test, event-loop test, retry-timer policy, Radius bounds tests and frame bounds tests all passed before the checker assertion. The e25 checker-only follow-up is pending exact-head Actions. The XY-C1 build for source SHA ad223 is independently still pending at its last observation; L3 for the RADIUS change remains NOT VERIFIED. The earlier XY-C1 full Build/TRX/artifact pipeline on 64b source SHA passed. L4 remains NOT VERIFIED.

## 2026-12-26 — Align 802.1X reload source contract with transactional callbacks

- Exact Actions for source commit `ad2236087c3ca00826348c713d420df9917cce22`: the new GNU89/Werror/ASan/UBSan transactional RADIUS reload regression compiled and PASSed. The umbrella 802.1x workflow then failed only in `scripts/check_rtdot1x_eloop_safety.py` at the pre-existing assertion block which still expected `Radius_client_clear()`, `Config_free()`, `Apd_free_stas()` and `Radius_client_init()` to be called directly inside `Handle_usr1()`.
- The production fix intentionally delegates those operations to `auth_reload_configuration()` and its typed callback adapters so candidate/previous config ownership is transactional. Updated the source contract to verify the wrapper call and status handling in the signal callback, and separately assert each underlying production operation is wired through its corresponding callback. No runtime source or test behavior changed in this checker-only correction.
- The XY-C1 production build attached to source commit `64b75c14610aadd6b00e61d90b49a3f4ae4004cc` (run `51861851772`, job `160338439764`) has now completed Build, TRX verification and artifact upload PASS. That exact SHA includes the VPN PPP rollback-grace prototype fix. This closes the pending XY-C1 build gate for that source SHA; this does not yet validate later unrelated 802.1X reload changes on `ad223`.
- The `ad223` XY-C1 job `51863064248` was still in dependency installation / pre-build at the last poll. Exact-head CI for this checker correction and the `ad223` firmware build remain to be checked. L3 is verified only for `64b75c1`; L4 physical-router validation remains NOT VERIFIED.

## 2026-12-26 — Make RADIUS configuration reload transactional

- Confirmed a runtime 802.1X reload failure path in `trunk/user/802.1x/src/rtdot1x.c`: `Handle_usr1()` closed the active RADIUS sockets/timer, immediately freed the active configuration, installed the candidate and freed all stations; if `Radius_client_init()` then failed, it cleared the partial candidate and returned while the long-running authenticator remained alive with no initialized RADIUS client and no previous configuration to restore.
- Added a reusable transactional reload policy. It keeps the old config alive, clears the old RADIUS runtime and sessions, attempts the candidate, and on candidate failure clears partial state and reinitializes the old config before freeing the candidate. A successful restore preserves service while reporting the rejected candidate; if both initializations fail, it terminates the event loop and makes the daemon exit nonzero rather than continue in a broken state.
- Added GNU89/ASan/UBSan regression coverage for candidate success, candidate failure with successful restore, double failure, ownership/free order, preserved errors and invalid inputs. The local standalone test was compiled with `-Wall -Wextra -Werror -fsanitize=address,undefined` and passed. Integrated the test and source contract into `rtdot1x-eloop-safety.yml`; the XY-C1 workflow already includes the complete `trunk/user/802.1x/**` tree.
- Full firmware compile and the integrated workflow for THIS atomic commit are pending. The separate XY-C1 build on source-fix SHA `64b75c14610aadd6b00e61d90b49a3f4ae4004cc` was still in progress at the last poll; build/TRX/artifact status remains unverified, and L3/L4 remain NOT VERIFIED.

## 2026-12-26 — Correct VPN client source-check string escaping

- Review of the exact diff for `64b75c14610aadd6b00e61d90b49a3f4ae4004cc` caught that the new Python contract encoded newline/tab matchers as double-escaped text. It would compare literal backslash sequences instead of matching the C declaration, causing the source checker to fail before validating the forward declaration.
- Corrected the matcher text to use Python's single-escape `\\n` and `\\t` literals. The production forward declaration in `vpn_client.c` is unchanged. The preceding exact-main VPN server checker correction on `a89d304` completed all 10 attached workflows successfully, including VPN server lifecycle and AI handoff documentation.
- This checker-only correction is included with the log and handoff in one atomic main commit (THIS COMMIT). Full checkout/source-check execution is unavailable in this runtime; require the exact-head VPN client contract and fresh XY-C1/DBDC target builds before closing the compile issue. L3/L4 remain NOT VERIFIED.

## 2026-12-26 — Declare the VPN client PPP rollback-grace callback before use

- Exact XY-C1 run `51860876346` failed its production MIPS build, and DBDC run `51860876455` failed both MT7615 and MT7915 board builds. The first fatal compiler diagnostic in both logs was `vpn_client.c:879:29: error: 'vpn_client_pppd_start_rollback_with_grace' undeclared`. The callback existed later in the same file (around line 977), but only the non-grace callback had a forward declaration before `start_vpn_client_locked()`.
- Added the missing static forward declaration before the startup function and strengthened the already-invoked `scripts/check_vpn_client_pppd_start.py` contract to require that declaration before the callback's first use and verify that the later wrapper still uses the shared bounded detached-daemon rollback helper. No behavior or cleanup policy was changed.
- The exact builds did not reach TRX verification or artifact upload; L3 remains NOT VERIFIED for `e36f15f`. This fix is included with the source contract, log and handoff in one atomic main commit (THIS COMMIT). Local MIPS build and full checkout test are NOT RUN in this runtime; exact-main XY-C1/DBDC Actions must recompile the changed C source.

## 2026-12-26 — Fix VPN server lifecycle checker NameError

- Exact push SHA `e36f15f2ae02ddc0e863bbe50e1eff45bf66326b` completed 58 of 61 workflows successfully; the VPN server lifecycle run `51860876198` failed only when its final source-contract script reached line 2241 and referenced undefined `vpn_server`. The file had already loaded `trunk/user/rc/src/vpn_server.c` into `vpn`.
- Corrected the checker to extract `start_vpn_server_locked()` from the existing `vpn` source buffer. The earlier GNU89/ASan/UBSan OpenVPN rollback, TUN/TAP presence, and dependent VPN policy regressions in that run passed; this is a checker-only fix and does not weaken or remove coverage. No firmware C source changed.
- Local full-checkout execution: NOT RUN (the 94-file checker input tree is not present locally). Exact-head Actions for THIS COMMIT are required. At last inspection, XY-C1 run `51860876346` was building and DBDC run `51860876455` was still in progress; L3 remains NOT VERIFIED until Build, TRX verification and artifact upload all pass on one production SHA. L4 remains NOT VERIFIED.

## 2026-12-26 — Exact-head OpenVPN preflight/rollback CI checkpoint

- Main before this checkpoint: `e36f15f2ae02ddc0e863bbe50e1eff45bf66326b`; backup branch `backup/pre-plugin-overhaul-2026-11-14` unchanged at `72f4f157a084f8184b9597ca5bf334b8080e5807`.
- Exact push Actions:
- Exact push SHA: `e36f15f2ae02ddc0e863bbe50e1eff45bf66326b`
- Workflow count: 61
- PASS (57): AI handoff documentation contract (#51860876135): PASS; OpenVPN PID-file authority regression (#51860876234): PASS; GPIO button daemon startup and press timing stability regression (#51860876162): PASS; MiniUPnP NFQUEUE SSDP packet framing regression (#51860876227): PASS; MiniUPnP SSDP M-SEARCH header bounds regression (#51860875893): PASS; rstats persistence and signal lifecycle stability regression (#51860875899): PASS; MiniUPnP options parser whitespace and pointer safety (#51860876190): PASS; PID 1 mdev hotplug configuration security regression (#51860875830): PASS; Wireless radio state regression (#51860875820): PASS; Adbyby download and dnsmasq configuration stability regression (#51860876199): PASS; NFS daemon start and reload lifecycle regression (#51860876255): PASS; DNS Forwarder launch path stability regression (#51860875900): PASS; DDNSTO lifecycle stability regression (#51860876142): PASS; FRP asynchronous startup lifecycle regression (#51860876240): PASS; HTTPD daemon lifecycle stability (#51860875851): PASS; WAN route operation status regression (#51860875884): PASS; AP/router mode checked-consumer regression (#51860876261): PASS; AliDDNS signed API transport security regression (#51860875868): PASS; IPv6 service-type checked-read regression (#51860875910): PASS; PID 1 notification queue stability regression (#51860876122): PASS; WAN IPv4 connectivity status regression (#51860876396): PASS; OpenVPN client credential staging regression (#51860875877): PASS; USB modem WDM/NDIS physical identity stability (#51860876250): PASS; iNIC signal lifecycle stability regression (#51860876231): PASS; EEPROM MTD exact-read and NAND logical read/write bad-block mapping policy (#51860876330): PASS; PPP options file stability (#51860875887): PASS; DNSMasq split-DNS reload regression (#51860876279): PASS; detect_internet signal lifecycle stability regression (#51860875836): PASS; AliyunDrive WebDAV lifecycle stability regression (#51860876409): PASS; Wireless restart NVRAM marker failure regression (#51860876186): PASS; ZeroTier lifecycle stability regression (#51860876258): PASS; AP-client association status regression (#51860876376): PASS; DNSMasq lifecycle stability regression (#51860876148): PASS; networkmap signal lifecycle stability regression (#51860876169): PASS; LAN bridge and wireless settle wait regression (#51860876150): PASS; 802.1x event-loop, descriptor and RADIUS safety (#51860876406): PASS; detect_link signal lifecycle stability regression (#51860876338): PASS; infosvr packet and signal lifecycle stability regression (#51860876431): PASS; vsftpd configuration publication stability regression (#51860876390): PASS; WAN DHCP callback state stability regression (#51860876284): PASS; AdGuardHome config security regression (#51860876363): PASS; MiniUPnP UDP datagram receive framing regression (#51860876375): PASS; Manual DDNS hostname result failure regression (#51860876379): PASS; Crond daemon lifecycle stability regression (#51860876289): PASS; Telnetd lifecycle serialization regression (#51860876232): PASS; Samba share configuration stability regression (#51860876348): PASS; HTTPD Authentication and Security Regression (#51860876256): PASS; MiniUPnP network and lease text input safety (#51860876369): PASS; miniupnpd atomic configuration publication regression (#51860876435): PASS; Inadyn fail-closed lifecycle regression (#51860876225): PASS; Process lifecycle inventory - e36f15f2ae02ddc0e863bbe50e1eff45bf66326b (#51860876266): PASS; Router mode NVRAM update failure regression (#51860876185): PASS; MiniUPnP select descriptor bounds regression (#51860875857): PASS; Firewall Startup Stability Regression (#51860876412): PASS; watchdog signal lifecycle stability regression (#51860876347): PASS; Process inventory and lifecycle fail-closed regression (#51860875906): PASS; NVRAM transaction boundary audit (#51860876355): PASS
- FAIL (1): VPN server lifecycle stability regression (#51860876198): FAIL
- PENDING (3): USB storage hotplug stability regression (#51860876334): PENDING/in_progress; Wireless DBDC production cross-build (#51860876455): PENDING/in_progress; XY-C1 Firmware Validation (#51860876346): PENDING/in_progress
- Other completed (0): none
- No PASS is inferred for a PENDING or missing workflow. OpenVPN code remains subject to exact-SHA C regression and source-contract validation.
- L3 MIPS/uClibc Build/TRX/artifact and L4 physical-router checks remain NOT VERIFIED unless explicitly completed on this SHA.

## 2026-12-26 — Preserve an existing OpenVPN role during startup rollback

- Follow-up base SHA: `50df3ab32e7c02599bdaf31bb0855333cfa590e4`. Review found that post-launch rollback must never signal a pre-existing same-role OpenVPN process. The server manager also cleared `/tmp/vpns.leases` before checking whether the OpenVPN server was already running.
- Added exact PID-file identity preflight status: ABSENT proceeds, RUNNING returns already-running without touching the process, and UNKNOWN/invalid fails closed. Both direct OpenVPN starters preflight before config, runtime-state or interface mutation.
- Added `openvpn_server_start_preflight()` and invoked it in `start_vpn_server_locked()` before `clear_vpns_lease_file()`, preserving live leases when a server is already active. Added GNU89 regression for ABSENT/RUNNING/UNKNOWN/invalid outcomes and tightened both OpenVPN source-contract checkers.
- No exact-head Actions are available yet for this follow-up SHA. L3 and physical-router L4 are NOT VERIFIED.

## 2026-12-26 — Add launch-scoped OpenVPN late-child rollback grace

- Base main SHA: `e5ab77af571c3119ca0f2c285a70d9b8a802e201`. Audit found OpenVPN startup rollback used two full-inventory ABSENT samples one second apart but never stopped a detached child that appeared after the final sample. A late child could outlive owned interface/script/credential cleanup.
- Added `openvpn_start_rollback_reconcile_with_ops()`: failures before daemon launch retain the two-snapshot no-stop path; after `_eval`, rollback targets only the exact server/client writepid identity and applies the shared one-second/three-pass grace. Existing PID/start-time/argv identity validation remains the only signal authority. Resource cleanup remains gated by ownership plus confirmed absence.
- Added GNU89 regression coverage for late-child second-stop, pre-launch no-stop, sticky UNKNOWN and interrupted wait. Updated both OpenVPN Python source contracts and client-secret workflow dependency filters.
- PPPD client rollback grace run #51859621299 PASS on exact base SHA `e5ab77a`. XY-C1 #51859621175 was IN_PROGRESS at last poll; no L3 or physical-router L4 result is claimed.

## 2026-12-26 06:36 CST — Close the PPPD late-child startup rollback gap

- Base main SHA: `870b1bf4d3552851386beb0babe33c197037c51f`. Audited `kill_services_with_pidfiles()` and `service_lifecycle_stop_targets()`: when the configured PPPD PID file is absent during preflight, the transaction captures no identity and returns STOPPED without a grace wait. A detached pppd that publishes `/var/run/ppp-vpnc.pid` afterward can therefore outlive the one-shot startup rollback.
- `vpn_client_pppd_start_rollback_with_grace()` retains the existing VPN lifecycle lock and strict PID-file identity stop; it applies the shared three-pass, one-second grace checks and repeats the identity-bound stop if a late child appears. UNKNOWN/wait failures fail closed and the original readiness failure remains primary.
- Extended the PPPD GNU89 regression with late-child/second-stop, sticky-UNKNOWN and interrupted-wait cases. Extended the existing VPN workflow's identical push/PR path filters, added ASan/UBSan test execution, and added production callback/source contract checks while retaining the xl2tpd attach coverage.
- USB hotplug umbrella #51859065694 PASS on exact base SHA `870b1bf`. XY-C1 run #51859065752 was IN_PROGRESS on that SHA at last observation; no current PPPD-slice L3 or router L4 validation is claimed.

## 2026-12-26 06:42 CST — Fix the second stale storage rollback checker

- Base main SHA `0744a83d47991bec9d6c6381f9bae9d82abc3a94`. USB hotplug run #51858620903 failed at `scripts/check_storage_safe_remove.py:1318` after all preceding 61 regression/ash/source steps passed. The updated embedded workflow checker itself passed; an independent checker still asserted the old one-shot `stop_daemon()` and immediate inventory scan, with a duplicate stale requirement at line 1450.
- Updated both source-contract blocks to require the shared `detached_daemon_start_rollback_with_grace_ops()`, 1-second/3-pass callback tuple, service stop adapter, complete `process_inventory_scan()` plus `process_snapshot_release()`, wait adapter and preservation of original `start_errno`/status. Existing adjacent contracts and workflow path filters remain intact.
- Exact-main Samba share run #51858620872 PASS; AI handoff #51858620916 PASS; workflow size #51858620889 PASS; hotplug workflow syntax #51858620927 PASS. USB umbrella awaits rerun on this checker-fix commit.
- No production source changed in this checker-only correction. Target MIPS/uClibc firmware, TRX artifact and router L4 are not claimed.

## 2026-12-26 06:36 CST — Repair detached-daemon rollback CI source contracts

- Base main SHA: `8ab27ec0a003be7ee38f03313760b7000664aba0`. This commit updates workflow contracts and handoff/log only; production source is unchanged.
- Samba share run #51858164542 failed on the exact base SHA after both C regression steps passed. Its embedded Python contract used literal backslash+n instead of actual newline escapes in the storage Samba and nmbd/WINS function signatures; corrected both.
- USB hotplug run #51857436140 failed on SHA `a665f9b25d8db3ffc18d3a34ab871cbf560b3eec` because its umbrella checker still required the removed one-shot storage rollback. Replaced those assertions with checks for the generic three-pass helper, stop/scan/wait callbacks, complete snapshot release, grace bounds, fail-closed state and original-error ordering. New exact-base USB run #51858164264 was QUEUED at this checkpoint.
- Focused storage enable #51858164157 and XY-C1 firmware #51858164124 on exact base SHA `8ab27ec` were IN_PROGRESS at last observation. Earlier focused storage run #51857436118 on exact `a665f9b` passed but does not verify this SHA.
- New commit's exact-main CI remains PENDING. L3 MIPS/uClibc firmware/TRX and L4 router validation are NOT VERIFIED.

## 2026-12-25 — Close Samba detached-daemon rollback race

- Both `samba_rollback_failed_daemon_start()` in `services_stor.c` and `samba_rollback_failed_nmbd_start()` in `services_ex.c` stopped the service once and accepted one immediate process-inventory result. A delayed detached Samba/nmbd child could become visible immediately after that ABSENT sample.
- Replaced both one-shot paths with `detached_daemon_start_rollback_with_grace_ops()`: preserve the existing `kill_services(...)` or `stop_nmbd()` stop semantics, take complete inventory snapshots and release them, wait one second between three grace passes, and retry stop when a late child is observed. UNKNOWN/wait failures remain fail-closed, and the original start errno is restored.
- Extended `samba-share-stability.yml` push/PR path filters for the shared helper/test, added GNU89/Werror/ASan/UBSan execution of the generic callback regression, and strengthened its embedded source contract for both Samba rollback call sites.
- Parent main SHA: `a665f9b25d8db3ffc18d3a34ab871cbf560b3eec`. Source/workflow/handoff/log are one atomic commit. Exact-SHA Actions are pending at commit creation; no firmware L3 or router L4 result is claimed.

## 2026-12-25 — Close shared storage-app late-daemon rollback race

- The shared `storage_rollback_failed_start()` helper is used by MiniDLNA, Firefly, Transmission and Aria2 launchers under the documented `storage.lock` caller contract. It previously called one service-specific stop and accepted one immediate process inventory. A detached daemon child becoming visible just after that ABSENT sample could survive a failed start.
- Replaced the one-shot cleanup with `detached_daemon_start_rollback_with_grace_ops()`. A stack-scoped context supplies the service-specific stop callback and daemon name; scan callbacks use complete process inventory and release every temporary snapshot; the wait callback uses the standard service wait. The helper performs the initial stop and three one-second grace scans/re-stops, keeps UNKNOWN fail-closed, and returns the primary start status/errno.
- Extended `storage-service-enable-stability.yml` to compile and execute the shared detached-daemon grace regression under GNU89, `-Werror`, ASan and UBSan, and added source-contract checks for all storage rollback adapters, helper bounds and gate ordering.
- Parent main SHA: `53a5ef5ee412de42a64d0c551ba680e807668a01`. The storage source/workflow/handoff/log are one atomic commit. Exact-SHA Actions are pending until checked; no firmware L3 or physical-router L4 result is claimed.

## 2026-12-25 — Add a daemonization grace window to FTP startup rollback

- Confirmed a second caller-backed race in `ftp_rollback_failed_start()`: a single `stop_ftp_locked(NULL)` plus immediate `process_inventory_scan("vsftpd")` can report ABSENT just before a delayed detached child appears.
- Replaced the one-shot cleanup with `detached_daemon_start_rollback_with_grace_ops()`, using the existing FTP lock-aware stop callback, full process-inventory scan with snapshot cleanup, and one-second grace wait for three passes. Late children trigger another targeted FTP stop; UNKNOWN inventory and wait errors remain fail-closed. The launch failure errno remains the returned errno.
- Extended `vsftpd-stability.yml` path filters for the shared rollback policy and its C regression, added the GNU89 `-Werror` ASan/UBSan regression executable, and updated the embedded source contract to verify the FTP callback wiring and grace bounds.
- Parent main SHA: `2f3583686535143c63b7e32fe77d127c40913828`. Source/workflow/handoff/dev-log changes are committed as one atomic tree. The exact-SHA VSFTPD Actions result is pending until observed; no firmware L3 or physical-router L4 result is claimed.

## 2026-12-25 — Align the second MiniUPnP source checker with grace rollback

- MiniUPnP config workflow #51856406541 on SHA 0de0f22 failed after all backend builds, C regressions and the embedded YAML Python integration contract passed. Its remaining failure was scripts/check_miniupnpd_lifecycle_lock.py:222, a separate source checker still requiring the removed one-shot rollback_status = stop_upnp_locked() and immediate process scan.
- Updated that checker to verify the production miniupnpd_rollback_stop/scan/wait callbacks, detached_daemon_start_rollback_with_grace_ops(..., NULL, 1U, 3U, ...), fail-closed UNKNOWN gate, original start_errno handling, and generic rollback-grace C regression cases.
- On exact parent SHA 5b33c957dc20cc09098734a4fa7e4afa9eeee7a5, Inadyn fail-closed lifecycle #51856670174 PASS, MiniUPnP daemon lifecycle signal #51856670170 PASS, AI handoff #51856670146 PASS, and workflow-size guard #51856670196 PASS. Process inventory #51856670299 and DNSMasq lifecycle #51856670166 were IN_PROGRESS; MiniUPnP config #51856670157 was QUEUED.
- This checker/handoff/dev-log correction is atomic. The resulting MiniUPnP config Actions status is PENDING until inspected on the exact new SHA.
## 2026-12-25 — Close DNS Forwarder late-child startup rollback race

- The detached DNS Forwarder launcher's readiness loop had a bounded probe, but its rollback called `func_stop()` only once. If the initial identity inventory found no process and `func_stop()` returned success, a daemon child published just afterward could survive the failed start.
- `dns_forwarder_start_rollback()` now performs three one-second grace passes after the initial stop. Each pass uses the existing complete identity-aware process inventory; a late daemon is stopped using the captured PID/start-time identity and immediately re-scanned. Process-inventory UNKNOWN and grace-wait failures are latched and cannot be cleared by a later ABSENT sample. The original launcher/readiness status remains the returned status.
- Extended `dns_forwarder_lifecycle.sh` with deterministic cases for a child appearing only after initial ABSENT and for UNKNOWN procfs followed by later ABSENT; the latter must still log that absence was not confirmed. Updated `check_dns_forwarder_launch.py` to assert the bounded loop and fail-closed state handling. The focused workflow already tracks these paths.
- Parent main SHA: `2a4546749447f2baaf793811d35c81627da56f22`. This source/test/checker/handoff/dev-log slice is committed atomically. Exact-SHA Actions are pending at commit creation; no result for the new SHA is claimed until observed.

## 2026-12-25 — Keep DNSMasq failed-start rollback inside a daemonization grace window

- Closed a race in both DNSMasq initial start and restart rollback: after the bounded launch probe, cleanup previously stopped DNSMasq once and accepted one immediate ABSENT process scan. A delayed daemon child could appear after that scan while rollback restored the old generated configuration and static-ARP state.
- The failure path now uses the shared detached-daemon rollback grace helper: issue the existing serialized DNSMasq stop, wait in three one-second intervals, rescan complete process inventory, and repeat the stop whenever a late child is observed. Any UNKNOWN observation or grace-wait error prevents generated-file/ARP restoration; only stable complete ABSENT permits rollback. The original launch failure status and errno remain authoritative.
- Added DNSMasq workflow integration for the existing GNU89 detached-daemon grace C regression under -Werror, ASan and UBSan; strengthened the DNSMasq source contract for the stop/scan/wait callbacks, retries, and push/PR path filters.
- Parent main SHA: 78c2a8af9d5e088a7d772a606a05df7b33b5cef9. Source, test integration, workflow, dev log and handoff were written as one atomic main commit. Resolve the resulting commit SHA from the live main ref; no hash is fabricated. Exact-SHA Actions are PENDING at commit creation. No firmware L3 or physical-router L4 result is claimed.

## 2026-12-25 — Close exact process-inventory check; continue lifecycle review

- Exact process inventory/fail-closed workflow #51854167217 on source SHA `4103d762527d82d648ba0a5b9f5c464f05481749` completed PASS.
- Exact XY-C1 workflow #51854167234 is still running at Build XY-C1; TRX verification and artifact upload remain pending. No firmware L3 claim.
- Reviewed WDS/APCLI/AP startup error propagation through the 2.4/5 GHz restart callers, partial-stop recovery, and DBDC peer restore. All failed startups are followed by full-band shutdown retry or peer-interface cleanup before authenticator start. No additional reproducible defect was established; no source edit was warranted.
- Rechecked PID-file ENOENT inventory semantics and regression coverage: matching live procfs entry without PID-file authority yields UNKNOWN/EAGAIN; a full scan with no match can report ABSENT. No change warranted.

## 2026-12-25 — Fix PID 1 fallback retry signal starvation

- Confirmed a main-loop liveness bug: after ITIMER_REAL scheduling failed, PID 1 used a fallback nanosleep while SIGTERM/SIGQUIT, SIGUSR1, SIGALRM and SIGCHLD remained blocked by the normal queued-work wait mask. Emergency shutdown, queued notifications and child reaping could be held off for the full fallback deadline.
- Production source, policy helpers and GNU89 regression coverage landed atomically in `4103d762527d82d648ba0a5b9f5c464f05481749` (`fix(pid1): keep fallback retry waits responsive to signals`). The fallback now restores the original mask while polling, checks pending work before sleeping, uses maximum one-second slices, subtracts actual elapsed timespec duration after success/EINTR, and reblocks the work mask.
- PID 1 C policy test compiled and ran successfully with ASan/UBSan on `4103d76`. The same SHA's PID 1 Python contract step exposed one stale assertion for the removed `pid1_signal_alarm_fallback_update_remaining` init.c call; this was a checker-only mismatch, not a C test failure.
- Atomic checker follow-up `6586cb30309061fbfe68a2947b49c7a4113af2a8` updated the source contract. Exact PID 1 emergency-shutdown workflow #51854284775 PASS; exact HTTPD authentication/security workflow #51854284833 PASS.
- Other exact-source `4103d76` checks PASS: USB storage #51854167169, NVRAM audit #51854167146, PID 1 mdev #51854167256, notification queue #51854167239, DNSMasq #51854167245, DNS Forwarder #51854167154, AP/router mode #51854167171, timezone NVRAM #51854167184, HTTPD #51854167237 and Process lifecycle inventory #51854167232. Process inventory/fail-closed #51854167217 and XY-C1 firmware #51854167234 were still running at the last check; poll exact SHA before claiming completion. No firmware L3 or physical-router L4 claim.
- `SESSION_HANDOFF.md` records the next exact-SHA polling tasks and the next separate P1 service/process review.

## 2026-12-25 — Extend boot wireless rollback and WAN6 snapshot regressions

- Boot-path recovery: `66e834069ded19d6c40c9eada905577155d82d98` makes `wireless_restart_stop_band_with_retry()` reusable from `services.c` and applies it to initial 802.1X rollback for both bands. The boot path now retries full-band shutdown, recognizes a successful retry as confirmed cleanup, and preserves fatal rollback status when both attempts fail. The wireless rollback policy test now verifies retry-status composition with authenticator rollback; the dedicated workflow tracks the new source/header paths and source-contract calls.
- WAN6 reset tests now additionally cover transaction-begin failure (must not read or close) and the native DHCPv6 manual-DNS snapshot path. Test helper null checks use standard C null-character literals.
- Exact-run checkpoint: - Current pre-handoff main: AP/router mode checked-consumer regression #51851092268: completed/success (SHA undefined); HTTPD Authentication and Security Regression #51851092239: completed/success (SHA undefined); WAN DHCP callback state stability regression #51851092279: in_progress (SHA undefined); XY-C1 Firmware Validation #51851092357: in_progress (SHA undefined); NVRAM transaction boundary audit #51851092261: in_progress (SHA undefined); Process lifecycle inventory - e8bca3de1d97d0ccac900050bb3bf709bd8d82f5 #51851092295: in_progress (SHA undefined); WAN IPv6 static DNS literal validation #51851092235: completed/success (SHA undefined) - Wireless restart regression reference (2a523...): GitHub Actions Workflow File Size Guard #51846439327: completed/success (SHA undefined); AI handoff documentation contract #51846439377: completed/success (SHA undefined); Wireless restart NVRAM marker failure regression #51846439399: completed/success (SHA undefined); HTTPD Authentication and Security Regression #51846439296: completed/success (SHA undefined) - PID1 synchronous wait regression reference (30a2...): HTTPD Authentication and Security Regression #51847979824: completed/success (SHA undefined); PID 1 emergency shutdown grace wait regression #51847979723: completed/success (SHA undefined) - Boot wireless rollback retry source (66e834...): HTTPD Authentication and Security Regression #51850466121: completed/cancelled (SHA undefined); Process inventory and lifecycle fail-closed regression #51850465798: completed/cancelled (SHA undefined); AI handoff documentation contract #51850466088: completed/cancelled (SHA undefined); SSH detached daemon startup rollback regression #51850466008: completed/success (SHA undefined); OpenVPN client credential staging regression #51850466080: completed/success (SHA undefined); AP-client association status regression #51850466067: completed/success (SHA undefined); EEPROM MTD exact-read and NAND logical read/write bad-block mapping policy #51850466243: completed/success (SHA undefined); Samba share configuration stability regression #51850466050: completed/success (SHA undefined); miniupnpd atomic configuration publication regression #51850465821: completed/success (SHA undefined); detect_link signal lifecycle stability regression #51850465957: completed/success (SHA undefined); DNS Forwarder launch path stability regression #51850466162: completed/success (SHA undefined); AP/router mode checked-consumer regression #51850465825: completed/success (SHA undefined); iNIC signal lifecycle stability regression #51850466051: completed/success (SHA undefined); infosvr packet and signal lifecycle stability regression #51850466064: completed/success (SHA undefined); PID 1 mdev hotplug configuration security regression #51850466106: completed/success (SHA undefined); DNSMasq split-DNS reload regression #51850465865: completed/success (SHA undefined); SkipDBv2 Regression #51850465878: completed/success (SHA undefined); Adbyby download and dnsmasq configuration stability regression #51850466159: completed/success (SHA undefined); WAN route operation status regression #51850465858: completed/success (SHA undefined); FRP asynchronous startup lifecycle regression #51850466029: completed/success (SHA undefined); ZeroTier lifecycle stability regression #51850465866: completed/success (SHA undefined); WAN DHCP callback state stability regression #51850466144: completed/success (SHA undefined); DNSMasq lifecycle stability regression #51850466013: completed/success (SHA undefined); WireGuard lifecycle and key staging regression #51850466201: completed/success (SHA undefined); networkmap signal lifecycle stability regression #51850465888: completed/success (SHA undefined); VPN server lifecycle stability regression #51850465829: completed/success (SHA undefined); NFS daemon start and reload lifecycle regression #51850466207: completed/success (SHA undefined); WAN IPv4 connectivity status regression #51850465830: completed/success (SHA undefined); HTTPD daemon lifecycle stability #51850465984: completed/success (SHA undefined); Manual DDNS hostname result failure regression #51850465917: completed/success (SHA undefined); IPv6 service-type checked-read regression #51850466143: completed/success (SHA undefined); Telnetd lifecycle serialization regression #51850466020: completed/success (SHA undefined); GPIO button daemon startup and press timing stability regression #51850466196: completed/success (SHA undefined); vsftpd configuration publication stability regression #51850465886: completed/success (SHA undefined); Process lifecycle inventory - 66e834069ded19d6c40c9eada905577155d82d98 #51850465966: completed/success (SHA undefined); detect_internet signal lifecycle stability regression #51850466082: completed/success (SHA undefined); GitHub Actions Workflow File Size Guard #51850466056: completed/success (SHA undefined); Inadyn fail-closed lifecycle regression #51850466102: completed/success (SHA undefined); SQM QoS normal boot and lifecycle regression #51850466035: completed/success (SHA undefined); XY-C1 Firmware Validation #51850466104: in_progress (SHA undefined); Crond daemon lifecycle stability regression #51850466110: completed/success (SHA undefined); LAN bridge and wireless settle wait regression #51850466047: completed/success (SHA undefined); DDNSTO lifecycle stability regression #51850466019: completed/success (SHA undefined); USB modem WDM/NDIS physical identity stability #51850466167: completed/success (SHA undefined); rstats persistence and signal lifecycle stability regression #51850466109: completed/success (SHA undefined); Router mode NVRAM update failure regression #51850466116: completed/success (SHA undefined); WAN gateway ARP probe socket stability regression #51850466105: completed/success (SHA undefined); LLTD daemon lifecycle stability regression #51850466187: completed/success (SHA undefined); AliDDNS signed API transport security regression #51850465831: completed/success (SHA undefined); Wireless restart NVRAM marker failure regression #51850466098: completed/failure (SHA undefined); Wireless DBDC production cross-build #51850466063: in_progress (SHA undefined); Firewall Startup Stability Regression #51850466075: completed/success (SHA undefined); AliyunDrive WebDAV lifecycle stability regression #51850465805: completed/success (SHA undefined); PID 1 notification queue stability regression #51850466297: completed/success (SHA undefined); Logger daemon lifecycle serialization regression #51850466072: completed/success (SHA undefined); watchdog signal lifecycle stability regression #51850466071: completed/success (SHA undefined); Wireless radio state regression #51850465910: completed/success (SHA undefined); Shadowsocks proxy process lifecycle regression #51850466259: completed/success (SHA undefined); AdGuardHome config security regression #51850466157: completed/success (SHA undefined); NVRAM transaction boundary audit #51850466090: completed/cancelled (SHA undefined); USB storage hotplug stability regression #51850466111: completed/failure (SHA undefined) - WAN6 reset snapshot follow-up (f748...): GitHub Actions Workflow File Size Guard #51849812630: completed/success (SHA undefined); AP/router mode checked-consumer regression #51849812595: completed/success (SHA undefined); AI handoff documentation contract #51849812638: completed/success (SHA undefined); WAN route operation status regression #51849812675: completed/success (SHA undefined); WAN DHCP callback state stability regression #51849812907: completed/success (SHA undefined); WAN IPv6 static DNS literal validation #51849812654: completed/success (SHA undefined); Process lifecycle inventory - f748e9a5ad15c26e838d1ba53a96227f00d0d46a #51849812753: completed/success (SHA undefined); HTTPD Authentication and Security Regression #51849812577: completed/success (SHA undefined); XY-C1 Firmware Validation #51849812651: completed/success (SHA undefined); NVRAM transaction boundary audit #51849812647: completed/success (SHA undefined) - WAN6 DNS snapshot reference (1349...): WAN DHCP callback state stability regression #51848845605: completed/failure (SHA undefined); WAN IPv6 static DNS literal validation #51848845628: completed/success (SHA undefined); HTTPD Authentication and Security Regression #51848845637: completed/success (SHA undefined)
- Previously verified: wireless restart regression `51846439399`; wireless radio state `51846645857`; HTTPD `51846645774`; AI docs `51846645813`; workflow-size guard `51846645894`; DBDC and XY-C1 production build/TRX/artifact runs `51846326014` and `51846326010`; PID1 regression `51847979723`. Those source SHAs predate the newest boot rollback source change where indicated; re-poll exact current SHA before claiming its CI pass.
- Next action: validate latest Actions, then continue a separate caller-backed P1 RC/service/process fix. Physical router L4 remains NOT VERIFIED.

## 2026-12-25 — Recover wireless stop-failure and startup rollback

- Source commit `5df1a9c4cc44d03e336d25c2818a0c32e1ba9e41` adds a fail-closed compensation after partial wireless stop rollback: attempt to restore the radio band; if any AP/WDS/APCLI or guest-isolation restore fails, stop the whole band again; if that cleanup fails, invoke the guest-isolation fail-closed callback. The policy and regression test cover restore success, restore failure/cleanup success, cleanup failure escalation, invalid callbacks, and preservation of the original error.
- Source commit `d51cbd3be73ae413caf1119cd0a44aaaf4b1be1e` adds a second full-band shutdown attempt for AP/WDS/APCLI or authenticator startup rollback. A successful retry confirms the stopped state; if both attempts fail, the first stop error remains primary and existing fail-closed handling stays active. New GNU89 policy regression cases cover retry success and failure.
- Workflow-only checker fixes: `ad095fd737f8821c33055ca05f0cefde27ae4660` updates partial-stop rollback expectations; `b6acc09e861fcf60f229a7f9b7f89eaaff1ee7f3` updates the initial+retry count; `2a523823f7756a89e887279f385b827c94009fa1` updates remaining startup rollback call-site expectations; `6e1fca5dcf606429d4966b2b250ad11e8d27a7b7` updates the wireless-radio-state cleanup matcher. No production source was changed in those descendants.
- Exact verification: restart regression `51846439399`, Wireless radio state `51846645857`, HTTPD security `51846645774`, AI docs `51846645813`, and workflow-size guard `51846645894` PASS. Earlier source runs exposed stale Python checkers, corrected by the workflow-only descendants. Exact d51 DBDC run `51846326014` (MT7615 and MT7915) and XY-C1 run `51846326010` were IN_PROGRESS at last poll; the XY-C1 workflow on `6e1fca5...` was host-only with Build/TRX/artifact SKIPPED. No L3/L4 claim.
- Next action: poll those exact d51 firmware jobs, then continue a distinct P1 RC/service lifecycle review. Physical-router L4 remains NOT VERIFIED.

## 2026-12-25 — AI handoff validator and wireless source CI checkpoint

- Main before this checkpoint: 666595b3a1177931fc014b481128d0a6620bbe52. The exact handoff contract now passes: AI docs run 51840386606 completed SUCCESS on this SHA.
- The same exact SHA passed MiniUPnP network/lease safety 51840386601, 802.1x event-loop/RADIUS 51840386603, MiniUPnP parser pointer/whitespace 51840386657, NFQUEUE SSDP framing 51840386636, UDP datagram framing 51840386615, SSDP M-SEARCH bounds 51840386557 and select descriptor bounds 51840386580.
- The preceding source commit c82f5b4081f13bf6fa3b3d1e2f6696fa0a89bdc4 passed Wireless radio state 51840238615, workflow size 51840238608, process inventory 51840238613, watchdog 51840238568, iNIC 51840238601, AP/router checked-consumer 51840238682, restart marker 51840238628, HTTPD 51840238626 and USB modem identity 51840238652.
- On c82, XY-C1 51840238644 remained in Build XY-C1; Wireless DBDC 51840238698 had MT7615 and MT7915 builds in progress; NVRAM transaction 51840238702 and Process fail-closed 51840238603 remained in progress at last poll. No result is inferred from these pending jobs.
- The prior AI handoff failures were literal documentation-contract mismatches and are now resolved. The current 666 SHA changes only documentation; it is not a firmware build. Physical-router L4 remains NOT VERIFIED.

## 2026-12-25 — Match handoff document to exact validator contract

- Main before this commit: c82f5b4081f13bf6fa3b3d1e2f6696fa0a89bdc4.
- AI handoff run 51840145772 on 5dd74cbd21115cd2c9aca079f0ff12a96a2e5d65 failed at scripts/check_ai_handoff_docs.py because the handoff omitted the literal phrase "one atomic main commit" and the required sections "## Current repository state", "## Active task", "## Verification boundary", and "## Exact first action for the next GPT". The prior run on f428 had already exposed the exact required "Mandatory handoff checkpoint" heading and sentence; both are now present alongside the other missing contract fields.
- Updated SESSION_HANDOFF.md to match the validator's literal cross-session contract and record the outstanding wireless source/build checks. The c82 AI run 51840238617 was also observed fail before this correction; require the next exact-head AI run to pass.
- On exact c82 source SHA at last poll: watchdog lifecycle 51840238568, workflow-size guard 51840238608 and iNIC lifecycle 51840238601 passed. XY-C1 51840238644, DBDC 51840238698, Wireless radio state 51840238615, process/security checks remained in progress. Source SHA 5df XY-C1 51839475299 and DBDC 51839475309 also remained in progress at last poll.
- No local firmware build or physical-router validation is claimed; L4 remains NOT VERIFIED.

## 2026-12-25 — Restore exact handoff checkpoint contract

- Main base SHA: f4283d20cecfae99a60dd6234e7df1070689ee07.
- AI handoff documentation run 51839986125 on this exact SHA failed at scripts/check_ai_handoff_docs.py: it requires the literal heading "Mandatory handoff checkpoint" and exact sentence "The checkpoint is mandatory; a document edit is conditional." The current handoff expressed the idea with different wording, so the validator correctly rejected it.
- Updated SESSION_HANDOFF.md to include the required heading and exact sentence, and added this failure/repair as the next-session first action. This is a documentation contract mismatch, not a production-code failure.
- On the same SHA, MiniUPnP network/lease text safety 51839986099, UDP receive framing 51839986077, select descriptor bounds 51839986055, SSDP M-SEARCH bounds 51839986137, parser whitespace/pointer safety 51839986118 had PASS. MiniUPnP NFQUEUE framing 51839986072 and 802.1x event-loop/RADIUS 51839986070 remained IN_PROGRESS at last poll.
- Source SHA 5dfcaa1adfcc08ddd6aa7a8329dd76a9f491b559 XY-C1 Build XY-C1 step 160266655405 and DBDC builds 160266654855 (MT7615) / 160266655098 (MT7915) remained IN_PROGRESS at last poll. Do not infer their result.
## 2026-12-25 — Record exact wireless build follow-up state

- Main before this checkpoint commit: 43b3291c5d8c785664ce19975afe4ca262e871c0.
- XY-C1 run 51839609997 on workflow-only SHA 4ca1d84ebe6a596a2d68d7955be37650c65460ea completed SUCCESS, but it was host-only: Build XY-C1, TRX verification and artifact upload were SKIPPED because that commit changed only the workflow contract. It is not a firmware build result.
- The actual source-change XY-C1 run 51839475299 on 5dfcaa1adfcc08ddd6aa7a8329dd76a9f491b559 had reached the Build XY-C1 step and remained IN_PROGRESS at last poll. DBDC run 51839475309 also remained IN_PROGRESS in both MT7615 and MT7915 board builds.
- On source SHA 5dfcaa1, NVRAM transaction audit 51839475269, process inventory/fail-closed 51839475298 and process lifecycle inventory 51839475305 completed SUCCESS. The initial Wireless radio state run 51839475331 failed only because the new source contract referenced guest-schedule variables; the correction was merged in 4ca1d84 and Wireless radio state run 51839609978 passed.
- On workflow-correction SHA 4ca1d84, workflow size 51839610000, AI documentation 51839610005 and HTTPD security 51839609995 passed; wireless radio state 51839609978 passed. Physical-router L4 remains NOT VERIFIED.

## 2026-12-25 — Roll back normal AP VIFs after bridge attach failure

- Main source/test/workflow fix: 5dfcaa1adfcc08ddd6aa7a8329dd76a9f491b559. The 5 GHz and non-MII 2.4 GHz normal AP startup paths previously left the main AP VIF up when adding it to br0 failed. They now stop the VIF and only then attempt bridge detach, preserve the attach error, and report compensation failure separately.
- Added wireless_radio_bridge_attach_failure_rollback() policy coverage for no-op success, original error preservation, successful rollback and rollback failure. Added workflow source assertions for both board-specific startup paths and teardown ordering.
- Wireless radio/interface C policy suite compiled and ran PASS on the source SHA. Initial Wireless radio state run 51839475331 failed later in the Python contract because the inserted assertion accidentally reused guest-schedule variables; corrected that test-harness scope error in workflow-only commit 4ca1d84ebe6a596a2d68d7955be37650c65460ea.
- On 4ca1d84, Wireless radio state run 51839609978 PASS, workflow size guard 51839610000 PASS, AI handoff docs 51839610005 PASS, and HTTPD regression 51839609995 PASS. XY-C1 run 51839609997 remained IN_PROGRESS at the last poll.
- On source SHA 5dfcaa1, Wireless restart marker, AP/router checked-consumer, iNIC/watchdog signal lifecycle, USB modem identity, HTTPD, AI docs, workflow-size, process inventory/lifecycle and NVRAM transaction checks passed. XY-C1 run 51839475299 and DBDC cross-build run 51839475309 (MT7615 and MT7915 board jobs) remained IN_PROGRESS at the last poll.
- Existing IPTV production commit d957446ed3c2304c0b473d81758d887ab48386e7 passed XY-C1 Build/TRX/upload in run 51837250359; artifact 17869146140 is 13,030,210 bytes. Physical-router L4 remains NOT VERIFIED. No local firmware build or physical-router test is claimed.

## 2026-12-25 — Update both Process IGMPproxy bridge-preflight contracts

- Exact base main SHA: 542a5dc13f75ce802edb1bfe96510c306b68b695. Process inventory/lifecycle run 51837945498 failed at two assertions in scripts/check_process_lifecycle_integration.py (lines 794 and 953), both requiring the obsolete literal-zero bridge status argument.
- The production wrapper correctly reads the checked IPTV NVRAM snapshot, obtains bridge_readiness_status from iptv_proxy_bridge_preflight_status(), and passes that status into start_igmpproxy_with_settings_locked(). The failure was confined to stale test-source assertions; earlier in that job, the targeted IPTV lifecycle serialization/bridge-preflight checker passed.
- Updated both duplicate Process integration contracts to require the preflight helper and real status propagation, including snapshot → preflight → launcher order. The existing workflow path filters already include this checker and net.c.
- No production C changed. XY-C1 run 51837250359 for production SHA d957446ed3c2304c0b473d81758d887ab48386e7 remains IN_PROGRESS at last poll, with Build active and TRX/artifact steps pending. No new L3 evidence claimed.
- No local compile or physical-router test is claimed; L4 remains NOT VERIFIED.

## 2026-12-25 — Correct IPTV lifecycle preflight source-contract return semantics

- Exact base main SHA: 509dc8dbb086e069056d703dfb8cf8b12aa530e2. WAN DHCP callback run 51837687485 and WAN route status run 51837687481 passed on this SHA after their checker updates; AI handoff run 51837687480 also passed.
- Firewall Startup run 51837687491 failed in scripts/check_iptv_proxy_lifecycle_lock.py after the IPTV NVRAM status contract and ZeroConf stop contract had both passed. The lifecycle checker expected the helper to return iptv_proxy_bridge_start_status(status, 0) directly, but production code correctly assigns that normalized result to status and returns status after logging any failure.
- Corrected the source contract to require the config_bridge() call, then the assignment status = iptv_proxy_bridge_start_status(status, 0), then the final return status. This preserves the behavioral assertion and matches the actual helper control flow.
- Process lifecycle run 51837687533 was still IN_PROGRESS at the last poll on the same base SHA. XY-C1 run 51837250359 for production SHA d957446ed3c2304c0b473d81758d887ab48386e7 also remained IN_PROGRESS; Build/TRX/upload not confirmed.
- This follow-up changes one Python checker and session records only; no production C changed. No local compile, firmware build or hardware test is claimed; L4 remains NOT VERIFIED.

## 2026-12-25 — Align IPTV startup checkers with verified bridge preflight

- Exact base main SHA: d957446ed3c2304c0b473d81758d887ab48386e7. WAN DHCP run 51837250406 (job 160259531195), Firewall Startup run 51837250369 (job 160259531218), Process lifecycle run 51837250426 (job 160259531677) and WAN route run 51837250346 (job 160259531248) each failed at stale checker expectations introduced by the production bridge-preflight change.
- WAN DHCP, Firewall and Process lifecycle logs show the GNU89/Werror IPTV NVRAM policy regression compiled and ran successfully with ASan/UBSan before Python `check_iptv_nvram_status.py` failed. Firewall additionally passed VLAN interface and IGMP config publication tests. WAN route passed the detached-daemon C regression before `check_udpxy_startup.py` asserted the old literal-zero wrapper call.
- Updated `check_iptv_nvram_status.py` to require one checked settings snapshot, call the bridge preflight, propagate its status into the settings-aware IGMP launcher, and use the preflight helper for the AP boot proxy-set gate.
- Updated `check_udpxy_startup.py` to assert snapshot → bridge preflight → settings-aware launcher ordering, instead of requiring an obsolete literal-zero bridge status. The source-contract assertions are stronger about the required preflight and do not relax runtime policy coverage.
- No production C source changed. No local compile/firmware build or hardware test is claimed. XY-C1 run 51837250359 was still IN_PROGRESS on base SHA d957446ed3c2304c0b473d81758d887ab48386e7 at the last poll.

## 2026-12-25 — Gate standalone IPTV proxy starts on confirmed multicast bridge configuration

- Exact base main SHA: 9c1bab242e27fdcf740dfca402d6b273b0c8706c. Process inventory/lifecycle run 51836041274 completed SUCCESS on this SHA; AI handoff 51836041336, HTTPD security 51836041258, LLTD lifecycle 51836041409, 802.1x 51836041293, service lifecycle ESRCH 51836041284 and all observed MiniUPnP exact-head runs also passed.
- Found a caller-backed readiness bypass in net.c. iptv_proxy_bridge_start_status() requires both LAN interface readiness and bridge configuration status, and restart_iptv_locked() passes the real config_bridge() result. In contrast, start_udpxy(), start_xupnpd(), start_iptv_proxies() and start_igmpproxy_locked() supplied a literal zero for bridge configuration status. A failed multicast bridge NVRAM snapshot or bridge setting could therefore be ignored by these standalone WAN/boot starts while br0 itself was up.
- Added iptv_proxy_bridge_preflight_status(): check live br0 readiness first, retrieve current AP/router mode via get_ap_mode_status(), apply config_bridge(), normalize failures through the existing IPTV policy helper, and refuse the startup transition on any failure. Routed all four standalone entry points through it before proxy starts. The existing restart_iptv_locked() implementation already passed the actual bridge status and is unchanged.
- Updated scripts/check_iptv_proxy_lifecycle_lock.py to assert preflight ordering, mode/config checks, all standalone call sites, igmpproxy status propagation and the pre-existing policy tests that preserve running proxies when readiness/configuration fails. The existing Process lifecycle workflow already path-filters net.c, net_lan.c, the checker and IPTV policy test for push and pull_request and compiles that policy regression with GNU89/Werror/ASan/UBSan.
- This is a production C change plus regression-contract coverage. No local compiler or firmware build was available. Exact-head Actions after this atomic commit are pending; physical-router L4 remains NOT VERIFIED.

## 2026-12-25 — Retarget final process lifecycle LAN transaction assertion

- Exact base main SHA: d12ae5dcf148806e4eabcd4f3b98db045f135e44. Process inventory run 51835569978 on checker-only SHA 813e706f0d891032097eaceebaf70b09fde03b passed the preceding shared library, process inventory, PPP/DHCP PID-file identity, and WAN/LAN no-force stop contracts, then failed at line 1890 because a second extractor still sliced the public stop_lan(int) wrapper. The missing `notify_pause_detect_internet()` was in the private implementation, not the wrapper.
- Updated the final transaction parser to extract `stop_lan_with_teardown_state(int is_ap_mode, int *interface_teardown_started)` through the public ABI wrapper boundary, preserving the existing AP DHCP stop and monitor-resume ordering assertions. No production source changed.
- WAN route follow-up commit d12ae5dcf148806e4eabcd4f3b98db045f135e44 has the gateway extractor corrected; its exact-head run 51835853276 was still in progress at step 48 at the last poll. Workflow-size guard passed on d12 (run 51835853201); XY-C1 exact d12 is in progress. Production L3 remains confirmed on 166264abdb84cb6dc6748e764101065aec64a7a1 by run 51834276503, whose Build, TRX verification and upload passed (artifact 17867674282).
- This is checker-only; no full local compiler or hardware validation is claimed.

## 2026-12-25 — Retarget remaining WAN route AP gateway cleanup contract

- Exact base main SHA: 813e706f0d891032097eaceebbeaf70b09fde03b. WAN route run 51835569966 passed all compiled/runtime policy steps but failed in its final inline source contract at Python line 503: the AP gateway cleanup extractor still called body() on the exported stop_lan() wrapper, which now only delegates to the private staged implementation. The earlier LAN teardown extractor was already corrected, but the second caller-backed extractor was missed.
- Changed the AP gateway cleanup source contract to inspect stop_lan_with_teardown_state(); the public wrapper delegation is still checked earlier in the same workflow block. No behavior assertion was weakened.
- On base SHA 813e706f0d891032097eaceebbeaf70b09fde03b, workflow-size guard, HTTPD security, AI handoff, service-lifecycle ESRCH, LLTD lifecycle, 802.1x and triggered MiniUPnP suites passed. Process lifecycle run 51835569978 and XY-C1 firmware validation run 51835569942 remained IN_PROGRESS at the latest poll.
- This follow-up changes only a workflow source contract and handoff/log records. No production C changed; exact-head WAN route and other triggered Actions are pending after publication. Physical-router L4 remains NOT VERIFIED.

## 2026-12-25 — Finish LAN stop-stage contract migration across lifecycle and WAN route checks

- Exact base main SHA: 600b4cf2f0012cefd10d5a8c3d65802f46c39206. On this SHA, WAN DHCP callback 51835134800, HTTPD security 51835134821 and AI handoff 51835134901 passed; triggered MiniUPnP and 802.1x suites passed. XY-C1 validation 51835134840 remained IN_PROGRESS at the latest poll. Workflow-size guard 51835134773 failed only because .github/workflows/httpd-security.yml measured 486731 bytes versus its 486400-byte safety budget.
- Process lifecycle integration still sliced net_lan.c at the public stop_lan(int) compatibility wrapper and asserted the removed local assignment form. Retargeted it to stop_lan_with_teardown_state(), preserving checks for successful AP DHCP stop, teardown-stage reset/publication and public ABI delegation. The same checker now confirms full_restart_lan() uses the staged helper and router restore gate.
- WAN route workflow's inline LAN teardown contract had the same obsolete public-wrapper extraction. Retargeted it to the private implementation and retained the wrapper delegation assertion. Removed trailing whitespace from the workflow to keep its source clean.
- Reduced duplicated HTTPD checker assertions while retaining checks for the guarded DNSMasq restore condition and both stage-aware LAN restart helpers. The updated workflow measures 486346 bytes, below the 486400-byte budget.
- This follow-up contains no production C changes. No local compiler or firmware build was available. All exact-head Process lifecycle, WAN route, HTTPD and workflow-size Actions are pending publication of this commit; physical-router L4 remains NOT VERIFIED.

## 2026-12-25 — Complete LAN DHCP checker migration and fail-closed DNSMasq contract

- Exact base main SHA: a14956f26f42d513ed950151f9ced1b66b194313. Four previously failing dependent checks now PASS on that SHA: detect-internet-signal-stability (51834841027), lan-bridge-init-waits (51834841023), dnsmasq-lifecycle (51834840893), and ai-handoff-docs (51834841026). The LAN stop-stage policy test and dedicated integration checker had already passed on the earlier exact SHA.
- The remaining WAN DHCP checker reached a later assertion at line 816: it still searched for the obsolete direct stop_lan() call, and a second AP teardown extractor still parsed the public ABI wrapper. Repointed both to stop_lan_with_teardown_state(); updated the router rollback assertion to require lan_restart_router_interface_restore_required(), while preserving the stop-order and AP rollback assertions.
- HTTPD security step 22 failed because its embedded DNSMasq checker expected unconditional "if (dnsmasq_status == 0)", whereas router-mode recovery is now intentionally guarded by the teardown-stage policy. Updated the source contract to require the guarded condition and both LAN restart policy helpers/header declarations.
- XY-C1 firmware validation run 51834841073 was still IN_PROGRESS at last poll. No production C was changed in this follow-up; exact-head checker and handoff Actions are pending after publication.

## 2026-12-25 — Align LAN restart source contracts with the stage-aware stop core

- Exact base main SHA: 166264abdb84cb6dc6748e764101065aec64a7a1. The new LAN restart stop-stage GNU89/Werror/ASan/UBSan policy test and scripts/check_lan_restart_dhcp_stop_recovery.py both passed on this exact SHA. Four dependent source checkers failed because they still inspected the old public stop_lan() implementation: WAN DHCP deconfig (run 51834276545), bridge initialization (run 51834276562), DNSMasq stop-gate (run 51834276585), and detect-internet signal stability (run 51834276509). The AI handoff checker (run 51834276456) also rejected the handoff because its required mandatory-checkpoint wording and section headings were absent.
- Updated the WAN DHCP and bridge checkers to inspect stop_lan_with_teardown_state() while explicitly retaining an assertion that the public stop_lan(int) ABI wrapper delegates to the private implementation. Updated the DNSMasq checker to follow full_restart_lan()'s new stage-aware call. Updated the detect-internet workflow's inline contract to inspect the private body and actual ap_dhcp_stop_status variable, preserving pause-before-DHCP-stop ordering.
- Reworked SESSION_HANDOFF.md headings to the canonical validator contract and added its mandatory end-of-session accuracy checkpoint. The checkpoint distinguishes mandatory inspection from conditional document churn.
- No production C was changed in this follow-up. The LAN policy test and integration checker were observed PASS on the base SHA; the checker fixes and handoff validation require exact-head Actions after this commit. No local full firmware build/compiler run is claimed.

## 2026-12-25 — Gate router-mode LAN rollback on successful AP DHCP stop

- Base main SHA: cf847d461089b028c8e7cc62400674be80c4e5d5. Found a fail-closed recovery contradiction in net_lan.c: during AP-to-router transition, stop_lan() returns immediately when the old AP udhcpc cannot be stopped, before touching routes or bridge addressing. full_restart_lan() nevertheless treated this as a partially completed router teardown and unconditionally called start_lan(0, 1), then restarted DNSMasq in router mode. That could reconfigure the bridge while the old DHCP client may still own it.
- Added private stop_lan_with_teardown_state() with an optional stage result, reset before preflight and set only after stop_udhcpc_lan() succeeds. Retained the exported stop_lan(int) ABI wrapper. Router address rollback and DNSMasq restart after an aborted teardown now require the stage result; an early AP-client stop failure preserves existing bridge/address state and keeps DNSMasq stopped. Existing AP-mode in-function rollback remains unchanged.
- Added lan_restart_policy.h decision helpers and GNU89 host assertions in tests/lan_restart_policy.c. Extended lan-bridge-init-waits.yml push/PR path filters, added a GNU89/-Werror/ASan/UBSan test step, and added scripts/check_lan_restart_dhcp_stop_recovery.py to verify stage propagation and both recovery gates.
- Source-backed structural validation: PASS. No local checkout/compiler is available; host regression and integration checker are pending exact-head Actions for THIS COMMIT. Production firmware build status is not yet known.

## 2026-12-26 — Retarget the WAN route inline SIT contract to the snapshot implementation

- Base main SHA: `867d9b9caa7b745d91074277827bc349044a331f`. Exact-head WAN route push run `51831535705` failed at step 70, `Verify route result propagation and cleanup ordering`: its duplicated inline source contract still extracted `int start_sit_tunnel(`, but that exported function is now a compatibility wrapper and the actual interface-presence/route rollback implementation is `start_sit_tunnel_with_snapshot()`. Steps 1–69 passed, including the route/VLAN policy and sanitizer regressions; this was a stale workflow matcher, not a firmware compile failure.
- Retargeted the workflow's inline SIT body extractor to `start_sit_tunnel_with_snapshot()`. Preserved the assertions for checked SIT presence, existing-interface handling, avoiding the unchecked legacy probe, and the stop-tunnel contract. The standalone `scripts/check_wan_vlan_setup.py` extractor was already corrected in the parent commit and its workflow step passed.
- Source-backed smoke check: the snapshot-consuming function was located and contains the checked SIT presence read and existing-interface branch, with no `is_interface_exist()` call; the workflow has exactly one updated extractor and no stale inline signature. No local full-workflow/compiler run is available. Exact-head WAN route and AI handoff Actions for THIS COMMIT are PENDING; L3/L4 are unchanged and unverified.

## 2026-12-26 — Retarget WAN VLAN/bridge contract to snapshot-aware SIT implementation

- Base main SHA: `3b277fbaab8ca63717039dbcacec90a0b6caa1da`. Exact-head WAN route run `51831220350`, job `160240269946`, passed all preceding route/VLAN prerequisites but failed at step 48, `Verify WAN VLAN and bridge error propagation`: `scripts/check_wan_vlan_setup.py:1194` still called `body(wan6, "int start_sit_tunnel(")`, a removed implementation signature. The public API is now a compatibility wrapper; tunnel ownership and rollback live in `start_sit_tunnel_with_snapshot()`.
- Changed only that source-checker extractor. Retained the route-owner, strict gateway normalization, exact cleanup, LAN-address snapshot, mutation ordering and rollback assertions. Source-backed smoke checks passed 14/14; no production C changed and no local compiler run is claimed.
- On exact SHA `3b277fbaab8ca63717039dbcacec90a0b6caa1da`, WAN route is FAIL only at that stale extractor; IPv6 service-type `51831220431`, AP/router mode `51831220283`, AI handoff `51831220321`, workflow-size `51831220509`, HTTPD `51831220305`, 802.1x `51831220276`, Process inventory `51831220303` and the completed MiniUPnP checks passed. XY-C1 `51831220389` was still IN_PROGRESS at last poll; Build/TRX/artifact and L3 are not yet confirmed.

## 2026-12-26 — Align WAN6 unit-address and XY-C1 contracts with the startup snapshot

- Base main SHA: `0c943bef3827890bd6826625bfb58c2627b7142c`. On exact SHA `b7c1c6e3dfe0512558edd189dc9d9c9f288fe1ac`, WAN route run `51830799428` passed the new SIT consumer section and then failed at `scripts/check_wan_dns_read_status.py:1416` because it still extracted the removed `wan6_read_unit_address_snapshot()` helper. The WAN DHCP workflow is now valid and its exact `0c943bef3827890bd6826625bfb58c2627b7142c` run `51830921289` PASS.
- The per-unit IPv4/IPv6 addresses, gateway, service mode and DHCP selectors are now read through `wan6_read_startup_snapshot()` as one transaction. Replaced the obsolete route-checker contract with ordering/error-propagation assertions over the startup snapshot and `wan6_up()` preflight, and added a GNU89 regression proving native-static address/gateway values share one transaction and partial values are discarded on a gate6 read error.
- XY-C1 run `51830115791` on `d165bf615c6dc8ee3ae55d104467a11fdf7b6147` failed at step 37 with `IndexError` because its LAN IPv6 publication checker also split on the removed contiguous `int start_sit_tunnel(` signature. It failed before Build. Retargeted only its `sit` body extraction to `start_sit_tunnel_with_snapshot()`; LAN publication/rollback assertions are preserved.
- Source-backed checks passed for the snapshot reader, all seven snapshot assignments before DHCPv6 stop, static preflight validation, transaction regression registration, and the XY-C1 function extraction. No production C was changed. No local compiler is available; exact-head WAN route and XY-C1 Actions must run the added regression and checker.

## 2026-12-26 — Repair YAML indentation in WAN DHCP snapshot contract

- Base main SHA: `b7c1c6e3dfe0512558edd189dc9d9c9f288fe1ac`. The first SIT lifecycle migration commit created a malformed inline workflow block: the newly added `unit, &startup_snapshot` assertion lacked the block's ten-space indentation. GitHub represented the malformed workflow-file parse as a completed failure run `51830796415` with no jobs; no Python regression step ran.
- Restored the assertion's indentation and checked the edited line remains inside the existing `run: |` script block. The companion WAN route source checker remains on the snapshot-aware contract. This is a workflow-only correction; no C source changed.
- The corrected workflow and route suites must rerun on this new exact SHA. On parent `b7c1c6e3dfe0512558edd189dc9d9c9f288fe1ac`, the other selected host suites were queued/in progress; no current L3/L4 claim is made.

## 2026-12-26 — Retarget SIT lifecycle checks to the snapshot-consuming implementation

- Base main SHA: `d165bf615c6dc8ee3ae55d104467a11fdf7b6147`. Exact-head WAN DHCP callback `51830115878` failed at inline `<stdin>:1490` because its detailed SIT lifecycle contract still extracted the old public `start_sit_tunnel()` implementation. Exact-head WAN route status `51830115769` failed at `check_wan_dns_read_status.py:1335` for the same stale function-body lookup.
- Retargeted both integration contracts to `start_sit_tunnel_with_snapshot()` for tunnel creation, endpoint-route ownership, rollback and status-gated side effects. The public `start_sit_tunnel()` ABI is separately checked as a compatibility wrapper that reads a fresh snapshot, rejects a changed mode with `EAGAIN`, and delegates that exact snapshot. Selector/6rd/relay/MTU/TTL checks now validate `wan6_startup_snapshot_policy.h` and its GNU89 regression instead of requiring removed independent NVRAM reads inside the tunnel mutator.
- Kept probe-before-delete, delete-before-owned-route-cleanup, route-before-tunnel-create, endpoint-route ownership, identity commit-after-LAN-publication, rollback and error-propagation assertions. Source-backed smoke checks passed (15/15) for wrapper delegation, snapshot fields, 6rd consumption and operation ordering. No production C changed and no local workflow/compiler run is claimed.
- Exact SHA `d165bf615c6dc8ee3ae55d104467a11fdf7b6147`: USB modem `51830115724` and Firewall Startup `51830115787` PASS; AI handoff `51830115766`, 802.1x `51830115868`, workflow-size guard `51830115801`, and completed MiniUPnP parser/NFQUEUE/UDP/select/M-SEARCH suites PASS. WAN DHCP and WAN route failed only at the obsolete SIT-body extractors above. Process lifecycle `51830115867`, XY-C1 `51830115791`, HTTPD `51830115838`, and MiniUPnP network/text `51830115877` were IN_PROGRESS at last inspection; L3 remains NOT VERIFIED.

## 2026-12-26 — Retarget DHCP and WAN-route contracts to the transactional WAN6 startup snapshot

- Base main SHA: `e31bf01f299545970331707337707f409fba94fd`. Exact-head runs on `e31bf01f299545970331707337707f409fba94fd`: USB modem identity `51829584565` and Firewall Startup `51829584535` failed because the previous follow-up accidentally double-escaped the Python regex, producing an unterminated pattern; it is corrected to match the exported wrapper's split return-type formatting. WAN DHCP callback `51829584454` and WAN route status `51829584489` each exposed stale contracts: the former still required the removed standalone IPv6 selector/address-snapshot sequence, and the latter still required independent native DHCP/privacy NVRAM reads.
- Updated the WAN DHCP inline contract to require one checked `wan6_read_startup_snapshot()` before selector publication, disabled-mode cleanup and DHCPv6-client stop; it also rejects the removed independent getter path. Updated `check_wan_dns_read_status.py` to verify the native RA/privacy fields are consumed from the same snapshot, its failure is returned before stop/DNS publication, and the existing snapshot policy/test cover transaction and close failures.
- The SIT checker regex correction is included in the same validation slice. Production C/header and runtime tests were not changed; the existing GNU89 snapshot regression includes transactional native-DHCP flags and read/close-failure invalidation. Source-backed smoke checks passed for the exported SIT signature, startup snapshot ordering, fields, and helper/test markers. No full local workflow/compiler run was available.
- On exact SHA `e31bf01f299545970331707337707f409fba94fd`, AI handoff `51829584521`, 802.1x `51829584539`, HTTPD `51829584508`, and MiniUPnP runs `51829584567`, `51829584476`, `51829584519`, `51829584546`, `51829584503`, `51829584540` passed; Process lifecycle `51829584518` and XY-C1 `51829584499` were still in progress at the last check. The four failures above are checker-contract failures, not evidence of a firmware compile failure. XY-C1 Build/TRX/artifact and physical-router L4 remain NOT VERIFIED.

## 2026-12-26 — Verify the exported SIT wrapper across split return-type formatting

- Base main SHA: `fb9d90656895accbea6a7a17a9692b7ad9b9b395`. Exact-head USB modem identity `51828380614`, Firewall Startup `51828380822`, Process lifecycle `51828380408`, and XY-C1 `51828380429` all stopped at `scripts/check_modem_wan_start_status.py:1132`: its literal matcher expected `int start_sit_tunnel(...)` on one line, while the exported C definition intentionally puts `int` and `start_sit_tunnel` on separate lines.
- Replaced the brittle substring assertion with a whitespace-tolerant exported-ABI matcher and checked the compatibility wrapper body: coherent startup snapshot read, error/errno propagation, stale-mode `EAGAIN`, and forwarding the exact snapshot to `start_sit_tunnel_with_snapshot()`. Existing status-gated argv checks on the internal implementation remain unchanged.
- Checker/test-contract only; no production C or firmware build inputs changed. A source-backed smoke check of the new wrapper predicates passed against `trunk/user/rc/src/net_wan6.c`; local workflow execution is unavailable. Exact-head Actions for the new main SHA are PENDING.
- Separate failures on the same pre-fix SHA remain: WAN DHCP callback `51828380839` stopped earlier in its inline source contract at `<stdin>:960` (`ValueError: substring not found`); WAN route status `51828380399` stopped at `scripts/check_wan_dns_read_status.py:1289` on an outdated native DHCP getter matcher. These are the next checker-triage items.

## 2026-12-25 — Update the modem/WAN checker for the snapshot-aware SIT implementation

- XY-C1 run `51827667890` on production SHA `b05d71105a31c4e39569565a98ef02a7ca268bc8` stopped at host step 33, `Compile and run RC LAN restart first-error aggregation regression`. The modem integration script had printed the USB modem WAN startup policy PASS, then failed at `scripts/check_modem_wan_start_status.py:1129` because it looked for the removed `int start_sit_tunnel(int ipv6_type` implementation.
- Actual tunnel commands and rollback are in `start_sit_tunnel_with_snapshot()`; the public `start_sit_tunnel()` remains as a wrapper. Updated the modem checker to test the internal function body for the status-gated argv commands, explicitly retain the public ABI assertion, and require `wan6_up()` to pass its owned snapshot to the internal implementation.
- Exact validation SHA `54678be07314b50f52b81153ad80a32c2f73709f` passed IPv6 service-type `51828103481`, native-route rollback `51828103498`, 6rd multi-relay `51828103426`, and HTTPD `51828103508`. Other exact-head host suites also passed.
- Checker and handoff/log only; no firmware production files changed. Exact-head WAN DHCP and XY-C1 reruns are required. The prior XY-C1 attempt stopped before firmware make, so no L3 evidence is claimed.

## 2026-12-25 — Retarget WAN6 integration contracts to the snapshot-aware SIT implementation

- Exact SHA `b05d71105a31c4e39569565a98ef02a7ca268bc8`: the new WAN6 startup snapshot C regression passed GNU89/`-Werror`/ASan/UBSan, but the IPv6 Python checker failed because it prohibited every NVRAM read in `start_sit_tunnel_with_snapshot()`. The only remaining read is the previous `lan_addr6` value for rollback; the checker was correctly narrowed in child `a5875df9608c29622a73aa4da770756e6d2b19dd`.
- Exact SHA `a5875df9608c29622a73aa4da770756e6d2b19dd`: C policy tests, including WAN6 transaction-snapshot regression, passed again; the IPv6 checker then failed at line 641 because a later source contract still searched for the old `int start_sit_tunnel(` implementation instead of `start_sit_tunnel_with_snapshot()`.
- The parent native-route checker also assumed the old declaration and `allow_ra = !wan_dhcp_enabled` scalar path; parent native-route run `51827667882` failed at line 77. The parent SIT identity/6rd checker run `51827667857` also searched for the old implementation signature. Updated all four checkers to inspect the internal snapshot consumer and the new `startup_snapshot` selector fields. Existing route ordering, tunnel replacement rollback, address-class, relay, identity publication and public ABI checks remain.
- This follow-up changes validation scripts and handoff/log only; production source is unchanged. Exact-head checks must now prove the adapted scripts and firmware build.

## 2026-12-25 — Keep the WAN6 rollback-only LAN snapshot in the source contract

- The WAN6 integration checker initially asserted that the snapshot-aware SIT function contained no `wan6_read_nvram_copy_status()` call at all. Source review showed the function still needs one independent read of the previous `lan_addr6` value for rollback if the derived LAN address update fails; that value is not part of the WAN activation selector tuple.
- Narrowed the assertion to forbid the mode-dependent activation keys (`ip6_6in4_remote`, `ip6_6to4_relay`, `wan0_6rd_size/relay`, and SIT MTU/TTL) from being read inside the tunnel body. The unrelated previous-LAN-address rollback read remains valid.
- This is a source-checker correction only. The parent WAN6 commit's exact-head IPv6 workflow was queued at run `51827667879` when checked; its outcome must be recorded separately from this follow-up SHA. No local compiler was available.

## 2026-12-25 — Snapshot the complete WAN IPv6 activation configuration atomically

- Base SHA: `ce2cacc643d705efc5f9e2d68fae8d21f48c505c`. `wan6_up()` read `ip6_service`, native DHCP/RA/privacy flags, per-unit addresses, SIT relays/6rd inputs, and SIT MTU/TTL through multiple reads or transactions. A concurrent configuration update could combine one service selector with dependent values from another generation.
- Added `wan6_startup_snapshot_policy.h` to capture mode-dependent fields under a single NVRAM transaction: native DHCP flags; native static address/gateway; SIT addresses/gateways, 6in4/6to4 relay and legacy unit-zero 6rd pair; and SIT MTU/TTL. The snapshot is published only after successful transaction close; backend/parse/close failures clear the whole result.
- Updated `wan6_up()` to preflight the snapshot before service mutation and pass the exact same snapshot through SIT creation. The public `start_sit_tunnel()` symbol/signature remains available through a wrapper that verifies the caller's service mode.
- Added callback-backed GNU89 sanitizer-test coverage for generation flips, native DHCP flags, relay snapshots, disabled-mode minimum reads, and read/close error invalidation. Updated IPv6 workflow path filters and source integration checker.
- No local checkout/compiler is available; exact-head Actions must supply GNU89 and integration verification. No local compile is claimed.

## 2026-12-25 — Update wireless radio-state contracts for WDS snapshot consumers

- Base SHA: `56691d76fc4f2c21c7031d7a5b350fa230e17c35`. Exact-head `Wireless radio state regression` run `51826015509` passed the mode-range checker, AP/guest scalar consumers, prototype-aware function extractor and the initial WDS band-specific call assertions. It then failed in the broader radio-state publication step at line 93 because a second, older contract block still required WDS mode/apply/count to be independently read with `wireless_nvram_get_int_status()`.
- Updated that block to retain scalar checked-getter validation for AP startup, explicitly require both WDS callers to use `wireless_wds_start_snapshot_status()`, and verify the helper reads mode/apply/count within one NVRAM transaction, closes before resolution, and propagates close failure. Removed obsolete direct-getter/count checks without weakening the existing fail-closed assertions.
- This is a CI-contract correction for the already-committed WDS transaction fix; production C/header and GNU89 tests are unchanged. The next exact-head `wireless-radio-state.yml` run is the required verification.
- On parent SHA `56691d76fc4f2c21c7031d7a5b350fa230e17c35`, XY-C1 `51826015428` and 802.1x `51826015518` were IN_PROGRESS at last poll; HTTPD `51826015462`, MiniUPnP input/NFQUEUE/UDP/descriptor/M-SEARCH/parser suites `51826015411`, `51826015515`, `51826015531`, `51826015478`, `51826015419`, `51826015523`, workflow size guard `51826015485`, and AI handoff `51826015648` PASS. No L3 carry-forward; L4 remains NOT VERIFIED.

## 2026-12-25 — Align wireless mode workflow with transactional WDS reads

- Base SHA: `04bba4f24b7994469d11f45058c93fd073333886`. The improved definition parser passed the earlier resolver/scalar/snapshot checks, but exact-head `Wireless radio state regression` run `51825785355` failed at assertion line 75. That assertion still required both WDS startup callers to invoke `wireless_nvram_get_int_status()` for `mode_x`; commit `49d1dcd` deliberately replaced those independent reads with `wireless_wds_start_snapshot_status()` so WDS mode/apply/count come from one NVRAM transaction.
- Updated the workflow contract to keep scalar checked-getter expectations for AP startup and guest controls, while explicitly requiring the 5GHz and 2.4GHz WDS callers to use the band-specific transactional snapshot and contain no direct scalar NVRAM reads.
- The exact-head run `51825785355` validated the new prototype-skipping definition parser through all earlier resolver/getter/iNIC assertions before reaching this stale WDS consumer assertion. This correction is workflow-only; the production WDS source and its passing GNU89 marker test remain unchanged. Next exact-head Actions must validate the adjusted contract.
- Parent `04bba4f24b7994469d11f45058c93fd073333886`: XY-C1 `51825785422` and 802.1x `51825785361` were IN_PROGRESS at last poll; HTTPD `51825785348`, MiniUPnP parser/UDP/NFQUEUE/M-SEARCH/text/descriptor suites `51825785376`, `51825785373`, `51825785389`, `51825785350`, `51825785388`, `51825785325`, workflow size guard `51825785406`, and AI handoff `51825785344` PASS. No L3 claim until same-SHA XY-C1 Build/TRX/artifact all pass; L4 remains NOT VERIFIED.

## 2026-12-25 — Make wireless workflow extractor skip forward declarations

- Base SHA: `847c2988ac7b7fa790792d51cc3e89879a637d60`. The workflow extractor change in `847c2988ac7b7fa790792d51cc3e89879a637d60` replaced `rindex()` with `index()`, but exact-head run `51825545378` still failed at assertion line 37. The first occurrence of `wireless_nvram_get_int_status(const char *name, int *value)` in `net_wifi.c` is a forward declaration at line 44, not its definition; the parser then consumed an unrelated later brace block and returned the wrong body.
- Reworked the inline `function_body()` helper to scan successive matches, skip any match whose next syntax is terminated by a semicolon before an opening brace (prototype/call), and parse the first actual function body. This supports both later call sites and earlier forward declarations.
- Ran a source-backed smoke check of the same definition-selection algorithm against live `net_wifi.c` and `wireless_radio_policy.h`: scalar getter, transaction snapshot getter and mode resolver all resolve the intended bodies and required assertions. This is not a CI or C compiler result; exact-head `wireless-radio-state.yml` must validate the correction.
- WDS marker regression `51825281738` on SHA `49d1dcd7d0ec14871f089049c9a1bb98f1618c04` passed. The WDS snapshot source remains unchanged; only the workflow parser is being corrected here. No physical-router L4 test has been performed.

## 2026-12-25 — Fix wireless selector workflow extractor after WDS snapshot

- Exact-head `Wireless radio state regression` run `51825281710` failed at its first inline source-contract step on SHA `49d1dcd7d0ec14871f089049c9a1bb98f1618c04`. The shared Python helper used `text.rindex(signature)`; the newly added WDS snapshot helper contains a later call to `wireless_radio_mode_x_resolve()`, so the checker selected the call rather than the function definition and failed its output-reset assertion.
- Verified the production resolver definition still sets `*resolved_mode = 0` and calls `wireless_radio_mode_x_status(mode)`. Corrected the workflow extractor to use the first definition occurrence, with an explanatory comment. The WDS change's own `wireless-restart-marker.yml` run `51825281738` passed on the same SHA.
- No local checkout/compiler is available; the corrected extraction predicate was checked against the live policy header, but no local C compile/full workflow run is claimed. The follow-up exact-head Actions must validate the workflow fix.

## 2026-12-25 — Use one NVRAM generation for WDS startup selectors

- Base SHA: `bea4d6e62c93229c59088164cd32b10273746f02`. Both `start_wifi_wds_rt()` and `start_wifi_wds_wl()` independently fetched `mode_x`, `wdsapply_x` and (when enabled) `wdsnum_x`. A concurrent WebUI NVRAM commit could therefore mix the old WDS mode with the new apply/count pair, unlike AP-client startup which already captures its selector tuple inside one transaction.
- Added a shared WDS snapshot reader using `nvram_transaction_begin/get/end`; the checked mode/apply/count tuple is resolved only after the transaction closes, and close errors invalidate an otherwise successful read. Radio-off and non-WDS paths retain their legacy four-interface default without consuming WDS-only selectors.
- Added GNU89 policy regressions for mode/apply/count read failures, invalid values, irrelevant selectors, and default/active WDS counts. Extended the existing wireless source checker to enforce the transaction/read/close/resolve order and require both band startup callers to use the snapshot before interface side effects. `wireless-restart-marker.yml` already watches all changed C/header/test/checker paths.
- No local checkout/compiler is available; no local test is claimed. Parent `bea4d6e62c93229c59088164cd32b10273746f02` exact-head CI: marker `51823531635`, process inventory `51823531572`, and 802.1x `51823531673` PASS; XY-C1 `51823531726` passed Build/TRX/artifact (L3 for parent SHA only). DBDC production cross-build `51823531618` had JCG-Q10Pro PASS while JCG-836PRO remained in progress. New commit exact-head Actions are pending; physical-router L4 remains NOT VERIFIED.

## 2026-12-25 — Fail closed on DBDC peer authenticator cleanup errors

- Base SHA: `a142a155e42ee304db576916bd309ed4044c898f`. `wireless_restart_peer_restore_run()` previously entered guest-isolation fail-closed recovery only when peer VIF cleanup failed. If the peer authenticator failed to stop after a partial startup, successful VIF teardown incorrectly bypassed the fail-closed callback; the primary-band rollback path already treats an unconfirmed authenticator shutdown as failed cleanup.
- The policy now triggers fail-closed recovery on either authenticator-stop or VIF-cleanup failure, exactly once using the first cleanup error. Nonzero cleanup statuses are treated consistently as failures.
- GNU89 regression coverage includes authenticator-stop failure with successful VIF teardown, VIF-cleanup failure with successful authenticator stop, and both cleanup stages failing. The original authenticator-start error remains the returned primary status.
- The existing `wireless-restart-marker.yml` workflow compiles/runs this policy test and is path-triggered by both changed files. No local compile is claimed; exact-head Actions are pending at commit time. Firmware L3 and physical-router L4 remain NOT VERIFIED.

## 2026-12-25 — Close exact-SHA wireless rollback regression gate and update handoff

- Latest source SHA `72e19af2aae8f60caf2daa2f39bb776a31a0e3bb` passed Process inventory/lifecycle fail-closed `51822096822`, Process inventory `51822096740`, Firewall Startup `51822096750`, AP/router consumer `51822096805`, AI handoff `51822096817`, SSH detached daemon rollback `51822096838`, 802.1x event-loop/RADIUS `51822096841`, HTTPD lifecycle `51822096801`, AdGuardHome config security `51822096824`, DNSMasq lifecycle `51822096848`, and NVRAM transaction boundary `51822096763`.
- XY-C1 Firmware Validation `51822096766` remains IN_PROGRESS at Build XY-C1 on the same SHA; no TRX verification/artifact completion is confirmed. L3 stays NOT VERIFIED; no physical router test, so L4 stays NOT VERIFIED.
- Reviewed AdGuardHome process-identity stop/start and DNS redirect cleanup paths for an independent P1 follow-up; no additional high-confidence defect was confirmed, and no speculative code was changed.
- Handoff first action is exact-SHA XY-C1 Build/TRX/artifact inspection; while PENDING, continue an independent P1 roadmap slice. No local checkout/toolchain is available, and no local compile/test result is claimed.

## 2026-12-25 — Abort remaining wireless startup after incomplete 5GHz rollback

- Base SHA: `7a409e990399caf25a5e4f88f5780b6c6951293d`. `start_services_once()` marked the boot fatal when a 5GHz 802.1X launch rollback could not verify authenticator/radio shutdown, but continued into the 2.4GHz authenticator start before checking `fatal_rollback_status` after both bands. This left another security-sensitive daemon launch running after the first band's rollback had already required PID 1 to block router startup.
- Added a tested inter-band policy gate: a zero rollback status allows normal 2.4GHz startup after a recoverable 5GHz start failure; any nonzero cleanup result returns immediately before starting the next band's authenticator or any remaining boot services. The original first service failure is returned and the existing PID 1 fatal status remains authoritative.
- Added GNU89 regression cases for allow-after-complete / block-after-incomplete rollback and strengthened `check_wireless_auth_rollback.py` to verify the gate and early return precede `start_8021x_rt()`. The existing Process lifecycle workflow already compiles this policy binary and runs the source contract. Local compiler/test execution is unavailable in this environment; exact-head Actions are pending.
- Latest known baseline CI: Firewall Startup `51821389195` PASS and AI handoff `51821389181` PASS on SHA `7a409e990399caf25a5e4f88f5780b6c6951293d`; MiniUPnP UDP `51821389185` was still in progress at the last poll. Firmware L3 / router L4 are not verified.

## 2026-12-25 — Check AP-mode restart release after its own locked stop

- Base SHA: `9732d3b89a83c980f8b976693e17351b339380d1`. Exact-head Firewall Startup run `51821252575` passed the compact policy-read phase labels, then failed at line 115 because the checker compared the AP-mode private stop against the FIRST lock-release occurrence. The new unknown-AP-mode fail-closed branch legitimately releases the lock before the later AP-mode-disabled branch is reached.
- Updated the contract to locate the lock release after the AP-mode stop call, preserving the requirement that the stop occurs inside the lock. Exact VPN lifecycle run `51821088373` and AP/router consumer run `51821088291` both PASS on production SHA `724f597ff4624fd4225a7cb9f9341a54d34f944d`.
- This commit only repairs the source-contract ordering assertion. Firewall Startup exact-head rerun pending; no local checkout/test execution.

## 2026-12-25 — Correct compacted VPN policy-read phase labels

- Base SHA: `724f597ff4624fd4225a7cb9f9341a54d34f944d`. Exact-head VPN server lifecycle run `51821088373` PASS, including the updated GNU89 policy binary and lifecycle source checker. AP/router checked-consumer run `51821088291` PASS.
- Firewall Startup run `51821088227` failed only at `scripts/check_firewall_remote_service_revocation.py:103`: the C cleanup phase is `after VPN server type read failure`, but the compacted-source assertion omitted the word `read` (the same typo was present in the reapply assertion).
- Corrected the compact token expectations to `afterVPNservertypereadfailure` and `afterVPNserverreapplytypereadfailure`; the C source is unchanged. Exact-head Firewall Startup rerun is required. No local checkout; local test execution NOT RUN.

## 2026-12-25 — Revoke VPN listeners when checked policy state becomes unknown

- Base SHA: `151979157cee6b37a55f8abd84dabdaab121cb25`. `start_vpn_server_locked()` and `reapply_vpn_server_locked()` previously returned on checked enable/AP-mode/type read errors without removing an already-running listener. `restart_vpn_server()` read AP mode before acquiring its lifecycle lock, leaving stale state on read failure and permitting a race with concurrent lifecycle operations.
- Added a locked fail-closed helper that attempts private VPN stop plus shared-xl2tpd restoration, logs cleanup failure, and preserves the original checked-read errno. Applied it to all three policy reads in both start and reapply.
- Restart now acquires the VPN lifecycle lock before reading AP mode. Unknown/invalid mode invokes the same stop/restore path under lock, then releases the lock and returns the original read error.
- Added GNU89 policy-helper regression coverage and updated the VPN lifecycle and Firewall Startup source contracts. Equivalent source-order/helper predicates passed against the live C implementation. No local checkout/toolchain is available; local compilation and full local tests are NOT RUN.
- Process inventory/lifecycle run `51820329234` completed PASS on base `151979157cee6b37a55f8abd84dabdaab121cb25`. Firewall Startup `51820166383`, AI handoff `51820166374`, and HTTPD `51820166385` passed on previously recorded exact SHAs; this production change awaits its own exact-head Actions.

## 2026-12-25 — Normalize WAN auth selector tokens in process integration checker

- Base SHA: `e8827558919a45fb9dcf7ac16d18fbdeb515312f`. Process inventory/lifecycle run `51819445274` on production source `5743b564a259640cb1bd8a48b4c8c56647ec8dac` failed at `check_process_lifecycle_integration.py:1713`. The C implementation correctly wraps the `rc_wan_nvram_auth_mode_status()` call across lines; the checker collapsed whitespace to single spaces but omitted the legal space after `(`, causing a false failure.
- Updated the assertion to compare whitespace-free C tokens and retained explicit ordering checks for checked NVRAM result → auth-mode validation → EAPOL launch gate → EAPOL call → failure path. Equivalent ordered token predicates passed against live `net_wan.c`.
- The same production function's EAPOL rollback cleanup and earlier process integration assertions passed before the stale formatting assertion. No production C change is needed for this checker failure. Firewall Startup run `51820166383` and AI handoff `51820166374` passed on base `e8827558919a45fb9dcf7ac16d18fbdeb515312f`; HTTPD run `51820166385` remained in progress at last poll. No local checkout/compiler; full local suite NOT RUN.

## 2026-12-25 — Align firewall boot VPN-denial contract with locked source

- Base SHA: `c519a02aebd5211e23a55e955c1b813e067f3746`. Exact-head Firewall Startup run `51819867222` failed in the embedded source-contract step at stdin line 124: it searched for a literal `} else if (!is_ap_mode)` branch, whereas `services.c` correctly uses an unconditional `else` to stop VPN Server for all denied cases and gates only the diagnostic log on `!is_ap_mode`.
- Updated the contract to locate the actual `else` branch, require the AP-mode-only diagnostic, and assert unconditional `stop_vpn_server()` plus first-error aggregation using whitespace-normalized C tokens. Equivalent assertions were evaluated against the live `start_services_once()` body and passed.
- The remote VPN checker now passes its preceding assertions; this run failed only later in an unrelated stale boot-branch expectation. This workflow update awaits exact-head rerun. No local checkout/compiler is available; local tests NOT RUN. Firmware L3 and physical-router L4 remain unverified.

## 2026-12-25 — Preserve the VPN service label in reapply source check

- Base SHA: 7148cc9e4084bf20a6ee0de839b120714e183314. Exact-head VPN lifecycle run 51819445335 PASS; AI handoff 51819623778 PASS. Firewall Startup 51819623781 failed at line 115 because its whitespace compactor also removed spaces inside the C string literal "VPN server".
- Kept compact-token checks for multiline call ordering and phase labels, but now verifies the human-readable service label against the un-compacted reapply function body. The exact-head VPN lifecycle run on unchanged VPN source SHA 5743b564a259640cb1bd8a48b4c8c56647ec8dac passed; the 7148-only checker descendant did not change VPN production source.
- No local checkout is available. Firewall Startup must rerun on the correction SHA; L3/L4 remain unverified.

## 2026-12-25 — Normalize disabled VPN teardown call in source contract

- Base SHA: `5743b564a259640cb1bd8a48b4c8c56647ec8dac`. Exact-head VPN lifecycle run `51819445335` PASS; AI handoff `51819445320` PASS. Firewall Startup `51819445412` failed only at `check_firewall_remote_service_revocation.py:92`: the newly added disabled-start assertion searched raw source for a one-line call, while C formats the string argument on the following line.
- The production disabled-start path is present and ordered correctly. The checker now compares the call in its existing whitespace-compacted C token stream, matching its other multiline-call assertions without discarding the original service-name string checked against the raw body.
- Exact-head Process inventory/lifecycle `51819445274` and XY-C1 `51819445282` were IN_PROGRESS at last poll. No local checkout exists; full local validation NOT RUN. L3/L4 remain unverified.

## 2026-12-25 — Clean disabled VPN start and align lifecycle source contracts

- Base SHA: `f50e81f23324f77ef2a29b19c4602b6065097c8d`. Exact-head VPN lifecycle run `51819003391` failed at `check_vpn_server_lifecycle.py:1479` because the checker still expected AP-mode rejection before the lifecycle lock; the implementation now correctly acquires the lock first, then performs private teardown and releases it. Firewall Startup run `51819003516` failed at `check_firewall_remote_service_revocation.py:89` because its whitespace compactor also removed spaces inside C string literals (`"VPN server"`).
- Corrected the VPN lifecycle order contract to require AP-mode read/validation → lock acquire → private stop → lock release. Corrected the remote VPN checker to inspect the service-name literal on the raw function body and added an ordering contract for disabled VPN Server startup.
- Confirmed a real stale-listener gap: `start_vpn_server_locked()` returned success immediately when VPN Server was disabled, without stopping a listener left running by an earlier configuration. It now uses the existing locked stop/shared-xl2tpd-restore helper and propagates its status. AP-mode and runtime-authorization rejection remain fail-closed.
- No local checkout is available, so local compile/tests are NOT RUN. Exact-head VPN lifecycle, Firewall Startup and Process workflows must validate this repair. XY-C1 on the previous source SHA remains pending; L3/L4 remain unverified.

## 2026-12-25 — Keep AP-mode VPN stop inside the lifecycle lock

- Base SHA: `f19253418b79c8e01827fd935e78fc1bb2ba85d6`. Exact-head VPN server lifecycle run `51818675188`, job `160200264429`, step 40 failed in `scripts/check_vpn_server_lifecycle.py`: `restart_vpn_server()` called public `stop_vpn_server()` on the AP-mode path before taking its lifecycle lock, violating the non-recursive serialized-helper contract.
- Moved AP-mode stop into the acquired VPN lifecycle lock and use `vpn_server_stop_with_shared_restore_locked()` so teardown and shared xl2tpd restoration remain atomic. Lock-release and stop errors preserve the first errno and return status.
- Updated `check_firewall_remote_service_revocation.py` to assert AP-mode restart uses the private locked helper after lock acquisition and releases the lock afterward; public start/stop wrappers are rejected inside restart.
- Previous exact-head Firewall Startup, WAN route, WAN DHCP and unrelated checks on `f19253418b79c8e01827fd935e78fc1bb2ba85d6` were still queued/in progress at the last poll; this repair is pending exact-head Actions. No local checkout/compiler was available, so local tests were not run. Firmware L3 and hardware L4 remain unverified.

## 2026-12-25 — Revoke VPN endpoints after runtime firewall/AP authorization loss

- Base SHA: `888057691a6336a033b3c28c26a4300751d3154a`. Runtime protected-listener revocation stopped administrative services but omitted VPN Server and WireGuard. WireGuard direct start/restart bypassed the common remote boot gate. VPN Server start/restart/reapply paths could return without stopping stale listeners in AP/denied states, and the OpenVPN reapply path could restart independently of the shared authorization check.
- Added a runtime remote-service gate requiring immutable boot WAN/firewall authorization plus currently verified router mode and core firewall. Runtime revocation stops VPN Server and (when compiled) WireGuard; WireGuard start/restart and VPN Server start/reapply enforce the gate. AP-mode/disabled VPN startup, restart and reapply paths stop stale listener state using the existing shared-xl2tpd cleanup path.
- Added GNU89 policy truth-table regression cases and `scripts/check_firewall_remote_service_revocation.py`, wired into Firewall Startup push/pull_request path filters and execution. The checker covers remote revocation callbacks, WireGuard start/restart, VPN Server start/restart/reapply and AP/disabled cleanup. Exact-head Actions are pending for THIS COMMIT; no local checkout/compiler was available, so local tests were not run.
- Base SHA `bb62e719ce9f11c083e7f150e08f9c0e40595c00`: Firewall Startup `51817566061` PASS; Process lifecycle `51817565888` failed only at the stale WAN auth checker assertion and was repaired in main `888057691a6336a033b3c28c26a4300751d3154a` (exact-head Process run `51818212468` was IN_PROGRESS at the last poll); XY-C1 Firmware `51817565918` remained IN_PROGRESS at its Build step. These runs are on the base or checker-repair SHA, not THIS COMMIT.
- PPPoE token-checker SHA `a5582be446ac353a892052a457409d87d19de978` passed Firewall Startup `51816499575`, USB modem `51816499508`, AI docs `51816499665`, WAN route `51816499657`, WAN DHCP `51816499647`, 802.1x `51816499706`, HTTPD auth `51816499515`, and Process lifecycle `51816499569`. XY-C1 `51816499562` was still in progress at the last check.
- Production L3 for later PPPoE/WAN-auth source changes remains unverified until Build, TRX verification and artifact upload all pass on one exact production SHA. Earlier unrelated L3 evidence: `ad98e691414f32d92007b0e7bc2c6fb87741e26f`, artifact `17858549356`, SHA-256 `17a1d0d45dd429e2cd9926c45acb6c60726df6ad6e167b8da32f75933959a875`. Hardware L4 remains NOT VERIFIED.

## 2026-12-25 — Align process-lifecycle WAN checker with checked auth-mode flow

- Exact-head Process inventory/lifecycle run `51817565888` on `bb62e719ce9f11c083e7f150e08f9c0e40595c00` passed all C regression binaries and preceding integration contracts, then failed at `scripts/check_process_lifecycle_integration.py:1707`. The source checker still required the superseded `if (nvram_status == 0 && wan_auth_mode > 1)` gate.
- The production WAN startup now reads `auth_mode`, validates it with `rc_wan_nvram_auth_mode_status()`, then launches EAPOL only when the validated mode is greater than 1. Updated the checker to require and order the read-result capture → range validation → launch gate → EAPOL call → cleanup gate. No production C code changed.
- XY-C1 validation run `51817565918` for the same SHA was still running its Build XY-C1 step at the time of this repair. The repaired checker must be validated on its own exact SHA; the process run failure is a source-contract-only failure, not a failing C regression.

## 2026-12-25 — Finish whitespace normalization in WAN auth rollback contracts

- Exact-head runs on `a13e9b9fe16c99d55d18467c68084e76420f6a3c` confirmed the new production logic compiled far enough for the shared WAN checker to execute. The checker still compared token-compacted C bodies to two literals containing spaces: the EAPOL failure gate and the EAPOL/Kabinet rollback mode gates. Both Firewall Startup and USB modem identity failed on this Python `ValueError`, not on a C regression.
- Normalized those remaining expected gate snippets with `compact_tokens()`. The WAN firewall propagation checker and WAN route workflow passed on `a13e9b9...`; the next checker-repair SHA must rerun the affected workflows and XY-C1.
- No production C changed in this correction.

## 2026-12-25 — Repair WAN EAPOL source contracts after selector hardening

- Exact-head Actions on `246cbc06b967f3294a978cfb1eb9f2beae7f450c` exposed two checker assumptions after adding checked auth-mode validation. `check_modem_wan_start_status.py` compared a whitespace-free tokenized branch against a literal containing spaces, raising `ValueError: substring not found`. `check_wan_firewall_status.py` still expected the old `nvram_status == 0 && wan_auth_mode > 1` launch gate and did not recognize the new explicit `rc_wan_nvram_auth_mode_status()` step.
- Updated the WAN checker to normalize the EAPOL launch token with the same `compact_tokens()` helper, and updated the firewall checker to require the read → range validation → launch condition → result handling order plus regression registration for valid/invalid auth modes. No C production source changed in this repair.
- Exact-main SHA `84784469ddb2863dc3f831a59b866c6569321266` had not yet completed all dependent Actions; the failures above are from the earlier `246cbc...` run. This checker repair must be verified on its own exact SHA.

## 2026-12-25 — Validate WAN auth selector during firmware rollback

- Follow-up caller tracing found both firmware rollback helpers in `net_wan.c` independently re-read `auth_mode`. `start_auth_eapol_if_configured()` returned success for every value <=1, and `start_auth_kabinet_if_configured()` returned success for every value other than 1. A malformed negative selector could therefore be mistaken for an intentionally disabled/non-Kabinet mode during service restoration.
- Generalized the strict 0..7 selector validator to `rc_wan_nvram_auth_mode_status()`, then applied it to the normal IPoE EAPOL start path and both firmware rollback callers. Valid legacy modes 0/1 remain unchanged; values 2..7 remain supported EAP methods. Invalid selectors and backend read errors now take the existing explicit rollback failure path.
- Renamed the GNU89 policy regressions and extended the source checker to require the validator before the restore helpers' mode gates. Exact-SHA Actions for the preceding production slice remain queued; this independent caller slice is now committed separately for its own exact-SHA validation.

## 2026-12-25 — Reject invalid IPoE EAPOL mode values

- The WAN UI (`Advanced_WAN_Content.asp`) exposes only `wan_auth_mode` values 0–7: 0 = no 802.1x, 1 = ISP KABiNET, and 2–7 = the supported EAP methods. `start_wan()` previously called `start_auth_eapol()` only when the value was greater than 1, so a malformed negative NVRAM value bypassed authentication and proceeded to IPoE address/lease activation. The EAPOL daemon's own snapshot rejects methods outside 2–7, but it is never called for this negative selector.
- Added a strict checked selector policy for the full UI domain 0–7, preserving read errors and the caller's output on invalid values. IPoE startup now validates before EAPOL launch; invalid selectors enter its existing error path, set WAN error state, and skip address/lease activation. Modes 0 and 1 retain legacy behavior.
- Added GNU89 tests for every valid UI mode, negative and oversized selectors, read errors, and NULL output. Extended the shared WAN source contract checker to pin policy coverage and validation ordering. Actions must confirm the exact production SHA; no local checkout/test execution was available in this connector-only environment.

## 2026-12-25 — Make PPPoE C source checks whitespace-insensitive at token level

- Base SHA: `21987f676147ec9a625d0e673f0c3388cf8bf1c5`. Exact-head Actions on this SHA exposed one remaining bug in the prior checker adjustment: `compact()` collapses newlines to spaces but intentionally preserves a space after the opening parenthesis. The expected PPPoE fragment omitted that formatting space, so the PPP and USB RAS assertions still failed even though the production C calls were present and correctly ordered.
- Firewall Startup run `51816180081`, job `160192291837`, step 26, and USB modem identity run `51816180138`, job `160192291185`, step 21, both ended at `assert pppoe_manual_mode_call in ppp_branch`. WAN route `51816180038`, WAN DHCP callback `51816179950`, and AI handoff `51816179989` passed. Process lifecycle `51816179997` and XY-C1 `51816179967` were still in progress at the last poll.
- Added `compact_tokens()` and compare the expected call plus both branch slices after removing all formatting whitespace. The AP-client wait call uses the same token normalization, so the order assertion remains meaningful and no longer depends on line wrapping or indentation.
- The PPPoE production C files are unchanged in this commit. This Python source-contract fix is not a production firmware validation. No local checkout was available, so local tests were not run; exact-head CI on THIS COMMIT is required. L3 remains unverified for production SHA `6e802d44dce59ff80b76dce0a6b2d7d3b612aa6b`; L4 remains NOT VERIFIED.

## 2026-12-25 — Normalize PPPoE checker against compacted WAN source and restore mandatory handoff contract

- Exact-head Actions for `6ef1791f06d205cad2628af2d33ffb20fe8d3ec0` showed the PPPoE checker compared a whitespace-stripped expected call with a whitespace-collapsed source body. This failed all workflows that invoke `check_modem_wan_start_status.py`, despite the validated call being present in both PPP branches. Normalize the expected call with the same `compact()` helper and compare both branches consistently.
- AI handoff workflow `51815672252` also rejected the live handoff because it lacked the required `Mandatory handoff checkpoint` heading and exact conditional-edit statement. Restored the required checkpoint and current/active/verification/next-action sections; recorded exact failures and the new first action.
- No production C source changed in this repair. Exact-head validation of the checker and handoff correction is pending; local tests were not run in this environment.

## 2026-12-25 — Fix WAN startup checker identifier typo

- Beijing time: 2026-12-26, 00:36:48 (UTC+8). Base SHA: `6e802d44dce59ff80b76dce0a6b2d7d3b612aa6b`; resulting commit: THIS COMMIT.
- Exact-head Firewall Startup run `51815346282` on `6e802d44dce59ff80b76dce0a6b2d7d3b612aa6b` failed at job `160189620716`, step 26, after the UPnP/firewall C regression passed. The source checker raised `NameError` because two PPPoE assertions referenced misspelled `ppppoe_manual_mode_call` instead of the declared `pppoe_manual_mode_call`.
- Corrected the two identifier references in `scripts/check_modem_wan_start_status.py`; no product source or policy tests changed. The PPPoE production validation was already moved to both regular PPP and USB RAS by `6e802d44dce59ff80b76dce0a6b2d7d3b612aa6b`.
- Validation observed on the base SHA: WAN route regression run `51815346088` PASS; AI handoff docs run `51815346257` PASS; Firewall Startup `51815346282` FAIL due solely to the checker NameError. XY-C1 firmware run `51815346082` was still in progress at the last poll. This commit's exact-head Actions are PENDING; local host tests were not run in this environment.
- Firmware L3 remains verified only on prior production SHA `ad98e691414f32d92007b0e7bc2c6fb87741e26f`; the PPPoE source changes have not yet passed a complete Build/TRX/artifact run. Hardware L4 remains NOT VERIFIED.

## 2026-12-25 — Apply PPPoE mode validation to both WAN launch paths

- Follow-up source inspection found the first insertion had matched the regular PPP branch twice instead of the more deeply indented USB modem RAS branch. The regular path contained a harmless duplicate validation call, while USB RAS still accepted unsupported `pppoe_man` values.
- Moved one validation into the USB RAS branch and left exactly one validation in regular PPP. The existing source-contract checker already requires both sites, so the WAN route workflow will exercise this correction on the exact new SHA.

## 2026-12-25 — Expand PPPoE manual-mode checker to the complete failure branch

- Exact-head WAN route regression run `51815051949` on `d28183aa3add19ea0370a20f01976090298bfcd7` compiled and ran the PPPoE policy regression successfully. Its existing WAN DNS checker failed because it inspected only the next fixed 600 characters after the PPPoE NVRAM read; the new validation call shifted the existing restore/continue statements beyond that arbitrary window.
- Reworked that checker to locate the following `if (nvram_status != 0)` branch and its terminating `continue;`, then verify WAN restoration inside the full branch. Production source and the new policy test are unchanged. Exact-SHA rerun is pending.

## 2026-12-25 — Reject unsupported PPPoE manual-mode selectors

- Found a caller-backed WAN startup defect in both regular PPP and USB RAS setup: `pppoe_man` was read as an arbitrary integer, but only modes 0, 1 and 2 are implemented. For PPPoE values outside that set, both branches skipped `launch_wanx()` while continuing toward PPP/RAS launch and could report a successful physical-underlay stage.
- Added strict selector validation before AP-client wait and any PPP/RAS launch. Invalid values now enter the existing error path, record the WAN startup failure and restore the WAN interface/firewall state. PPTP/L2TP retain their existing compatibility behavior because this selector does not control their underlay.
- Added GNU89-compatible policy tests for all accepted values, negative/too-large values, read errors and invalid output pointers. Extended the WAN source checker to require validation in both regular PPP and USB RAS call paths. Exact-SHA Actions validation is pending.

## 2026-12-25 — Align PID 1 emergency checker with shared fallback scheduler

- Exact-head PID 1 emergency shutdown run `51811897931` on `effa8ffbcab392be1ed84241cad5d02e0f7d6a7c` compiled and ran the PID 1 signal-policy regression successfully, then failed in the source checker because it still expected `init_schedule_alarm_earliest()` to call the fallback-recording helper directly. That responsibility was intentionally factored into the shared policy helper in the same change.
- Updated the checker to follow the call chain: init wrapper → shared fallback scheduler → policy fallback recording. Also pinned the two new regressions for alarm scheduling failures and expired EINTR remainder. No production behavior changed; exact-head PID1 emergency and notification workflows must rerun.

## 2026-12-25 — Repair PID 1 fallback regression contract check

- Exact-head PID 1 notification Actions run `51811897940` on `effa8ffbcab392be1ed84241cad5d02e0f7d6a7c` compiled and passed all C regression binaries, but its source-contract step failed at the new assertion requiring a C call with no whitespace between the function's opening parenthesis and its argument. The implementation correctly formats that call across two lines.
- Relaxed only the source assertion to check the function name and argument independently; no production C behaviour changed. Re-run the full PID 1 queue workflow on the repair SHA.

## 2026-12-25 — Service PID 1 fallback deadlines interrupted at expiry

- Reviewed the nanosleep fallback in PID 1's wait loop. An EINTR racing the requested deadline can report a zero remaining interval; the loop previously stored that zero interval and continued without setting alarm_pending, clearing the only retry deadline while leaving deferred work pending.
- Added an explicit expired-remainder policy predicate, made the interrupted-wait path immediately dispatch deferred work when the returned remainder is zero, and added coverage for zero, nonzero and null remaining intervals. Updated the PID 1 notification workflow source contract. Exact-head Actions validation is pending.

## 2026-12-25 — Preserve PID 1 fallback when RC notification retry alarms fail

- Traced notification read/dequeue retry through `rc_notify_schedule_read_retry()`, the RC alarm wrapper and PID 1's SIGALRM loop. The RC wrapper called `pid1_signal_alarm_schedule_earliest()` directly and only logged getitimer/setitimer failures; unlike init's scheduler, it did not record a deadline in `alarm_fallback_state`. A queue-read/dequeue failure could therefore leave its retry flag pending with no timer or polling fallback to wake it.
- Unified both call paths through PID 1's alarm scheduler, factored the getitimer/setitimer failure-to-fallback transition into the tested policy, and added GNU89 regression cases for both failure points plus earliest-deadline preservation. Updated the notification workflow's semantic source contract. Exact-head Actions validation is pending; no target firmware or hardware result is claimed.

## 2026-12-25 — Restore atomic cross-session execution wording in handoff

- AI documentation run `51806414454` on `514b63abf22cac4025972f6fee8ec6b753fc3a98` passed the end-of-session checkpoint check but failed the next contract: `SESSION_HANDOFF.md` lacked the exact cross-session phrase `one atomic main commit`.
- Expanded the execution mandate to state the cross-GPT work loop, one atomic main commit per logical slice, non-forced expected-SHA update, exact-head Actions check, and safe checkpoint before context exhaustion. Existing mandatory end-of-session checkpoint wording is retained.
- On `d8efad5...`, the XY-C1 checker passed and target Build was running; Process lifecycle was in progress. Those are ancestor-SHA results and must not be represented as exact validation of this documentation commit.

## 2026-12-25 — Restore mandatory handoff checkpoint wording

- AI handoff documentation run `51806185962` on `d8efad52228d536e720984866440e52b9fd2d840` failed only at the handoff contract check: the current `SESSION_HANDOFF.md` omitted the exact requirement `The checkpoint is mandatory; a document edit is conditional.` even though the protocol itself already enforced an end-of-session checkpoint.
- Expanded the handoff checkpoint section to require a live-state comparison, materiality-gated edits, an explicit no-change conclusion when accurate, and no no-op commit. This restores the required resumability contract; no product source is changed.
- On `d8efad5...`, the AI docs failure is exact and recorded; XY-C1 run `51806186126` and Process lifecycle `51806186077` were still in progress at last check. The prior checker regex repair is not yet validated by the XY-C1 pre-build step.

## 2026-12-25 — Correct escaping in optional FRP checker regexes

- Static review of commit `a029653c9d7214ade469c517ab320e025906a7f9` found the new Python raw regexes were over-escaped: the comment pattern would not remove C comments, and the function-call pattern compiled incorrectly rather than matching a C identifier call.
- Corrected both raw regex literals to `r"/\*.*?\*/|//[^\n]*"` and `r"\bstart_frp\s*\("`. The regression now strips C block/line comments from the APP_FRP-disabled branch and rejects actual calls while ignoring explanatory comments.
- Exact XY-C1 run `51805944513` on `a029653...` was still in progress at last inspection before its checker step. The prior run `51805459265` failed on the comment false-positive before Build; this follow-up fixes the regex implementation itself. No target compile result is claimed yet.

## 2026-12-25 — Ignore C comments when checking the disabled FRP branch

- Exact XY-C1 run `51805459265` on `e621c4ecf9801c59b4ec9187835189cb2590336d` reached `Verify firmware update notification status propagation` and failed at checker line 349. The disabled `APP_FRP` branch correctly returns 0 and contains no call to `start_frp()`; the checker matched the harmless explanatory C comment “this image has no start_frp() symbol” as if it were executable code.
- Updated the source contract to remove C block/line comments before searching for a disabled-branch function call, while still requiring an executable `return 0;` and rejecting any actual `start_frp(` call. This is a false-positive in the regression checker; production source is unchanged.
- On the same SHA, FRP lifecycle `51805459232`, AI handoff `51805458992`, and Process inventory `51805458970` passed. The Process lifecycle aggregate `51805458962` remained in progress at last inspection with no failed steps. XY-C1 Build/TRX/artifact had not started because its pre-build checker failed; this new exact-head run must clear the checker before linking can validate the optional-symbol fix.

## 2026-12-25 — Guard firmware rollback FRP launcher for builds without APP_FRP

- XY-C1 firmware run `51804368116` on `d3e346eef8be6ba6c40c7e68c4100389c18397cc` passed all pre-build checks and compiled third-party dependencies, then failed linking `rc`: `rc.c:(.text.firmware_update_restore_background_services+0x420): undefined reference to start_frp` (and a second reference). `rc.h` declares `start_frp()` only under `#if defined(APP_FRP)`, but the newly added firmware rollback adapter referenced it unconditionally; XY-C1 has FRP disabled.
- Guarded the FRP-specific rollback launch body with `#if defined(APP_FRP)` and return success in the disabled-app branch. This matches the existing firmware snapshot policy, which records FRP as ABSENT when APP_FRP is not selected. Updated the firmware notification source checker to require the compile-time guard and the no-symbol fallback, preventing another optional-app link regression.
- The Process lifecycle run `51804843534` on `65bf86410c040c5ecfcf3a9ba3be441b76597b9a` passed; AI handoff docs `51804843500` and Process inventory `51804843523` on the same SHA passed; FRP lifecycle `51804587238` on `75a777a3d04e4ff24f166c5c99da203beb7f4039` passed. The new XY-C1 exact-head build must verify this linker fix; TRX/artifact were skipped on the failing run.

## 2026-12-25 — Update autostart regression for FRP PID1 notification

- Process inventory/lifecycle run `51804368048` on `d3e346eef8be6ba6c40c7e68c4100389c18397cc` failed in `trunk/user/scripts/tests/autostart_optional_start_status.sh`: the fixture still expected `frp:start`, while boot now correctly calls `/sbin/notify_frp`. The `/sbin` path was neither sandboxed nor stubbed, so the test falsely reported that FRP had not been attempted.
- Rewrote the notifier path to a sandbox executable, added a stub recording `frp-notify` while preserving the simulated FRP failure status, and updated independent-add-on/NVRAM failure assertions. Production code is unchanged; rerun the exact process-lifecycle regression.

## 2026-12-25 — Update FRP checker for status-returning protected start wrapper

- Exact FRP lifecycle run `51804266664` on `68e4396c888cf4ed0893bdd6f91927db6358b5f4` passed shell syntax, watchdog notification, FRPS-only stop, process identity and lock regressions, then failed its source contract because `scripts/check_frp_lifecycle.py` still looked up `void start_frp(void)`. The FRPS authorization change intentionally changes this API to `int start_frp(void)` and requires a checked selector, firewall authorization and fail-closed FRPS-only stop.
- Replaced the stale void-wrapper assertion with executable source contracts for the integer-returning start API, the `frps_enable` read, `services_protected_listener_start_status("FRPS")`, stop-server containment and guarded start/restart calls. The failure was in the checker, not the shell lifecycle regression. Exact-head FRP and XY-C1 checks remain required.

## 2026-12-25 — Align XY-C1 rollback checker with protected FRP startup

- XY-C1 run `51803912808` on `5ed5897c54c185d99d3c04d928bfbb1d59064e8b`, job `160153210621`, failed at `Verify firmware update notification status propagation`. The checker required `system("/usr/bin/frp.sh start")` plus `WIFEXITED(wait_status)`, but firmware rollback had deliberately been moved to `start_frp()` so it shares the PID1 protected-listener authorization and returns its status directly.
- Updated the contract to require `start_frp()`, failure return handling and the post-start process-presence check, and to reject the old direct script invocation. No production code changed; rerun XY-C1 on the exact new SHA to establish Build/TRX/artifact results.

## 2026-12-25 — Cover RC applet packaging in the FRP pull-request workflow filter

- Exact FRP lifecycle run `51803912851` on `5ed5897c54c185d99d3c04d928bfbb1d59064e8b` passed shell syntax, archive extraction, async startup, watchdog notification, role-scoped stop and process-identity regressions, then failed the final source contract: `trunk/user/rc/Makefile` was present once in the push path filter but absent from the pull_request path filter.
- Added the missing pull_request filter entry. The checker continues to require exactly one occurrence in each event filter, ensuring the installed `notify_frp` RC applet packaging path is covered for both pushes and PRs.
- This is workflow/test-coverage alignment only; exact-head FRP Actions must validate this change.

## 2026-12-25 — Fix Python comment syntax in the RC lifecycle regression

- Review of commit `5ed5897c54c185d99d3c04d928bfbb1d59064e8b` caught that the new protected-listener declaration-order assertion had been appended to a Python checker with a C-style block comment. The production prototype-order change is valid, but that comment would make the checker fail to parse.
- Replaced only the comment delimiters with Python `#` comments; the prototype → runtime-refresh definition → call ordering assertion is unchanged. The Process lifecycle workflow executes this checker, so its exact-head run must confirm the corrected syntax and assertion.
- The parent commit's Process/XY-C1 and AI handoff runs were still pending at last inspection. No checker PASS or firmware L3 is claimed until exact-SHA Actions complete.

## 2026-12-25 — Fix RC firewall listener helper declaration order

- Exact XY-C1 run `51802262422` on ancestor production SHA `10fa460b5d17e1c00da24cded733fd3e936fcb07`, job `160147961244`, failed at `Build XY-C1`: `services.c` called `services_stop_protected_listeners_on_revoke()` from `services_refresh_protected_listeners_runtime_policy()` before its static prototype, producing an implicit declaration followed by a conflicting static declaration. TRX verification and artifact upload were skipped.
- The parent main source still contained the same invalid ordering. Moved the sole static prototype before the runtime-refresh definition and added an executable Process lifecycle source-contract assertion for prototype → function → call ordering. Existing path filters already trigger Process and XY-C1 validation for these files.
- No local checkout or target compiler was available. Exact-head Process and XY-C1 Build/TRX/artifact Actions must validate THIS COMMIT; no firmware L3 or physical-router L4 result is claimed.

## 2026-12-25 — Correct FRP checker after PID1 watchdog transition

- Exact-head FRP lifecycle run `51803368482` on `2d063359e4533270fb2485296ed2e4d0c22ca76e` passed all shell syntax, asynchronous startup, FRP watchdog notification, selective FRPS stop, NVRAM-independent containment, procfs identity and lock regressions. It failed only in `scripts/check_frp_lifecycle.py`: the watchdog order assertion still searched for the removed `frp_start` call, and the final regression marker list still expected the old `expect_check_start` helper.
- Updated those source-contract markers to require `frp_notify_pid1`, the new notification-based test helper, and added `trunk/user/rc/Makefile` to the path-filter coverage for the installed `notify_frp` symlink. No production code changed. Re-run FRP/Firewall/Process/XY-C1 Actions on the new SHA.

## 2026-12-25 — Gate wildcard FRPS listeners through PID1 firewall authorization

- FRP's generated server configuration publishes wildcard `bind_port`, dashboard and HTTP vhost listeners. Its watchdog, boot autostart and firmware-update rollback could start FRPS directly, bypassing the protected-listener policy used by other LAN-facing services.
- Added `/sbin/notify_frp` as a fixed rc applet that queues the existing PID1 `RCN_RESTART_FRP` path. Watchdog and autostart enqueue instead of launching; firmware rollback calls the checked C start wrapper. FRPS start/restart require a checked `frps_enable` selector and protected-listener authorization; selector-read or authorization failure triggers a role-scoped stop.
- Runtime firewall revocation stops FRPS under the existing lifecycle lock without depending on NVRAM or terminating outbound FRPC. Exact process identity preflight and verified TERM-to-KILL escalation are retained. Added shell/source-contract regressions for PID1 notification errors, role isolation and UNKNOWN procfs state. Exact-head Actions are pending; no production firmware build or hardware test is claimed.

## 2026-12-25 — Update UDPXY detached-start checker after firewall gate

- Exact-head WAN route run `51802262177` on `10fa460b5d17e1c00da24cded733fd3e936fcb07` failed only in its shared detached-daemon readiness stage: `scripts/check_udpxy_startup.py` still expected the pre-gate local declaration without `listener_status`. The Process lifecycle run `51802262097` and Firewall Startup Stability run `51802262228` both passed on the same SHA, including the new SmartDNS/UDPXY/XUPnPD paths.
- Updated the UDPXY checker to require the new `listener_status` local. Its existing ordered assertion already checks disabled → protected-listener firewall gate → interface validation → process inventory. This was a stale source contract, not a runtime or compiler failure; the WAN workflow must rerun on the new SHA.

## 2026-12-25 — Fail closed for wildcard SmartDNS listeners

- The generated SmartDNS configuration binds its primary UDP listener to `:$sdns_port` (all IPv4 interfaces), or `[::]:$sdns_port` when IPv6 server mode is enabled; TCP listeners use the same wildcard forms. The optional secondary server also defaults to an empty address, producing `bind :$sdnse_port`, with optional `[::]` dual-stack listening. SmartDNS documentation confirms `:port` listens on IPv4 and `[::]:port` listens on IPv4/IPv6; restricting a listener to one interface requires an explicit `@device`. citeturn178410search0turn178410search1
- Added the shared `services_protected_listener_start_status("SmartDNS")` check to both checked boot-start and runtime-restart paths. Disabled SmartDNS may still run its shell restart handler to clean up stale state; enabled SmartDNS cannot bypass firewall authorization. Added `stop_smartdns` to runtime protected-listener revocation under `APP_SMARTDNS`, so a failed firewall refresh also requests shutdown of an already-running instance.
- Extended the dedicated SmartDNS lifecycle checker to pin wildcard bind configuration, checked enabled-mode ordering, both startup gates, and runtime stop registration. The Process Lifecycle workflow already runs this checker and includes `services.c` in its path filters. No local build/test is claimed because a local checkout remains unavailable; exact-head Actions validation is required.

## 2026-12-25 — Update shared RC integration contract for protected IPTV listeners

- Exact Process lifecycle run `51800921949` on `ed27edc0836dad4f1bf8e6db5bb681a8eb8aeb0b` passed the earlier lifecycle regressions, including the IPTV-specific stages, then failed in `scripts/check_process_lifecycle_integration.py` because its UDPXY source contract still required the pre-gate local declaration `int port = 0, port_status, port_enabled, interface_status;`.
- Updated the integration contract to require the new `listener_status` local and assert disabled → protected-listener authorization → interface snapshot → proc inventory ordering for UDPXY. Added the analogous disabled → XUPnPD authorization → LAN snapshot → proc inventory ordering check. The failure was a stale source assertion, not a C compile or runtime regression; exact-head Process lifecycle, Firewall Startup Stability, XUPnPD storage, and XY-C1 validation are still required after this checker update.
- The exact-head Firewall Startup Stability run `51800922380` passed; XUPnPD trusted storage run `51800921794` passed. XY-C1 firmware validation remained in progress at handoff.

## 2026-12-25 — Gate wildcard IPTV HTTP listeners on verified firewall state

- Security review found that `start_udpxy_locked()` launches UDPXY without an explicit listen address. UDPXY documents `-a` as the listen-address option and defaults it to `IPv4_ALL`, so an enabled proxy can bind a wildcard HTTP listener while router firewall startup is failed or unverified. XUPnPD also publishes an HTTP port without a matching protected-listener authorization check.
- Routed both enabled launch paths through the shared `services_protected_listener_start_status()` gate before process inventory, storage/config mutations, or daemon launch. Disabled services remain no-ops; AP and verified router-mode behavior continue to be decided by the existing central firewall policy.
- Added UDPXY/MSD Lite and (when built) XUPnPD to runtime listener revocation, so an unsuccessful runtime firewall refresh attempts to stop already-running IPTV listeners. Exported the shared gate in `rc.h` and extended the UDPXY, XUPnPD, and IPTV lifecycle source contracts to pin disabled → authorization → inventory ordering and revocation coverage.
- Existing Process Lifecycle and Firewall Startup Stability workflow path filters already include the changed C sources, header, and regression checkers. Exact-head Actions validation is required after publication. The container has no working GitHub DNS/checkout, so no local compilation or regression PASS is claimed.

## 2026-12-25 — Update firewall notification checker for propagated listener teardown errors

- Exact-head Firewall run `51800642806` and USB modem/WAN run `51800642736` on `76ba8dd20cfc8b2e4bb26bf77e74f223ee382450` passed the new listener policy test, the CLI firewall result contract, and the modem/WAN propagation checks. Both then failed on a second stale assertion in the shared checker: the FIREWALL notifier expected a bare runtime-refresh call, while the implementation now correctly nests it in `rc_notify_merge_action_result()` so containment failures are reported.
- Updated the remaining branch token to require that result-propagating wrapper while retaining notification ordering assertions. Source is unchanged; latest exact-SHA Firewall, USB modem/WAN, XY-C1 and Process Actions must close the regression loop.

## 2026-12-25 — Order nested CLI status contract by outer return assignment

- Static review of checker commit `72bae050851cdbed563e8b981831468d7fe5241f` found the new order assertion mistakenly placed the inner listener-refresh call before its enclosing `ret = rc_first_service_start_status(` expression. In C source the outer assignment necessarily appears first; the separate compact assertion already verifies the nested argument structure.
- Corrected the order check to enforce firewall invocation → mode read → combined return assignment, retaining the nested-expression tokens separately. Await exact-head Firewall, XY-C1 and Process Actions after this checker-only fix.

## 2026-12-25 — Use the shared whitespace normalizer for CLI firewall contract

- Before another Actions run, review of the checker-only commit `22d2d96fe3d6cca1c382c82ce4e45f561d84c44c` caught an over-escaped regular expression in its new normalization line. Replaced it with the checker's existing `compact()` helper and explicit assertions for the nested first-error expression.
- No production code changed. The exact-head Firewall Startup run `51800479151` must validate the corrected source contract along with the policy suite.

## 2026-12-25 — Align shared modem/WAN checker with firewall containment result propagation

- Firewall Startup Stability run `51800269806` on exact SHA `103f9b2de30298d1bad709200609f0c7407968d4` passed the firewall policy compile/run, runtime listener revocation source contract, UPnP restart policy, and workflow path contracts. It then failed in the shared `scripts/check_modem_wan_start_status.py` because the CLI firewall branch no longer assigns `ret = firewall_status`: it correctly combines the firewall result with the new listener-containment result via `rc_first_service_start_status()`.
- Updated the checker to assert that nested status-combination expression and preserve the restart → mode-read → listener-refresh → returned-status order. Production source is unchanged; exact-SHA Firewall and dependent regressions must confirm the updated contract.

## 2026-12-25 — Bind listener revocation test before workflow source assertions

- Firewall Startup Stability run `51800096403` on exact SHA `2e0ca25bce4b9698e28ea7066946807aac40059e` compiled and executed the new GNU89 ASan/UBSan policy test successfully, then failed in its inline source contract with `NameError: startup_test is not defined`. The newly-added test marker assertion referenced the test file without loading it in this step.
- Added the explicit `tests/firewall_startup_policy.c` read next to the other source inputs. The firmware/policy implementation is unchanged; exact-head Firewall and Process Actions must validate the complete contract after this checker-only fix.

## 2026-12-25 — Stop already-running wildcard listeners when runtime firewall authorization is revoked

- Caller-backed review found that the runtime firewall refresh only cleared the future-start authorization flag. A router-mode transition or failed firewall/NAT refresh could therefore leave HTTPD, telnetd, SSHD and enabled optional wildcard listeners running under the previous authorization.
- Added a tested stop sweep for every service gated by the protected-listener policy. The sweep attempts all teardown callbacks, preserves the first failure, and the notification/CLI callers now propagate containment errors.
- Added sanitizer-backed callback coverage plus workflow source contracts for the stop inventory and all caller status paths. Exact-head Actions and production firmware validation remain pending.

## 2026-12-25 — Align Process workflow AdGuardHome rollback contract with guarded service startup

- Exact Process lifecycle run `51798747118` on `35e03b60d6051b9ab0a2703e220867b4ab27c134` passed earlier service snapshot/policy tests and reached the inline firmware rollback contract, then failed at its old assertion that `firmware_update_start_adguardhome()` directly invokes `/usr/bin/adguardhome.sh start`. The current wrapper is feature-guarded and delegates to `start_adguardhome()` in `services.c`, which checked-reads `adg_enable`, skips disabled mode, then applies the protected-listener firewall gate before launching.
- Replaced the obsolete bypass expectation with assertions for the `APP_ADGUARDHOME` compile-time guard, wrapper delegation, checked enabled-mode read, disabled-mode early return, protected-listener gate ordering, and final service script invocation. The dedicated firmware checker had already been aligned to this service implementation; this closes the duplicate stale contract in the Process workflow.
- Exact-head Process lifecycle and XY-C1 validations are required after publication; no firmware build or host test result is inferred from this checker edit.

## 2026-12-25 — Normalize firewall notification branch before ordered assertions

- Exact USB-modem and Firewall Startup Stability runs `51798508222` and `51798508218` on `e66ad6c6d7bffb3bbe8ef7c1381a5baf4fffa168` reached the new branch-specific contract but failed because `compact()` preserves single spaces; its tokens did not match the whitespace-free C fragments the contract intended to test.
- Switched only the extracted `RCN_RESTART_FIREWALL` branch to the same whitespace-free normalization already used for global RC call counts. Its required capture/merge/mode/first-error/listener-refresh tokens are consequently compared consistently, while branch scoping and order checks remain unchanged.

## 2026-12-25 — Update PPPoE semantic ordering check for LAN ingress gate

- WAN route operation run `51798426657` on `088cd4b177d7ae233eeaf19e0b58001f474fd891` passed the PPPoE shell regression and the preceding WAN route/PPP lifecycle checks, then failed in `scripts/check_pppoe_mwan_status.py` line 240 because its source-order assertion still searched for the old classifier prefix `PREROUTING -m comment`. The production rule now correctly emits `PREROUTING -i br0 -m comment`.
- Updated the semantic checker to anchor the order assertion to the LAN-bridge-scoped first classifier, while retaining the private route → fwmark rule → classifier ordering check. Runtime PPPoE and WAN DHCP tests passed on the same SHA; the WAN route workflow's source checker must rerun on the updated checker SHA.

## 2026-12-25 — Normalize captured-status tokens in modem source checker

- Firewall Startup Stability run `51798318010` on `bc7ec9d59e1daf8d2d782a8a9443f23acef2ea09` passed the corrected workflow notification-function split and ran the shared modem/WAN source checker. It then failed because the new checker compacted the C branch whitespace but its required declaration token still included a space after `int`; the source contains `int nat_module_status = ...`, which compacts to `intnat_module_status=...`.
- Removed the unmatched type-prefix space from both captured-status tokens, keeping the remainder of the branch-scoped order assertions against the compact source unchanged.

## 2026-12-25 — Make PPPoE-MWAN fixture reset deterministic

- Exact WAN/PPPoE runs on `d12afcb734f8f5e367bcc32b688f0fb534ae7a7f` passed the sparse-peer assertions but then stopped when the next sparse test attempted to `mkdir ppp2` while a prior fixture had left that directory behind. The original `reset()` cleared log/state files but never removed extra mocked interfaces, so a ppp2 created in one scenario leaked into the next.
- Updated `reset()` to recreate the mocked sysfs interface tree from scratch and clear PPP2_UP along with the other scenario overrides. Also fixed the second copy of the unavailable-peer negative grep, which still lacked `--` before its leading `--set-mark` pattern and produced a grep option error/false PASS.
- The subsequent two-peer tests now get ppp0+ppp1 regardless of which sparse topology ran before; exact WAN/PPPoE/DHCP CI must confirm all cases.

## 2026-12-25 — Fix firewall workflow notification signature escape

- Firewall Startup Stability run `51797979656` on `9f69a6a3c94871f62b19472ee7301ea8c0ad8ecf` passed the corrected helper-owner assertion, then failed at inline Python line 20 with `IndexError`. The workflow split `rc.c` on the literal two-character sequence `\\n`, although the C function signature contains an actual newline between `void` and `handle_notifications`.
- Changed the Python string escape to `\n` so the split matches the source signature and the existing per-notification branch checks can run. Earlier firewall C policy compilation and its unit regression passed on the failed run; the rest of that step was skipped after the source-contract exception.

## 2026-12-25 — Read AdGuardHome rollback gate from its service implementation

- XY-C1 run `51797947692` on `b94c4d16871dde4004ee3b0a0f23fe741231c3a0` passed the new feature-guard/delegation checks, then failed because the expanded checker looked for `start_adguardhome()`'s NVRAM/firewall gate in `rc.c`; that implementation is in `services.c`, already loaded as `services_source`. The source call spans multiple lines, so the checker must normalize whitespace before asserting it.
- Updated the test to extract the service function from `services_source`, normalize it, and verify checked enable-mode read → disabled-mode return → protected-listener firewall gate → script invocation. The wrapper in `rc.c` remains checked for its compile-time feature guard and delegation.
- Exact-head XY-C1 and process-lifecycle checks remain required.

## 2026-12-25 — Count both guarded NAT reload notification paths

- The exact USB modem run `51797904729` on `9917fd8bd0412c47bbf2b988a8bfdaed089af199` exercised the new branch-scoped firewall contract but failed one remaining global count: the checker expected only one `nat_module_status = reload_nat_modules()` call in `rc.c`. Inspection confirmed there are two legitimate calls: one in the guarded `RCN_RESTART_NETFILTER` branch and one in `RCN_RESTART_FIREWALL`, each merging the captured result; no branch uses the obsolete inline reload expression.
- Corrected the global source-contract counts from one to two. The detailed firewall-branch contract remains scoped to `RCN_RESTART_FIREWALL` and still verifies its first-error and protected-listener refresh order.

## 2026-12-25 development log — WAN6 consistency and wireless lifecycle

- Made the AliyunDrive procfs late-arrival regression deterministic using a filesystem marker that survives command-substitution subshells.
- Added a checked NVRAM transaction for DHCPv6 lease-callback mode plus automatic LAN/DNS flags; reused the WAN startup snapshot in the DHCPv6 launcher so mode and startup flags do not come from different generations.
- Added a checked atomic selector/flag snapshot for WAN6 static address/DNS classification.
- Aligned DHCPv6 source-contract checkers and WAN route/read-status workflow assertions with the shared internal startup helper.
- Continued the concurrent wireless-restart rollback work by checking its source-contract failures and subsequent corrected workflow runs; no claim is made for a firmware artifact while XY-C1 remains pending.
- Verification IDs and the exact current-main Actions snapshot are recorded in `SESSION_HANDOFF.md`.
