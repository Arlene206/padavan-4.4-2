## 2026-12-27 — Align USB modem reconnect errno checker to production ternary

- Storage hotplug run `52033300838` on `ff3e2ac` failed at step64 in `scripts/check_storage_safe_remove.py:1040`. The checker expected separate `if (status > 0) errno = status; else errno = errno-or-EIO` statements, but live `safe_remove_usb_device()` uses the equivalent ternary `wan_reconnect_errno = wan_reconnect_status > 0 ? wan_reconnect_status : (errno > 0 ? errno : EIO);`.
- Updated only the checker to assert the exact ternary. The order contract still requires reconnect call → nonzero failure gate → errno mapping → status+errno diagnostic → `rc_service_lifecycle_restore_errno()` → failure return, followed by the independent success return. A normalized source simulation against current `services_usb.c` confirmed the exact token and order.
- Process checker full-function extraction repair is `d374870`; exact-head Process and Storage Actions are pending. No product source changed in this slice; local tests NOT RUN; XY-C1 L3/L4 NOT VERIFIED.
---
## 2026-12-27 — Use brace-aware extraction for SkipDBv2 boot contract

- Exact Process run `52033300816` on `ff3e2ac` failed at step129 / `scripts/check_process_lifecycle_integration.py:3952`, after the IAPP/TProxy startup assertions passed. The SkipDBv2 matcher failed because `iappd_boot` used `.split("\\n}\\n", 1)`, truncating `start_services_once()` at the first nested closing block rather than the end of the C function.
- Replaced that extraction with the existing `c_function_body(services_source, "start_services_once(")` parser, which tracks C braces while respecting comments and string/character literals. The source-level intent and SkipDBv2 errno/status assertions are unchanged; Process exact-head rerun required.
- Storage hotplug exact run `52033300838` separately failed step64 because the checker expects an `if/else` errno mapping while current source uses the equivalent ternary; queued as a separate checker-only fix. Local tests NOT RUN; XY-C1 L3/L4 NOT VERIFIED.
---
## 2026-12-27 — Correct USB errno fix checkpoint SHA and Actions frontier

- Corrected the active `SESSION_HANDOFF.md` source/test baseline from a placeholder to exact commit `ff3e2ac758a887b85ccba04e9b61b2af7cb8669a`.
- At this checkpoint, exact-head Process run `52033300816` was in progress with 74 successful steps and step75 running; XY-C1 `52033300845` and storage hotplug `52033300838` were still in progress.
- DBDC matrix `52033300944` had one JCG-836PRO cross-build failure caused solely by repeated HTTP 503 fetching `sys/queue.h` from raw.githubusercontent.com; its sibling build remained in progress. A rerun request for job `160884675860` returned 403 because the parent matrix workflow had not yet completed. Retry after completion; no source change is warranted for this external outage.
- The USB first-errno implementation and candidate-source checker simulation passed. Local C compile/test NOT RUN; XY-C1 L3 and hardware L4 remain unverified at this checkpoint.
---
## 2026-12-27 — Preserve the first errno in USB printer group teardown

- `usb_printer_kill_services()` returned the identity-bound `service_lifecycle_stop()` result but logged before restoring its errno. `record_usb_printer_stop_status()` then retained only the first status; later u2ec/lpd/p910nd stop attempts and their logs could replace the originating errno. The start transaction also logged an abort before `usb_printer_lifecycle_finish()` captured errno.
- The wrapper now clears stale errno before stop, normalizes the result with `service_lifecycle_result_errno()`, includes status+errno in the diagnostic, and restores errno before returning. The group recorder captures the first status+errno pair, continues all independent stop attempts, restores the first errno after each log, and publishes it from the aggregate. The start transaction captures/maps that errno before its abort log and restores it before lock cleanup.
- Added Process source-contract checks for all four preservation boundaries. Candidate-source compact-order simulation passed. Exact `738ce21` Process run `52033145997` remained IN_PROGRESS at the last poll; this commit triggers new exact-head Actions. Local C compilation/tests NOT RUN; XY-C1 L3/L4 NOT VERIFIED.
---
## 2026-12-27 — Normalize IAPP command literals in Process checker

- Exact Process run `52032733755` on `f2e9a97` passed the LLTD and rstats contracts, then failed step129 at `scripts/check_process_lifecycle_integration.py:3890`. The IAPP checker compares an operation string against `iappd_boot_compact`, which strips whitespace from the entire C block; expected command literals still contained spaces inside shell-command string literals.
- Updated the checker to normalize each expected `command` literal before constructing the errno-reset → command → errno-capture matcher. A source simulation against live `start_services_once()` verified the three IAPP/TProxy operation sequences and their later `rc_service_start_status_with_errno()` aggregation order.
- No production source changed; exact-head Process rerun required. The next source task is USB printer stop first-errno preservation across logging and sequential daemon stops. Local tests NOT RUN; XY-C1 L3/L4 NOT VERIFIED.
---
## 2026-12-27 — Normalize rstats launch rollback source-order matcher

- Exact Process run `52032343792` on `82d4b09` passed the LLTD multiline launch/errno/log/rollback contract and the preceding 127 assertions, then failed at `scripts/check_process_lifecycle_integration.py:3768`. The next raw matcher missed the wrapped `optional_daemon_rollback_failed_start("rstats", start_status, start_errno)` call in `start_rstats_enabled_unlocked()`.
- Updated the checker to compare the rstats launch call, errno normalization, full diagnostic call and rollback call in the already whitespace-compacted function body. The corresponding compact-token sequence was simulated against live `services.c` and all four offsets matched in order. Production C unchanged.
- LLTD daemon lifecycle run `52032343756` and service-lifecycle ESRCH race run `52032343784` both PASS on exact `82d4b09`; detect_internet exact `52032122213` PASS on `0c7e043`. Exact-head Process rerun required; local tests NOT RUN; XY-C1 L3/L4 NOT VERIFIED.
---
## 2026-12-27 — Normalize LLTD launch rollback source-order matcher

- Exact Process run `52031838269` on `9678426` failed step129 at `scripts/check_process_lifecycle_integration.py:3627`. The checker searched the raw function for a one-line `optional_daemon_rollback_failed_start("lld2d", start_status, start_errno)` call, but production formats the return call across two lines.
- Changed the checker to match the launch call, errno normalization, complete diagnostic call and rollback call in the whitespace-compacted function body. The compact diagnostic token accounts for whitespace removal inside string literals; a simulation against live `start_lltd_enabled_unlocked()` confirmed all four tokens and their exact order. No production code changed.
- Detect_internet exact run `52032122213` on `0c7e043` PASS. PID1 `52031319289`, SSH `52031583511`, networkmap `52031695061` PASS on exact ancestors. New exact-head Process run required; local tests NOT RUN; XY-C1 L3/L4 NOT VERIFIED.
---
## 2026-12-27 — Fix detect_internet checker assertion initialization order

- Exact detect_internet run `52031905228` on `c439a28` passed all four GNU89 compile/runtime regression steps, then failed step7 with `NameError: lan_release_wait is not defined`. The new scoped-errno order assertion referred to that offset before its subsequent assignment.
- Moved the `lan_release_wait` offset lookup immediately before the assertion. This is a checker-only ordering repair; the enforced source sequence remains release signal → capture scoped `signal_errno` → absent/stale identity gate → diagnostic → errno restore → return → grace wait. Production C unchanged; new exact-head workflow required.
- Process run `52031838269` on `9678426` was still in progress at last poll. PID1 `52031319289`, SSH `52031583511`, and networkmap `52031695061` exact ancestor runs PASS. Local tests NOT RUN; XY-C1 L3/L4 NOT VERIFIED.
---
## 2026-12-27 — Correct detect_internet LAN DHCP identity gate matcher

- Parent detect_internet signal run `52030405813` failed at inline Python line 502 in `.github/workflows/detect-internet-signal-stability.yml`. The checker searched for `errno != ENOENT && errno != ESRCH`, but `stop_udhcpc_lan()` stores `errno > 0 ? errno : EIO` in `signal_errno` and gates against `signal_errno != ENOENT && signal_errno != ESRCH`.
- Updated the workflow contract to match `signal_errno` and strengthened it to assert signal errno capture → ENOENT/ESRCH identity gate → diagnostic → `rc_service_lifecycle_restore_errno(signal_errno)` → return, all before the separate 300ms deconfig grace wait. Source-order simulation against current `net_lan.c` passed. No production C changed.
- Exact PID1 `52031319289` on `b71f056`, SSH `52031583511` on `607bc9c`, and networkmap `52031695061` on `1cf014c` PASS. Process `52031838269` on `9678426` QUEUED at last poll. Exact-head detect-internet run required. Local tests NOT RUN; XY-C1 L3/L4 NOT VERIFIED.
---
## 2026-12-27 — Fix Process checker initialization order

- Exact Process run `52031441041` on `707666d` passed its previous IAPP multiline matcher and then failed at checker line 3365 with `NameError: service_status_test is not defined`. The fixture file was loaded only later in the same top-level script.
- Moved the single `service_start_status.c` fixture read immediately after root-path initialization and removed the late assignment. This preserves marker assertions while ensuring the variable exists before its first use. No production source changed; new exact-head Process CI required.
- Exact SSH run `52031583511` on `607bc9c` PASS; exact PID1 run `52031319289` on `b71f056` PASS. Networkmap exact `1cf014c` run `52031695061` was IN_PROGRESS at last poll. Local tests NOT RUN; XY-C1 L3/L4 NOT VERIFIED.
---
## 2026-12-27 — Align networkmap launch errno diagnostic checker

- Parent `08b39b6` networkmap signal run `52030405531` failed at `scripts/check_networkmap_signals.py:507`: the checker expected `networkmap launch failed (status=%d)` with only `launch_status`, while live `start_networkmap_unlocked()` logs `networkmap launch failed (status=%d, errno=%d)` with both `launch_status` and `launch_errno` before the targeted rollback.
- Updated the source contract to match the actual diagnostic, assert `launch_errno` is present in the log arguments, and retain eval → errno normalization → diagnostic → rollback ordering. A source-order simulation against current `services.c` passed; no product source changed.
- PID 1 run `52031319289` on `b71f056` PASS. Process run `52031441041` on `707666d` and dedicated SSH run after `607bc9c` were still pending/in progress at last poll. Local tests NOT RUN; networkmap exact-head Action required. XY-C1 L3/L4 NOT VERIFIED.
---
## 2026-12-27 — Align SSH startup inventory diagnostic checker

- Parent `08b39b6` SSH detached startup workflow `52030405735` failed only at `scripts/check_sshd_start_rollback.py:56`: checker expected `cannot verify SSH startup (scan_error=%d)` but live `start_sshd_with_mode()` intentionally logs `cannot verify SSH startup (errno=%d)` with the normalized `start_errno`, then restores the same errno before targeted rollback.
- Updated the checker to match the production diagnostic and assert `start_errno` is passed to the log call. This preserves the check that log → errno restore → rollback recovery remain ordered; no product C/test behavior changed. Source snippet was checked directly.
- PID 1 notification queue Action `52031319289` on exact `b71f056` PASS. Process run `52031441041` on exact `707666d` IN_PROGRESS at last poll. SSH checker is in its dedicated workflow path filter; local test execution NOT RUN. XY-C1 L3/L4 NOT VERIFIED.
---
## 2026-12-27 — Fix remaining multiline IAPP presence assertion

- Exact Process run `52031038732` on `0076f6c` failed at step 129 / `scripts/check_process_lifecycle_integration.py:3017`. The previous checker follow-up compacted the ordering offsets but still asserted the multiline `wireless_restart_system_status()` token against the raw C block; the first presence assertion therefore still failed.
- Updated the presence assertion to normalize whitespace in both the expected call and live function block. A source-order simulation against both `restart_wifi_wl()` and `restart_wifi_rt()` confirmed errno clear → system() → errno capture → normalized status call → failure gate → status merge → return.
- PID 1 notification queue run `52031319289` on exact `b71f056` was IN_PROGRESS at last poll; its ttyd matcher was fixed separately in parent `b71f056`. Exact `dd3f14a` Firewall Startup run `52030565631` PASS. No product C changed; local host tests NOT RUN. Current-source L3/L4 NOT VERIFIED.
---
## 2026-12-27 — Normalize PID 1 ttyd status aggregation checker

