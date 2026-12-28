## 2026-12-28 — Serialize full radio restarts through PID 1

- Parent main: `16c08715ba3ee7ac38f05145a473805d05325258`; result: THIS COMMIT.
- Caller review found `radio2_restart` and `radio5_restart` ran `restart_wifi_rt/wl(..., 1)` directly in short-lived RC applets. Those full config/driver transitions have no enclosing cross-process lifecycle lock; parallel band restart applets could interleave stop/start and DBDC peer recovery. PID 1 already has `RCN_RESTART_WIFI2/5` handlers with checked scheduled-target resolution and the same restart functions, processed through its serialized notification loop.
- Routed both aliases through `notify_rc_status(RCN_RESTART_WIFI2/5)`. Extended `check_rc_service_alias_dispatch.py` to assert both child-to-PID1 handoffs and the retained checked target/restart dispatch; wired it into Wireless Radio State push/PR validation. DHCP AP-host preflight checks remain intact.
- Exact parent `16c0871` Actions: 10/10 completed PASS, including DNSMasq lifecycle, AI handoff and related MiniUPnP/HTTPD/802.1x checks. XY-C1 #52313562881 and DBDC #52313562880 remain in progress on product-source SHA `dcad132e`; no MIPS L3 or physical-router L4 is claimed.

---

## 2026-12-28 — Align Wing lifecycle contract with PID 1 DHCP dispatch

- Parent main: `fb28d1bb28ce691763b0260a79fd67e2a17b3197`; result: THIS COMMIT.
- Exact push run `#52314257630` failed only at `scripts/check_wing_dnsmasq_lifecycle.py:68`: all preceding DNSMasq C/policy regressions and Wing shell regressions passed, but this second checker still required the `restart_dhcpd` child alias to call `restart_dhcpd()` directly.
- Updated that assertion to require `notify_rc_status(RCN_RESTART_DHCPD)` and forbid the stale direct return path. The existing check that the underlying `restart_dhcpd(void)` function owns the DNSMasq lifecycle lock is retained; no product source behavior changed in this validation-only repair.
- New push Actions must validate the updated checker. MIPS L3 and physical-router L4 are not claimed by this script-only commit.

---

## 2026-12-28 — Align DNSMasq source contract with PID 1 DHCP restart dispatch

- Parent main: `dcad132e84d8c49726e7091d09d179078877027c`; result: THIS COMMIT.
- Exact-head Actions for `dcad132e84d8c49726e7091d09d179078877027c`: 60 runs observed (28 success, 11 in progress, 20 queued, 1 failure). DNSMasq lifecycle run #52313562900 was the only completed failure at this poll.
- Its daemon-start/status regression had passed the earlier C compile and runtime policy regressions, then failed at inline Python `<stdin>:284` on the stale assertion `ret = restart_dhcpd();`. The child alias now correctly queues `RCN_RESTART_DHCPD`; PID 1 owns the AP/router mode check and AP-mode host refresh. Replaced the stale assertion with a required `notify_rc_status(RCN_RESTART_DHCPD)` check and a prohibition on the old direct return path. The dedicated `check_rc_service_alias_dispatch.py` independently validates the PID 1 handler's fail-closed mode handling and host-refresh ordering.
- Caller-backed review of the remaining direct `restart_dns` and `restart_networkmap` aliases found their lifecycle-locked helpers use process inventory/identity validation and live bridge-readiness checks, not PID 1-only boot snapshots. No speculative routing change was made.
- The new commit needs a fresh exact-head Actions run. No complete local checkout, local compile, MIPS L3 or router L4 is claimed.

---

## 2026-12-28 — Route DHCP daemon restart alias through PID 1

- Parent main: `8a56bf821f4e914bac3611f523427413de60f2f9`; result: THIS COMMIT.
- Caller-backed review found that the short-lived `restart_dhcpd` RC applet called `restart_dhcpd()` directly, bypassing PID 1's `RCN_RESTART_DHCPD` dispatch. That dispatch performs a checked AP/router-mode read, refreshes AP-mode hosts, and starts DNSMasq only after the host refresh succeeds. The service's own lifecycle lock did not provide this PID 1 mode/host context.
- Routed the applet through `notify_rc_status(RCN_RESTART_DHCPD)`. Added `scripts/check_rc_service_alias_dispatch.py` to pin the child queueing contract and PID 1's unknown-mode fail-closed / AP-host-refresh / router-mode behavior; wired the checker and path filter into Firewall Startup push and pull_request validation.
- No complete repository checkout or firmware build is available here. Exact-head Actions must validate this commit; MIPS Build/TRX/artifact L3 and physical-router L4 are not claimed.

---

## 2026-12-28 21:53 UTC+8 — Remove the remaining inline-firewall CLI source expectation

- Parent main: `08f9b619500adf61832b880cf57505cc015d0510`; result: THIS COMMIT.
- Exact-head checks on `08f9b619500adf61832b880cf57505cc015d0510` validated the telnetd checker, VPN checker, modem/WAN source contract, notification-queue workflow, and AI handoff contract. Firewall Startup still found a second, older inline Python assertion later in the same step that required the `restart_firewall` alias to run the full firewall lifecycle in the child process.
- Replaced that stale assertion with the same queue contract: the alias must enqueue `RCN_RESTART_FIREWALL` and must not call the firewall refresh implementation. Existing assertions separately inspect the PID 1 notification handler for NAT reload, serialized firewall rebuild, protected-listener refresh, and result propagation.
- At checkpoint, the Firewall Startup step was the sole confirmed fail on this SHA; XY-C1 cross-build and several lifecycle jobs remained in progress. No firmware result is claimed.
- No local checkout is available. Re-run the corrected Firewall Startup workflow on the new exact SHA, then close out the still-running jobs and continue independent caller-backed review.

---

## 2026-12-28 21:51 UTC+8 — Align legacy source contracts with PID 1 RC alias dispatch

- Parent main: `e1537ebd1f93f0b677f2b8ea7696cf6a95c5a79e`; result: THIS COMMIT.
- Exact-SHA Actions for `e1537ebd1f93f0b677f2b8ea7696cf6a95c5a79e` exposed stale source contracts, not runtime or compile failures. Telnetd lifecycle expected the CLI alias to call `run_telnetd()`; VPN server lifecycle expected a direct `restart_vpn_server()`; the modem/WAN checker expected the CLI alias to perform the firewall lifecycle inline; the notification-queue workflow also expected the old direct telnetd call. Those expectations contradict the deliberate PID 1 queue handoff.
- Updated the affected scripts/workflows to require `notify_rc_status(RCN_RESTART_TELNETD)`, `notify_rc_status(RCN_RESTART_VPNSVR)`, or `notify_rc_status(RCN_RESTART_FIREWALL)` in the short-lived alias while retaining assertions that PID 1 handlers perform the operation and aggregate results.
- Corrected the Firewall Startup regression's VPN dispatch slice to inspect bytes immediately following the exact `RCN_RESTART_VPNSVR` handler marker. The former end-marker split was brittle.
- Parent-SHA Actions: Firewall Startup, VPN server lifecycle, telnetd lifecycle, modem/WAN, PID 1 notification queue, and Process inventory failed at source assertions. Related focused C compile/regression steps passed before these failures. The six stale source-contract failures are being corrected together.
- No full local checkout is available; no local build/host test is claimed. Fresh exact-head Actions are required; firmware results from older SHAs do not carry forward.

---

## 2026-12-28 21:45 UTC+8 — Keep direct VPN server restart in PID 1

- Parent main: `7952825e215644d88460a39488b490c4b5eae181`; result: THIS COMMIT.
- Continued the RC alias caller trace and found `/sbin/restart_vpn_server` called `restart_vpn_server()` in the short-lived alias process. `start_vpn_server_locked()` checks `services_remote_listener_start_status()`, which reads PID 1's process-local firewall/WAN authorization snapshot. In a child process that flag is default-denied; restart can stop the running server and then refuse to relaunch it even when PID 1 had verified the prerequisites. The PID 1 `RCN_RESTART_VPNSVR` handler already owns the intended restart.
- Changed the alias to enqueue `RCN_RESTART_VPNSVR`. Extended the Firewall Startup source contract to assert the direct alias forwards and the PID 1 handler dispatches `restart_vpn_server()`.
- Exact parent-SHA `7952825e215644d88460a39488b490c4b5eae181` push Actions were queried: 60 runs returned, with no FAIL observed at the poll; most relevant runs were still queued/in progress. Those do not validate this commit. Local checkout/host suite unavailable; no compile or MIPS firmware result is claimed. Check fresh exact-head Firewall Startup and XY-C1/DBDC Actions.

---

## 2026-12-28 21:43 UTC+8 — Route context-sensitive service aliases through PID 1

- Parent main: `6a5fd6b486711ba153fa5f409f5c6cf7c37ecde2`; result: THIS COMMIT.
- Caller-backed review found `/sbin/run_telnetd` and `/sbin/restart_firewall` are links to the shared RC binary and execute in short-lived processes. Those processes do not own PID 1's `services_set_protected_listeners_boot_policy()` snapshot: the runtime gate therefore sees default-denied state, while direct firewall refresh can run containment stops against live daemons using an uninitialized boot context. The direct firewall branch also omitted the PID 1 handler's NAT-module reload.
- Changed both aliases to enqueue `RCN_RESTART_TELNETD` / `RCN_RESTART_FIREWALL`; PID 1 now performs the existing locked service/firewall path with its persistent boot context. Extended the Firewall Startup workflow's source contract to require forwarding from the child aliases and verify that PID 1 retains the actual telnetd, NAT, firewall and listener-refresh dispatch.
- Local checkout/host suite unavailable; no local compile or host regression is claimed. Exact-head push Actions must validate this commit. MIPS firmware L3 and hardware L4 are not claimed.

---

## 2026-12-28 — Preserve unknown MiniUPnP interface-index errors

- Parent main: `41b97a6aa2a6e765f27620169fde082578ea3874`; result: `272b455fd8fb2884885e82ab9c59a22d620f1a91`.
- Caller-backed review found `miniupnpd_lan_interface_check_live()` classified every zero return from `if_nametoindex()` as a missing interface. That collapsed permission, resource, and errno-less failures into MISSING rather than UNKNOWN/UNAVAILABLE.
- Added `miniupnpd_lan_interface_index_status()`: a nonzero index is READY; only ENODEV/ENXIO are MISSING; all other zero-index results are UNAVAILABLE. The live probe clears errno before lookup, classifies the result before opening the ioctl socket, and preserves the errno or uses EIO when none is available.
- Added cases for READY, ENODEV/ENXIO, EACCES/EPERM/EIO, and errno-less failure. The MiniUPnP workflow enforces helper behavior, source ordering, and regression cases.
- Focused GNU89 / `-Wall -Wextra -Werror` / ASan / UBSan host regression PASS. Exact SHA 272 Actions: 23 PASS, 0 FAIL, 1 PENDING; DBDC both boards Build/TRX/artifact PASS, XY-C1 #52300109967 still pending. No full local firmware build or hardware L4 is claimed.

## 2026-12-28 — Align process lifecycle checker with hardened log regression

- Parent main: `1783c83add0c3aa99c24d27ce6adba969abe23d6`; result: `41b97a6aa2a6e765f27620169fde082578ea3874`.
- `shutils_log_errno.c` uses `logmessage("errno-test", "probe %d: %s", 17, untrusted_value)`, while `check_process_lifecycle_integration.py` still expected the former two-argument marker. Updated the checker to the exact test call; no production source changed.
- Exact Process inventory/fail-closed #52299576100, service ESRCH race #52299576104, LLTD lifecycle #52299576170 and HTTPD #52299576174 PASS.

## 2026-12-28 — Repair mdev SIGUSR2 checker and preserve IPv6 output contracts

- PID 1 consumers had moved to the four-output `init_signals()` contract. `1c5ce0a67cc14e6cb3d97d2dbfaecdc27c889148` updated the five stale mdev workflow call markers and SIGUSR2 assertions; `1783c83add0c3aa99c24d27ce6adba969abe23d6` fixed malformed embedded Python assertion syntax. Exact mdev #52299507904 PASS.
- The IPv6 restart policy regression retained both legacy WAN-route and new DNSMasq stop-gate output markers in `4e5fded0594d31092e869085851401edeb8e7acc`. WAN route #52299330053, IPv6 service-type #52299330082, Process inventory #52299330078, AP/router #52299330162, HTTPD #52299330121 and NVRAM #52299330526 PASS.
- XY-C1 #52299330047 was host-only for that checker/test-only SHA: Build, TRX, and artifact steps were SKIPPED, not firmware L3 evidence.

## 2026-12-28 — Repair dependent workflow and PID 1 source-check contracts

- `655d74133a7d46a0c1bb461bcb60fcd977243234` removed a duplicate `net_wan.c` path from Firewall Startup workflow triggers.
- `fe4257ff47aece9cbb584c9fbd81798153cb6eba` aligned PID 1 boot and NVRAM transaction checkers with the four-output SIGUSR2 status contract. `8e11cfbe04764f8b6f37c41e223dc18609239d2e` repaired the dependent WAN-route IPv6 output marker.
- These were checker/workflow-only repairs, not product-source builds. Firmware L3 must always be tied to the exact production-source SHA.

---

## 2026-12-28 — Align SIGUSR2 and IPv6 restart checker contracts

- Parent main: `7ae4c12c86d81da922aa21369c0560e7ca310c66`; result: THIS COMMIT.
- Exact-head checks on `7ae4c12c`: DNSMasq lifecycle #52298210915 PASS; Firewall Startup #52298210933 PASS; Process lifecycle inventory #52298211040 PASS; WAN DHCP callback #52298211086 PASS; HTTPD security #52298210941 PASS; AP/router checked-consumer #52298211010 PASS; IPv6 service-type #52298210863 PASS. XY-C1 #52298210965, Wireless DBDC #52298211042, Process inventory #52298210812 and NVRAM #52298211032 were still IN_PROGRESS at inspection.
- Two exact-head checker failures were isolated:
  - PID 1 / mdev / process consumers failed in `scripts/check_dev_init_boot.py` at the SIGUSR2 merge assertion because `sigusr2_block` is whitespace-collapsed, but the expected token incorrectly includes a space immediately after `pid1_signal_status_merge(`. Production `init.c` calls `pid1_signal_status_merge(signal_status, sigusr2_safety_status)`; corrected the source contract to match that exact compact form. The PID 1 clock-init and dev_init shell regressions passed before the checker error.
  - WAN route #52298211002 passed all C policy regressions and failed only its final inline checker: the expected IPv6 policy-test output still used the previous message, while the new DNSMasq stop-gate test correctly prints `IPv6 restart runtime-mode, DHCPv6 stop-failure and DNSMasq stop gate policy: PASS`. Updated the workflow assertion to the actual output; the new production stop gate and unit cases remain unchanged.
- This commit changes only two test contracts. Structural pre-commit checks verified the exact production SIGUSR2 merge spelling and the IPv6 test's current PASS string. Re-run Process/mdev/Aliyun WebDAV/ WAN-route Actions on this exact commit. No firmware build or hardware validation is claimed.

---

## 2026-12-28 20:37 UTC+8 — Revoke AP-boot listener exception on a WAN-only router-mode transition

- Parent main: `60acc090c0a6f94948357593712b964265f44623`; result: THIS COMMIT.
- Exact-head Actions for `60acc090c0a6f94948357593712b964265f44623`: 10/10 push workflows completed SUCCESS, 0 pending, 0 failures. This includes FRP asynchronous lifecycle, HTTPD authentication/security, process and MiniUPnP regressions, 802.1x, and the AI handoff contract.
- Caller-backed review found a listener authorization gap. `full_restart_wan_with_start_status()` documents that a WAN restart can be the only notification for an AP/router mode transition. It revoked listeners on unreadable-mode and current-AP exits, but the current-router path proceeded without refreshing the listener runtime policy. When PID 1 had booted in AP mode, protected local listeners retained the AP boot exception and could later be restarted after entering router mode without a router INPUT firewall refresh. The existing policy already explicitly rejects AP-boot authorization in router mode; this path simply failed to invoke it.
- Added a policy predicate for the verified AP-boot -> router-mode transition and a service helper that uses the existing runtime revocation machinery with firewall status `EIO` (fail closed). The WAN restart invokes it before interface/route reads and aborts if listener containment fails. Router boots are unaffected; unknown mode and AP-mode paths retain their existing handling. Added a host regression for transition predicates, source-contract checks, and included `services.c` / `net_wan.c` in push path filters so future fixes trigger this workflow.
- Local validation: isolated C policy regression compiled with `-std=gnu89 -Wall -Wextra -Werror -fsanitize=address,undefined` and passed. Full repository firewall startup unit and static checker are delegated to exact-head Actions; no full firmware build or hardware validation is claimed.

---

## 2026-12-28 20:19 UTC+8 — Align FRP idempotence source-check anchor