- Exact product-source parent `08b39b6`, PID 1 notification queue run `52030405708`, reached the final inline source contract and failed at line 449 with `ValueError: substring not found`. `start_services_once()` formats the `rc_service_start_status_with_errno()` aggregation call across two lines; the checker concatenated its expected string fragments but searched the raw source block.
- Production captures both ttyd start/stop errno values and aggregates the result. Updated only the workflow checker to compare stop capture, failure diagnostic and aggregation in a whitespace-normalized view; raw log argument checks remain. A JS simulation against the current `services.c` confirmed the expected order.
- Exact current-head Process run `52031038732` on `0076f6c` was IN_PROGRESS at last poll. Exact `dd3f14a` Firewall Startup Stability run `52030565631` PASS. Local shell/C workflow tests NOT RUN; this commit triggers the PID 1 workflow. XY-C1 L3 and router L4 NOT VERIFIED.

---

## 2026-12-26 — Fix multiline IAPP restart status checker

- Exact Process run `52030405745` on parent `08b39b6` passed steps 1–128, then failed step 129 in the IAPP restart source-contract check. The checker compared a raw source block against a normalizer token with all whitespace removed; the production call is intentionally split across two lines.
- Updated the order check to compact the entire block and each token before computing offsets. The enforced order remains errno clear → system call → errno capture → status normalization → failure log → sticky status merge → return. Raw source spelling and diagnostic assertions remain.
- Exact `dd3f14a` Firewall Startup Stability run `52030565631` PASS. Parent Process steps 130–153 were skipped after the step-129 failure; exact-head Process rerun is required. Local tests NOT RUN.

---

## 2026-12-26 — Lock in runtime firewall revocation errno contract

- Extended `check_firewall_remote_service_revocation.py` to assert that the runtime policy wrapper captures errno from the protected-listener group before invoking the remote-VPN group, captures the second group separately, and restores errno for whichever nonzero status is returned first after logging.
- The checker also verifies each policy callback runs with errno cleared, the first failing callback errno is retained across later hooks, negative status with missing errno maps to EIO, and successful cleanup restores the caller's incoming errno.
- Parent `08b39b6` Firewall Startup run `52030405929` and Process run `52030405745` were queued; this checker follow-up triggers fresh exact-head runs. Local C/Python tests NOT RUN.

---

## 2026-12-26 — Preserve first errno during runtime firewall listener revocation

- `firewall_startup_policy_stop_protected_listeners_if_denied()` attempted every stop hook but let later callbacks overwrite errno from the first failed hook. A first `-1/EACCES` could therefore return `-1` with unrelated `ENOENT` or success-hook errno.
- It now clears errno before each callback, records the first failure’s errno, restores it after the full best-effort loop, uses EIO if a negative status had no errno, and restores the caller’s original errno on complete success.
- `services_refresh_protected_listeners_runtime_policy()` now captures the protected and remote-VPN stop groups independently and restores errno corresponding to the first nonzero status after logging both outcomes.
- Added tests for first errno surviving later failures/success and for incoming errno surviving all-success cleanup. Wired ASan/UBSan compile/run and path triggers for push + pull_request. Local tests NOT RUN.
- Previous a02 Process run `52029739265` failed at step 128 on stale 802.1x diagnostic text; checker correction was committed in `1117cbd`, exact-head validation still needed.

---

## 2026-12-26 — Align compact 802.1x failure diagnostic matcher

- Exact a02 SHA Process run `52029739265`, job `160873041925`, failed at source-contract step 128. The checker compacted `services.c` but its expected diagnostic literal used `802.1X authenticator launch failed`; actual code logs `802.1X startup failed`, which the same checker already asserted in its readable form.
- Corrected the compact diagnostic literal for both radio bands. No production C or test behavior changed; the existing launch errno capture, normalization and rollback-order checks remain intact.
- Exact a02 parallel PASS: 802.1x event loop `52029739358`, AI handoff `52029739268`, HTTPD `52029739441`, service ESRCH `52029739294`, LLTD `52029739288`, MiniUPnP options `52029739266`, select `52029739274`, UDP `52029739347`, SSDP M-SEARCH `52029739402`.
- Process steps 129–152 were skipped after step 128. Local tests NOT RUN; exact-head Process rerun required.

---

## 2026-12-26 — Fix compact 802.1x checker launch token

- Exact production SHA `42216747759c87ce0faf5b1d56b7b99f492f358a`, Process workflow `52029321631`, failed step 128. The Python checker removes all whitespace from the function body but its expected compact launch token retained spaces after the commas in `eval(...)`; that assertion could never match either band.
- Corrected expected 5GHz and 2.4GHz launch tokens to the whitespace-free representation. The required order (eval → errno capture → normalize → diagnostic) remains asserted; no product C source changed.
- Exact e20 SHA `e20e8e41bdcba746f1d676e40d61c3902ceee155`: DNSMasq lifecycle `52029455615` PASS (26/26); AI handoff, 802.1x event loop, MiniUPnP SSDP/UDP/options/select/network/lease/NFQUEUE and HTTPD checks all PASS. Process workflow did not trigger on e20 because its checker was unchanged.
- Exact 422 Process inventory `52029321704` PASS; XY-C1 `52029321652` was still building at last poll. Process steps 129–152 were skipped after step 128. Local tests NOT RUN.

---

## 2026-12-26 — Align SmartDNS startup rollback call-count checker

- Exact SHA `42216747759c87ce0faf5b1d56b7b99f492f358a`, DNSMasq lifecycle run `52029321712`, failed Python source assertion `start.count("smartdns_start_config_rollback") == 11` at line 468. The MD5 digest-read error branch correctly added one transactional rollback call, so actual count is 12.
- Updated checker to require 12 and match the new digest-read startup rollback diagnostic. Runtime helper/status/format tests and the full runtime snapshot shell regression had completed successfully before this checker assertion.
- Exact SHA Process run `52029321631` and XY-C1 run `52029321652` were still in progress at last poll. Local tests NOT RUN.

---

## 2026-12-26 — Propagate SmartDNS DNSMasq digest errors

- Three DNSMasq configuration digest reads used `md5sum | awk` command substitutions; a failed md5sum could be hidden by successful awk. Added `smartdns_read_dnsmasq_md5()` to preserve md5sum status, require 32 hexadecimal characters and return EIO for malformed output.
- Runtime snapshot returns before lifecycle changes on digest failure. Startup uses the existing transactional rollback. Stop aborts before firewall/daemon teardown and retains retry state.
- Runtime regression covers helper success, md5sum status 75, malformed digest, and injected status 76 through the full snapshot. SmartDNS source checker verifies all call sites and ordering.
- Parent `2623b3a` exact-head DNSMasq/Process/XY-C1 jobs were pending at last poll. Local shell tests NOT RUN.

---

## 2026-12-26 — Restore SmartDNS runtime test compatibility marker

- Exact e255 SHA `e255592f423dcdb8a789a276c16f9ba151fa9b4d` DNSMasq lifecycle run `52028684302` failed at step 3 in `scripts/check_smartdns_dnsmasq_config.py:155`: the expanded runtime snapshot regression renamed a historical stdout marker that the checker still validates.
- Restored the original `valid runtime snapshot captures settings and LAN cleanup context: PASS` line and added a separate one-query consistency PASS line. Existing status-74 failure injection and the assertion that no later md5 read happens remain unchanged.
- At last poll, e255 Process inventory `52028684323` PASS; full Process lifecycle regression `52028684361` running step 92/153; XY-C1 `52028684433`, USB storage `52028684318`, and fail-closed umbrella `52028684361` pending. Other listed parallel checks are PASS.
- Local shell tests NOT RUN. This is test-output synchronization only; require exact-head DNSMasq and Process Actions.

---

## 2026-12-26 — Preserve SmartDNS br0 snapshot failures

- `smartdns_load_runtime_nvram_state()` previously ran two separate `ifconfig br0 | ... | awk` pipelines. Pipeline status came from the final `awk`, hiding a failed `ifconfig`; the function could return success with empty/stale LAN address variables and lose the actual interface-query error before a SmartDNS lifecycle transition.
- Now captures `ifconfig br0` once, returns its exact nonzero status before the DNSMasq digest read, and parses both IPv4/IPv6 from the same snapshot.
- Extended `smartdns_runtime_nvram_snapshot.sh` with an injected status-74 failure case and assertions that no later digest read occurs; the successful snapshot case asserts a single consistent interface read. Wired the regression into Process CI.
- Parent `7db3874` Process run `52028274914` was IN_PROGRESS at last poll (step 4); it is ancestor evidence only. This source commit's exact-head Process run must validate the new test and full downstream lifecycle suite. Local tests NOT RUN.

---

## 2026-12-26 — Fix UPnP errno diagnostic literals in Process checker

- Exact SHA `6a5f58f1727e5ce7ea1d0edfc434130400a29313`, Process Inventory run `52027765662`, FAILED at step 128 / `scripts/check_process_lifecycle_integration.py:2577`: two expected compact diagnostic strings omitted the percent sign in `(errno %d)`. Production `update_upnp_locked()` emits the correct `errno %d`; after whitespace compaction the matching token is `errno%d`.
- Updated only the process-inventory-unknown and mapping-reload-signal expected literals. All three other UPnP messages already matched; errno restore and return-order assertions were preserved. No product C change.
- Exact `6a5f58f` parallel Actions PASS: UDP `52027765691`, SSDP M-SEARCH `52027765709`, options `52027765838`, select `52027765804`, HTTPD `52027765844`, service ESRCH `52027765713`, LLTD `52027765764`, NFQUEUE/SSDP `52027765779`, 802.1x `52027765806`, network/lease `52027765647`, AI handoff `52027765686`.
- Parent `b57dc37` doc-only exact-head Actions: eight triggered checks PASS; Process was not triggered by path filters. New checker commit requires exact-head Process validation, including all steps skipped after 128. Local tests NOT RUN.

---

## 2026-12-26 — Correct handoff status for USB reconnect checker run

- Clarified that the prior Process Inventory job exposed 154 total step records; it failed at step128 and therefore did not complete the workflow. The steps after the failed gate were skipped.
- Recorded the checker repair commit `6a5f58f1727e5ce7ea1d0edfc434130400a29313` and its replacement exact-head Process run `52027765662` as PENDING at the last observed poll. No CI PASS claim is made until that job and steps129–152 complete.
- Documentation/handoff-only correction; no source change and no local tests.

---

## 2026-12-26 — Align USB WAN reconnect errno contract

- Exact parent SHA `45ea3931645e997502f35629b1f590d97a8d6b88`: Process Inventory run `52027273161` passed preceding RC/DHCP/PPP/USB teardown contracts, then failed at `check_process_lifecycle_integration.py:2157`.
- The checker expected direct `errno = wan_reconnect_status;` plus explicit `else if (!errno)` and `errno = EIO;` branches. Production `safe_remove_usb_device()` captures `wan_reconnect_errno` with the equivalent positive-status / existing-errno / EIO fallback, sets errno for logging, calls `rc_service_lifecycle_restore_errno()` after the log, and returns failure. Replaced the obsolete matcher with assertions for that exact ordered flow; no product source change required.
- Same SHA PASS: MiniUPnP UDP `52027273225`, select `52027273244`, 802.1x `52027273238`, NFQUEUE `52027273177`, HTTPD `52027273184`, AI handoff `52027273171`, options `52027273263`, SSDP `52027273257`, MiniUPnP network/lease `52027273243`, LLTD `52027273250`, and ESRCH race `52027273203`.
- Process step128 failed; all preceding contracts passed up to this point. Later workflow regressions 129–152 have not run yet and must be reached after this repair. Checker/handoff/log-only; no local tests and no production C changes. XY-C1 L3 source-equivalent ancestor pass; L4 NOT VERIFIED. THIS COMMIT.

---

## 2026-12-26 — Fix multiline IAPP status matcher in Process checker

- Exact parent SHA `caa6b27a07377ee358913555b84adfe661f0d27a`: Process Inventory run `52026873008` passed the preceding regression steps, including firmware-update abort markers and NVRAM-default failure markers, then failed at `scripts/check_process_lifecycle_integration.py:1968` with `ValueError: substring not found`.
- The checker searched the original `full_restart_lan()` body for a concatenated status-normalization string that omitted the actual newline/indentation before the function arguments. Updated the assertion to locate the call start, compact only that call expression, and compare its normalized arguments exactly; subsequent record-order assertions remain.
- Exact SHA `caa6b27` PASS: MiniUPnP UDP `52026873006`, NFQUEUE `52026872836`, AI handoff `52026872871`, Service ESRCH `52026872838`, LLTD lifecycle `52026872957`, MiniUPnP network/lease `52026872967`, SSDP `52026872779`, select `52026872806`, options `52026872939`, 802.1x `52026873043`, HTTPD `52026872929`.
- Process steps 129–152 were skipped after step 128 failed; exact-head revalidation is required. Checker/handoff/log-only; no production C changes or local tests claimed. Source-equivalent XY-C1 Build/TRX/artifact evidence exists on ancestor `2d27400`; L4 NOT VERIFIED. THIS COMMIT.