- Parent main: `615c21134f17b9dd68bafad463ff496111470bbd`; result: THIS COMMIT.
- Exact-head FRP run `52293231376` reran the complete download, extraction, asynchronous startup, crontab, boot, config, process-stop, lock, and CA-seeding regressions successfully. The final Python source-contract step failed because the checker searched for the old comment text `# A complete package is reused;` after the test comment changed to `# A complete package is reused by the extractor ...`. Its case extraction therefore returned an empty string; the test itself passed.
- Updated the checker anchor to the current test comment. The direct extractor invocation and no-Make requirement remain enforced. AI handoff contract `52293231222` passed on the same parent SHA.
- Validation: inspected the exact failing traceback and source strings; verified the corrected anchor selects the idempotence block and its direct extractor call. Full FRP workflow must rerun on this commit. No product source changed; L3/L4 are not applicable.

---

## 2026-12-28 20:17 UTC+8 — Isolate FRP extraction idempotence from downloader cache validation

- Parent main: `4e04afe9b517383875328174013443a2938dc6c6`; source/test baseline: `bd3c88101b717e76a0ef25bc3c935294b827806b`; result: THIS COMMIT.
- Exact-head FRP workflow `52292437713` on the source/test baseline failed at the extraction-idempotence case. The test prepended a tar mock that rejects every tar command, then invoked `make extra_test`; the newly required `download_test` prerequisite correctly re-validates the cached archive with `tar -tzf`, rejects it under the mock, and attempts the real release URL (404 in CI). This is a test-isolation defect, not a demonstrated production extraction failure.
- The idempotence fixture now invokes `frp_extract.sh` directly while the tar mock rejects all tar use. The standalone FRP source checker requires that isolated invocation and rejects reintroducing the Make downloader prerequisite into this case. Other Make-based fixtures continue to verify their pinned local archive cache.
- Local validation: `sh -n` on the complete production `frp_extract.sh` and an isolated complete-package idempotence invocation with tar forbidden both PASS. The full repository regression was not run locally because a complete checkout is unavailable; verify the exact-head FRP Actions on this commit. No product firmware source changed; L3/L4 are not applicable to this test-only correction.

---

## 2026-12-28 20:22 UTC+8 — Adapt FRP extraction tests to verified-download prerequisite

- Parent main: `6cc508d45afb3c1e85ebcd193dbfebd1708476e1`; result: THIS COMMIT.
- Exact-head FRP workflow `52291768838` on `729ac13f210047f0002c34af9fe1153330f5eb63` passed all archive download/checksum/cache tests and shell syntax checks, then failed at the first extraction test because the isolated Makefile fixture did not include the newly required `frp_download.sh` prerequisite. The failure is a harness setup mismatch; the production Make dependency is still needed to serialize parallel builds.
- Each Make-based fixture now copies the downloader as well as the extractor, computes the generated fixture archive's SHA-256, and passes it through to the prerequisite. The downloader therefore validates and reuses the local archive cache without network access before the extraction regression runs. The checker enforces this for the normal, partial-failure and traversal fixtures.
- Re-run the FRP lifecycle workflow on this exact commit; the previous run's download regression was PASS and extraction failed before reaching the extractor.
 
---

## 2026-12-28 20:09 UTC+8 — Fix PID 1 boot checker whitespace normalization

- Exact-head `1eae0a3dc1ae70234b2127cdae6be4cec1c6621e` passed the RC boot/WAN/firewall/LAN policy regression, but mdev configuration failed in `scripts/check_dev_init_boot.py:695`. Three copies normalized source using `" ".join(loop.split())` but compared the four-argument `init_signals()` call and the preceding SIGUSR1 block using whitespace-free tokens.
- Added a separate `loop_minified` source view in all three checker sections and routed only the no-whitespace call/order assertions through it. Kept `loop_compact` unchanged for assertions that intentionally retain token spacing. No firmware source changed.
- The exact-head failure is mdev workflow run `#52291599878`, job `#161716243089`, step 13. A later main commit `729ac13f210047f0002c34af9fe1153330f5eb63` independently fixed FRP archive sequencing; this checker patch is based on that current main. Fresh PID1/mdev and HTTPD checks are required.

---

## 2026-12-28 20:16 UTC+8 — Serialize FRP archive download before extraction

- Parent main: `1eae0a3dc1ae70234b2127cdae6be4cec1c6621e`; result: THIS COMMIT.
- Found a parallel-build race in `trunk/user/frp/Makefile`: `all` listed `download_test` and `extra_test` as independent prerequisites. A normal `make -j` may start archive extraction before the verified download/cache publication has completed, causing intermittent missing/partial archive failures.
- Make `all` depend on `extra_test`, and make `extra_test` explicitly depend on `download_test`; declare the command targets phony so stale same-named files cannot suppress either operation. Extend `check_frp_lifecycle.py` to enforce the dependency graph and phony declarations.
- The FRP lifecycle workflow already covers both changed paths and runs its source checker plus archive download/extraction regressions; exact-head Actions are required. This is a build-order fix; release version, HTTPS and pinned SHA-256 remain unchanged.
 
---

## 2026-12-28 20:13 UTC+8 — Normalize PID 1 main-loop call checks in boot checker

- Parent main: `f17a9368f4116a2db97402a8cfc574d665470e3d`; result: THIS COMMIT.
- Exact `46147e55e67eeab21ea7d7749f517800c98d4383` mdev/boot Actions compiled and passed the PID 1 signal, console, router-result and file-presence policy tests, plus the dev_init boot shell regressions, then failed at `check_dev_init_boot.py:695`. The four-argument `init_signals()` call is wrapped across C source lines, but three duplicated boot-contract sections still searched the unnormalized main-loop body and used raw-text ordering.
- Replace all three copies of the call assertion and the corresponding pre-call ordering assertion with checks against `loop_compact`. No firmware source changed.
- Exact `f17a9368f4116a2db97402a8cfc574d665470e3d` emergency-wait and HTTPD Actions are still validating the preceding PID 1 signal checker correction; new process-lifecycle, mdev and FRP/HTTPD dependent checks are required after this boot-checker update.
 
---

## 2026-12-28 20:42 UTC+8 — Normalize wrapped SIGUSR2 safety-policy call assertion

- Fresh exact-head PID 1/HTTPD Actions against the previous checker commit still stopped at `check_pid1_signal_contract.py:108`: the source call to `pid1_signal_reserved_event_safety_status()` is wrapped across lines, while the checker compared a spaced single-line token against the raw function body.
- The previous commit normalized the main-loop body for the four-output `init_signals()` call; reused that normalized body for the safety-policy call. This removes a formatting-dependent false negative without weakening the required fail-closed assertion.
- Main was advanced concurrently by another session to `46147e55e67eeab21ea7d7749f517800c98d4383`; the patch is based on that exact head. New exact-head emergency-wait, HTTPD, and mdev/boot runs are required after this commit.

---

## 2026-12-28 20:07 UTC+8 — Normalize wrapped PID 1 signal setup guard in boot checker

- Parent main: `227c28471210d91e939d5280161624055af5a184`; result: THIS COMMIT.
- Exact `0fa5af893aeaf31391aaa68773d5c0cdd1fa2262` process-lifecycle Actions completed the FRP/storage/dev_init regression shell tests and the new `shutils_log_errno` regression successfully, then failed only when `check_dev_init_boot.py` compared the fourth-output-pointer null guard as one line. The real C guard is correctly wrapped across two lines.
- Compact the extracted `init_signals()` body for this guard assertion in all three duplicated contract sections. Keep runtime source unchanged; subsequent source contracts and shell regressions remain covered.
- The updated PID 1 signal call-site checker is at `227c28471210d91e939d5280161624055af5a184`; its fresh emergency-wait and HTTPD runs were still in progress at last poll. This commit must trigger fresh process-lifecycle and mdev/boot checks.
 
---

## 2026-12-28 20:35 UTC+8 — Normalize PID 1 signal call-site contract

- Exact-head `0fa5af893aeaf31391aaa68773d5c0cdd1fa2262` completed most push checks successfully, but `PID 1 emergency shutdown grace wait regression` failed at `scripts/check_pid1_signal_contract.py:106`. The checker compared a spaced, one-line call token against `init_main_loop()`, while the valid four-argument `init_signals()` call is split across two source lines.
- Normalize the extracted main-loop body before checking that call, matching the formatting-insensitive contract already used for the inline HTTPD and boot checkers. This is test-only; the SIGUSR2 runtime policy and C regression are unchanged. The HTTPD security job failed at its delegated PID 1 signal check for the same assertion.
- Exact SHA `0fa5af893aeaf31391aaa68773d5c0cdd1fa2262`: shared POSIX file-lock, RC timezone/NVRAM failure, MiniUPnP network/lease and multiple shared-I/O regressions PASS; process lifecycle inventory and process fail-closed checks were still running at last poll; DBDC production cross-build, NVRAM transaction audit and XY-C1 firmware validation were still in progress. This checker fix requires fresh exact-head runs.

---

## 2026-12-28 20:03 UTC+8 — Prevent syslog format-string interpretation of rendered messages

- Parent main: `4b9feb5b18b0632428cd8355e417fbc3344d1961`; result: THIS COMMIT.
- Caller-visible defect in `shutils.c::logmessage()`: it first rendered the caller's message into `buf`, then passed that buffer as the `syslog()` format string. Any percent conversion embedded in a logged value (for example a hostname, NVRAM value or network-supplied label) was parsed a second time as a format directive with no matching arguments; this is a format-string vulnerability and can cause memory disclosure or writes.
- Pass the completed message through the literal `"%s"` format. Extended `shutils_log_errno.c` to assert the literal format and verify that untrusted `%s`, `%n` and `%` sequences remain plain message text while the caller's `errno` is preserved.
- The existing `process-lifecycle-regression.yml` already path-filters both changed source and test and compiles/runs this regression. No local complete checkout is available; exact-head Actions are the verification gate.

---

## 2026-12-28 20:00 UTC+8 — Make PID 1 checker signature extraction tolerate wrapped declarations

- Parent main: `bcc984e7eba1f0c91530351ff9e45ed8667c8abe`; result: THIS COMMIT.
- Exact-head Actions for the SIGUSR2 safety fix exposed a formatting-only failure shared by the PID 1 boot, signal and HTTPD contracts: the checker searched for the full four-argument `init_signals()` signature as one contiguous string, but the real C declaration wraps after the second argument. The code compiled and policy unit tests passed before these source-contract steps failed.
- Updated the three checkers to anchor function extraction on the stable first declaration line. Corrected the HTTPD call-order assertion to include the fourth handler-status argument. No production C code or runtime behavior changed.
- Re-run the PID 1 boot/mdev, PID 1 emergency-signal, process-lifecycle and HTTPD workflows on this exact commit; no local checkout is available, so CI is the execution evidence.

---

## 2026-12-28 19:57 UTC+8 — Update all PID 1 boot checkers for SIGUSR2 safety output

- Exact SHA `794e636499e5d4dc6b2f33c8528af424f73a699d` exposed two stale consumer contracts after the SIGUSR2 fail-closed source change:
  - `check_pid1_signal_contract.py` still asserted the three-output `init_signals()` call at one compact call-site ordering check.
  - `check_dev_init_boot.py` contained three stale function signatures, 14 stale call-site expectations and the old assumption that reserved SIGUSR2 blocking failure was always optional. It now checks the fourth handler-status output, the handler-or-block safety policy, both-failed startup gating, and the existing degraded case where the handler is already installed.
- Production and policy regression code are unchanged in this commit. Exact SHA `794e...` Actions `PID 1 emergency shutdown grace wait regression` failed in the stale signal checker; `PID 1 mdev hotplug configuration security regression` failed in the stale boot checker. The mdev staging/regex/descriptor host tests passed before its boot checker stopped. Fresh exact-head runs must verify the corrected contracts and all host regressions.

---

## 2026-12-28 20:10 UTC+8 — Fail closed when PID 1 loses both SIGUSR2 protections

- Caller-backed defect: `SIGUSR2` installation failures are classified as optional because a successfully installed no-op handler is safe; the main loop separately attempts to block SIGUSR2 as fallback. However, those results were never combined. If both `sigaction(SIGUSR2)` and `sigprocmask(SIG_BLOCK, SIGUSR2)` fail, startup still proceeded with SIGUSR2's terminating default disposition, allowing a reserved notification signal to terminate PID 1.
- Added a small policy that permits degraded startup when either the no-op handler is installed or the signal is blocked, but promotes simultaneous failure to a required signal prerequisite. `init_signals()` now reports SIGUSR2 handler status separately; the main-loop startup gate merges the fallback-safety result before `init_router()`. Added host regression cases for either-safe path and the both-failed case, plus standalone and inline workflow source contracts.
- Parent exact SHA: `6f090335d49816b616741cc73d1f5a6a1bc68aad`; all its push Actions were completed/success, including PID 1/HTTPD and wireless tests. XY-C1 on that tests-only SHA ran host validation only; firmware image validation for production SHA `6ff681f8af04cc8b36d1714df811037284b43076` passed XY-C1 cross-build/TRX/artifact upload. This SIGUSR2 fix requires a fresh exact-head Actions run.

---

## 2026-12-28 19:46 UTC+8 — Complete iNIC fail-closed rollback-output coverage

- The report API had regressions for unisolation, disable and publication compensation, but three earlier failure branches still had legacy-wrapper tests only: initial isolation failure followed by failed power-off, failed radio power-on followed by failed power-off, and TxPower preparation failure followed by failed isolation/power-off.
- Added report-API host regressions for all three, checking that the initiating error remains primary and the first compensation error is exposed separately. Registered the tests in the C runner, standalone source checker and Wireless Actions contract. No production code changed.
- Parent SHA `5733b70831f2193cc7c08f2b4fc8bdb22450cfa9` exact-head Wireless radio regression PASS, including the OFF-publication retry test; XY-C1 firmware cross-build/TRX/artifact PASS on production commit `8d0e754e6108c2be912930ea5dd3b1db308842da` and follow-up production commit `6ff681f8af04cc8b36d1714df811037284b43076`. Fresh host regression is required for these additional tests.

---

## 2026-12-28 19:40 UTC+8 — Cover failed OFF-state publication retry reporting

- Review of the new iNIC report API identified one uncovered branch: after hardware is isolated and powered off, the first MLME OFF-state publish can fail and the retry can fail too. The helper returns the first publish error as primary and reports the second write through `cleanup_status_out`, but the existing test only exercised that path through the compatibility wrapper.
- Added a regression that starts with the old published ON state and forces both OFF writes to fail; it requires the primary `EIO`, secondary `ENOSPC`, both publish attempts, and unchanged published ON state. Registered it in the C test runner, standalone source checker, and Wireless Actions contract.
- Exact SHA `4504a5d0538334191e23355f4fff638de7846fdf`: Wireless radio state regression PASS; iNIC signal lifecycle stability PASS; AI handoff doc contract PASS; Actions file-size guard PASS. XY-C1 firmware validation remained in progress at last poll. The added branch regression needs a fresh exact-head run.

---

## 2026-12-28 19:36 UTC+8 — Fix final iNIC rollback consumer test contracts

- Exact-head `1a9855c867b210cacf8dd088cfa072d3ea1239cb` confirmed the updated wireless source assertions now reach the periodic iNIC health section, but failed because the workflow searched a raw multiline function body using a whitespace-normalized call token. The follow-on ordering assertion also mixed raw and compact offsets. Switched the call/error/return ordering check to one compact source string.
- The same exact SHA exposed stale iNIC signal checker startup assertions at `scripts/check_inicd_signals.py:408`, still expecting the compatibility wrapper for radio-off/radio-on startup. Updated those assertions to require the report-bearing helper and cleanup result, without reducing ordering guarantees.
- Exact-head Actions: AI handoff doc contract PASS; workflow file-size guard PASS; Wireless radio state and iNIC signal lifecycle FAILED on these stale source contracts; XY-C1 firmware build remained in progress when polled. A fresh exact-head run is required for both corrected checks.

---

## 2026-12-28 19:34 UTC+8 — Align iNIC signal and wireless checks with cleanup-reporting callers

- Exact-head `6ff681f8af04cc8b36d1714df811037284b43076` produced two expected stale-contract failures after moving the startup and periodic health callers to the reporting API:
  - Wireless radio state run #52286058086 stopped in embedded Python at line 1230 because its workflow revision still expected the compatibility wrapper in `start_inic_mii()`.
  - iNIC signal lifecycle run #52286058013 failed in `scripts/check_inicd_signals.py:261` because that checker still searched for the old watchdog call.
- The workflow source contract had been updated on the following commit but retained two malformed duplicate string entries in its setup-effects tuple; removed those stale entries, strengthened the RGMII-before-radio-off ordering assertion, and corrected the compact health-call token. Updated the iNIC signal checker to require the new report API and secondary cleanup log.
- These are test-contract updates only. Exact-head Wireless and iNIC signal runs are required to verify the updated checks.

---

## 2026-12-28 19:32 UTC+8 — Update iNIC startup and health workflow contracts

- The production-call-site follow-up moved both `start_inic_mii()` transitions and the periodic `check_inic_mii_rebooted()` fail-closed shutdown to the status-reporting API. Updated the wireless regression workflow's embedded source contracts to require those report-bearing callers, the two startup calls, aggregation into the existing bridge cleanup result, and health cleanup logging.
- This is a source-contract change only; the production change is in `6ff681f8af04cc8b36d1714df811037284b43076`. The previous commit's exact-head workflow result will be recorded separately from this contract run.

---

## 2026-12-28 19:31 UTC+8 — Capture iNIC rollback errors at startup and health-recovery callers

- Follow-up call-site review found two remaining production users of the compatibility wrapper that intentionally discards the new cleanup output: `start_inic_mii()` (radio-off/radio-on startup) and `check_inic_mii_rebooted()` (periodic fail-closed radio disable).
- Migrated both to `wireless_inic_radio_transition_report_cleanup()`. Startup now merges a failed transition compensation into its existing bridge-gating cleanup result, preserving the primary startup errno; startup and health logs include the secondary cleanup result. The standalone source contract now requires both callers to consume the report API.
- The previous workflow-contract correction `c3b9e3ae7e30c48cbeae142c49741aa9a37a6d41` passed its exact-head Wireless radio run #52285510000. This expanded production change requires fresh source, host-regression and firmware checks; no firmware/device result is claimed.

---

## 2026-12-28 19:29 UTC+8 — Repair workflow Python syntax after helper-contract update

- Exact-head Wireless radio run #52285290271 exposed a syntax error in the previous workflow-checker commit: the string replacement updated the iNIC helper signature but dropped the closing parenthesis of the multi-line `function_body()` call. The run passed earlier workflow checks and the C wireless-policy regression, then stopped at embedded Python line 468 with `SyntaxError: '(' was never closed`.
- Restored the closing call syntax without changing the runtime policy. This commit only repairs the embedded workflow assertion syntax and records the failure. The next exact-head Wireless run must confirm the complete script and host test suite.

---

## 2026-12-28 19:26 UTC+8 — Align wireless workflow contract with reported iNIC rollback API

- Exact-head Wireless radio state run #52284946092 failed after the C regression binary passed (the run printed `Wireless radio and interface lifecycle policies: PASS`). Its following embedded Python source contract still required `mlme_radio_rt_apply()` and the policy implementation to call/define the legacy `wireless_inic_radio_transition()` directly.
- The new report-cleanup API intentionally keeps that legacy function as a compatibility wrapper, while production RT3352 radio control now calls `wireless_inic_radio_transition_report_cleanup()`. Updated the workflow's inline contract to inspect the production reporting entry point and implementation rather than the wrapper. This is a test-contract correction, not a weakening of runtime assertions.
- Failing exact SHA: `8d0e754e6108c2be912930ea5dd3b1db308842da`, run #52284946092, job #161694010572, step 6. The failure is an obsolete string assertion at embedded Python line 400; later embedded assertions also targeted the wrapper body and are updated consistently. A fresh exact-head Wireless radio run is required.

---

## 2026-12-28 19:11 UTC+8 — Preserve iNIC fail-closed rollback errors

- Audited the RT3352 iNIC radio transition path: a failed switch-isolation, radio power, TxPower preparation, or MLME publication starts compensating isolation/power-off operations, but the helper discarded secondary compensation errors. A failed unisolation/publication could therefore leave the security-boundary state unconfirmed while the caller logged only the initiating error.
- Added a status-reporting iNIC transition variant while preserving the existing helper signature; it keeps the initiating operation error primary and reports the first failed rollback step separately. The RT3352 caller now logs both statuses. Added host regressions for unisolation rollback, disable shutdown, and publication rollback failures, plus a source contract assertion.
- No firmware or physical-device test is claimed. Exact-head Wireless radio state Actions are required to validate this change after commit.

---

## 2026-12-28 19:14 UTC+8 — Align optional-start checker with Adbyby's status-returning API

- Exact-main process-inventory run #52282839225, job #161687069346, passed preceding lifecycle and shell/host regressions, then failed step 90 in `scripts/check_optional_app_start_status.py`: the checker still classified both DDNS.to and Adbyby as legacy `void` wrappers and demanded a bare `return;`. Adbyby was deliberately converted to `int start_adbyby(void)` with checked status propagation in `aa6f441`; its header and firmware-restore callers were updated accordingly.
- Narrowed the legacy-void exception to DDNS.to only. Adbyby now follows the int-wrapper contract (`return config_status;`, disabled `return 0;`) without weakening any assertions.
- Checker-only follow-up; rerun exact-head process-inventory Actions. No firmware source behavior changed in this correction.

---

## 2026-12-28 19:12 UTC+8 — Also suppress Adbyby cron refresh when the service selector is disabled

- Tightened the cron-only `G` guard: even if a stale process is still visible during the interval before a queued stop notification is handled, a disabled `adbyby_enable` selector now makes the scheduled refresh a no-op. The process snapshot checks from the previous commit still require `RUNNING`; `ABSENT` remains a no-op and `UNKNOWN` fails closed.
- Added the disabled-but-running case to `tests/lifecycle_lock.sh` and the source contract. This prevents an old cron invocation from reactivating a service that has already been disabled in NVRAM.
- Base: `1d2eeec49ba5ed91bf51b6fc222c6761a164c564`; exact-head Adbyby and dependent workflows will validate this change.

---

## 2026-12-28 19:10 UTC+8 — Normalize the Adbyby stop-wrapper source contract

- Exact-head USB storage hotplug run #52281379610 on `aa6f44179659900afe4492e7ff26e2b9b42a45aa` passed caller-graph validation through step 63, then step 64 failed only because the optional-service checker compared `stop_adbyby()` against a whitespace-sensitive string. The new wrapper correctly returns `eval("/usr/bin/adbyby.sh", "stop")`; the checker still expected the legacy no-space formatting.
- Added an Adbyby-specific whitespace-normalized assertion while keeping the status-propagation requirement. No C source behavior changed. The latest integrated head at fix time was `2867b86f2c95c2f410da1d11844cb94ee9cea062`; exact-head USB hotplug Actions will rerun.
- Related earlier evidence: USB hotplug `#52280549386` on `009ce7c` passed all steps. The aa6f failure was confined to this formatting-sensitive contract.

---

## 2026-12-28 19:08 UTC+8 — Keep Adbyby scheduled refresh from reviving a revoked proxy

- Follow-up caller-graph audit found a shell-only start bypass left after the C entry-point gate: cron schedules `/usr/bin/adbyby.sh G`, and `G` shared the same updater as the firewall-gated `updateadb` notification. The updater closes and relaunches the daemon. If firewall-revoke cleanup cannot remove a stale cron entry, the scheduled action could restart Adbyby after authorization was revoked.
- Split the cron-only `G` action from `updateadb`: under the existing lifecycle lock, `G` updates only when the process snapshot is `RUNNING`; `ABSENT` is a no-op and `UNKNOWN` fails closed. Manual `updateadb` remains routed through the C authorization gate.
- Extended `tests/lifecycle_lock.sh` for RUNNING / ABSENT / UNKNOWN and aligned the competing-session `check_adbyby_hosts_config.py` assertion with the new dispatch. The Adbyby workflow already covers all changed paths; exact-head Actions will validate the fix.
- Base: `59fbf32f36130796f03a4538c111bcfe8cc39e4d`. This is shell/host-test scope only; no firmware build or hardware validation is claimed.

---

## 2026-12-28 19:03 UTC+8 — Gate Adbyby's transparent proxy on firewall readiness

- Caller-graph review found Adbyby was absent from the protected wildcard-listener group: `start_adbyby()`, firmware-update restore and the `restart`/`updateadb` paths could relaunch its transparent TCP/8118 proxy without `services_protected_listener_start_status()`. Runtime firewall revocation therefore also omitted an already-running Adbyby process.
- Converted `start_adbyby()` to a status-returning API, routed firmware restore through it, and applied one fail-closed authorization helper to start/restart/rule-update launches. If authorization is denied, the helper invokes the script's serialized stop/cleanup path before returning the original denial (or the stop failure).
- Added `stop_adbyby` to the protected listener stop group, covering both boot pre-service containment and runtime revocation. Added a dedicated Python source-contract regression and wired it into the firewall workflow for push/PR changes.
- Exact current base: `009ce7c6ad0d630cabccaf1b4376b0393de40e31`; workflow remains below the 128 KiB file-size guard (`130263` bytes). Exact-head Actions and XY-C1/DBDC builds are required for validation; no firmware build or router validation is claimed here.

---

## 2026-12-28 18:57 UTC+8 — Align storage caller graph with Firefly start-state helper

- Exact-main USB storage hotplug run #52279726766, job #161676791273, failed at step 64 after all 63 preceding steps passed (including GNU89/ASan/UBSan policy tests, shell syntax, BusyBox ash lifecycle tests, storage operation-lock source checks and whole-caller-graph checks).
- The only failed assertion required `start_stor_apps()` to call `run_itunes()`, but current source correctly calls `run_itunes_with_start_state()` so the checked Firefly enable snapshot is passed through the storage startup flow. The public `run_itunes()` API separately acquires the storage operation lock and calls that same helper. Updated the caller graph assertion to match the actual checked API; no source behavior was changed.
- Run #52279726766 exact SHA was `dd700e5960bbaea36b5bf78272825f02932653fd`; this checker-only correction requires a fresh exact-SHA hotplug run.

---

## 2026-12-28 18:55 UTC+8 — Align telnetd checker with the guarded firmware-restore entry point

- Exact-main run #52279725727 (job #161676739790, step 4) failed only because `scripts/check_telnetd_lifecycle.py` explicitly asserted that `start_ss_for_firmware_restore()` did not call the protected-listener firewall gate. That assertion contradicted the new intentional security requirement from `dd700e5960bbaea36b5bf78272825f02932653fd`; the runtime telnetd C lock regression in the same job passed.
- Replaced the obsolete negative assertion with a positive source-order contract requiring the Shadowsocks firewall authorization call, deny return, and special restore launcher in that order. The Telnetd workflow already path-filters this checker for push and pull requests.
- Checker-only follow-up; rerun exact-head Actions on this new SHA. No telnetd or Shadowsocks product C behavior changed in this repair.

---

## 2026-12-28 18:52 UTC+8 — Gate the firmware-rollback Shadowsocks listener

- Found a security gap outside the normal boot path: `start_services_once()` already calls the special `start_ss_for_firmware_restore()` under `protected_listeners_boot_start_allowed`, but `firmware_update_restore_shadowsocks_service()` also calls it during rollback, when that boot guard is not necessarily active. The wrapper previously launched `shadowsocks.sh start-for-firmware-restore` without rechecking the firewall authorization.
- Added the same `services_protected_listener_start_status("Shadowsocks")` fail-closed gate used by normal start/restart before dispatching the locked restore launcher. The script’s no-global-node/local-only success mapping remains unchanged.
- Extended the firewall startup workflow’s source-contract regression to prove the authorization check precedes the shell launch and that firmware rollback continues to call the guarded wrapper rather than bypassing it. Validation is through exact-head Actions; no firmware build or router test is claimed.
- Base: `38304c1a904728c30ab828dd92411edf85781842`. The USB safe-remove checker follow-up `38304c1a904728c30ab828dd92411edf85781842` has outstanding Actions; this source fix is an independent task and does not wait for those runs.

---

## 2026-12-28 18:51 UTC+8 — Correct newline-independent storage checker lookup

- Follow-up to `ab4b2c544c436b2c41ff2c48159d62827d6cdba7`: the Transmission/Aria wrapper contract now locates public C functions by their unique `run_* (void)` signature token, matching the checker’s other function-body lookups. This avoids a Python escaped-newline mismatch while keeping the lock/helper/unlock/errno assertions intact.
- Exact-head Actions on `ab4b2c5` were queued when this correction was made; use the new commit’s own runs for final validation. No production source changed.

---

## 2026-12-28 18:49 UTC+8 — Align storage safe-remove checker with locked FTP/download starts

- Exact-head USB storage hotplug run #52278511383 on `041e202905da4ae79cf8609d4c2715531e54f02a` failed in `scripts/check_storage_safe_remove.py`, not product code: it still expected the public FTP wrapper to directly return from its enable-state helper. Production `run_ftp()`, `run_torrent()` and `run_aria()` serialize through `storage_operation_lock_acquire(file_lock)`, call their checked start-state helper, capture operation errno, unlock, and restore errno.
- Updated all stale FTP/Transmission/Aria wrapper assertions, including the later API-signature check, to verify lock → checked helper → unlock → errno restoration, and corrected the checker’s newline-separated C signature lookup. The hotplug workflow already triggers on this checker path for both push and pull requests.
- Exact run #52278511383 failure evidence: job #161672670802, step 64, assertion at old line 1346. This checker-only repair is committed separately; exact-head Actions will verify it. No product C source, firmware build or router validation changed.

---

## 2026-12-28 — LAN IPv6 input validation and router hostname fallback hardening

- `cf1417e0c5b639ef5d96dc73a086eec20552ad59` introduced strict validation of LAN IPv6 literals and optional `/0..128` CIDR suffixes before storage or host-address snapshot publication. Follow-up `83c1e093187fb7ba00e6888e1ce40d9b41edab50` corrected C regression literals; `502409914cbd16757329f7366d1922d200469d45` added `<arpa/inet.h>` after the first compile exposed missing declarations; `51a95d4b0777b6b0abf4bd77ca60d3decf050808` strengthened source-order checks; `6cafcf4c8d6add1685008835f58b16d47a03e47a` extended validation to legacy host and SLAAC-prefix accessors.
- `5a29eb6cc07d4f5312bbaf2d5b765d5b38bcdaf7` validates the independently sourced `productid` fallback in `get_our_hostname()` before returning it to `/etc/hosts`, kernel hostname and DHCP consumers. Invalid/empty fallback values now return `EINVAL`. `scripts/check_lan_dhcp_deconfig.py` asserts checked-read/error handling, validation, rejection and publication ordering.
- Exact host regressions on `5a29eb6`: WAN DHCP callback #52263071582 PASS (LAN DHCP deconfig and kernel hostname tests), DNSMasq #52263071547 PASS, WAN route #52263071527 PASS, daemon EINTR #52263071528 PASS, WAN teardown #52263071580 PASS, XUPnPD #52263071481 PASS, MiniUPnP #52263071622 PASS, HTTPD #52263071714 PASS, Firewall Startup #52263071634 PASS, AP/router #52263071642 PASS, process lifecycle #52263071584 PASS, inventory #52263071703 PASS, NVRAM audit #52263071518 PASS.
- USB storage #52263071591, XY-C1 #52263071563 and DBDC #52263071537 were IN_PROGRESS at the last checkpoint. Current L3 remains PENDING until exact-SHA XY-C1 build/TRX/artifact and both DBDC board build/TRX/artifact steps complete. Earlier `c68cbc` L3 PASS predates current source changes; do not reuse it as proof for `5a29eb6`.
- Immutable backup remains unchanged. No local firmware build or physical-router L4 result is claimed.

---
## 2026-12-28 — Exact-SHA firmware validation completed

- Firmware Actions for production-source SHA `c68cbcbe86b5fbda8f69ac757e9dd7732fbd43b2` have now completed successfully. XY-C1 #52258606274 PASS for Build XY-C1, TRX verification and artifact upload. Wireless DBDC #52258606419 PASS for both JCG-836PRO / BOARD_MT7615_DBDC and JCG-Q10Pro / BOARD_MT7915_DBDC cross-builds and both artifact uploads.
- Verified artifact metadata: `XY-C1-firmware-c68cbcbe86b5fbda8f69ac757e9dd7732fbd43b2` 13,054,486 bytes; `JCG-836PRO-mipsel-linux-musl-c68cbcbe86b5fbda8f69ac757e9dd7732fbd43b2` 21,643,485 bytes; `JCG-Q10Pro-mipsel-linux-musl-c68cbcbe86b5fbda8f69ac757e9dd7732fbd43b2` 18,514,492 bytes. All three were unexpired and expire 2027-01-04.
- This verifies firmware L3 for exact product SHA `c68cbc`; it does not establish a local firmware build or physical-router L4 test.
- Workflow-size guard #52258942179 for validation head `0191e4f` remained IN_PROGRESS at last poll, still in source checkout; no failure was reported.
- A bounded follow-up review of LAN bridge readiness and boot-service aggregation found no additional high-confidence defect; no speculative source change was made. Immutable backup remains untouched.

---

## 2026-12-28 — Fail closed IPv6 restart and release DHCPv6 callback fence before DNSMasq refresh