---

## 2026-12-26 — Normalize NVRAM failure markers in Process checker

- Parent main `9e5ee3462ec9c451592e089a661fc1e3b0962760` added identical whitespace normalization for the three firmware-update abort markers in the compacted `flash_firmware()` body.
- A review of the next source contract found another guaranteed mismatch: `compact_nvram_defaults` has all whitespace removed, while the two `failure_text` values still contain spaces. Normalized each expected diagnostic with `"".join(failure_text.split())` before lookup; errno-restoration and return-order checks remain unchanged.
- Exact-head Process run `52026612509` on parent `9e5ee34` was still in progress at last poll; no final result is claimed. Exact-head CI on the preceding `8c0f545` had passed all listed network/lifecycle suites, while Process failed at the earlier firmware-update marker check.
- Checker/handoff/log-only change. No production C changes and no local tests run. Revalidate full Process workflow on this exact SHA, including later steps 129–152. L3 remains qualified source-equivalent; L4 NOT VERIFIED. THIS COMMIT.

---

## 2026-12-26 — Normalize firmware-update abort markers in Process checker

- Exact parent SHA `8c0f5450bb35afbd9043e55854e19d284ec00dbf`: Process inventory run `52026212505` passed the preceding 127 workflow steps, then failed at `scripts/check_process_lifecycle_integration.py:1512` with `ValueError: substring not found`.
- The checker searched the whitespace-compacted `flash_firmware()` body for three human-readable abort diagnostics that still contained spaces. Production C strings are present; the checker’s `compact_flash` transformation strips whitespace inside literals too. It now compacts the expected marker using the same operation before lookup. The subsequent restoration, errno and return ordering assertions are retained.
- Exact SHA `8c0f545` PASS: AI docs `52026212508`, HTTPD `52026212519`, LLTD `52026212495`, 802.1x `52026212571`, MiniUPnP network/lease `52026212570`, options `52026212612`, UDP `52026212584`, NFQUEUE `52026212527`, select `52026212516`, and SSDP bounds `52026212521`.
- Checker/handoff/log-only change; no production C modification and no local tests run. Revalidate Process on the resulting exact SHA; later test steps 129–152 remain to be reached. Ancestor XY-C1 Build/TRX/artifact evidence is source-equivalent only; L4 remains NOT VERIFIED. THIS COMMIT.

---

## 2026-12-27 — Repair the Process integration checker's RStats loop tail

- Exact parent SHA `431fd11fdeefd24d719bdb1e4b0041803bd9a3f7`: Process inventory run `52025807982` passed steps 1–127, then Python parsing failed at checker lines 4322–4323. The diagnostic loop's body ended with an unterminated quote and an orphaned closing parenthesis followed the already-closed `for ...:` loop.
- Removed both malformed tokens while preserving the per-diagnostic assertion. This follows the prior RStats literal correction; step 128 had advanced past the previous syntax failure and encountered this next malformed tail.
- Exact-head SHA `431fd11` PASS: AI handoff `52025807976`, 802.1x `52025808014`, HTTPD `52025808101`, LLTD `52025807936`, MiniUPnP SSDP `52025807963`, network/lease `52025808013`, select `52025808077`, NFQUEUE `52025807986`, service ESRCH race `52025807973`, options `52025807993`, and UDP framing `52025807988`.
- XY-C1 ancestor run `52024680368` on `2d27400`: DUID staging, RC helper include-scope, Build, TRX and artifact upload all PASS. The later chain through `431fd11` has no production firmware source changes; exact full-tree `431fd11` did not run XY-C1. L4 remains NOT VERIFIED.
- Checker/handoff/log-only. No production C change and no local tests run. Revalidate Process on the new exact SHA. THIS COMMIT.

---

## 2026-12-27 — Fix the next Process lifecycle checker parse failure

- Exact parent SHA `a17cdcf65f05624db11a64930a6e1266c8cff29b`: WAN DHCP callback `52025395788` PASS, VPN server lifecycle `52025395725` PASS, AI handoff `52025395761` PASS, Service lifecycle ESRCH race `52025395830` PASS, LLTD lifecycle `52025395769` PASS, HTTPD `52025395872` PASS, 802.1x `52025395751` PASS, workflow-size `52025395736` PASS and the listed MiniUPnP regressions PASS.
- Process inventory run `52025395801` passed workflow steps 1–127 and then failed at step 128 before the shared-library/RC integration checker could execute. Python reported an unterminated string at `scripts/check_process_lifecycle_integration.py:4304`: the RStats lock-release matcher lacked its closing quote/parenthesis and expected spaces in a whitespace-compacted source literal.
- Updated that one matcher to use compact text and closed the `.index(...)` expression. The earlier Samba quote fix is confirmed indirectly by the run reaching this later step.
- Checker/handoff/log-only change; no product C modification and no local test execution claimed. The replacement exact-head Process run is pending. XY-C1 remains unverified for L3; router L4 remains unverified. THIS COMMIT.

---

## 2026-12-27 — Correct compacted WAN/VPN contracts and Samba checker syntax

- WAN callback `52025047538` on parent `0b797e1` reached the native static-address contract after the earlier SIT and C regression stages passed. The new matcher searched for `goto native_failed;` even though it compared a whitespace-compacted function body; corrected the token to `gotonative_failed;` without loosening the order check.
- VPN server `52025047497` passed preceding GNU89/ASAN/UBSAN C tests and failed at the lease-clear diagnostic count. The checker compacts all whitespace, including inside string literals; corrected its expected diagnostic to the compact spelling.
- Process inventory `52024680420` on parent `2d27400` failed Python parsing at the malformed escaped Samba log literal before the remainder of source checks. Replaced it with a valid single-quoted Python string.
- Firewall Startup `52025047508`, AI handoff `52025047605`, HTTPD `52025047889`, 802.1x `52025047466`, workflow-size guard `52025047505`, and the listed MiniUPnP network/lease, options, SSDP, UDP, NFQUEUE and select suites PASS on `0b797e1`.
- Checker-only corrections plus handoff/log. No production C or local test run claimed. Revalidate current tip; L3 firmware and L4 hardware remain unverified. THIS COMMIT.

---

## 2026-12-27 — Align WAN, VPN and firewall boot source contracts

- On parent SHA `2d27400f63b4b92569e9291b085f09e88dc4f9bf`, WAN DHCP callback `52024680427` passed the earlier SIT teardown matcher and tests but failed a stale check that expected native static address addition to use `WAN6_NATIVE_CHECK`. Production instead uses explicit eval status handling, records successful address ownership, and routes failures to `native_failed`; the workflow now asserts that guarded sequence and errno/rollback path.
- VPN server lifecycle `52024680385` passed the earlier FIFO and C regressions but failed because its source checker compacted all whitespace, including inside the C diagnostic string, while expecting un-compacted words. Corrected the expected compact diagnostic string.
- Firewall Startup `52024680359` passed preceding C regressions and the IPTV lock-release errno contract, then failed because the boot-denial checker expected `rc_first_service_start_status()`. Production captures `vpn_stop_errno` and calls `rc_service_start_status_with_errno()`; updated the contract to assert that exact behavior.
- Same SHA PASS: AI docs `52024680402`, HTTPD `52024680441`, workflow-size guard `52024680434`, 802.1x `52024680330`, and the MiniUPnP network/lease, options, SSDP, UDP, NFQUEUE and select suites (`52024680443`, `52024680387`, `52024680371`, `52024680405`, `52024680454`, `52024680419`). XY-C1 `52024680368` and Process `52024680420` were in progress.
- Workflow/checker/handoff/log-only repair. No production C or local tests claimed. Revalidate all affected gates on this exact SHA; firmware L3 and router L4 remain unverified. THIS COMMIT.

---

## 2026-12-27 — Repair DHCP, VPN, firewall and XY-C1 validation contracts

- Parent SHA `6153b9ff11a0112406107021e25a54e95843218e`: WAN DHCP callback `52024219342` failed at inline SIT teardown matching because the contract omitted production's `errno=0;`; VPN server lifecycle `52024219415` failed with `NameError: require is not defined`; Firewall Startup `52024219411` failed because the lock-release checker expected a global errno write before logging even though production correctly preserves the saved release errno locally and restores global errno after logging.
- Updated the SIT teardown matcher, replaced the undefined FIFO-checker `require()` with an equivalent built-in assert, and aligned the IPTV lock checker with release-error and primary-error preservation order.
- XY-C1 run `52024219225` on the same SHA failed its DUID staged-header preflight before Build: the push-path list contained duplicate entries for `net_lan6.c`, `net_wan6.c`, `vpn_client.c` and `vpn_server.c`. Removed exact duplicate path entries while retaining one trigger per source file; no dependency was removed.
- The IA raw/compacted offset comparison is already corrected in parent `fee7d3a`; its exact-head run `52024447515` was in progress at last poll, and AI handoff `52024447501` passed.
- Checker/workflow/handoff/log-only follow-up; no product C changes and no local tests run. Revalidate all affected suites on this exact SHA. L3 MIPS Build/TRX/artifact and L4 hardware remain unverified. THIS COMMIT.

---

## 2026-12-26 — Fix DHCPv6 ifindex checker offset comparison

- DHCPv6 IA `52023691040` and WAN callback `52023691082` on SHA 6c passed their C regression stages, then failed at checker line 832. The checker compared `ifindex_close` (an index into raw `socket_body`) with positions from whitespace-compacted `socket_compact`; these offsets are not comparable.
- Recomputed the close location with `socket_compact.rindex("close(sk);", 0, ifindex_complete_success)` and asserted the success/reset/error-log ordering entirely within the compacted body. Production C was unchanged.
- The RC linker visibility fix (6153b9f) and LLTD readiness matcher fix (4effca7) are already committed; their exact-head Actions must be inspected. No local tests or firmware L3 result claimed. THIS COMMIT.

## 2026-12-26 — Align LLTD readiness diagnostic matcher

- Process run `52023431885` on SHA 229 failed at `scripts/check_optional_app_start_status.py:639` after earlier SCUT/MentoHUST checked-NVRAM, SCUTClient credential-parser, ttyd lifecycle and optional app recovery assertions passed. The checker expected `cannotverifyLLTDreadiness(status=%d)`, but production `services.c` emits `cannot verify LLTD readiness (errno=%d)`. Updated only the source contract matcher after confirming the actual log format.
- The independent source linker correction is already on main as `6153b9f`; its XY-C1 and related exact-head workflows were queued at first poll. The 6c DHCPv6 IA/WAN callback gates separately fail at a later ifaddrconf errno/ordering matcher.
- This is checker/handoff-only; no local test or firmware result claimed. THIS COMMIT.

## 2026-12-26 — Fix RC inline errno helper visibility for XY-C1 link

- XY-C1 Build job `52022778343` on production SHA `5a9ac680a34288f2655aec72c93b72ee804d404e` failed at final RC link: undefined `rc_service_lifecycle_restore_errno` references from `vpn_server.o`, `vpn_client.o`, and `net_lan6.o`. The helper is `static inline` in `service_start_status.h`; the referring translation units lacked a direct include. Added direct includes after `rc.h` in `net_lan6.c`, `net_wan6.c`, `vpn_client.c`, and `vpn_server.c`.
- Added `scripts/check_service_start_errno_header.py`, requiring exactly one direct include in every top-level RC C caller, and wired the checker plus affected source paths into XY-C1.
- 6c exact-head AI/HTTPD/MiniUPnP/802.1x checks PASS. DHCPv6 IA and WAN callback later failed at retry-order checker line 832; Process on 229 failed at LLTD readiness matcher line 639 (production text uses errno). These are separate follow-up checker fixes.
- No local MIPS cross-link or firmware image build was run. Await exact-head XY-C1 Build/TRX/artifact before any L3 claim. THIS COMMIT.

## 2026-12-26 — Extend DHCPv6 callback unlock path contract

- Exact-head 229 SHA 229ee33fba2174d5371995bae0c6f6262596181e: DHCPv6 IA 52023431975 and WAN callback 52023431883 passed GNU89 rollback/callback-generation tests, then failed line 505 because checker expected two unlock errno captures. Current dhcp6c_main() has four captures: stale-generation reject, settings snapshot reject, non-DHCPv6 callback reject, and final callback teardown.
- Extended checker to expect all four and pin stale-generation and non-DHCPv6 early-exit ordering: unlock failure is normalized, logged and fatal; success safely ignores the stale/non-DHCPv6 callback.
- On 229, AI, HTTPD, LLTD and MiniUPnP options/SSDP/network/UDP/NFQUEUE/select all PASS. Process and 802.1x pending at last poll. No production C change or local tests claimed. THIS COMMIT.