- LAN IPv6 snapshot publication fix: `4b09348a686920b994fe608f4884f998f57cdb22` makes host-address and IPv6-type publication atomic. Previously the getter set the enabled selector before checking whether the derived host address fit the caller's buffer; ENAMETOOLONG could return with a partially published enabled state. The policy helper now leaves an empty host and disabled selector on any read/length error, and commits both outputs only after validation. Added C regressions and checker coverage.
- DHCPv6 callback lock-order fix: `33882115a3ab6102dcab9e1e6aa7a92b8306fb33` defers resolver reconciliation until after `dhcp6c_callback_session_unlock()`. `full_restart_ipv6()` holds the DNSMasq lifecycle lock before stopping dhcp6c; callback-side resolver refresh previously held the callback-session fence while acquiring the DNSMasq lock, creating an opposing lock order. The callback now queues the refresh decision while fenced, unlocks, and only refreshes on confirmed unlock. Added helper regression and source-order checks.
- IPv6 restart fail-closed fix: `c68cbcbe86b5fbda8f69ac757e9dd7732fbd43b2` moves `stop_dhcp6c()` to the first operation after acquiring the DNSMasq lifecycle lock. A stop/generation-fence failure now releases the lock, preserves the first errno and returns before any LLTD/HTTPD/UPnP/DNSMasq shutdown or global IPv6 cleanup. Added the stop gate helper, GNU89 test cases for success/EBUSY/EIO/-1, checker ordering, and CI compilation.
- Validation follow-ups: `47e65fc71fac3118ee539f6130638ff4ada88971` updated the LAN DHCP checker/workflow for the atomic getter; `5138237b82e956d49f9d3fb95b636be5ea81f3eb` and `9ae518da6e3719a76108febdae0bee3ba78e1a05` aligned DHCPv6 DNS ordering checks; `0191e4fb9a0925d09da909cb924152529bb481f5` repaired three stale IPv6/DHCPv6/WAN-route test expectations after the stop gate changed the production ordering/output. The first stale-checker runs failed for contract mismatch only; the updated exact-head suites pass.
- Exact PASS on validation SHA `0191e4f`: WAN route #52258942234, DHCPv6 IA/delegated-prefix #52258942257, AI handoff #52258942155, HTTPD #52258942159, IPv6 service-type #52258942147 and WAN DHCP callback #52258942157. Workflow-size #52258942179 was still IN_PROGRESS at checkpoint. XY-C1 #52258942181 was host-only validation; Build/TRX/artifact steps were SKIPPED.
- Exact PASS on product-source SHA `c68cbc`: process inventory #52258606451, process fail-closed #52258606415, HTTPD #52258606340, NVRAM transaction #52258606390, DNSMasq lifecycle #52258606385, AP/router mode #52258606368, Firewall Startup #52258606350, workflow-size #52258606418 and AI handoff #52258606366. XY-C1 #52258606274 and Wireless DBDC #52258606419 remained IN_PROGRESS; XY TRX/artifact and DBDC artifact steps had not yet run. Firmware L3 and physical-router L4 are not claimed.
- Immutable backup `backup/pre-plugin-overhaul-2026-11-14` remains `72f4f157a084f8184b9597ca5bf334b8080e5807`, untouched.

---

## 2026-12-28 — Move IPTV proxy lock after DHCP callbacks to prevent WAN teardown deadlock

- Parent main SHA: `53cbe7b1457c47da09e0b053cea99c2775188b98`. WAN teardown previously acquired the shared IPTV proxy lifecycle lock in the `stop_wan()` wrapper before entering `stop_wan_locked()`. That function sends SIGUSR2 to WAN/VIPTV udhcpc and waits/reaps the clients; however, their BOUND/DECONFIG callbacks synchronously call `start_igmpproxy()`/`stop_igmpproxy()`, which need the same lock. Teardown could wait for a callback blocked on its own lock until the bounded stop timeout.
- Product fix `b61333d400b6e0786724b22a8d37827ebbcc99eb` moves IPTV-lock acquisition into `stop_wan_locked()`, after DHCP signal + grace + process stop/reap. The lock remains held through identity-checked proxy shutdown, WAN daemon stop, ifdown and WAN state clear; success and abort release it before returning/resuming the monitor. VPN lock still surrounds the full WAN stop. `ae1b2aa55ef08a3849f7d37b963173a0a439cbbd` removes obsolete locals left in the wrapper.
- Extended standalone and inline WAN teardown regressions to verify exact signal → grace → reap → IPTV lock → proxy stop → interface teardown → unlock ordering, and assert both VIPTV BOUND and DECONFIG use the lock. Checker-only follow-ups: `88dbacbdd3af50afa228bbc3b6e6b39de5eac6a1` fixed function-body matching; `9071b681df29e73e6ad04414138cee67939e03d8` aligned HTTPD lifecycle assertions; `66b9a775bd6d937a2beef398c49634a14c512084` fixed compact-source token expectations.
- Exact PASS: WAN teardown #52245692890, Firewall Startup #52245692863 and Process lifecycle #52245692891 on 88db; HTTPD #52246313481, workflow-size #52246313634 and AI handoff #52246313570 on current main 66b. Process lifecycle #52243164049 PASS (156/156) on 5c849. Earlier IPTV DHCP lease-default workflow #52242316693 and HTTPD #52242316811 PASS.
- Caller-backed review of `launch_viptv_wan()`, `stop_udhcpc_pidfile()` and dynamic rollback found no second reproducible lock inversion. DBDC #52245307125 PASS on source SHA ae1 for both JCG boards, including TRX and artifact upload; XY-C1 #52245307153 is still IN_PROGRESS at Build XY-C1, with TRX/artifact steps pending. No local compile or physical-router L4 result is claimed.

---

## 2026-12-28 — Revalidate PID-file authority before mapping a missing signal target to ESRCH

- Parent main SHA: `2c47e82e7bbfd5f2d065939a0188bae863dcbfe4`; product-source commit: `a10247ccda3b3609d9298b40fb884462d41336b1`. A path-backed PID signal returned ESRCH as soon as the first procfs inventory no longer contained the originally captured PID. If a replacement daemon had published a new PID-file generation during that scan, stop callers could interpret ESRCH as completed shutdown and skip the required DHCP RELEASE/deconfig.
- The no-match branch now re-reads the current PID-file authority through `process_pidfile_read_identity()`, which performs complete procfs and PID-file revalidation. A live/new generation maps to EAGAIN; UNKNOWN retains its original positive error or EIO; only confirmed ABSENT maps to ESRCH. Pathless identity signaling keeps its original behavior.
- Added `process_pidfile_signal_missing_target_errno()`, GNU89 regression cases for ABSENT/RUNNING/UNKNOWN/invalid presence, and workflow source-order assertions requiring the recheck before the ESRCH decision. The first checker attempt had over-escaped newline literals; checker-only commit `5c849fb65f0430bf05b6456cf4c2ff0d8094337f` corrected them.
- Exact Process inventory/lifecycle regression #52243164049 PASS (156/156) on 5c849; HTTPD #52243164036, workflow-size #52243163992 and AI handoff #52243164205 PASS. XY-C1 #52243080870 and DBDC #52243080935 remain IN_PROGRESS on source SHA a10247c. No local compiler or physical-router test is claimed.

---

## 2026-12-28 — Use BusyBox effective lease duration in IPTV BOUND callback

- Parent main SHA: `bac97137dd6e1bd264e8d603442edc95cddc5e33`; product-source commit: `64927b9fc87fec05413f5e66436344923df945d7`. The IPTV `udhcpc_viptv_bound()` callback initialized the event lease duration to zero when BusyBox omitted DHCP option 51, even though BusyBox applies a 3600-second default. It also logged malformed supplied values and continued with a partially valid BOUND transition.
- IPTV BOUND now uses the shared `dhcp_lease_effective_duration_seconds()` policy. Omitted option 51 resolves to the effective 3600-second default; malformed values return their error before retry-marker, interface or route mutation. Extended the WAN lease-duration checker to enforce the production ordering.
- The first exact WAN run #52242062969 exposed only a compact-source checker token-spacing mismatch. Checker-only commit `2c47e82e7bbfd5f2d065939a0188bae863dcbfe4` corrected the token; exact WAN DHCP callback #52242316693 and HTTPD #52242316811 then PASS. No local compiler or physical-router L4 result is claimed.

---

## 2026-12-28 — Preserve detect_internet notification errno across diagnostics

- Parent main SHA: `f6cdcde09a7f6ca085d9bee1d1c73ca3ec712cd5`; product fix: `56121e9b41f2183cb0733d2ef7c191a8dd918d12`. WAN teardown already captured and restored the pause error in `stop_wan_locked()`, but `notify_pause_detect_internet()` normalized the signal failure, logged it, and returned without restoring errno. A logger-side errno change could therefore cross the API boundary and replace the original signal/inventory failure. The same provenance issue existed for errors returned by `notify_run_detect_internet()`.
- Added `detect_internet_operation_result()` to restore the normalized positive error (or EIO fallback) to errno after diagnostics, and routed both notification functions' failure returns through it. Success intentionally leaves errno unspecified. Added `test_notification_result_restores_errno_after_logging()` and exact-source assertions for both call paths. Exact detect_internet signal lifecycle #52240764346 PASS on 56121.
- Related exact evidence: process lifecycle inventory #52240764255, WAN IPv4 #52240764267, AP/router #52240764278 and NVRAM transaction audit #52240764302 all PASS on 56121. HTTPD #52240876887, workflow-size #52240876911 and AI handoff #52240876941 PASS on checker-only successor 85271. On latest checker-only main fad, service lifecycle ESRCH #52241304834, LLTD #52241304893 and HTTPD #52241304948 PASS; process inventory #52241304910 remained IN_PROGRESS at checkpoint. XY-C1 #52240764259 and DBDC #52240764332 also remained IN_PROGRESS on source SHA 56121; no L3 claim.
- The WAN DHCP route-whitespace production fix is `7212a8c0994b279f017ffe86a7d36d34d71482d7`; WAN DHCP callback #52240138580 PASS on checker-only successor d1a. Checker follow-ups d1a/f6 align source contracts with canonical route matching. A short-lived experimental IPTV optional-lease snapshot expansion (63d7...) was found unjustified because IPTV RENEW does not consume DNS/domain/WINS/lease snapshots; it was reverted by 2a658..., including its test and checker expectations. Keep IPTV's `include_lease_options=0`.
- Checker-only follow-ups after the source fix: 85271 aligns the HTTPD checker with the new WAN pause errno declaration; fad aligns the process-inventory checker with the new errno-restoring result helper. Earlier HTTPD #52240764251 and process-inventory #52240764222 failures were stale source-contract assertions; subsequent exact runs on 85271/fad are listed above. No local full checkout/compiler run or physical-router L4 test is claimed.

---

## 2026-12-27 — Avoid DHCP RENEW route churn from trailing separators

- Parent main SHA: 9a466a89b0aa0eec3842d7e3e10c671948c191a5. The WAN and IPTV BOUND callbacks store DHCP route-option strings after trim_r(), while both RENEW callbacks compared raw BusyBox environment strings using strcmp(). The route validators explicitly accept a single trailing space as harmless, so an otherwise identical option such as "0.0.0.0/0 192.0.2.1 " was treated as changed and unnecessarily forced the full BOUND transition, tearing down and reinstalling the current route inventory.
- Added dhcp_lease_route_text_snapshot_matches() to compare route text after removing trailing spaces from both sides. Both ordinary WAN and IPTV RENEW now use it for RFC3442, Microsoft and legacy route snapshots; route parsing and validation remain unchanged, and materially changed route contents still trigger BOUND.
- Added GNU89 policy cases for exact match, trailing-space equivalence in either snapshot, empty values, changed next hop and NULL inputs. Extended check_wan_dhcp_retry_intent.py to require all six production comparisons to use the helper. Exact WAN DHCP callback Actions are pending; no local compiler or physical-router L4 test is claimed.

---

## 2026-12-27 — Preserve IPoE DNS teardown semantics for NDIS WAN

- Follow-up to 04821c3fa606e3269163e2781f404bd13ad4a864: rechecked the transport identities against `is_ifunit_modem_status()` and WAN startup. `modem_unit_id == 2` is the verified USB NDIS interface, which uses IPoE and owns its indexed DHCP DNS lease; it must retain the existing unconditional IPoE DNS cleanup. `modem_unit_id == 1` is the RAS/PPP interface and uses the shared MAN DNS snapshot policy. The earlier restriction to wired-only was too broad and risked retaining stale NDIS DNS after disconnect.
- Refined `wan_teardown_force_clear_dns_snapshot()` to allow verified wired (0) and NDIS (2) IPoE paths, while RAS PPP (1), unreadable identity/protocol and non-IPoE modes use the checked global MAN DNS decision. Added regression coverage for both static and DHCP NDIS paths and RAS preservation. The workflow checker verifies production uses the identity-aware helper.
- Exact-head WAN teardown Actions for this correction are pending after commit. No local compiler run or physical-router L4 test is claimed.

---

## 2026-12-27 — Initial USB-modem DNS hypothesis (superseded by the following correction)

- Parent main SHA: a0344af0d03b43cb658d22798a2576b437c84c66. WAN-down used only the configured IPoE protocol and checked-read success to force-clear the indexed WAN DNS snapshot. It omitted the already checked modem identity, even though WAN-up publishes global MAN route state only for a verified non-modem interface. An NDIS USB modem configured with an IPoE protocol could therefore be mistaken for wired MAN and clear its own DNS snapshot without checking whether global MAN DNS was still present.
- Added wan_teardown_force_clear_dns_snapshot(): forced clearing now requires successful modem/protocol reads, modem_unit_id == 0, and a static/DHCP IPoE protocol. A modem path instead uses the checked global wanx_dns read and preserves the indexed snapshot when that read fails or no MAN DNS is present.
- Added regression cases for wired static/DHCP IPoE, RAS and NDIS modem identities, modem/protocol read errors, and non-IPoE protocol. The WAN teardown workflow compiles the GNU89/Werror test and checks that production calls the policy with the validated modem identity.
- Exact-head WAN teardown Actions are pending after commit. No local compiler run or physical-router L4 test is claimed.
- This was an intermediate, overly broad interpretation and is superseded: NDIS modem identity 2 carries an IPoE lease whose indexed DNS must still be cleared. The corrective source/test commit is 114f584e9382928bc0a1b0b31ebd0dc1f420a4a2; only RAS/PPP identity 1 is routed through the shared MAN DNS snapshot decision.

---

## 2026-12-27 — Preserve errno from RWFS UBI mtd_num parsing

- Parent main SHA: 87eed80fa1493a80277ae03662f7058842472922; implementation commit: d18377921801a87e898420b173c73b11ebc3cd57. The /sys/class/ubi/ubiN/mtd_num probe did not clear errno before fscanf(). Matching failures and EOF can leave errno unset, so stale errno from earlier sysfs/file operations could be returned as the cause of a malformed or unreadable UBI identity.
- Clear errno immediately before the conversion, capture it immediately afterward, and normalize every non-single-conversion result to the captured positive errno or EIO. Keep the UBI presence result UNKNOWN on parse failure; no detach or storage-persistence authorization is added.
- Added GNU89 regression cases for successful conversion with stale errno, malformed input, EOF with a real errno, EOF without errno, read error, and unexpected conversion count. The existing storage-hotplug workflow already compiles this policy test; its source contract now verifies production ordering and propagation.
- Exact-head USB storage run #52237010350 and process lifecycle #52237010277 were QUEUED; process inventory #52237010272 and XY-C1 #52237010339 were QUEUED; DBDC #52237010286 was IN_PROGRESS on d18377921801a87e898420b173c73b11ebc3cd57. No local checkout/compiler or physical-router L4 test is claimed.

---

## 2026-12-28 — Preserve NVRAM read errno during legacy-setting migration

- Parent main SHA: `46866eec9a638c21e95fc1600b7c4581227a3c02`. `nvram_legacy_get_copy()` claimed to return negative errno-style errors but collapsed every `rc_nvram_policy_read()` failure into `-EIO`, losing the actual backend error from `nvram_get_checked()`.
- Added `rc_nvram_legacy_read_result_status()` to preserve captured read errno, use EIO only when no cause exists, and retain absent/present 0/1 results. Production clears errno before the checked read, captures it immediately, and preserves the actual `strdup()` allocation errno too.
- Added regression cases for EACCES, ENOENT, missing errno, absent/present results, and invalid result normalization. Extended `check_process_lifecycle_integration.py` to assert production read/error ordering and test wiring; the existing workflow already compiles this GNU89 test.
- Parent exact process-lifecycle run #52233893732 and inventory #52233893680 both PASS. XY-C1 #52233893684 and DBDC #52233893683 were still in progress on the parent when checked. Exact-head verification for this change is pending.
- No local checkout/test/build is claimed; physical-router L4 remains unverified.

---

## 2026-12-28 — Preserve errno in service lifecycle early returns

- Parent main SHA: fa6933664fc9919813b9bc7fabb321ecf36160dd. The documented deterministic errno contract in service_lifecycle_policy.h was not upheld by public stop/notify APIs: invalid arguments and target-size overflow returned result enums without setting errno; calloc failure returned UNKNOWN without ENOMEM; empty success could leak stale errno.
- Updated target-level and public stop/notify APIs to set EINVAL for invalid input, EOVERFLOW for target allocation-size overflow, ENOMEM on target-array allocation failure, and zero for empty/successful completion. Operation failures still preserve their original errno across snapshot release.
- Added regression coverage for null entrypoint arguments, empty-name success with preloaded EINTR, and overflow in both target-level operations. Existing result-to-errno tests verify ENOMEM is retained for UNKNOWN results. Stop order, PID identity checks and TERM/KILL policy are unchanged.
- PID1 emergency-shutdown check repair passed exact run #52233276901 on fa693; all six steps succeeded, including signal-policy and synchronous-wait tests. Exact process-lifecycle verification for THIS commit is pending. No local checkout or compile was available.