## 2026-12-26 — Fix compact DHCP stop checker and RStats errno matcher

- Exact-head b206 SHA `b2069b1b23a223c9588fdabcb83cb31bf188a469`: DHCPv6 IA `52023181930` and WAN DHCP callback `52023181870` passed C regressions, then failed because `check_dhcp6c_start_presence.py` searched un-compacted `stop_body` using whitespace-free declaration/log tokens. The checker already creates `stop_body_compact`; moved these three ordering lookups to the compact representation. The actual production log remains `client stop or callback-lock release incomplete (status=%d, stop_errno=%d, unlock_errno=%d)`.
- Parent 3244 Process run `52023076642` passed earlier C and source contracts, including DNS Forwarder and IAPP, then failed at RStats checker line 598 because production logs `cannot verify rstats readiness (errno=%d)`; updated the checker from `status` to `errno`.
- b206 AI, MiniUPnP UDP/NFQUEUE/network/select/SSDP/options, and 802.1x PASS; HTTPD still in progress at last query. This is checker/handoff-only; no local test or production source change. THIS COMMIT.

## 2026-12-26 — Align DHCPv6 atomic-write ENOENT checker branch

- Exact-head 06fd SHA `06fdafea18673cacfa5238d2b22423cec509c045`: DHCPv6 IA `52022982697` and WAN DHCP callback `52022982667` passed GNU89 detached-daemon rollback, callback-generation, DUID, packet-info ancillary and failed-start rollback tests, then failed at `check_dhcp6c_start_presence.py` when matching the expected-missing target branch in `dhcp6c_callback_session_write_with()`. Production compacts to `}elseif(errno!=ENOENT){gotofailed;}`; the checker omitted both braces. Updated the token to the actual source.
- Same SHA LLTD lifecycle `52022982707` PASS, including lock C test and all LLTD RC source assertions. Process `52022982698` was cancelled before reaching the optional-app checker. The prior 5a run's DNS Forwarder aggregate correction and firmware stop errno correction are in 3244; validate on its replacement Process run.
- This commit is checker/handoff-only. No local C/Python test or firmware L3 claim. THIS COMMIT.

## 2026-12-26 — Align firmware stop errno checker in Process inventory

- Process workflow `52022778463` on SHA `5a9ac680a34288f2655aec72c93b72ee804d404e` passed 89 earlier steps, including optional-daemon tri-state policy, autostart shell, SCUT/MentoHUST checked NVRAM, and SCUTClient credential parsing. It then failed at `check_optional_app_start_status.py:194`: checker expected `if (saved_errno)` and direct errno assignment in `flash_firmware()`, but production uses the first-error ternary fallback in diagnostics and `rc_service_lifecycle_restore_errno(saved_errno > 0 ? saved_errno : EIO)`. Updated the checker to that real contract.
- The DHCP/LLTD checker fixes on 06fd are simultaneously being exercised by the exact-head workflows. This is checker/handoff-only; no local tests or production change. THIS COMMIT.

## 2026-12-26 — Fix DHCP and LLTD source-checker whitespace/diagnostic matches

- Exact-head `5a9ac680a34288f2655aec72c93b72ee804d404e`: DHCPv6 IA `52022778486` passed the GNU89 detached-daemon rollback and callback-generation regressions, then failed because `check_dhcp6c_start_presence.py` compared the un-compacted test source against the token `errno=ERANGE;`; the real test has `errno = ERANGE;`. WAN callback `52022778455` hit the same readiness matcher. Corrected the checker to match the actual source.
- LLTD lifecycle `52022778380` passed its GNU89/ASan/UBSan cross-process lock test, then the checker expected a `status=%d` release error although production logs `errno=%d`. Updated the log contract to the real emitted diagnostic.
- 802.1x event-loop/RADIUS `52022778350` PASS. Process lifecycle, AI, HTTPD and XY-C1 were in progress at last poll; XY had not reached Build/TRX/artifact. No production code or C tests changed and no local test execution is claimed. THIS COMMIT.

## 2026-12-26 — Repair DHCPv6, boot lifecycle and firmware checker contracts

- Exact-head main SHA `699c74aea970ad6e05fef8d3cf10ff9af5f0030c`: DHCPv6 IA `52022506382` and WAN callback `52022506439` reached and passed their GNU89 C policy regressions, including detached-daemon rollback and callback-generation tests, then failed because `check_dhcp6c_start_presence.py` called an undefined `function_body()`. Added the comment/string-aware C body extractor used by its subsequent assertions.
- Parent fb1 Process lifecycle `52022307474`: multiple lifecycle binaries and shell regressions passed, then its Python checker rejected the production DNS Forwarder boot aggregate. Updated the contract to require capture of `dnsforwarder_start_errno` and the current `rc_service_start_status_with_errno(status, result, errno)` call.
- Parent fb1 XY-C1 `52022307469`: firmware stop errno policy passed, then checker line 579 expected a direct errno assignment after UPnP/services stop failure. Production uses `rc_service_lifecycle_restore_errno()`; aligned the checker. Build/TRX/artifact were not reached on fb1.
- Checker/handoff-only atomic change; no local tests or production-source changes. Validate DHCP, WAN, Process and complete XY-C1 Build/TRX/artifact on this exact SHA. THIS COMMIT.

## 2026-12-26 — Correct DHCPv6 rollback fixture declaration matcher

- Exact-head fb1 SHA fb1f292fd0fdc1aeaaccb208a9138c9836710da0: DHCPv6 IA publication 52022307497 and WAN DHCP callback 52022307494 both passed the associated GNU89 C regressions, including callback generation and detached-daemon rollback tests, then failed at line 314 of check_dhcp6c_start_presence.py. The fixture declares int stop_status = 0;, int stop_errno = 0;, and int scan_error = 0; on separate lines; checker expected one combined declaration. Replaced the single spelling-dependent assertion with three semantic declaration checks.
- fb1 AI handoff, MiniUPnP UDP/select/SSDP/network-lease/options tests PASS. XY-C1 52022307469, Process, HTTPD, NFQUEUE and 802.1x were in progress at last poll. The parent e64 XY-C1 checker error is already corrected in fb1; inspect that exact run for Build/TRX/artifact.
- This commit changes only the source checker plus the refreshed handoff/log. No local C/Python execution and no firmware L3 claim. THIS COMMIT.

## 2026-12-26 — Align DHCPv6 teardown and firmware errno checkers

- Exact-head c56 SHA `c56d3c435e1cb09d68b45a398824744386fc330c`: DHCPv6 IA publication `52022053703` and WAN DHCP callback `52022053660` ran their GNU89 regressions successfully (DHCPv6 callback generation and detached-daemon rollback both PASS), then failed in `check_dhcp6c_start_presence.py:205`. The source checker searched for a later helper call outside the `wan6_down()` body because its source slice extended to EOF. The real function uses inline normalization `stop_errno=stop_status>0?stop_status:(errno>0?errno:EIO)`, logs the active-client refusal, restores errno unconditionally and returns the stop status; updated all three matchers to that implementation.
- Parent e64 XY-C1 `52021801996` failed before firmware build at `check_firmware_update_notification.py:561`: its auth-stop assertion expected direct errno assignment, but production correctly restores through `rc_service_lifecycle_restore_errno(saved_errno > 0 ? saved_errno : EIO)`. Updated the checker to assert the helper call. The checker is in XY-C1's watched path list, so the new SHA should retrigger Build/TRX/artifact validation.
- c56 exact-head route rollback `52022053758`, AI handoff `52022053709`, HTTPD `52022053717`, and the listed networking/MiniUPnP/802.1x suites PASS. This is checker/handoff-only; no local C/Python execution and no firmware L3 claim. THIS COMMIT.

## 2026-12-26 — Correct DHCPv6 and native-route checker matchers

- Exact-head SHA `e64f40f57e1607030c7ff65b03b2c5f22d308a9d`: DHCPv6 IA publication `52021801971` and WAN DHCP callback `52021802286` reached GNU89 regression stages (DHCPv6 callback generation printed PASS) then failed at `check_dhcp6c_start_presence.py:148`, whose Python string contained a double-escaped `\\n` and therefore searched for a literal slash+n instead of the C declaration newline. Corrected the string literal.
- WAN IPv6 native route rollback `52021802050` compiled/ran the policy tests (WAN6 identity regression printed PASS) and failed at the source checker because normalized C text is `elseif(first_status==0){`, not `elseiffirst_status==0{`. Corrected the exact compact matcher.
- No production C or policy tests changed. This is a checker-only atomic fix; no local tests were run. Rerun the three exact-head workflows before closing these gates. THIS COMMIT.

## 2026-12-26 — Reject reserved sysctl selectors as WAN interfaces

- Source trace: `set_igmp_mld_version()` validates the checked NVRAM interface via `wan_ifname_copy()`, then `write_igmp_mld_operation()` writes both IPv4 and IPv6 multicast settings using `set_interface_conf_int(..., context->ifname, ...)`. The helper accepted the kernel's virtual `all` and `default` sysctl selector directory names, so a bad WAN ifname could target global or future-interface configuration rather than a concrete interface.
- Updated `wan_ifname_copy()` to reject those two exact reserved names while retaining valid names such as `eth3.2`, `ppp0` and `usb_net-1`. Added both names to the invalid-token GNU89 policy regression and source checker.
- No local compile/test was available. The source header change should trigger WAN DHCP callback, WAN route status and XY-C1 Actions; validate each on this exact commit, including firmware Build/TRX/artifact before any L3 claim. THIS COMMIT.

## 2026-12-26 — Fix two stale MiniUPnP source-contract checks

- Exact-head Actions on `ff940cada2683dba52d0d35e42ee359fb785da24` found two checker failures. Process run `52021228968`: the MiniUPnP lifecycle-lock C regression passed, but the Python checker compared the first `errno = saved_errno` (the normal release-success branch) rather than the occurrence within `if (operation_status != 0)`. Corrected the ordering search to anchor at that branch.
- MiniUPnP config run `52021228922`: its inline source check used `function_body(wan, "start_wan(void)")`, which now only returns `start_wan_internal(NULL)`, while checking implementation details in the wrapper. Changed it to inspect `start_wan_internal(int *remote_service_status_out)` and separately assert wrapper delegation. Verified the internal implementation contains exactly two checked PPP UPnP transition calls, one WAN interface call, and the expected checked status handling.
- No production source/C test changes and no local test execution. Rerun both exact-head workflows plus AI handoff on this commit. THIS COMMIT.

## 2026-12-26 — Correct MiniUPnP lifecycle-lock checker contract

- Exact-head Process fail-closed run `52020957222` on SHA `e305e87d688d82c1d8d24fe1398203adc926d61e` passed the new positive-status 802.1X rollback C regression and source checker, then stopped at `scripts/check_miniupnpd_lifecycle_lock.py:114`. The MiniUPnP lock C binary passed; the only failure was a stale expectation for `operation_status != 0 ? operation_status : lock_errno`.
- Inspected `services_ex.c`: `miniupnpd_lifecycle_lock_finish()` implements the same first-error rule as explicit branches, retaining `operation_status`/its errno on operation failure and returning `lock_errno` only if release alone fails. Updated the checker to verify the real control-flow and errno ordering rather than a source spelling. Production source and MiniUPnP C regression remain unchanged.
- This checker correction is atomically committed with the refreshed handoff/log. No local test execution is claimed; exact-head Process, XY-C1, NVRAM and AI workflows must verify the next SHA. THIS COMMIT.

## 2026-12-26 — Extend wireless 802.1X rollback status regression

- Bounded review of current `net_wan6.c` startup/teardown, SIT route ownership and DHCPv6 callback/start/stop paths found no further source-backed IPv6 defect; the retained-lock slice remains closed. The earlier IPv6 exact-head service workflow passed on the code-equivalent SHA `2a989b4`.
- The next distinct validation gap is the 802.1X boot rollback source change: `services.c` errno-preservation commit `3ea12d6` had XY-C1 and DBDC cross-build PASS, but its exact Process workflow `52007686890` was CANCELLED. Added positive errno-style authenticator and radio cleanup cases to the GNU89 policy regression and pinned both in `check_wireless_auth_rollback.py`, so Process lifecycle is retriggered on the checkpoint tree.
- This is regression/checker/handoff work only; no production source changed and no local C/Python test was run. Await exact-head Process and AI Actions. THIS COMMIT.

## 2026-12-26 — Repair exact atomic-main wording in handoff contract

- Exact-head AI handoff run `52020271885` on SHA `2a989b435fc6f33a2fe42e39a07e861de6d09de1` failed in `scripts/check_ai_handoff_docs.py`: SESSION_HANDOFF.md lacked the validator's literal phrase `one atomic main commit`. Added the precise atomic-main rule and recorded the exact-head result/next action in the handoff. The same SHA's IPv6 service-type regression `52020271894` passed; MiniUPnP UDP framing and HTTPD auth/security were still in progress at the last observation.
- Handoff/checker contract correction only; production source unchanged. No local Python checker was executed. The AI handoff workflow must validate the next main SHA. THIS COMMIT.

## 2026-12-26 — Align final IPv6 teardown checker call forms

- Exact-head IPv6 service-type run `52020032321` on `963ecc74f79031019ca28cbd1d5c07ab3e5b2171` passed its earlier source contracts, then raised ValueError at `check_ipv6_service_type_status.py:1013`. The checker concatenated `errno=0;` directly with the function name, but `wan6_down()` assigns the result to `presence_status` between those tokens: `errno=0; presence_status=wan6_interface_presence_read(...)`. Updated both previous-interface and SIT-interface assertions to match the real assignment and still enforce errno reset before the call, failure capture, diagnostic, errno restoration and return.
- Exact-head AI documentation run `52020032405` on the same SHA failed because SESSION_HANDOFF.md used “document changes are conditional” instead of the validator's required exact sentence “The checkpoint is mandatory; a document edit is conditional.” The handoff now carries the exact mandatory checkpoint wording.
- These changes are a CI checker correction and required handoff repair; no production source changed. No local checker/C test was executed. THIS COMMIT.

## 2026-12-26 — Correct LAN RADV errno-order checker

- Exact-head IPv6 service-type run `52019877929` on `44e6c8f913abacbbcbc9701ad7ea57dc62d0a76d` passed all compiled C regressions, including WAN IPv6 teardown, startup snapshot and DHCPv6 callback snapshot. Its source checker then raised ValueError at line 828 because it searched for `errno = status;` starting after the diagnostic log, despite current `is_lan_radv_on()` correctly assigning errno before logging and restoring it afterward.
- Corrected the source-order assertion to locate the errno assignment independently and require `errno assignment < diagnostic < lifecycle restore`. Production source unchanged. Exact-head IPv6 service workflow must rerun. No local checker/C execution claimed. THIS COMMIT.

## 2026-12-26 — Align IPv6 callback and firmware-stop CI contracts

- Two previously observed exact-SHA CI checker failures were traced to assertions lagging behind already-correct production error propagation:
  - IPv6 service-type run `52019081428` on `f562364...` failed at `check_ipv6_service_type_status.py:348`. `dhcp6c_main()` now captures unlock errno, logs cleanup failure, and selects the primary snapshot error with `dhcp6c_callback_primary_errno(saved_errno, unlock_errno)`; the checker still searched for the retired `errno = saved_errno;` after an early return. Updated its order contract to enforce capture, branch-specific diagnostic, primary-error selection and return before reading the rest of the callback snapshot.
  - XY-C1 firmware run `52019235660` on `d693307...` failed at `check_firmware_update_notification.py:544`. `flash_firmware()` now restores the first stop failure via `rc_service_lifecycle_restore_errno(saved_errno > 0 ? saved_errno : EIO)`; the checker still required the superseded inline `if (saved_errno) errno = saved_errno;`. It now validates the shared helper call and the helper's EIO fallback implementation.
- Both are checker-only corrections; no production source was changed. Exact-head Actions must verify them. No local Python/C execution is claimed. THIS COMMIT.

## 2026-12-26 — Match LAN DHCP stop checker to normalized signal errno

- WAN DHCP callback run 52019235493 on SHA d693307ba366fbbdf16fe32b8894e46820254f21 passed the compiled DHCP lease and LAN DHCP callback policy binaries, then failed at check_lan_dhcp_deconfig.py:628. The source now captures errno into signal_errno (normalizing missing values to EIO) and tests that local value against ENOENT/ESRCH; the checker still searched for a raw errno comparison.
- Updated the checker to require the errno capture to precede the absent/stale PID classification. Production source is unchanged. Re-run WAN DHCP callback on the next matching source/test/checker SHA. No local tests executed. THIS COMMIT.

## 2026-12-26 — Align DHCPv6 rollback caller checker with errno-aware API

- Exact-head DHCPv6 IA run 52019235520 on SHA d693307ba366fbbdf16fe32b8894e46820254f21 compiled and ran all preceding C regression binaries, including the detached-daemon rollback test, successfully. It then failed at the DHCPv6 start source checker line 30: the caller contract still expected detached_daemon_start_rollback_with_grace_ops(), while production had already migrated to detached_daemon_start_rollback_with_grace_ops_and_errno() to report stop errno separately.
- Updated only the stale checker expectation to the actual errno-aware caller. The new test and its checker newline boundary are also now corrected; exact-head IA and WAN DHCP workflows must rerun this checker. No local checker run is claimed. THIS COMMIT.

## 2026-12-26 — Fix detached-daemon checker function delimiter

- Static review of D693307ba366fbbdf16fe32b8894e46820254f21 found the new source-checker boundary used a double-escaped "\\n" literal, which searches for two printable characters rather than the source file's newline and would fail when the checker next ran.
- Changed the boundary to construct the newline with chr(10), removing the escaping ambiguity. The C test itself now declares its stop_errno output and calls detached_daemon_start_rollback_with_ops_and_errno() with the full output tuple.
- Exact-head DHCPv6 IA and WAN DHCP runs are required to validate both the test and checker. No local test/checker execution is claimed. THIS COMMIT.

## 2026-12-26 — Repair DHCPv6 rollback regression compile failure

- Exact-head DHCPv6 IA workflow run 52018695072 on SHA 62ee71a passed IA partial-publication, signal snapshot, DUID hardware identity, packet-info ancillary and preceding callback tests, then failed compiling detached_daemon_start_policy.c:141 because the test referenced undeclared local stop_errno.
- The test intended to assert the separate cleanup errno while ensuring the primary launcher errno remains ETIMEDOUT. It mistakenly called the compatibility helper detached_daemon_start_rollback_with_ops(), which intentionally has no stop_errno output. The regression now declares stop_errno and uses the explicit *_with_ops_and_errno API with both outputs; this tests the policy's intended contract instead of deleting the assertion.
- Extended the source checker to require that exact function use/output ordering. Production code unchanged. The DHCPv6 IA workflow and WAN callback workflow both include this test file and must be checked on the new SHA. No local C execution is claimed. THIS COMMIT.

## 2026-12-26 — Correct macro line-splice normalization in IPv6 checker

- Review of checker follow-up 02c5fae854c5b74400388cc2e0247979a6d4fa56 caught an escaping mistake in its new CRLF normalizer before claiming validation: the Python literal did not reliably express backslash+CR+LF.
- Replaced that literal-based normalization with explicit character construction using chr(92), chr(13) and chr(10), then removes both CRLF and LF C line splices before whitespace compaction.
- Parent 02c5fae also updated the LAN IAPP checker to match current status/errno capture and normalization ordering. Both affected workflows must run on the new exact SHA. No local script/test execution is claimed. THIS COMMIT.

## 2026-12-26 — Repair two stale source-checker assumptions

- Exact SHA `62ee71a7f106e6f607a13c1dfaf06888589c91e7` produced two CI script-only failures:
  - WAN DHCP callback run `52018694989` passed its compiled DHCP lease/LAN callback policy tests but `check_lan_dhcp_deconfig.py` raised ValueError because it searched for an old inline `int iappd_status = system(...)` form. Current `net_lan.c` correctly declares status and errno separately, captures errno, normalizes the `system()` result and then logs. Updated the checker to enforce that actual ordered contract.
  - IPv6 service-type run `52018695038` passed all compiled C regressions; its checker failed because macro whitespace compaction retained C backslash-newline continuations. The checker now removes both LF and CRLF line splices before compacting.
- No production source changed; this is a test-contract correction. Re-run both workflows on the new exact SHA. No local tests were executed. THIS COMMIT.

## 2026-12-26 — Clear stale DHCPv6 DUID when WAN MAC override is absent

- Confirmed a stale-identity path across `net_wan6.c` and BusyBox: startup removed `/tmp/dhcp6c_duid` only inside the valid-`wan_hwaddr` branch, while `dhcp6c_main()` always calls `get_duid(DUID_FILE,...)`; `get_duid()` reads and reuses any existing file before it probes current hardware. Clearing or losing the WAN MAC override could therefore launch a new client with the previous WAN's DUID instead of generating one from current hardware.
- Moved the bounded, no-follow stale-DUID unlink before the optional WAN-MAC override branch. A valid override is then written as before; with no valid override the file remains absent and BusyBox generates a DUID from current hardware. An unlink error still aborts startup rather than launching with uncertain identity.
- Added a config-file regression for removing an old DUID and idempotently accepting a missing file, plus a start-source contract requiring the reset before the MAC override branch. Exact-head WAN DHCP Actions must validate; no local C/Python execution, MIPS build or router test was performed. THIS COMMIT.

## 2026-12-26 — Restore mandatory handoff checkpoint contract

- Exact-head AI handoff workflow `52017883745` on `9e76f093030b125c180b49eadfa58ca3d981baff` failed because the live `SESSION_HANDOFF.md` had been shortened and omitted the mandatory end-of-session accuracy checkpoint wording and required section structure.
- Restored the cross-session mandate, current repository state, active task, verification boundary, mandatory checkpoint, exact first action and standing rules. The handoff explicitly distinguishes a mandatory checkpoint from a conditional document edit and records the observed callback/IA queued and HTTPD PASS statuses without claiming results for a newer SHA.
- This documentation correction requires exact-head AI handoff and relevant DHCPv6 workflow validation. No local tests, firmware build or router validation were performed. THIS COMMIT.

## 2026-12-26 — Correct early-callback checker log literals

- Static review of `cae05499f0200491ba8aa4fb46f20ce1c1b92257` found two newly added source-checker expected log strings used `DHCP6c` / `non-DHCP6`, while production correctly spells `DHCPv6`. This would fail the checker despite correct C behavior.
- Corrected both expected literals to match whitespace-compacted production messages exactly. No production source changed. The source checker workflow must still confirm the fix. THIS COMMIT.
## 2026-12-26 — Report early DHCPv6 callback unlock failures

- The stale-generation and non-DHCPv6-mode branches in `dhcp6c_main()` acquired the callback session lock, attempted cleanup, then returned `-1` on unlock failure without logging which early-exit path had failed. They also did not explicitly normalize an empty errno.
- Both paths now capture a positive unlock errno (fallback `EIO`), log the branch-specific failure and set errno through `dhcp6c_callback_primary_errno(0, unlock_errno)`; successful early exits still return zero.
- Extended the DHCPv6 callback source checker with ordering assertions for both locked early-exit paths. The existing GNU89 C helper test covers cleanup-only errno fallback. No local C/Python run was performed; exact-head Actions remain required. THIS COMMIT.

## 2026-12-26 — Discard DHCPv6 IA options with invalid lifetimes

- The shared `update_prefix6()` parser handles both IA_NA addresses and IA_PD delegated prefixes. It previously returned `-1/EINVAL` for preferred-lifetime > valid-lifetime; `update_ia()` then treated that protocol-invalid option as a local kernel failure and made `client6_recvreply()` retransmit/retry the entire Reply.
- RFC 3315 §22.6 and RFC 3633 §10 require the client/requesting router to discard the individual address/prefix option. Production now validates the lifetime pair through `dhcp6c_ia_lifetimes_valid()`, logs and returns success with clean errno for only that malformed option, preserving any previously installed IA state and allowing the rest of the Reply to proceed.
- Added GNU89 policy regression cases for finite, equal, zero and infinite lifetime pairs, plus invalid finite/infinite preferred lifetimes. Extended `scripts/check_dhcp6c_ia_publication.py` to require discard-before-controller-mutation and test registration. No local C/Python run was performed; exact-head IA Actions are the test gate. THIS COMMIT.

## 2026-12-26 — Preserve DHCPv6 callback errors across unlock cleanup

- `dhcp6c_main()` could replace a coherent-settings snapshot error or LAN-address/DNS publication error with a secondary callback-session unlock error. It now normalizes and logs secondary unlock errno while preserving the primary callback error through `dhcp6c_callback_primary_errno()`; unlock failure remains fatal when callback work itself succeeded.
- Extended `scripts/check_dhcp6c_start_presence.py` to enforce both cleanup/error-ordering paths. The existing C regression `test_primary_operation_errno_survives_cleanup_failure()` covers the primary-error selector.
- No local checker/C execution, target firmware build, TRX validation or router test was performed. Exact-head Actions are required. THIS COMMIT.