---

## 2026-12-28 — Update emergency-shutdown checker for shared mask recovery helper

- Parent main SHA: `6cd900388bb07a32e4ebd8598fd93d13b0622c58`. Emergency-shutdown run #52232980032 passed synchronous recovery-shell wait test, PID1 signal-policy GNU89/Werror/ASan/UBSan compile/run and the signal-contract checker, then failed in `check_pid1_emergency_shutdown_wait.py:118` with `ValueError: substring not found`.
- The checker still located the alarm retry restore by looking for a direct `pid1_signal_alarm_fallback_wait_restore_mask()` call in `init_main_loop`. Production intentionally centralizes that operation in `init_main_loop_restore_work_mask()`; the updated source contract follows the wrapper and verifies policy fallback to full-set `SIG_UNBLOCK`, original errno preservation, persistent recovery gating and test coverage for both fallback success and dual failure.
- No production C or runtime test changed. Exact-head emergency-shutdown verification of this checker-only commit is pending.
- On exact `6cd9003`, HTTPD, MiniUPnP NFQUEUE/UDP/network/select/SSDP/options and AI documentation checks passed; 802.1x was still in progress. Exact-source process inventory #52232787661 and process-lifecycle regression #52232787664 both passed on `9427b6c`. The inventory artifact #18024657929 reports 8,022 source candidates, 7,634 text files, 125 API occurrences and 13,892 lifecycle occurrences; it is lexical navigation evidence only.
- XY-C1 Build/TRX/artifact PASS remains recorded on exact earlier production tree `ecb0200`; no physical L4 result is claimed.

---

## 2026-12-28 — Align PID 1 shutdown contract checker with shared mask recovery