## 2026-12-26 — Normalize invalid DHCPv6 address-operation commands

- ifaddrconf() returned -1 from its default command-switch branch without setting errno, leaving callers with unrelated stale error state. The invalid enum path now reports EINVAL, matching the function's other argument/operation failure contracts.
- Extended the IA integration checker to assert invalid-command rejection occurs before socket creation and sets EINVAL. The valid ADD/REMOVE paths are unchanged.
- No local checker/C tests, firmware build, TRX validation or router test was run; exact-head IA Actions remain the validation gate. THIS COMMIT.

## 2026-12-26 — Correct DHCPv6 IA checker quote escaping

- The new ifaddrconf checker assertion contained two backslashes before the apostrophe in a single-quoted Python literal; that would terminate the literal incorrectly. Reduced it to the single escape used by the existing checker assertion. The production C change from 51b4c9e remains unchanged.
- This is a checker-only correction. Exact-head IA publication Actions must validate the complete checker; no local Python execution is claimed. THIS COMMIT.

## 2026-12-26 — Clear errno after completed DHCPv6 address operations

- ifaddrconf() deliberately treats certain failed kernel probes as completed address operations: for example, removing an address after the interface has disappeared, or receiving an already-completed add/remove result from the IA policy. The SIOGIFINDEX benign-completion branch returned success while retaining the probe errno; it now clears errno before returning.
- The shared successful ioctl exit also ignored close() errors and returned success, but could leak errno from the address ioctl or close. It now normalizes errno to zero after close. Error paths continue to restore the primary socket/ioctl errno.
- Extended check_dhcp6c_ia_publication.py with ordering assertions for both benign-success paths. Existing IA policy regressions continue to verify duplicate-add/removal completion rules.
- No local checker/C tests, firmware build, TRX validation or physical-router test was performed; exact-head IA Actions remain the validation gate. THIS COMMIT.

## 2026-12-26 — Report DHCPv6 stop and unlock errors separately

- stop_dhcp6c() already preserved the daemon-stop errno as the primary failure and logged a callback-lock release failure separately, but its final aggregate diagnostic only exposed the status and hid both errno values. It now logs stop_errno and unlock_errno independently; unlock_errno is initialized to zero so a successful release has deterministic diagnostics.
- Extended the source checker to enforce the initialized secondary errno and the expanded final log arguments. No runtime policy changed.
- No local checker/C test execution, firmware build, TRX validation or router test was performed; exact-head Actions remain the validation gate. THIS COMMIT.

## 2026-12-26 — Fix missing-state test fixture setup

- Corrected the first-token publication regression fixture: the shared state-file helper requires non-NULL content, so the test now creates a unique temporary pathname and removes the seed file before acquiring the session lock. This preserves the intended missing-state/lstat(ENOENT) scenario without dereferencing NULL.
- No production source changed in this test-only follow-up. Exact-head WAN DHCP callback Actions must validate it; no local test execution is claimed. THIS COMMIT.

## 2026-12-26 — Clear expected ENOENT after first DHCPv6 token publication

- dhcp6c_callback_session_write_with() intentionally accepts lstat(ENOENT) when creating the first generation file, then atomically renames the temporary token into place. A successful rename previously returned with the expected ENOENT still in errno. The success path now clears errno after the atomic publication.
- Added a first-token-write regression starting from a missing state file and asserting a successful publication returns errno=0; added the source checker ordering assertion.
- No local C/Python execution, firmware build, TRX validation or physical-router test was performed; exact-head Actions remain the validation gate. THIS COMMIT.

## 2026-12-26 — Preserve DHCPv6 session-read failure across unlock cleanup

- dhcp6c_callback_session_lock_with() previously released F_UNLCK before saving the errno from a failed session-state read. A failing unlock syscall could therefore replace the primary read failure. The helper now snapshots the read error first, clears errno before the best-effort unlock, and restores the saved error before the common close path.
- Added a regression for a failed injected read after lock acquisition and a checker assertion enforcing primary-error capture before unlock cleanup.
- No local C/Python execution, firmware build, TRX validation or physical-router test was performed; exact-head Actions remain the validation gate. THIS COMMIT.

## 2026-12-26 — Normalize DHCPv6 retained owner-lock success errno

- dhcp6c_callback_session_owner_lock_with() could return a retained descriptor or a newly acquired descriptor while leaving the caller/injected lock callback's errno intact. Both successful paths now return with errno=0; poisoned/unowned and validation failures retain their existing explicit errors.
- Extended the owner-lock test callback to deliberately set errno on success and added assertions for both retained-descriptor reuse and newly acquired lock success. Extended the source checker; PASS banner remains last.
- No local C/Python test execution, firmware build, TRX validation or router test is claimed; exact-head Actions remain the validation gate. THIS COMMIT.

## 2026-12-26 — Keep DHCPv6 initial callback-state read errno-neutral

- A missing callback-generation data file is a valid generation-zero state when allow_missing is set, but dhcp6c_callback_session_read_with() previously returned success while leaving errno=ENOENT. It now clears errno on that accepted initial-state path and after a successful read/close; close failure gets deterministic EIO fallback if needed.
- Extended the stop-fencing setup regression to enter with unrelated errno and verify a successful generation-zero lock/read returns errno=0. Added source-checker assertions; PASS output remains last.
- No local C/Python execution, firmware build, TRX validation or physical-router test was performed; exact-head Actions remain the validation gate. THIS COMMIT.

## 2026-12-26 — Correct DHCPv6 unlock checker boundaries

- Corrected the static checker's unlock helper boundary literals to use actual newline escapes rather than a literal backslash sequence. Production code and the unlock regression from 93f26ff are unchanged.
- The checker PASS banner remains after every assertion. Exact-head WAN DHCP callback Actions must validate this checker-only follow-up; no local checker execution is claimed. THIS COMMIT.

## 2026-12-26 — Normalize DHCPv6 callback session unlock errno

- dhcp6c_callback_session_unlock() now clears errno independently before the fcntl unlock and close operations, preserves the first operation error (falling back to EIO), and returns with errno=0 after complete success.
- Added a C regression that enters with unrelated errno, unlocks a valid descriptor, and verifies the success path clears errno. Extended the DHCPv6 source checker and moved its PASS banner after every assertion.
- No local test/checker execution, firmware build, TRX validation or physical-router test was performed; exact-head Actions remain the validation gate. THIS COMMIT.

## 2026-12-26 — Isolate errno for DHCPv6 callback I/O and generation publication

- The injected read/write retry adapters previously trusted errno left by the preceding caller when a callback returned a negative result without setting errno; a stale EINTR could trigger spurious retries and other stale errors could be misreported. Each callback now starts with errno=0, an errno-less failure becomes EIO, and successful reads/writes return with errno=0.
- dhcp6c_callback_session_advance_with() now clears errno before generation calculation and the generation-write callback, captures EIO rather than stale errno when a failed write callback omits an error, and returns errno=0 after successful publication.
- Added C regressions for stale EINTR on errno-less read/write failures, success callbacks that deliberately set errno, and generation publication success/failure error isolation. Extended the DHCPv6 source checker.
- No local GNU89/sanitizer or Python execution, firmware build, TRX validation or physical router test was performed; exact-head Actions remain the validation gate. THIS COMMIT.

## 2026-12-26 — Clear errno after successful DHCPv6 callback environment cleanup

- dhcp6c_callback_environment_clear() already captured the first failed unsetenv callback's errno while attempting both removals, but a successful callback that left errno nonzero could leak that stale value to the caller. The all-success path now explicitly returns with errno=0; the first-failure path still returns its original errno.
- Added an injected callback regression where both unsets return success but deliberately set different errno values; it verifies both callbacks run and the helper exits with errno=0. Extended check_dhcp6c_start_presence.py.
- No local C/Python test execution, firmware build, TRX validation or router test is claimed; exact-head Actions are the validation gate. THIS COMMIT.

## 2026-12-26 — Correct DHCPv6 rollback checker function-boundary lookup

- Fixed the escaped-newline literals delimiting dhcp6c_start_failure_recover() in check_dhcp6c_start_presence.py. The checker now searches for the actual C function boundary rather than a literal backslash sequence.
- Moved the checker PASS banner after the newly added rollback errno assertions so a later assertion failure cannot be preceded by a misleading success message.
- This is a checker-only correction; no production C behavior changed. No local checker execution is claimed; exact-head Actions are the validation gate. THIS COMMIT.

## 2026-12-26 — Preserve DHCPv6 startup rollback stop errno

- Added errno-reporting detached-daemon rollback helpers that snapshot the first stop callback's paired errno before process-inventory scans can overwrite it, and preserve that first error across late-child retry stops. Existing status-only helper entry points remain compatibility wrappers.
- DHCPv6 startup rollback now logs both stop_status and stop_errno for confirmed-absent and incomplete cleanup; its return errno remains the original startup failure.
- Added regressions for a negative initial stop errno surviving an EAGAIN/absent grace scan and for paired errno from late-child retries. Extended check_dhcp6c_start_presence.py.
- No local GNU89/ASan tests, static checker, firmware build or physical-router validation were run. Exact-head WAN DHCP callback stability Actions are the validation gate. THIS COMMIT.

## 2026-12-26 — Keep successful WAN IPv6 cleanup errno-neutral

- wan6_clear_runtime_metadata() now clears errno on full success after both independent NVRAM updates; callbacks that succeed but leave errno set can no longer pollute the next caller's failure diagnostics.
- wan6_sit_route4_cleanup_record() now clears errno for an empty-record no-op and after successful route deletion plus record clearing. Malformed ownership records retain their positive parse status as errno; failed callbacks continue to preserve their own paired error.
- Added three regressions for successful metadata callbacks, successful route cleanup callbacks and empty-record cleanup. Extended the SIT integration checker to enforce the success/error branches.
- No local checkout/test execution, firmware build, TRX validation or router test was performed; exact-head Actions remain the validation gate. THIS COMMIT.

## 2026-12-26 — Preserve errno in SIT route-record read wrapper

- wan6_sit_route4_cleanup() now clears errno before reading the persisted ownership record, returns a deterministic errno on read failure, and clears errno again before invoking policy cleanup. This prevents a successful read (or a failed read without errno) from contaminating route-delete/record-clear diagnostics; an empty record remains a clean no-op.
- Extended check_wan6_sit_identity_rollback.py to verify read-failure normalization and the second clear before policy cleanup.
- No local checker/C tests, firmware build or physical-router test was run; exact-head Actions remain the validation gate. THIS COMMIT.

## 2026-12-26 — Clear stale errno before SIT tunnel deletion

- stop_sit_tunnel() already cleared errno before probing interface presence, but its subsequent ip-tunnel deletion reused whatever errno the successful probe left behind. The deletion now clears errno independently before eval(), so a negative delete result cannot be misreported with stale probe errno.
- Extended check_wan6_sit_identity_rollback.py to require the clear immediately before the delete after the confirmed-absent fast path.
- No local checker/C tests, firmware build or physical-router test was run; exact-head Actions remain the validation gate. THIS COMMIT.

## 2026-12-26 — Preserve errno in partial SIT tunnel cleanup

- The SIT startup rollback now clears errno before each independent partial-tunnel link-down, IPv6-route clear and IPv6-address clear operation, captures each operation's positive status or negative-operation errno/EIO before logging, and continues all later cleanup.
- Each secondary cleanup diagnostic now includes status and errno; the common failure exit still restores the original SIT startup failure errno.
- Extended check_wan6_sit_identity_rollback.py with source-order checks for all three callbacks and the final primary-errno restoration. The existing WAN IPv6 native route rollback workflow executes this checker.
- No local checker, C tests, firmware build, TRX validation or hardware test was performed; exact-head Actions remain the validation gate. THIS COMMIT.

## 2026-12-26 — Correct SIT rollback checker main() lookup

- Corrected a double-escaped newline in the newest SIT route-cleanup regression loop so the checker resolves the C identity test's actual main() body and verifies all three test registrations.
- The source and unit-test implementation from ac345356159f8e75c487dc42f2d53c467aeb5767 are unchanged; the fresh exact-head native-route rollback Actions run must validate the corrected checker.
- No local checker execution or target firmware/router validation is claimed; THIS COMMIT.

## 2026-12-26 — Preserve SIT endpoint-route cleanup errno