- Parent main SHA: `9427b6c635f7054f8d59e884d01554b51f8cd736`. PID1 mdev/security run #52232787665 passed, including the policy test compiled with GNU89, `-Wall -Wextra -Werror`, ASan and UBSan. The PID1 emergency-shutdown run #52232787638 also passed its synchronous child-wait and compiled signal-policy tests, then failed in `scripts/check_pid1_signal_contract.py`.
- The only failure was a source assertion requiring a direct `init_signal_mask_update(SIG_SETMASK,&original_mask,NULL,...)` call in `init_main_loop`. The production call was intentionally routed through `init_main_loop_restore_work_mask()` so all restore paths share the SIG_UNBLOCK fallback and bounded retry behavior. Replaced that stale assertion with contracts for the wrapper, three call sites, full-mask recovery gate and normal SIG_BLOCK re-entry.
- No production source or runtime test changed in this checker-only correction. Exact-head emergency-shutdown validation is pending. Process lifecycle/inventory, XY-C1 firmware and USB storage checks on `9427b6c` were still in progress at last observation.
- XY-C1 Build/TRX/artifact PASS remains available on exact earlier product tree `ecb0200` (#52229915525, artifact #18024032260); physical-router L4 remains NOT VERIFIED.

---

## 2026-12-28 — Recover PID 1 queued-work signals after failed mask restoration

- Parent main SHA: `0c5a433b3e98ff35d987c163cd57f52b08f4e7c7`. A saved `SIG_SETMASK` restore failure in PID 1's alarm fallback, console launch or sigsuspend error path could leave SIGUSR1, SIGALRM, SIGCHLD and shutdown notifications inside the queued-work mask. The old code only activated polling for some SIGCHLD-handler failure cases; successful handler installation did not protect against the complete work set remaining blocked.
- Added a policy fallback that explicitly attempts `SIG_UNBLOCK` of the complete queued-work set after saved-mask restoration fails, preserving the primary restore errno. The PID 1 wrapper invalidates the stale saved mask and forces child reaping when that fallback succeeds; if both syscalls fail, the main loop skips waits, enters bounded one-second recovery polling and retries unblocking the full set before event waiting resumes.
- Applied the wrapper to alarm-deadline polling, recovery-console startup and non-EINTR `sigsuspend` failure. Added policy regressions for fallback success and dual-failure status preservation, plus source-contract checks for all three callsites and the persistent retry gate. No normal-success signal behavior is changed.
- The ZeroTier storage checker marker correction from parent `4a1d81e` is present in this tree (`TEST_ZT_LAUNCH_STATUS=23`). Exact storage and PID 1 CI for THIS COMMIT are pending; no local checkout, GNU89 test, ASan/UBSan or hardware test was run.
- XY-C1 Build, TRX verification and artifact upload PASS on exact product tree `ecb020014a323b71db962815005e119f59a3d249` (#52229915525, artifact #18024032260). Checker-only #52231681109 skipped firmware steps. Physical-router L4 remains NOT VERIFIED.

---

## 2026-12-28 — Correct ZeroTier restart regression marker in storage integration checker

- Parent main SHA: `4a1d81e75ef9c31594f59750faf8d483896ad9fc`. USB storage run #52231680910 completed the preceding storage safety checks and failed only at the final ZeroTier regression-presence assertion.
- The staged-restart source-order contract passed. The remaining marker expected `TEST_ZT_START_STATUS=23`, but the current fixture uses `TEST_ZT_LAUNCH_STATUS=23`; the assertion therefore rejected the correct regression fixture. Updated the marker to the real test variable. No product source or runtime test changed.
- Exact `4a1d81e` non-storage checks passed: 802.1x, HTTPD, all six MiniUPnP security/regression runs, and AI handoff. XY-C1 run #52231681109 completed but Build/TRX/artifact steps were skipped because this checker-only change did not touch firmware inputs.
- Separately, XY-C1 run #52229915525 on exact product tree `ecb020014a323b71db962815005e119f59a3d249` completed Build XY-C1, TRX verification and artifact upload successfully (artifact #18024032260, 13,053,403 bytes). Physical-router L4 remains NOT VERIFIED.
- Exact-head USB storage validation for THIS COMMIT is pending. No local checkout or local test run was available.

---

## 2026-12-28 — Align storage hotplug ZeroTier restart contract with staged launch

- Parent main SHA: `ecb020014a323b71db962815005e119f59a3d249`. USB storage hotplug run #52229738236 on `0110e7b9542bdad38d4df0fd8e6cc7ed6189918e` failed in `scripts/check_storage_safe_remove.py` at line 1956: the checker searched for `start_zero`, which no longer exists in the lifecycle-locked restart action.
- Current production flow validates `zerotier_enable`, stages replacement configuration with `zerotier_prepare_start_config()`, stops the old daemon, honors disabled mode, then launches only the prepared configuration with `zerotier_launch_prepared()`. The existing shell regression injects preflight failure (29), stop failure (17), disabled restart and launch failure (23), verifying ordering and preserved status.
- Updated the integrated storage source contract to assert the current preflight/stop/launch order and both failure returns, and strengthened its test-presence check for preflight failure coverage. No firmware C or shell source changed; no behavior test was removed or skipped.
- Exact predecessor `ecb0200`: Process inventory/lifecycle #52229915593 PASS, HTTPD #52229915533 PASS, AI handoff #52229915627 PASS and workflow-size guard #52229915565 PASS. XY-C1 #52229915525 was still IN_PROGRESS at last observation (Build XY-C1 active; TRX/artifact pending). Exact storage-hotplug validation for THIS COMMIT is pending.
- No local checkout or local test run was available. No MIPS L3 or physical-router L4 result is claimed.

---

## 2026-12-28 — Refresh XY-C1 LAN IPv6 snapshot source-contract checks

- Parent main SHA: `0110e7b9542bdad38d4df0fd8e6cc7ed6189918e`. XY-C1 run #52229428977 on `9a6cf09de7ea42fde3c2cc5838c3da1569c6b90c` failed at "Verify LAN IPv6 NVRAM publication failures propagate" before the Build XY-C1 step.
- Root cause: `.github/workflows/xy-c1-firmware-validation.yml` used stale split tokens `lan6_read_reset_snapshot(int ipv6_type,` and `static int`, although the production API is now `lan6_read_reset_snapshot(struct lan6_reset_snapshot *snapshot)` followed by `int reset_lan6_vars(void)`. It also sliced reset_lan6_vars up to a removed function boundary and expected the old two-argument call. The resulting embedded Python raised `IndexError: list index out of range`.
- Updated the workflow to inspect the actual one-argument snapshot helper and validate `ip6_service`, address/prefix/auto values, transaction callbacks, snapshot selector publication, and the call `lan6_read_reset_snapshot(&snapshot)`. No production C changed and coverage was strengthened around snapshot completeness.
- At parent 0110, exact mdev #52229738251, process lifecycle #52229738163, XY-C1 #52229738207, HTTPD #52229738302 and USB storage #52229738236 were in progress; AP/mode, MiniUPnP and AI handoff checks reported PASS. Earlier 9a6 PID1 emergency #52229428890 and HTTPD #52229429272 PASS.
- No local MIPS build or router test was performed.


## 2026-12-28 — Align PID 1 boot checker with recovery-console wait-mask fallback

- Parent main SHA: `9a6cf09de7ea42fde3c2cc5838c3da1569c6b90c`. Exact mdev configuration workflow #52229428992 failed at job 161513611324, step "Check PID 1 boot initialization status contract", `scripts/check_dev_init_boot.py:633`.
- The preceding GNU89/Werror/ASan/UBSan tests for mdev config staging, device regex, mdev retry, OpenVPN TUN identity, boot device nodes, PID 1 signal and console policy, init_router result merge, file presence, and service start status all passed. Failure was a stale source checker asserting an inline `if (pid1_sigchld_reap_polling && ...)` gate before shell-reaped handling.
- Updated the checker to require the new `pid1_signal_reap_polling_should_yield()` helper and its exact policy/test coverage, assert it precedes console-shell reap processing, and verify wait-mask failure gates and performs synchronous `run_shell(0, 0)` recovery. The separate failed-shell-start drain guard remains required.
- Exact PID 1 emergency workflow #52229428890 PASS and HTTPD workflow #52229429272 PASS on parent `9a6cf09`. This checker repair is pending exact-head mdev CI; no local compiler or MIPS/router validation was performed.


## 2026-12-28 — Restore opening brace in PID 1 console policy test

- Parent main SHA: `120516886cc119a9cdb59e46d2fd78d6ad2a8ab5`. Review of the preceding source diff found the inserted test-policy functions had replaced the old test's opening brace as well as its declaration; the original async-mode test signature was left immediately before assertions without its function body brace.
- Restored the missing opening brace. No product-source or policy behavior changed; all new polling-yield and wait-mask fallback assertions remain.
- Exact initial PID1 run #52229344207 on the parent SHA was in setup/checkout, with compile step still pending when this correction was committed. The original run must be inspected; corrected source requires its own exact-head checks.
- No local compiler/test, MIPS L3 or router L4 was performed.


## 2026-12-28 — Preserve PID 1 interactive recovery console when wait-mask construction fails

- Parent main SHA: `50f03d642ac421ab348404f9d74f0cb73de76d23`. The periodic SIGCHLD gate included `wait_mask_build_status != 0`, so it broke out before consuming `console_shell_reaped`. The subsequent wait-mask-failure branch only slept/continued, preventing initial recovery-shell launch and respawn despite a usable console.
- Added a tested polling-yield policy that yields only for a live console child or an unavailable console; added a recovery-start gate requiring an actual wait-mask build failure, interactive console, no pending shutdown and no outstanding shell PID. The failure branch now launches `run_shell(0, 0)`, using synchronous exact-child wait independently of the broken queued-work mask.
- Source contract explicitly checks yield ordering and synchronous fallback; GNU89/Werror/ASan/UBSan validation is pending exact-head Actions. No local compiler/test, MIPS L3 or router L4 was performed.
- Preceding WAN checker-only work is verified: WAN route #52228692542 PASS on `50f03d642ac421ab348404f9d74f0cb73de76d23`; WAN teardown #52228576387 PASS on `038706d3973ad63a9f34f21724ed833303c7e131`. Parent XY-C1 #52228692594 was still IN_PROGRESS; no L3 claim.


## 2026-12-28 — Align WAN route DHCPv6 lifetime contract with transactional snapshot

- Parent main SHA: `038706d3973ad63a9f34f21724ed833303c7e131`. Earlier parent SHA `04b1c31414b1b7df78d82a29cb6bd00ad9f40526` had WAN route status run #52228392778 fail at job 161510264131, embedded Python line 1532. All preceding native route, DHCPv6, callback lifecycle and source-order regressions reached PASS.
- Root cause was a stale source assertion expecting `rc_lan_addr6_lifetime_status(status, is_static, irt)`. `net_lan6.c` now gets IPv6 service type and static/dynamic mode from `lan6_read_reset_snapshot(&snapshot)`; it checks read failure, checks disabled service, then calls `rc_lan_addr6_lifetime_status(0, snapshot.is_static, irt)`. Updated the contract to assert this exact order and reject the obsolete call.
- This checker-only change is atomic with the handoff and log. Exact-head WAN route and WAN teardown runs are pending; no product C changed, no local compile, MIPS L3 or router L4 performed.
- The earlier checker repair `038706d3973ad63a9f34f21724ed833303c7e131` also updates WAN teardown's stale snapshot-reader signature; exact WAN teardown run #52228576387 was still IN_PROGRESS at handoff preparation.
- Prior SoftEther exact run #52228027639 on `d2fea017d689713f9add4ddfbd8f74692864a669` PASS.


## 2026-12-28 — Align WAN teardown LAN IPv6 source contract with transactional snapshot

- Parent main SHA: `04b1c31414b1b7df78d82a29cb6bd00ad9f40526`. Exact WAN interface teardown run #52228392792 failed in job 161510263835 at the embedded Python source contract, line 34. Both PPPoE-MWAN managed-interface reconciliation and the preceding LAN IPv6 address reload regression passed.
- Root cause is a stale workflow assertion: it still expected `lan6_read_reset_snapshot(ipv6_type, &snapshot)`, but the new one-generation transaction deliberately moved the service selector read inside `lan6_read_reset_snapshot(&snapshot)`. Production code's new snapshot regression and the IPv6 service-type workflow passed on the parent SHA. Updated the single assertion to the current helper signature; other ordering, failure-before-write, and prefix-bounds checks remain intact.
- Checker/workflow/handoff files are committed atomically in THIS COMMIT. Exact-head WAN teardown Actions are pending; no product C changed, no local tests or MIPS/router validation performed.
- Previous SoftEther source/test commit `d2fea017d689713f9add4ddfbd8f74692864a669` exact runtime-staging run #52228027639 PASS (host shell syntax and full regression).


## 2026-12-28 — Isolate SoftEther daemon configuration staging

- Base main SHA: `713495e6471652a29a0378f0f10d23ca38271b9a`. `func_start()` previously copied both persisted daemon configs on every invocation, so a malformed/unreadable client config could block server startup (and vice versa), while `vpncmd` unnecessarily depended on both. Copying both could also overwrite the peer daemon's live runtime config.
- Startup now selects exactly one config by executable: server-only for `vpnserver`, client-only for `vpnclient`, and none for `vpncmd`; unknown selectors fail closed. The regression invokes actual startup logic with fake executables, poisoned peer symlinks, preserved peer runtime files, and config-free `vpncmd`.
- Source/test/docs are included atomically in THIS COMMIT. Exact SoftEther staging workflow push validation is pending; no local shell test, MIPS L3, or router L4 was performed.
- Latest independent evidence: WAN ARP #52227103553 PASS on `713495e`; detect-internet signal #52227024603 PASS on `3a3426c`; XY-C1 #52227024523 and DBDC #52227024538 were still IN_PROGRESS on `3a3426c`.


## 2026-12-28 — Find resolver status aggregation after the refresh call

- Parent: `768edafd7cba5e343f8c33ce55a57dc6336f0729`. Exact WAN route #52214599122 on `768edafd` fixed startup matcher escaping, then failed at the WAN-up assertion. The function had several earlier `route_status_accumulate()` calls, so matching the first occurrence incorrectly treated an unrelated pre-refresh merge as the resolver result merge.
- Updated the WAN/MAN up/down source checks to search for the aggregate specifically after the resolver call. The up checks still require the DHCP route-only snapshot before resolver refresh; the down checks still require the later independent cleanup operation after aggregation.
- This is a checker-only correction; production C is unchanged. Exact-head WAN route Actions must pass before the resolver-status slice is considered complete.

---

## 2026-12-28 — Correct resolver source matcher regex escaping

- Parent: `ea1a2b60a6120e6f7bcf3ac0ac112e999de2a9b7`. The first regex-based repair in `ea1a2b6` retained two literal backslashes in Python raw regex strings because the source was generated through an escaped template. The exact WAN route run #52214484062 was queued when this was found; its final result must be recorded independently and is not treated as PASS.
- Reduced each doubled escape in the new resolver-contract block to the intended single regex escape. The assertions still match raw C source including spaces in quoted event names, verify aggregation order, keep the DHCP route snapshot before refresh, and require later teardown work.
- No production C changed. Exact-head WAN route validation on this corrective commit is required.

---

## 2026-12-28 — Correct resolver source matcher without stripping C string-literal spaces

- Parent: `26786e52d536eb1d60ea2f02a1a633081d6a995a`. Exact WAN route run #52214032349 failed at step 24, `scripts/check_wan_dns_read_status.py`; the production C change was present, but the new checker compacted all whitespace with `split()`, also deleting meaningful spaces inside C string literals. The expected token `"WAN startup"` therefore could never match the source's `"WAN startup"`. The earlier 23 steps passed; subsequent steps were skipped by the workflow's fail-fast shell.
- Replaced the new five-path assertions with whitespace-tolerant regular expressions over the original source text. The patterns retain exact event labels, verify result capture and aggregation order, preserve the DHCP route-only snapshot before resolver refresh, and require WAN/MAN teardown to continue into later cleanup.
- No production source changed in this correction. Exact-head WAN route Actions must be rerun and pass before treating resolver-status propagation as verified. No local build or physical-router test was performed.

---

## 2026-12-28 — Propagate resolver refresh failures through WAN/MAN status

- Parent: `2fafac1d72c15eaa63d1db707acf275e27cdcf0c`. The nonfatal resolver helper already returned publication/DNSMasq reload failures, but WAN startup, WAN up/down and MAN up/down discarded the result even though those paths expose an operation status to their callers.
- Captured the resolver result in the normal startup/status accumulator for WAN startup and in the route-status accumulator for WAN/MAN event paths. This reports incomplete resolver state without rolling back an established link or short-circuiting teardown. WAN-up and MAN-up keep their DHCP route-status snapshots ahead of resolver refresh, so lease acceptance remains governed by address/route setup only. The DHCP renewal callback remains nonfatal after its lease tuple is committed; a later renewal retries resolver reconciliation.
- Added source-contract regressions to `scripts/check_wan_dns_read_status.py` for all five status-returning call paths, including cleanup continuation and route-only DHCP snapshot ordering. Exact-head Actions are pending on the resulting commit; no physical-router test was run in this session.

---

## 2026-12-28 — Remove obsolete firmware authenticator stops from detect-internet contract

- Parent: `c9a82f785029efd3d272726288a06838a5e599aa`. Exact detect-internet run #52212954883 passed the updated four-argument `wan_down_internal()` source extraction and reached later firmware shutdown-order assertions, then failed at inline Python line 492: `flash.index()` could not find the next expected `eapol_stop_status` call.
- The workflow duplicated an older firmware stop-order tuple that still included EAPOL, Kabinet and 802.1x stop calls. Current `flash_firmware()` deliberately does not stop those authenticators because WAN/AP interfaces remain active until reboot. Replaced the stale nine-entry tuple with the six real checked operations: VPN client, VPN server, lifecycle-lock release, UPnP, checked services and PPPoE relay. Added an exact stop-capture count assertion and explicit checks that all three authenticator stop calls remain absent.
- The prior exact detect workflow passed the WAN signature matcher and failed only at this stale duplicate tuple. The corrected workflow should re-run on this new SHA. No production C changed. XY-C1 #52209380106 PASS on combined production tree `bfa0ed5` (Build/TRX/artifact; artifact #18016406775). Physical-router L4 remains NOT VERIFIED.

---
## 2026-12-28 — Align detect-internet source contract with deferred WAN teardown API

- Parent: `06bce7d05f6374fab6c90851b1625702c07e84ad`. Historical detect-internet workflow runs #52206256280 (`73a92b2e`) and #52206789711 (`b5bb50ef`) both failed at the normal-context/service-wiring source-check step with `ValueError: substring not found`; the inline checker still extracted `wan_down_internal(char *wan_ifname, int unit, int is_static)` using the obsolete three-argument signature. Current production definition has a fourth `defer_authenticator_stop` parameter on a wrapped line.
- Updated the single workflow `body()` matcher to the stable three-argument prefix ending in a comma. This keeps the full source-body assertion while accepting the current four-argument signature; no production source changed.
- Exact parent `06bce7d` Actions PASS: USB modem identity #52212107545, DNSMasq lifecycle #52212107578, HTTPD #52212107529, 802.1x #52212107556, MiniUPnP SSDP #52212107636, NFQUEUE #52212107482, options #52212107546, UDP #52212107602, AI handoff #52212107542, network/lease text #52212107547, select #52212107581 and workflow-size guard #52212107614. Process #52211535715 PASS on `56996e0`; WAN DHCP callback #52211805324 PASS on `6552606`.
- Verified the previously pending combined production-source XY-C1 run #52209380106 on `bfa0ed5`: Build XY-C1, TRX verification and artifact upload all PASS. Artifact #18016406775, 13,053,038 bytes. Later descendants in this development slice changed checker/test/workflow/handoff files only. This supports XY-C1 L3 for the combined production tree; physical-router L4 remains NOT VERIFIED. Exact-head detect-internet CI is pending after this workflow edit.

---
## 2026-12-28 — Synchronize USB modem and DNSMasq source checks with deferred WAN-down API

- Parent: 655260606407e4f47b6f75dd13c2961d94bcbf8d. Exact Process lifecycle #52211535715 PASS on 56996e08eca51194b503ea1a2833e519b4817392. Exact WAN DHCP callback #52211805324 PASS on 655260606407e4f47b6f75dd13c2961d94bcbf8d. The WAN callback workflow fix corrected the old three-argument deconfig call and two old signature extractors.
- Audited remaining directly relevant workflows and found stale function-body signatures in `.github/workflows/usb-modem-identity-stability.yml` and `.github/workflows/dnsmasq-lifecycle.yml`. USB modem run #52206256434 failed at the exact `wan_down_internal(...three args...)` body lookup; DNSMasq runs #52206256469 and #52206790321 failed at the same obsolete signature in `function_body()`. Changed each matcher to the stable prefix `wan_down_internal(char *wan_ifname, int unit, int is_static,`, which handles the multiline fourth defer flag. Each stale occurrence was unique; production C is unchanged.
- Exact 6552606 pass set: WAN DHCP callback #52211805324, 802.1x #52211805242, workflow-size guard #52211805252, HTTPD #52211807130, MiniUPnP text #52211805219, UDP #52211805207, options #52211805380, select #52211805235, NFQUEUE #52211805278, AI handoff #52211805343, SSDP headers #52211805291. USB modem/DNSMasq reruns are pending on this checker-only commit.

---
## 2026-12-28 — Update WAN DHCP callback checks for the four-argument WAN teardown API

- Parent: 56996e08eca51194b503ea1a2833e519b4817392. The WAN callback workflow on earlier production SHAs (runs #52206256558 and #52206790306) failed at the ordinary DHCP deconfig source contract, which still expected `wan_down_internal(wan_ifname, unit, 0)` while current code calls `wan_down_internal(wan_ifname, unit, 0, 0)`. Two later source-body extractions in the same workflow also used the obsolete three-argument signature and would fail after the first assertion.
- Updated all three stale workflow references: ordinary DHCP deconfig expects the explicit non-deferred flag; the IPv4 teardown function body is extracted using the stable 3-argument prefix plus comma, allowing the fourth argument to wrap to a second line. Production WAN source is unchanged.
- Process lifecycle #52210926405 on dff3 failed at a stale old `wan_down()` assertion; checker updated in 56996e0. Exact run #52211535715 on 56996e0 was still in progress at last poll. Aria2 identity #52210926272, USB hotplug #52210926338, process inventory #52210926418 and Aria2 path build #52210926356 passed on dff3. XY-C1 #52210926375 skipped Build/TRX/artifact (host-only).

---
## 2026-12-28 — Align Process WAN shutdown contract with deferred authenticator cleanup

- Parent: dff3c5057063e7e8591678fc3e123aa415f45d18. Exact Process fail-closed run #52210926405 reached the final shared-library/RC integration checker and failed at scripts/check_process_lifecycle_integration.py:2296: it still searched for the old 3-argument public wan_down(man_ifname, unit, 1), while current production code correctly calls wan_down_internal(man_ifname, unit, 1, 1) to defer Kabinet cleanup until whole-interface ifdown. The adjacent checker conditions also expected the former combined EAPOL/Kabinet failure branch and pre-relay auth-stop ordering; current code checks the two auth stops independently inside wan_teardown_authenticator_stop_allowed(ifdown_status), after the confirmed ifdown.
- Replaced those stale source expectations with explicit ordering/fail-closed contracts: PPPoE relay stop failure must abort, static-route down uses the deferred 4-argument API, all-interface ifdown precedes the authenticator gate, both independent stop attempts remain inside that gate, and callback cleanup follows the auth phase. No production source was changed.
- Exact dff3 PASS: Aria2 executable identity #52210926272, USB storage hotplug #52210926338, process inventory #52210926418, 802.1x #52210926404, MiniUPnP options #52210926348/NFQUEUE #52210926394/UDP #52210926342/SSDP #52210926390/text #52210926304/select #52210926334 and AI handoff #52210926324. Process #52210926405 failed only at the stale checker assertion. XY-C1 #52210926375 was host-only (Build/TRX/artifact skipped); Aria2 path-confinement #52210926356 was still building. No MIPS L3 or hardware L4 claim.

---
## 2026-12-28 — Export Aria2 fd9 race target into the stat interposer

- Parent: 6c2d5d9b91721dedb65060306f978853997ee1e1. The corrected Process checker syntax is now on main. Exact Aria2 run #52210746599 reached the shell identity suite, passed the source contract and lifecycle-lock checks, then failed at the new status-case fd9 link-target assertion.
- Root cause is in the test harness: `TEST_OTHER_DOWNLOAD_DIR` is referenced by the external `stat` wrapper but was not exported to that subprocess. The marker therefore appeared but the link replacement used an empty target and never mutated fd9. Exported the variable; retained explicit unlink/recreate and target assertions in status and stop cases. This explains the earlier #52180788423 `stop accepted an unstable download fd observation`: the old injection never changed fd9, so that failure was not a valid product-code race reproduction. No production Aria2 source change.
- Exact 6c2d5d9 Process lifecycle #52210746651, process inventory #52210746587 and XY-C1 #52210746677 were still in progress at last poll; AI handoff #52210746565 passed. Aria2 #52210746599 failed only at the new fixture target assertion, after source-contract and lock tests passed. Re-run all exact-head gates after this fixture fix.

---
## 2026-12-28 — Repair WAN checker syntax and harden Aria2 fd9 reassignment regression

- Parent: 9d667502ae58eaf7ec0809daea3e0818a7320ea0. Process run #52210101901 failed at integration boundary verification because scripts/check_process_lifecycle_integration.py contained an unmatched close parenthesis in the c_function_body() WAN-down lookup. Balanced the call, keeping the stable three-argument prefix matcher.
- Aria2/Process run #52180788423 on source 721b5ceb1c9acd312615b77b8754ea359a20ee65 exposed a test failure after prior optional-daemon, ttyd, iperf3, autostart, PPP, WAN and firmware checks passed: check_aria2_reload() ran aria2_process_identity.sh and the stop fd9-reassignment scenario returned success instead of UNKNOWN. The status fd9-reassignment scenario passed. The test-only stat interposer now explicitly unlinks/recreates fd9 rather than relying on ln -sfn; both paths assert the target actually changed and the stop failure reports status, fd9 target and signals. Production Aria2 source is unchanged pending this stronger reproduction.
- The dedicated Aria2 identity run #52180788429 on 721b5 stopped earlier on a stale marker assertion. Later checker revisions (5400160/372a05c/3f9f3a5) contain the current markers; no exact-head Aria2 Action had run yet on 9d6675.
- Exact 9d6675 independent PASSes: AI handoff #52210101998, HTTPD #52210101947, MiniUPnP text #52210102039, UDP #52210101999, select #52210102019, SSDP #52210101883, parser #52210102051, LLTD #52210101991, 802.1x #52210101973, NFQUEUE #52210102281 and ESRCH #52210101872. Process #52210101901 failed only at the checker syntax error above. No local test or firmware L3/L4 claim.

---
## 2026-12-28 — Repair Process lifecycle checker for multiline deferred-auth WAN teardown

- Parent: bfa0ed5a61e6a638180e7b985bb1cff960024dec. Exact Process lifecycle run #52209380154 completed FAILURE at step 130, “Verify shared-library and RC integration boundaries”, after all earlier scanner, service-lifecycle, WAN/LAN teardown, firmware snapshot/rollback and detached-exec regressions passed. The traceback was IndexError at scripts/check_process_lifecycle_integration.py:2246: the checker split on a one-line wan_down_internal(..., int defer_authenticator_stop) definition, while the actual definition wraps the fourth parameter onto the next line.
- Replaced the exact-string split with the existing c_function_body() extractor and a stable three-argument declaration prefix ending in a comma. The helper skips the earlier prototype and extracts the wrapped definition; downstream auth-deferral source assertions are unchanged.
- Checker-only repair; no product C changed. Exact-head Process lifecycle rerun is pending. XY-C1 #52209380106 on source bfa0ed5a61e6a638180e7b985bb1cff960024dec was at Build XY-C1 at last poll. Exact other bfa0 checks (HTTPD #52209380112, MiniUPnP #52209380113/#52209380149/#52209380080/#52209380069/#52209380090/#52209380152, AI handoff #52209380171 and 802.1x #52209380271) passed. No current MIPS L3 or physical-router L4 claim.

---
## 2026-12-27 — Align firmware notification checker with authenticator retention

- Parent: `e0343c65cd840575571642d51bab1bf9c94bab5d`. Process lifecycle regression #52208803245 on `57ed6f38cef0fb3a8a85380ee89384c8084461f0` passed the optional-app checker after the indentation repair, and passed firmware service snapshot/rollback contracts, then failed at `check_firmware_update_notification.py:556`: its ordered `stop_calls` tuple still contained the EAPOL, Kabinet and 802.1X stop calls removed by the firmware auth-preservation fix.
- Reduced the ordered stop list to the six remaining operations (VPN client/server, VPN-lock release, UPnP, checked services and PPPoE relay); replaced the obsolete auth-stop failure block with explicit assertions that those daemon stops remain absent and that PPPoE-relay stop failure restores background services and errno before aborting.
- No product C changed. Exact-head Process rerun on this checker update is pending. WAN route workflow #52209157612 PASS on parent `e0343c65cd840575571642d51bab1bf9c94bab5d`; HTTPD #52209157488, 802.1x event-loop #52209157544, AI docs #52209157661 and workflow-size #52209157523 also PASS. XY-C1 #52209157521 remained IN_PROGRESS. No MIPS L3 or physical L4 claim.

---

## 2026-12-27 — Align WAN route workflow with deferred internal-down API

- Parent: `57ed6f38cef0fb3a8a85380ee89384c8084461f0`. WAN route operation status regression #52208802955 passed earlier script-level PPPoE and route contracts, then failed in the workflow inline source contract at Python `body()` with `ValueError: substring not found`. The inline checker still had four old 3-argument `wan_down_internal` definition lookups, two old public-wrapper call assertions, and one old DHCP deconfig call assertion.
- Updated all seven inline contracts: function extraction now matches the 4-argument internal signature; ordinary public `wan_down()` and DHCP lease teardown explicitly pass defer=0; whole-WAN stop continues using defer=1. No product C source changed.
- On exact parent `57ed6f38cef0fb3a8a85380ee89384c8084461f0`, HTTPD #52208802951 PASS, AI handoff #52208802974 PASS, LLTD #52208802928 PASS and all seven MiniUPnP regressions PASS. Process lifecycle #52208803245, XY-C1 #52208803031 and 802.1x event-loop #52208803077 were still IN_PROGRESS at last poll. No MIPS L3 or physical L4 claim.

---

## 2026-12-27 — Fix WAN wrapper and firmware-auth checker contracts

- Parent: `799089df32a8436f05059b4a870fbcbf8eda1e4e`. WAN route-status #52208476267 failed at the PPPoE-MWAN source contract after all preceding detector/control tests passed: the checker still expected the public `wan_down()` wrapper to call the now-four-argument `wan_down_internal()` with three arguments. The real wrapper correctly calls `wan_down_internal(wan_ifname, unit, is_static, 0)` and returns the saved status. Updated the checker to assert each public wrapper's exact internal call and status return.
- Process lifecycle run #52208388017 on `d78593dcc69fc3e7ac193b7777b6f9744def8b09` reached the optional-app checker after ttyd, SCUT and optional-daemon tests passed, then failed with an `IndentationError` at line 194. The six-stop-count/authenticator-retention assertions added in `d78593dc` had lost their function indentation. Restored the indentation; assertions remain unchanged.
- No product C changed. Both failures were stale/malformed source-checker contracts. Exact-head WAN route and Process fail-closed runs are pending; no firmware MIPS L3 or physical-router L4 claim.

---

## 2026-12-28 — Update PPPoE-MWAN checker for deferred WAN-down signature

- Parent: `d78593dcc69fc3e7ac193b7777b6f9744def8b09`. WAN route-status #52208208009 on `0f896c37a4b06c97bf7c3671be83ca9f3bde4095` passed PPPoE control framing/status and xl2tpd readiness regressions, then failed in `scripts/check_pppoe_mwan_status.py:108` because a caller-order check still searched for the former 3-argument `wan_down_internal()` definition.
- The checker contained two stale occurrences (definition contract and a later WAN source-body lookup); both now use the 3-argument prefix plus comma to match the 4-argument deferred-auth implementation. Public `wan_up()`/`wan_down()` wrappers remain 3-argument and were not changed.
- No product C source changed. Process fail-closed #52207986029 also exposed a stale firmware stop-capture count, fixed in `d78593dc`; its new exact-head rerun is pending. WAN route-status rerun after this signature repair is pending. No MIPS L3 / router L4 claim.

---

## 2026-12-28 — Align optional-app checker with firmware auth retention

- Parent: `0f896c37a4b06c97bf7c3671be83ca9f3bde4095`. Process lifecycle fail-closed #52207986029 on `aab859c14e470b197c000abd5c68746b848c4e89` passed the modem/WAN checks and multiple optional-daemon policy tests, then failed in `check_optional_app_start_status.py:188`: it still expected nine `firmware_update_stop_first_errno()` captures, counting the three EAPOL/Kabinet/802.1X stop paths removed by the firmware auth-preservation fix.
- Updated the expected explicit stop count to six (VPN client, VPN server, VPN lock release, UPnP, checked services and PPPoE relay), and added direct assertions that the three WAN/AP authenticator stops remain absent from firmware preparation.
- No product C change. Exact Process fail-closed rerun on the updated source-checker SHA is pending; WAN route status also pending after the latest detect_wan lookup correction. No MIPS L3 or router L4 claim.

---

## 2026-12-28 — Update WAN detect_wan checker for deferred teardown signature

- Parent: `aab859c14e470b197c000abd5c68746b848c4e89`. WAN route-status #52207986136 passed DNS/read-status, VLAN/bridge and firewall contracts, then failed at `scripts/check_wan_detect_wan_status.py:264` because its `wan_down_internal()` lookup still expected the old 3-argument signature. The current definition has a fourth `defer_authenticator_stop` parameter.
- Updated that lookup to the stable 3-argument prefix plus comma. No product C source changed.
- On parent `aab859c14e470b197c000abd5c68746b848c4e89`, AI handoff #52207986131 PASS; Process fail-closed #52207986029 and HTTPD #52207986087 were QUEUED at last poll. Exact route-status rerun after this fix pending. No MIPS L3 or physical L4 claim.

---

## 2026-12-28 — Complete modem checker migration to deferred WAN teardown

- Parent: `c7cbeeed5b50aef488c0ca0a70db0ca31c190e65`. Review of the updated `check_modem_wan_start_status.py` found one remaining stale order assertion at line 1318: although the expected stop call at line 1313 had been updated, the subsequent ordering check still searched for the removed `wan_down(man_ifname, unit, 1)` call.
- Updated the ordering assertion to require `wan_down_internal(man_ifname, unit, 1, 1)` before USB modem shutdown, matching the real `stop_wan_locked()` implementation and preserving the interface/authenticator ordering contract. No product source changed.
- Exact current-parent Process rerun after the earlier first assertion fix is still pending; WAN route-status rerun after firewall checker updates is still pending. No local build or L3/L4 claim.

---

## 2026-12-28 — Align WAN shutdown and firewall checkers with deferred-auth API

- Parent: `c77451c6ba62f6f8c98548e6c1ceec67563b7e90`. Process fail-closed #52207582233 on `65cf5529e713df09594309944c5fb09162365e60` passed the modem definition lookup after its fix, then failed at `check_modem_wan_start_status.py:1313`: it still expected `stop_wan_locked()` to call the 3-argument public `wan_down()`, while the implementation now calls `wan_down_internal(man_ifname, unit, 1, 1)` to defer Kabinet stop until the later checked interface-down phase.
- WAN route-status #52207660233 on `c77451c6ba62f6f8c98548e6c1ceec67563b7e90` passed `check_wan_vlan_setup.py` after its signature fix, then failed at `check_wan_firewall_status.py:1083` due three old 3-argument function lookups.
- Updated the process stop-call contract and all three firewall WAN-down lookups to match the current implementation. No product C source changed. Exact-head Process and WAN route Actions pending.
- AI handoff #52207659920 PASS and 802.1x event-loop #52207659946 PASS on parent `c77451c6ba62f6f8c98548e6c1ceec67563b7e90`; HTTPD #52207659989 was IN_PROGRESS before the previous check. No L3/L4 claim.

---

## 2026-12-28 — Update WAN VLAN checker for deferred route teardown

- Parent: `65cf5529e713df09594309944c5fb09162365e60`. WAN route-status #52207406680 on `d4d08320a4c37cdea5eaa0770608cb0c03a6c65d` passed the earlier DNS/read-status contracts after the syntax repair, then failed in `scripts/check_wan_vlan_setup.py:1086`: the checker still searched for the old three-argument `wan_down_internal()` definition.
- Updated its WAN teardown function lookup to the new stable declaration prefix with the deferred-auth argument. No product C change in this checker follow-up.
- Process fail-closed #52207222971 on `77cd0d8e` had earlier failed on a similar stale lookup in `check_modem_wan_start_status.py:1143`, corrected in `65cf5529`; exact Process rerun for that fix is pending. Exact route-status rerun including this new checker correction is pending. No MIPS L3 or physical L4 claim.

---

## 2026-12-28 — Update modem/WAN source checker for deferred route teardown

- Parent: `d4d08320a4c37cdea5eaa0770608cb0c03a6c65d`. Process lifecycle fail-closed run #52207222971 on ancestor `77cd0d8e165f3a0332c20e913f525b77ff812239` reached “Compile and run RC boot service status aggregation regression” and failed in `scripts/check_modem_wan_start_status.py:1143`: the WAN-down function lookup still used the old three-argument signature. Earlier GNU89/Werror/ASan/UBSan policy compiles and preceding boot/WAN regressions passed.
- Updated the one stale lookup to the stable prefix including the comma before the deferred-auth parameter. No product C change in this follow-up.
- WAN route-status #52207406680 on parent `d4d08320a4c37cdea5eaa0770608cb0c03a6c65d` was IN_PROGRESS at last poll after checkout/PPP callback regressions; the exact route checker syntax repair is pending result. HTTPD #52207406574, AI docs #52207406802 and 802.1x event-loop #52207406653 were also IN_PROGRESS. No L3/L4 claim.

---

## 2026-12-28 — Remove orphaned WAN DNS checker assertion from auth deferral repair

- Parent: `77cd0d8e165f3a0332c20e913f525b77ff812239`. WAN route-status #52207026433 (source commit `22fbc0fbcd77a31aff673dd94821616c8eb67bfd`) reached the corrected deferred-auth check but failed parsing `scripts/check_wan_dns_read_status.py:463`: the previous assertion's message line remained orphaned after its condition was replaced, causing an `IndentationError`.
- Removed only that obsolete continuation line; the new route-auth deferral assertion remains intact. This is a checker syntax repair, not a production-source change.
- On parent `77cd0d8e165f3a0332c20e913f525b77ff812239`, Process lifecycle inventory #52207025610 PASS and Wireless 802.1X boot rollback #52207026123 PASS (both on ancestor source SHA `22fbc0fb`); exact Process fail-closed #52207222971 was IN_PROGRESS. WAN route-status rerun on this new checker SHA is pending. No local compile, MIPS L3 or physical L4 claim.

---

## 2026-12-28 — Align Process lifecycle firmware contract with retained authenticators

- Parent: `22fbc0fbcd77a31aff673dd94821616c8eb67bfd`. The new `flash_firmware()` source behavior is intentionally auth-preserving, but `check_process_lifecycle_integration.py` still required `stop_auth_eapol()`, `stop_auth_kabinet()` and `stop_8021x_all()` before custom-script/flash preparation, and expected their old aggregate failure message.
- Updated the integration contract to require all three authenticator stop calls to be absent, keep checked PPPoE-relay stop as the only remaining relay teardown gate, and preserve its failure rollback before subsequent preparation. No production source changed in this checker-only follow-up.
- Exact source parent `22fbc0fbcd77a31aff673dd94821616c8eb67bfd`: Wireless 802.1X boot rollback #52207026123 PASS. WAN route-status #52207026433 QUEUED; Process inventory #52207025610 IN_PROGRESS; Process fail-closed #52207026466 QUEUED; HTTPD #52207026097 QUEUED; AI docs #52207026341 QUEUED; DBDC #52207025532 QUEUED; XY-C1 #52207025602 QUEUED. No MIPS L3 or physical L4 claim.

---

## 2026-12-28 — Align WAN DNS checker with deferred authenticator policy

- Parent: `b5bb50efe1efc357913ab1e7d87e630bd5d3b700`. The first WAN checker repair correctly made the deferred-auth function lookup pass: WAN teardown #52206691047 PASS on checker-fix SHA `4411d0d976bd6407a3ee5d159b7b9b9910a83d83`. WAN route-status #52206690995 then reached its next assertion and failed because `check_wan_dns_read_status.py:459` still required an unconditional `auth_status != 0 || auth_mode == 1` stop condition.
- Updated that assertion to require the actual `wan_teardown_route_authenticator_stop_allowed(defer_authenticator_stop, ...)` gate and Kabinet stop call. Also removed an obsolete firmware-update comment that still described multiple stop attempts after auth-daemon stops were removed.
- Firmware auth-preservation source contract #52206790330 PASS on this exact parent SHA. HTTPD #52206790164 was PENDING; Process fail-closed #52206790334 IN_PROGRESS; Process inventory #52206790357 and AI docs #52206789732 QUEUED; DBDC #52206789965 QUEUED and XY-C1 #52206790211 IN_PROGRESS. No MIPS L3 or physical L4 claim.

---

## 2026-12-28 — Keep WAN and wireless authenticators alive through firmware preparation

- Parent: `4411d0d976bd6407a3ee5d159b7b9b9910a83d83`. Review of `flash_firmware()` showed it stopped EAPOL, Kabinet and both wireless 802.1X authenticators, although neither `stop_services(0)` nor `stop_misc()` takes WAN/AP interfaces down. Subsequent custom-script, storage, persistence or flash-preparation errors can abort, leaving still-active interfaces without their authentication daemons.
- Removed those premature authenticator stops. They now remain alive until successful `mtd_write -r` requests reboot; checked PPPoE-relay stop and its abort gate remain. Existing background-service snapshot and rollback behavior is preserved.
- Extended `check_wireless_auth_start_rollback.py` to reject authenticator stops in firmware preparation and require PPPoE stop failure to abort before the irreversible write. No local C build is available. Exact-head wireless rollback, HTTPD, process inventory and docs checks are pending.
- Checker compatibility commit `4411d0d976bd6407a3ee5d159b7b9b9910a83d83` was pushed immediately before this source change; its 12 push Actions were QUEUED at last poll. WAN source run #52206256612 and WAN route-status #52206256607 on parent `73a92b2e` exposed the two stale signatures now repaired in `4411d0d9`. No MIPS L3 or physical L4 claim.

---

## 2026-12-28 — Align WAN source checkers with deferred-auth teardown signature

- Parent: `76cb8b52853acf17a24dcbe9455907860a9001b9`. The static/protocol-unknown route-down fix changed `wan_down_internal()` to take a fourth `defer_authenticator_stop` parameter and wraps the definition across lines. WAN teardown #52206256612 failed at its route-deferral assertion (inline Python line 142); WAN route-status #52206256607 failed at `check_wan_dns_read_status.py:203`. Both failures were stale function-body lookups; preceding policy/compile checks passed.
- Updated the WAN teardown inline check and all seven DNS/read-status lookups to match the stable three-argument prefix plus comma. No product C source changed in this checker repair.
- On source parent `73a92b2ee23aff69c1bec9f5b763ab62a98884ae`, 802.1x event-loop #52206256294, AI docs #52206256329 and workflow-size guard #52206256685 PASS. DBDC #52206256625 and XY-C1 #52206256414 remained IN_PROGRESS at last poll. No current-main MIPS L3 or physical L4 claim.

---

## 2026-12-28 — Defer static-route WAN auth cleanup until interface down

- Parent: `740d9863e89bf052b19c56123b549aad94ded34d`. The initial WAN fix moved EAPOL and Kabinet teardown after the final all-interface ifdown, but static/protocol-unknown WAN teardown has an earlier route cleanup: `stop_wan_locked()` calls `wan_down()`, whose `wan_down_internal()` could still stop Kabinet before final ifdown.
- Added an explicit defer flag used only by the whole-WAN static route-down path. The preliminary route cleanup continues recording auth-mode read errors but does not stop Kabinet. After all managed WAN interfaces are confirmed down, the existing final gate stops EAPOL and Kabinet. Public `wan_down()` and DHCP lease callbacks pass `0`, preserving normal route/lease-down behavior.
- Added a GNU89 policy regression for the defer decision and source-order assertions in both the WAN and Process lifecycle checkers. The HTTPD workflow declaration assertion was corrected in parent `740d9863e89bf052b19c56123b549aad94ded34d`.
- Exact-head WAN, Process lifecycle, HTTPD and XY-C1 Actions for this SHA are not yet verified; no workflow result is claimed. No local compile or hardware test is claimed.

---

## 2026-12-28 — Align HTTPD WAN teardown contract with gated authenticator cleanup

- Parent: `b5c7f06faaa29ec6b7e59f556c381eac4321e277`. Exact-head HTTPD security run #52205002161 failed in “Verify bounded service termination and WAN stop failure gates” at the old function-scope declaration assertion. The WAN fix in `a45cbc8e5a6b1618603db7001b21baac61fdc6bb` correctly keeps only pause/resume status in the outer scope and declares EAPOL/Kabinet stop statuses inside the confirmed-ifdown gate.
- Updated the HTTPD source contract to assert both declarations in their actual scopes; retained its `trunk/user/rc/src/**` dependency trigger because the workflow reads `net_wan.c`. No product source changed.
- Exact WAN teardown run #52205002248 PASS on `b5c7f06faaa29ec6b7e59f556c381eac4321e277`; Process inventory #52204804757 PASS on `a45cbc8e5a6b1618603db7001b21baac61fdc6bb`. Exact-head HTTPD rerun is pending. XY-C1 #52204804692 and Wireless DBDC #52204804740 remained IN_PROGRESS on the WAN source SHA. No local build or device validation is claimed.

---

## 2026-12-28 — Keep WAN authentication active until interface teardown is confirmed

- Parent: `e7bc20c1c7362d7f4352a39e66ef6f7dea95c14b`. Review found `stop_wan_locked()` stopped `wpa_supplicant/wpa_cli` and `lanauth` before attempting the final checked `wan_teardown_ifdown_interfaces()`. On a later ifdown failure, the function aborted and resumed only the Internet monitor, leaving a WAN interface potentially active after its authentication daemons had been stopped.
- Moved both authentication stops after the complete managed-interface ifdown attempt, gated on `ifdown_status == 0`. When any interface remains uncertain, EAPOL and Kabinet daemons are preserved, the existing interface error controls the abort, and the monitor resumes. Successful ifdown still attempts both independent auth cleanups and propagates their first failure.
- Added a policy regression and exact source-order assertions to `.github/workflows/wan-teardown-stability.yml`. Exact-head WAN, process-lifecycle and firmware Actions are pending. No local build is available; no device validation is claimed.

---

## 2026-12-28 — Update lifecycle integration contract for radio-first auth teardown

- Parent: `b44991fb0f474b2f75b0f8a3f05602ec0a0043b8`. The Process lifecycle run on the previous checker checkpoint (#52203596754) reached the broad RC integration suite and found a stale boot-order assertion: it still required stopping 802.1X before the radio VIFs. Its shutdown sub-suite also required the old `stop_8021x_all()` call before radio teardown.
- Rewrote those source-contract assertions in `scripts/check_process_lifecycle_integration.py` to verify the current fail-closed invariant for both bands in boot rollback and PID 1 shutdown: stop VIFs first, stop 802.1X only inside the confirmed-radio-down gate, otherwise preserve the daemon and record `-ECANCELED`. The integration checker still verifies status aggregation and the MTD persistence gate.
- Production source is unchanged in this checker checkpoint. Process lifecycle exact-head rerun is required; on source SHA `87313a18e50129d6cc39074190478f366b335cc1`, the dedicated Wireless 802.1X boot rollback workflow #52203997658 and Wireless restart marker #52203997592 are PASS. XY-C1, Process inventory and other target Actions were still running/queued at last poll.

---

## 2026-12-28 — Preserve 802.1X through uncertain shutdown radio teardown

- Parent/source SHA: `87313a18e50129d6cc39074190478f366b335cc1`. A second concrete fail-open ordering defect was found in `shutdown_router()`: PID 1 previously called `stop_8021x_all()` before `stop_wifi_all_wl()` / `stop_wifi_all_rt()`. If any VIF teardown failed, a still-active AP could lose its 802.1X authenticator.
- Commit `87313a18e50129d6cc39074190478f366b335cc1` now stops each band's VIFs first, then stops only that band's authenticator after confirmed radio-down. On uncertain radio teardown it preserves the daemon, records `-ECANCELED`, logs the reason, and keeps the existing MTD persistence gate closed. Boot rollback and shutdown share the renamed confirmed-radio-down predicate.
- Added process-lifecycle source assertions for both shutdown bands and kept the GNU89 regression tied to the shared helper. Exact-head Process inventory, 802.1X regression and XY-C1 Actions are pending; no local firmware build or hardware shutdown test is claimed.

---

## 2026-12-28 — Align process-lifecycle gate with radio-first 802.1X rollback

- Parent: `f493ff63057788bf91f50f9e33cbea847efa8316`. The source fix in `a17cd09170f744dff875ab65577e95d336cbe1d7` passed the dedicated 802.1X policy executable, but the broad process-lifecycle workflow #52202724788 stopped at its older source checker.
- The stale checker required the former `if (auth_stop_status != 0)` branch and enumerated pre-change test names/output. Current policy intentionally returns a failed band shutdown first, then returns auth-stop failure only once radio shutdown is confirmed. Updated ordered source checks and synchronized the checker’s required C regression names and PASS banner with the actual test file.
- No production source changed in this checkpoint. Exact-head Process inventory / lifecycle Actions must pass before considering the boot rollback slice fully CI-validated. The dedicated 802.1X regression on `f493ff63057788bf91f50f9e33cbea847efa8316` is PASS (#52203316059); physical router L4 is not verified.

---

## 2026-12-28 — Normalize the 802.1X checker’s logged-message contract

- Parent: `7f384e65dc5e142b229f3531831903254b32d29b`. Exact Wireless restart marker run #52203153023 now PASS, including the updated radio-first rollback-precedence regression.
- Exact 802.1X run #52203152972 passed the GNU89/ASan/UBSan policy executable, and passed the gate/order assertions after the prior repair, but failed its final log assertion because the checker searched the whitespace-stripped C source for a message fragment that still contained spaces. The production log is present; this is another checker normalization defect, not missing logging.
- Adjusted only the checker’s expected fragment to match its own whitespace-compacted source representation. Re-run the exact-head 802.1X workflow after this checkpoint. XY-C1 validation and both wireless DBDC build jobs remain in progress on parent `7f384e65dc5e142b229f3531831903254b32d29b`.
- No local compiler/test or firmware result is claimed.

---

## 2026-12-28 — Align boot rollback regression with radio-first failure precedence

- Parent: `a17cd09170f744dff875ab65577e95d336cbe1d7`. Exact 802.1X boot rollback run #52202724820 compiled and passed its GNU89/ASan/UBSan policy executable, but the Python source checker rejected an over-specific contiguous branch string: production correctly logs an auth-stop error inside the allowed branch before its closing brace.
- Exact Wireless restart marker run #52202724773 failed its host preflight because `test_boot_auth_rollback_uses_confirmed_radio_stop_retry()` still expected the old authenticator-first error priority. The new boot contract intentionally preserves the failed band-down status when auth teardown is skipped; auth-stop error becomes primary only after band-down is confirmed.
- Adjusted the checker to verify the gate, auth-stop call and `-ECANCELED` alternate branch in order, without requiring them to be adjacent. Updated the restart-policy regression to assert radio-error precedence for failed band-down and auth-error precedence after confirmed shutdown.
- This commit is a test/checker correction only. Exact-head Actions must rerun; no local compiler/test or firmware L3 result is claimed.

---

## 2026-12-28 — Keep 802.1X running until boot radio teardown is confirmed

- Base main: `6225621bbff71ffaa5d3180dbb34655589a9cff8`. Audit evidence: `start_8021x_wl()` / `start_8021x_rt()` are invoked only after each main AP VIF is confirmed UP; the old boot failure path stopped the authenticator before attempting whole-band VIF shutdown, which could leave an active AP without its 802.1X daemon when radio teardown failed.
- Reordered both boot rollback paths in `start_services_once()`: stop and retry all band interfaces first; stop the authenticator only when the band-down result is confirmed. If shutdown remains uncertain, record `-ECANCELED`, explicitly keep the authenticator alive, and let the existing fatal rollback gate block the other band and all later services.
- Updated `wireless_auth_start_rollback_policy.h`, its GNU89 regression cases, and `check_wireless_auth_start_rollback.py` to assert the radio-before-auth invariant and radio-error precedence.
- Exact-head Actions for this source commit are pending. No local checkout is available, so no local compiler/test result is claimed. XY-C1 MIPS Build/TRX/artifact and physical-router L4 remain unverified.

---

## 2026-12-28 09:24 UTC+8 — Normalize DBDC peer-restore source contracts

- Base main: `ddc171e3e9a4e1931d055832fa2ecb55335004c8`; result: THIS COMMIT.
- Exact push failures traced to workflow-only whitespace assumptions: Wireless restart NVRAM marker #52201231813 (SHA `197179a044dc5b0bf03c5f0524ea864397f81915`, step 8) and Wireless radio state #52200532097 (SHA `1f09da88f2f18d4771773b56a89ec25c75b4d406`, step 6); the earlier radio-state run #52199687334 had the same assertion. Production legitimately places the `else` and `-ECANCELED` assignment on separate lines.
- Updated both `.github/workflows/wireless-restart-marker.yml` and `.github/workflows/wireless-radio-state.yml` to compact whitespace before checking the required cancellation branch. The semantic assertion is preserved; no product C or test source changed.
- No complete local checkout is available, so no local compile/test is claimed. Exact-head push Actions for THIS COMMIT are pending. Wireless DBDC production cross-build #52200622362 on SHA `8032fc25d233d9f2ad300f10ecb9e15106fd3575` was still in progress at the last check.

---

## 2026-12-27 — Order DBDC peer restore teardown safely

- Fixed the DBDC peer restore failure path so it stops the peer-band interfaces before stopping the 802.1X authenticator. If interface shutdown is uncertain, the initial authenticator stop is skipped and recorded as `-ECANCELED`; the fail-closed callback retries band shutdown before retrying auth teardown.
- Updated the `wireless_restart_policy.c` and `wireless_radio_policy.c` regressions to assert event ordering, skip semantics, first-error precedence, and fail-closed recovery. Updated the DBDC peer checker and its marker/radio-state workflow contracts.
- Related source commits: `4ffed43fd80414a941a852e4bf4a21f98196feb4` (peer fail-closed order), `1f09da88f2f18d4771773b56a89ec25c75b4d406` (peer restore order), `8032fc25d233d9f2ad300f10ecb9e15106fd3575` (test declaration correction). Checker/validator-only follow-ups include `f0b5f4227a92b1f5c70e5c2d59196822cb6ff248` and this session's commits before the handoff checkpoint.
- Exact Action status snapshot at the time of this note:
- 4ffed43fd80414a941a852e4bf4a21f98196feb4: iNIC signal lifecycle stability regression #52199687327 completed/success; Wireless restart NVRAM marker failure regression #52199687439 completed/success; AP/router mode checked-consumer regression #52199687392 completed/success; Wireless 802.1X boot rollback fail-closed regression #52199687397 completed/success; watchdog signal lifecycle stability regression #52199687389 completed/success; Process lifecycle inventory - 4ffed43fd80414a941a852e4bf4a21f98196feb4 #52199687490 completed/success; HTTPD Authentication and Security Regression #52199687446 completed/success; USB modem WDM/NDIS physical identity stability #52199687345 completed/success; Wireless radio state regression #52199687334 completed/failure; NVRAM transaction boundary audit #52199687469 completed/success; Process inventory and lifecycle fail-closed regression #52199687387 completed/success; Wireless DBDC production cross-build #52199687399 completed/success; XY-C1 Firmware Validation #52199687451 completed/success
- 8032fc25d233d9f2ad300f10ecb9e15106fd3575: XY-C1 Firmware Validation #52200622308 completed/success; NVRAM transaction boundary audit #52200622347 completed/success; AP/router mode checked-consumer regression #52200622322 completed/success; Wireless restart NVRAM marker failure regression #52200622343 completed/failure; Process lifecycle inventory - 8032fc25d233d9f2ad300f10ecb9e15106fd3575 #52200622312 completed/success; Wireless DBDC production cross-build #52200622362 in_progress/PENDING; HTTPD Authentication and Security Regression #52200622304 completed/success; Process inventory and lifecycle fail-closed regression #52200622306 completed/success
- f0b5f4227a92b1f5c70e5c2d59196822cb6ff248: Wireless restart NVRAM marker failure regression #52200794537 completed/failure; HTTPD Authentication and Security Regression #52200794530 completed/success
- 197179a044dc5b0bf03c5f0524ea864397f81915: GitHub Actions Workflow File Size Guard #52201231825 completed/success; Wireless restart NVRAM marker failure regression #52201231813 completed/failure; HTTPD Authentication and Security Regression #52201231803 completed/success; AI handoff documentation contract #52201231805 completed/success
- No local full firmware build or physical-router test is claimed. Firmware L3/L4 remain unverified.
---
## 2026-12-28 — Restore canonical AI handoff section headings

- Documentation checkpoint `617e5fbff9fc33d51043683593bd5d2047348d9f` passed seven exact-head host regressions, including MiniUPnP and 802.1x suites, but AI handoff docs #52195474600 failed because the handoff headings had been renamed from the validator's required `## Active task` and `## Verification boundary`.
- Restore both stable headings and retain the precise first-next-GPT-action section. This is a documentation-validator compatibility repair; no product source changed. Exact follow-up AI handoff run must be checked by SHA.
- Exact select descriptor #52195474562, SSDP header #52195474559, network/lease text #52195474581, options parser #52195474599, NFQUEUE/SSDP framing #52195474594, UDP datagram #52195474557, and 802.1x #52195474606 all PASS on the parent SHA. Firmware L3/L4 not claimed.
---
## 2026-12-28 — Repair PID 1 source-contract whitespace check

- Parent source commit: `87185e4ad369458a10cc7e5ffe471f100caf28e8`; checker correction: `dbe081e5c0bd05b2b01ad7b210b6b3f37f1dbe1d`.
- Exact PID 1 run #52194847393 failed after the GNU89/ASan/UBSan synchronous-wait and signal-policy binaries passed. The failure was a checker false negative: the assertion removed all whitespace from the policy header but retained spaces in the expected C prototype.
- Replaced the impossible compact-signature comparison with helper-body assertions for handler-error precedence, block-error precedence and unblock-status fallback. No product C file changed.
- Exact `dbe081e5` PID 1 emergency-shutdown grace wait #52195006073 passed every job step; HTTPD authentication/security #52195005986 also passed. No local compile/build or firmware L3/L4 is claimed.
- A bounded follow-up review of `start_services_once()`, shutdown stop aggregation and the target Linux 4.4 route insertion path found no further reproducible defect; next source focus is `net_wifi.c` runtime restart/reload and DBDC rollback.
---
## 2026-12-28 — Gate router startup on successful SIGUSR1 release

- Parent main: `10c7d79b46e8bd09ffd4b0dc57562a59603ea90b`; result: THIS COMMIT.
- `init_main_loop()` previously called `init_router()` before releasing SIGUSR1. If the final `control_signal(SIGUSR1, SIG_UNBLOCK)` failed, PID 1 only cleared `router_ready`; services already started remained running while restart/configuration/hotplug notifications were permanently ignored.
- The event handler only records a `sig_atomic_t` pending flag, and the main loop drains queued notifications only after router readiness. Move the release operation to immediately before the required-prerequisite gate. Pending signals remain represented by the flag until the normal event loop runs; an unblock error is merged into required `signal_status` and prevents all router service startup.
- Added `pid1_signal_usr1_unblock_status()`, GNU89 tests for unblock error and first-error preservation, and source-contract checks asserting the unblock/merge occur before `init_router()`.
- The parent SHA had eight exact-head push Actions PASS; this implementation must be validated by the exact-head PID 1 emergency-shutdown-wait Action. No local compile/test is claimed because no complete checkout is available.
---

## 2026-12-28 08:19 UTC+8 — Fix compact IPv6 service-type identifier

- Parent main: `292d7eb2cf99b72f140128d396f9316abe10f16d`; result: `f5fb9adb4eebfa7dd2aa558fa95d0cbee7a9951e`.
- Exact-292 IPv6 workflow #52193917276 passed all GNU89/ASan/UBSan policy tests and then failed at the compact disabled-branch selector because the checker had used `ipv6_issit` instead of the source variable `ipv6_is_sit`. Corrected both compact selector identifiers. No product source changed; exact-f5 rerun is pending.
---

## 2026-12-28 08:18 UTC+8 — Normalize all compact IPv6 branch tokens

- Parent main: `cecbe1d7ba83b841702e3352022202dda8d557d3`; result: THIS COMMIT.
- Exact-5f IPv6 service-type #52193701754 passed every GNU89/ASan/UBSan policy regression, then failed in the checker because its normalized function body was searched with an unnormalized conditional-branch token. The same whitespace mismatch remained in the new disabled/native branch selectors.
- Normalize both selector tokens to the whitespace-free form used by `ipoe_start_compact`. Together with the immediately preceding error-branch correction, all compact-body lookups now use compact tokens. No firmware source changed; exact-head IPv6 rerun is required.
---

## 2026-12-28 08:17 UTC+8 — Normalize the compact IPv6 error-branch token

- Parent main: `5f77627c08ad20e173883793455cbfe3e3305ef2`; result: THIS COMMIT.
- Exact-655 IPv6 service-type #52193541545 failed only after all GNU89/ASan/UBSan policy tests passed. The new source checker stripped whitespace from the function body but retained spaces in its `if (ipv6_type_status != 0)` search token, so the compact body could never contain that token.
- Exact-5f follow-up #52193701754 exposed the same remaining token. Normalize it to `if(ipv6_type_status!=0)`, consistent with the other compact source checks. No product source changed; exact-head IPv6 rerun is required.
---

## 2026-12-28 — Remove stale static-MAN MTU test-name assertion

- Parent main: `2731ea1ac8ecd9668c725dee03f84714e8431e9c`; result: THIS COMMIT.
- Exact-f15 WAN route workflow #52192626824 failed at its last source-check step. The preceding GNU89/ASan/UBSan tests and the native IPv6 gate checks passed. The checker already required the renamed IPv4/IPv6 regression `test_man_custom_mtu_failure_blocks_address_route_and_ipv6_setup()`, but a duplicate legacy assertion still required the removed `...address_and_route_setup()` name.
- Removed only the obsolete duplicate assertion; the current regression name plus address/route/IPv6 attempt-count assertions remain mandatory. No firmware source changed.
- Exact-head WAN route Actions are required after this checker correction; no local run is claimed.
---

## 2026-12-28 — Fail closed on unexpected BusyBox PID 1 waitpid errors

- Parent main: `f15ffaa2802f4511316f57acb3bcc44a7d2980b0`; result: THIS COMMIT.
- The BusyBox PID 1 exact-child `waitfor()` path only logged unexpected `waitpid()` errors and continued, while both opportunistic/global child-reap loops treated every nonpositive result as an empty queue. Errors other than `EINTR`/`ECHILD` could therefore silently leave child/action ownership uncertain.
- Added `init_waitpid_unexpected_error()` to classify successful results and normal `EINTR`/`ECHILD` separately from real failures. Exact-child wait failures and unexpected failures from either WNOHANG reaper now log and halt PID 1 rather than continuing with an untrusted reap state.
- Added GNU89 policy regression cases for stale errno after success, no-child, EINTR, ECHILD, EACCES and missing errno; expanded the BusyBox init source-contract checker. The existing `busybox-init-reap-queue` workflow compiles this test with `-Wall -Wextra -Werror` and ASan/UBSan.
- No complete checkout is available, so no local compile/test is claimed; exact-head GitHub Actions are required. Hardware L4 is not claimed.
---

## 2026-12-28 08:16 UTC+8 — Compact IPv6 source-body searches

- Parent main: `655da5367bd85f285d42984b92cb689af51f80ce`; result: `5f77627c08ad20e173883793455cbfe3e3305ef2`.
- Exact-655 IPv6 workflow exposed a whitespace-sensitive source lookup for the new IPoE MTU gate. The checker now searches a whitespace-compacted extracted function body; the exact-5f run exposed another unnormalized token fixed in cec, with remaining selector typos fixed in 292/f5.
---

## 2026-12-28 08:15 UTC+8 — Assert static IPoE native IPv6 MTU gating

- Parent main: `c853434e9ed7621c2745702454be809620b9fb15`; result: `655da5367bd85f285d42984b92cb689af51f80ce`.
- Added source-contract ordering checks for service-type read, disabled cleanup, native branch, PPP selector and physical MTU gate. Exact-655 IPv6 #52193541545 failed only at a fragile source-checker substring lookup after C policy tests passed.
---