- The owned IPv4 endpoint route cleanup helper now clears stale errno before route deletion and ownership-record clearing, and returns the errno belonging to a failed callback (positive status wins; negative status falls back to EIO).
- SIT startup rollback now captures and logs both the route cleanup error and any failed recovery-record publication error before subsequent cleanup callbacks. Failed tunnel removal similarly captures its error before trying to publish sit1 recovery identity; recovery-identity publication and identity-clear failures now include errno in their diagnostics.
- Added three route-record cleanup errno regressions; extended check_wan6_sit_identity_rollback.py to enforce callback and logging order. The existing native-route rollback workflow runs the GNU89 ASan/UBSan identity test and checker.
- No local checkout/test execution, firmware build, TRX validation or router test was performed. Exact-head Actions are the validation gate; THIS COMMIT.

## 2026-12-26 — Preserve first errno in SIT LAN-address rollback

- wan6_sit_restore_lan_addr6() now clears stale errno before each independent clear/add/publish callback, preserves the first failure's positive status or negative-operation errno (falling back to EIO), continues remaining compensation, and restores the paired errno at return.
- The SIT startup rollback caller captures that secondary errno before logging it; the final return still restores the original startup failure errno.
- Added GNU89 regression cases for first negative errno surviving later callback failures, positive status precedence, a later callback becoming the first failure, and errno-less negative fallback. Extended check_wan6_sit_identity_rollback.py; the existing native-route rollback workflow compiles both policy tests and runs the checker.
- No local checkout/test execution, MIPS firmware build, TRX validation or physical-router test was available/performed. Exact-head Actions are the validation gate; THIS COMMIT.

## 2026-12-26 — Capture direct SIT startup operation errno

- Continued the SIT startup audit beyond the common operation macros. The ownership-sensitive endpoint route add, route-identity publication, pointer-returning WAN address formatting, LAN address persistence and final interface-identity publication bypassed the macro and could enter rollback with stale errno.
- Each direct operation now clears errno before invocation and captures positive status or negative-operation errno/EIO before rollback. The three preflight `inet_ntop()` calls also clear stale errno and use deterministic EIO only when libc fails without setting errno.
- Extended `check_wan6_sit_identity_rollback.py` to require direct route/publish/store/identity capture order and all four `inet_ntop()` error contracts. The existing native route rollback workflow already runs this checker.
- No local Python/C tests, MIPS build or physical-router test was run; exact-SHA Actions remain the validation gate.

## 2026-12-26 — Preserve first errno in native route rollback

- `wan6_native_route_rollback()` already returned the first failed route-delete status and continued independent deletes, but later callbacks could overwrite errno belonging to that first failure.
- The helper now clears stale errno before each delete, captures errno only with the first nonzero status (positive status remains authoritative; negative status uses operation errno or EIO), continues all remaining deletes, and restores the first failure errno before returning. Failed route ownership flags remain set for retry.
- Added three GNU89 regression cases: first negative failure survives later errno changes, first positive status controls errno despite a later negative failure, and a last-operation negative failure preserves its own errno.
- Extended `check_wan6_native_route_rollback.py` to verify capture/restore ordering and registration of all new unit cases. Existing `wan6-native-route-rollback.yml` compiles/runs this unit with ASan/UBSan and executes the checker.
- No local C/Python test or target firmware/router verification was run; exact-SHA Actions remain the validation gate.

## 2026-12-26 — Preserve first errno in IPv6 runtime metadata cleanup

- `wan6_clear_runtime_metadata()` attempted both independent NVRAM clears and correctly returned the first nonzero status, but the second callback could overwrite errno from the first negative failure.
- The helper now clears stale errno before each callback, snapshots the errno associated with the first failure, still attempts the independent second clear, and restores the first failure errno with unchanged first-status return semantics.
- Added three regression cases for negative-first/second-success-with-different-errno, positive-first/later-negative, and first-success/second-negative behavior.
- Extended `check_wan6_sit_identity_rollback.py` to enforce capture-before-second-clear and final restore. The existing native-route rollback workflow compiles/runs `wan6_identity_policy.c` and runs this checker under its normal CI job.
- No local C/Python tests, firmware build or router test was run; exact-SHA Actions remain the verification gate.

## 2026-12-26 — Preserve SIT presence-probe errno

- `stop_sit_tunnel()` translated a failed SIT interface-presence probe to `-1`, but its diagnostic could overwrite the positive probe errno or the underlying errno from a negative probe result.
- The probe now starts with a cleared errno, snapshots the positive status or negative-operation errno (falling back to EIO), logs, and restores that errno before returning `-1`.
- Extended `check_wan6_sit_identity_rollback.py` with exact probe/capture/log/restore ordering assertions. The existing WAN IPv6 native route rollback workflow already runs this checker.
- No local checker, C test, firmware build or hardware test was executed; exact-SHA Actions remain the verification gate.

## 2026-12-26 — Preserve first IPv6 teardown errno

- `wan6_down()` used first-error status aggregation but did not preserve the errno corresponding to that first failure while subsequent best-effort teardown continued.
- Added a first-failure errno snapshot for the disappeared-interface path and for each teardown operation (RADV, autoconf, link-down, routes, neighbours, addresses, SIT tunnel/route and metadata). Later cleanup or diagnostics can no longer replace the error returned with the aggregate status.
- The configuration, interface-identity and interface-presence preflight exits now also clear stale errno before reads and restore the read failure errno after logging. DHCPv6 stop failures restore a deterministic errno for both positive and negative statuses.
- Extended `check_ipv6_service_type_status.py` to cover each first-error capture, aggregation and final restoration. Its existing workflow watches the production source and runs the checker.
- No local checker, host C tests, firmware build or router test is claimed; exact-SHA Actions remain the verification gate.

## 2026-12-26 — Preserve native WAN startup status and errno

- Fixed `WAN6_NATIVE_CHECK` to clear stale errno before every fallible operation and snapshot either a positive status or a negative operation errno before native rollback. The static-address `eval()` result was computed before macro expansion, so that path now captures its errno explicitly rather than clearing it after the operation.
- Native readiness wait, unsupported-mode and interface-identity publication failures now set or capture a deterministic primary errno; native rollback restores it after its last diagnostic for both positive and negative status results.
- Partial DHCPv6 client-stop failure now chooses the positive stop status or the preserved negative-operation errno before recovery-identity logging, then restores it before returning.
- Updated `check_ipv6_service_type_status.py` to enforce macro capture, the pre-evaluated address operation, rollback order, and partial-stop errno retention. Existing IPv6 service-type workflow runs the checker.
- No local checker/C tests, firmware cross-build or physical-router test was executed; exact-SHA Actions remain the verification gate.

## 2026-12-26 — Preserve early WAN IPv6 startup errno

- Fixed the logged preflight exits in `wan6_up()`: WAN configuration snapshot failure, invalid SIT IPv4 address/gateway or IPv6 prefix, invalid native-static address/gateway, DNS-state publication failure, and bridge/WAN DAD setup failure.
- Each fallible status-returning operation now clears stale errno first; a positive status remains authoritative and a negative status retains its operation errno or deterministic EIO. Every diagnostic is followed by errno restoration before the original status is returned.
- Extended `check_ipv6_service_type_status.py` with source-order assertions for all affected early exits. Its existing workflow path-filters `net_wan6.c` and runs the checker.
- No local checker/test, MIPS firmware build or physical-router test was run; exact-SHA Actions remain the verification gate.

## 2026-12-26 — Preserve SIT tunnel startup errno through rollback

- Fixed the SIT start failure macros: they now clear stale errno before each fallible operation and snapshot the primary error before entering rollback. Positive status codes remain authoritative; negative returns preserve the operation errno or use EIO.
- The rollback label retains that snapshot across route/tunnel cleanup and every diagnostic, restoring errno immediately before returning the original failure status.
- Fixed both logged SIT preflight exits (invalid endpoint and invalid gateway) and the additional `wan6_up()` SIT failure diagnostic so neither logger can replace the returned failure's errno.
- Extended `check_wan6_sit_identity_rollback.py` with capture/rollback/log/restore ordering checks. The existing WAN IPv6 native route rollback workflow already runs this checker and path-filters the source and checker.
- No local checker, GNU89 tests, firmware build or physical-router validation was executed; exact-SHA Actions remain the test gate.

## 2026-12-26 — Preserve DHCPv6 stop errno through IPv6 restart aggregation

- full_restart_ipv6() was another stop_dhcp6c() caller: it logged the negative stop result, then performed further teardown/start work and returned the aggregate status without restoring the original errno.
- It now captures a normalized errno only when DHCPv6 stop establishes the first restart failure, retains existing first-nonzero status semantics, and restores that errno immediately before the aggregate return.
- Extended check_dhcp6c_start_presence.py to assert capture-before-log, first-failure aggregation and final errno restoration. The existing WAN DHCP callback workflow path-filters net6.c and runs this checker.
- No local Python/C tests or target firmware build were run; exact-SHA Actions remain the gate.

## 2026-12-26 — Correct DHCPv6 startup checker boundaries

- Corrected the public-wrapper checker slice to locate the exact `stop_dhcp6c()` declaration without a double-escaped newline.
- Bounded the successful-start unlock assertion before the later `session_failed:` rollback label, so it checks the success-path unlock rather than matching a subsequent rollback cleanup.
- These checker issues were caught during source review before treating CI as validation; this slice changes no production behavior.

## 2026-12-26 — Preserve public DHCPv6 startup wrapper errno

- Fixed both preflight failure exits in public `start_dhcp6c()`: invalid interface token and failed DHCPv6 NVRAM snapshot previously assigned errno, called `logmessage()`, then returned `-1` without restoring it.
- Both now normalize the positive status (or negative fallback to `EIO`), log from the saved value, and restore errno before returning. Successful and positive-status helper results are unchanged.
- Extended `check_dhcp6c_start_presence.py` with separate wrapper-level ordering assertions; the existing WAN DHCP callback workflow executes the checker.
- No local checker/test/build was run; exact-head Actions remain authoritative.

## 2026-12-26 — Preserve DHCPv6 startup preflight and unlock errno

- Fixed four `start_dhcp6c_with_settings()` error exits where `logmessage()` could overwrite errno associated with a returned `-1`: invalid interface token, invalid DHCPv6 settings, callback-session lock acquisition, and callback-session unlock after a successful launch.
- Positive validation statuses remain authoritative; negative lock/unlock failures normalize to their captured errno or `EIO`. Successful-launch state publication remains unchanged so the caller can still roll back a live client when session unlock fails.
- Extended `check_dhcp6c_start_presence.py` with exact capture/log/restore/return ordering assertions. Existing WAN DHCP callback Actions already execute this checker.
- No local host test or firmware build is claimed; exact-SHA Actions are the verification gate.

## 2026-12-26 — Preserve DHCPv6 stop errno through callback locks and callers

- `stop_dhcp6c()` now captures/normalizes errno when callback-session lock acquisition or daemon stop returns a negative status, before logging or callback-lock release can overwrite it. The negative stop errno is restored after final cleanup diagnostics.
- `wan6_up()` and `wan6_down()` also preserve that negative errno across their own stop-failure logs. Positive status-return behavior is unchanged.
- Added a GNU89 unit test for negative-status errno selection and extended `check_dhcp6c_start_presence.py` with production ordering assertions. The existing WAN DHCP callback workflow compiles/runs the C test and runs the checker.
- No local test execution is claimed; exact-head Actions remain the verification gate. No target firmware or physical-router result is claimed.

## 2026-12-26 — Preserve native WAN IPv6 startup failure errno

- `wan6_up()` could return a negative native-startup status after teardown/route rollback/logging had overwritten the original errno. It now snapshots the primary errno (falling back to `EIO`) immediately at `native_failed:` and restores it after the final diagnostic; positive status returns and stop-failure precedence are unchanged.
- Extended `check_ipv6_service_type_status.py` to require capture-before-rollback and restore-after-diagnostic ordering. The existing IPv6 service-type workflow already watches both modified paths.
- No local build or test execution is claimed. Exact-head Actions must validate this commit; no MIPS firmware build or physical-router test is claimed.

## 2026-12-26 — Label lifecycle lock failures as errno

- Inspected the service lifecycle lock diagnostics across logger, infosvr, crond, networkmap, telnetd, SSH, HTTPD, rstats and LLTD. Their `%d` arguments are captured lock-acquisition or lock-release errno values, not daemon operation statuses; the old `status=%d` labels were misleading.
- Changed 37 lifecycle lock diagnostics to `errno=%d` and updated the rstats lifecycle-lock source contract. The Process lifecycle checker now rejects stale status labels and explicitly requires representative acquire/release messages to expose errno.
- No lock behavior, failure return, or retry semantics changed. Exact-SHA Process lifecycle and XY-C1 Actions are pending; no local firmware/router test is claimed.
## 2026-12-26 — Correct process-inventory diagnostic labels

- The syslogd, klogd, telnetd and SSH startup probes convert process inventory scan failures into a stable errno (using `EIO` when no concrete errno is available), then pass that normalized errno to the logger. Their messages incorrectly called the value `scan_error`, even though it was no longer the raw scan result.
- Renamed those four placeholders to `errno=%d` and strengthened both process-lifecycle and SSH source checkers to verify the corresponding normalized errno argument.
- No launch, retry, rollback or startup policy changed. Exact-SHA Actions remain the validation gate; no local firmware build or physical-router run is claimed.
## 2026-12-26 — Label readiness errno accurately for rstats and LLTD

- The rstats and LLTD readiness-probe failure messages passed the saved errno value but labeled it `status=%d`. This could mislead diagnosis because the wait status and the positive errno are distinct.
- Renamed those two placeholders to `errno=%d`; the numeric arguments and failure/rollback behavior are unchanged. Tightened the Process lifecycle checker to verify the updated label and saved errno argument.
- Exact-SHA Process lifecycle validation is pending. No local firmware build or router runtime is claimed.
## 2026-12-26 — Preserve detect_link and detect_internet boot failure diagnostics

- Both detached-monitor start functions restore their original launch/readiness errno after rollback. `init_router()` then logged only the integer return status, discarding the errno that the callees deliberately preserved and making exec/readiness failures less diagnosable.
- The boot caller now snapshots errno immediately after each start operation and includes it in the corresponding detect_link/detect_internet failure log. Boot readiness aggregation and network service ordering remain unchanged.
- Extended the Process lifecycle source checker to require immediate snapshots before logging and both status/errno arguments. No local firmware build or physical-router test is claimed.
- Exact-SHA Process lifecycle and XY-C1 Actions are pending after push.
## 2026-12-26 — Preserve SSH launcher errno across failure logging

- `start_sshd_with_mode()` called `logmessage()` before `sshd_start_failure_recover()` captured errno. Since the recovery helper treats its entry errno as the primary launcher failure, logging could replace the original exec/wait cause and make rollback report a logging-side error.
- The caller now converts the launcher failure into a stable errno immediately, restores it across the diagnostic, logs status plus that errno, then restores it again before entering the rollback helper.
- Extended `check_sshd_firewall_status.py` to enforce capture → restore → log → restore → recovery ordering and both diagnostic arguments. The SSH workflow already runs this checker and watches `services.c`.
- Exact-SHA SSH/Process Actions must validate the change. No local cross-compile, firmware image or router runtime is claimed.
## 2026-12-26 — Expose saved errno in optional-daemon launch diagnostics

- Auditing errno-aware start/rollback paths found several launch failures that already captured errno before logging and passed it to rollback, but emitted only the status: crond, networkmap, telnetd, rstats and LLTD. Telnetd's process-inventory preflight abort also restored its error but omitted it from the message.
- Updated these six diagnostics to include the captured errno without changing startup, retry, rollback or daemon-presence policy.
- Extended the Process lifecycle source checker to assert capture-before-log, both logger arguments and rollback ordering for all affected launcher paths. The existing workflow watches both `services.c` and the checker.
- Exact-SHA Actions are pending after push. No local cross-build, firmware image build or router runtime is claimed.
## 2026-12-26 — Capture syslogd launcher errno before logging

- The syslogd failure branch called `logmessage()` before reading `errno`; logging can overwrite errno, so the subsequent rollback received an unrelated or zero cause. It now maps the launcher failure with `rc_service_start_failure_errno()`, restores that errno, logs status and saved errno, then performs rollback.
- The klogd path already saved errno before logging, but omitted it from the diagnostic; its launcher log now includes the captured errno too.
- Extended the Process lifecycle integration checker to assert exact call → capture → restore → log → rollback ordering for syslogd and capture-before-log/errno arguments for klogd. The existing workflow tracks the modified source and checker.
- No cross-compile or router runtime test is claimed; exact-SHA Actions will provide the available regression verification.

## 2026-12-26 — Preserve errno for ttyd boot startup and containment

- The notification queue workflow caught a boot path where PID 1 captured `ttyd_start_errno` from both `start_ttyd()` and the firewall-rejected `stop_ttyd()`, and aggregated it with `rc_service_start_status_with_errno()`, but the failure diagnostic printed only status.
- Updated the ttyd failure log to include saved errno. Replaced the workflow's retired single-status/first-status source check with assertions for the paired declaration, independent clear/capture on start and containment branches, both-value logging and errno-aware aggregation.
- Exact-SHA Actions must verify the updated source contract. No local firmware build or router test is claimed.

## 2026-12-26 — Fix whitespace normalization in MiniUPnP source checker

- The first MiniUPnP revalidation after the log improvement failed inside the checker itself: it removes all whitespace from the C source into `compact`, then searched that normalized string for a message literal that still contained spaces. The source log and saved errno arguments are correct.
- Updated the expected literal to the whitespace-free form produced by the checker. The existing assertion still checks that status and the captured errno are both passed to the log.
- Checker-only correction; exact-SHA MiniUPnP workflow remains to be rerun.

## 2026-12-26 — Align SSH firewall checker with shared timeout-errno restoration

- Exact-SHA process inventory/fail-closed run on 38782 passed the SSH tri-state policy unit test and firewall shutdown source check, then failed only because `check_sshd_firewall_status.py` still expected a direct `errno = ETIMEDOUT` assignment.
- The SSH start path calls `rc_service_lifecycle_restore_errno(ETIMEDOUT)` before rollback so the timeout errno survives cleanup/logging. Updated the checker assertion and its ordering lookup to the shared helper contract; production code was already correct.
- The next exact-SHA process lifecycle run must validate this checker-only correction. No local firmware build or router run is claimed.

## 2026-12-26 — Remove duplicate stale Copyscripts declaration checks

- Exact-SHA 38782 run failures in both PID 1 mdev security and AliyunDrive WebDAV lock provisioning reduced to the same duplicated assertion in `check_dev_init_boot.py`: three later sections still demanded `int copyscripts_status = system(...)`, despite the errno-preserving declaration/capture/normalize block already being asserted earlier in that checker.
- Updated all three duplicate declaration expectations to the current status/errno pair. The full call → saved errno → normalization → diagnostic → boot aggregate ordering check remains in place; no production code change was necessary.
- The checker runs in both workflows, so a new exact-SHA push will retest both paths. Earlier dev_init shell policy cases passed on 38782; only this duplicate source assertion failed.

## 2026-12-26 — Correct IPTV proxy errno declaration source assertion

- The earlier Firewall Startup Stability run passed the VLAN, IGMP proxy, IPTV NVRAM and ZeroConf regressions, then failed because `check_iptv_proxy_lifecycle_lock.py` looked for a standalone `int udpxy_start_errno;` declaration. The actual function correctly declares it in the combined local declaration `int lock_fd, status, readiness_status, udpxy_start_errno;`.
- Updated the checker to validate the real declaration while retaining its existing checks for saved errno capture, status normalization, and serialized proxy starts.
- No production behavior changed. The checker is already in the firewall workflow path filter; exact-SHA workflow validation is pending.

## 2026-12-26 — Make infosvr launcher errno visible and align its source contract

- The infosvr daemon launcher already mapped a failed `eval()` to a stable errno with `rc_service_start_failure_errno()` and passed that errno into rollback. Its failure message displayed only the raw launcher status, hiding the cause. Updated the log to include the normalized/saved errno.
- The previous lifecycle checker expected a direct `start_errno = errno` assignment, but the real implementation deliberately distinguishes positive wait statuses (mapped to `EIO`) from a negative launch result (mapped from the saved errno). Updated the checker to assert that mapping and the errno-bearing log arguments.
- Rollback and optional-daemon failure semantics are unchanged. Exact-SHA infosvr workflow must validate the checker update; no local firmware/router test is claimed.

## 2026-12-26 — Include captured errno in VPN server boot failure diagnostics

- PID 1 already clears/captures errno around `start_vpn_server()` and preserves it in `rc_service_start_status_with_errno()`, but the boot diagnostic omitted the captured value. Updated the message and arguments to report both status and errno.
- Updated the VPN lifecycle source contract to require the errno-bearing log while retaining its existing checks for the immediate capture, errno-aware aggregation and no legacy first-status merge.
- This addresses the earlier VPN workflow failure at the matching stale logger contract and makes launch failures diagnosable. No VPN lifecycle semantics changed; exact-SHA VPN Actions must confirm. No local build/router test is claimed.

## 2026-12-26 — Include saved errno in rejected-boot MiniUPnP containment log

- The firewall/WAN-rejected boot path calls `stop_upnp()`, snapshots its errno, and includes it in the errno-aware first-error aggregate, but the diagnostic displayed only the status. Updated the log to include the captured errno as well.
- Updated `check_miniupnpd_boot_errno.py` to require both values and preserve the capture → diagnostic → aggregation order. This also fixes the ValueError in the earlier MiniUPnP workflow run, which expected the shorter obsolete message.
- No lifecycle policy changed. Exact-SHA MiniUPnP Actions must confirm the new source contract; no local firmware/router test is claimed.

## 2026-12-26 — Update notification queue HDD tuning contract for errno normalization

- Exact-SHA PID 1 notification queue run failed in its embedded production-source assertion because it still expected the removed inline `int hddtune_status = system(...)` and raw status-argument form. `RCN_RESTART_HDDTUNE` already captures errno immediately, normalizes negative launcher failures, and logs both status and errno.
- Replaced that stale workflow assertion with ordering checks for clear → system call → errno capture → normalization → diagnostic → notification-result merge. It also retains the invariant that page-cache reclaim follows the notification action result.
- This is checker-only; the production path is unchanged. The workflow watches itself, so a new exact-SHA run will re-evaluate the contract. No local workflow execution is claimed.

## 2026-12-26 — Update PID 1 boot checker for errno-preserving system helpers

- Exact-SHA run `52004202598` ("PID 1 mdev hotplug configuration security regression") passed all eight compiled policy tests, then failed in `scripts/check_dev_init_boot.py:821` because it still required the old inline `int copyscripts_status = system(...)` declaration. The production implementation now declares a status/errno pair, captures errno immediately, normalizes the result, and only then logs and aggregates it.
- Updated the dedicated boot checker to enforce the new CA preparation sequence and to cover the early `dev_init.sh` and emergency MTD reboot helper errno snapshots/normalization. Existing readiness gates remain unchanged. No production behavior changed in this checker-only commit.
- The mdev security workflow directly runs `check_dev_init_boot.py`; its next exact-SHA run will revalidate the updated source contract. The eight policy test PASS results are from SHA `df725241ef97cd2b3529ac53546b7a0a678191da`, whose overall workflow still had this checker failure. No local build or device test is claimed.

## 2026-12-26 — Align AdGuardHome boot contract with errno-aware fail-closed aggregation

- Exact-SHA run `52003920837` ("AdGuardHome config security regression") passed shell syntax, config permission/publication, lifecycle lock, DNS rollback, process identity and launcher tests, then failed its final source contract because `check_adguardhome_config.py` still expected the retired `rc_first_service_start_status()` call and a declaration containing only one status variable.
- Current `start_services_once()` already captures errno separately from both `start_adguardhome()` and the containment `stop_adguardhome()` path, then merges via `rc_service_start_status_with_errno()`. Updated the checker to validate both guarded branches, immediate errno snapshots, firewall gate ordering, diagnostics and the errno-aware first-error aggregate. No production behavior changed.
- The AdGuardHome workflow watches this checker, so a new exact-SHA run will revalidate the contract. The other passing shell regression results above are from the failed 9285 SHA; no local firmware or router test is claimed.

## 2026-12-26 — Align GPIO button lifecycle checker with errno-aware service aggregation

- Exact-SHA run `52003920829` ("GPIO button daemon startup and press timing stability regression") compiled and passed all four GNU89/ASan policy tests, then failed its source checker at `check_gpio_btn_lifecycle.py:209`. The assertion still expected the retired `rc_first_service_start_status(start_status, start_gpio_btn())` form.
- Current `start_services_once()` correctly clears errno, calls `start_gpio_btn()`, captures its errno immediately, and aggregates with `rc_service_start_status_with_errno()`; this preserves a negative launcher failure's actual errno while retaining the first failure. Production code was already correct; updated the checker to assert the current sequence and saved errno.
- The GPIO workflow watches `scripts/check_gpio_btn_lifecycle.py`, so this checker-only commit schedules an exact-SHA rerun. No local C compile or router test is claimed.

