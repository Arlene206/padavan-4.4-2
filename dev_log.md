## 2026-12-29 — Refresh XY-C1 boot checker for guarded module-probe errors

- The XY-C1 exact-head run on `dd60723d` built no firmware: it failed in `scripts/check_rc_boot_module_loads.py`, which still asserted the removed `return -loaded;` implementation. The updated shared loader now routes negative probe values through `rc_module_probe_error_errno()`.
- Updated the checker to require both use of the guarded helper and its explicit `INT_MIN` to `EIO` mapping. Combined with the preceding modem/WAN checker fix, the module policy source contract is now consistent across the dedicated regression, firewall and firmware checks.
- The DBDC cross-build on `dd60723d` was still active at last poll; XY-C1 must be rerun on a SHA containing this checker correction.

---

## 2026-12-29 — Refresh module-probe contracts after INT_MIN hardening

- Exact-head module regression failed at the source-contract check because it required a standalone `return EIO` statement, but the correct helper uses a conditional return expression. Firewall Startup Stability and Process Lifecycle Regression also exposed an older modem/WAN contract that still required `return -loaded;`.
- Updated both checkers to assert the actual guarded conversion `probe_status == INT_MIN ? EIO : -probe_status` and to require load-policy callsites to use the helper. The underlying GNU89/ASan/UBSan regression binaries and the main service-status regression had already passed; these were stale source assertions, not C test failures.
- New exact-head Actions runs will verify the checker corrections; earlier failures remain recorded as failures on their original commits.

---

## 2026-12-29 — Update module policy checker for guarded errno conversion

- The new INT_MIN safety helper correctly replaced the direct `-loaded` conversions in both load and unload paths, but the module-policy workflow still asserted the old loader line. Updated the workflow contract to require the guarded conversion helper.
- This keeps the source-level test aligned with the new four-path regression coverage. No firmware source changed in this checker correction.

---

## 2026-12-29 — Keep DBDC build triggers aligned with the module-probe policy

- The INT_MIN module-probe hardening touches the shared RC wireless module policy header and regression source. XY-C1 already watches both paths, but DBDC watched only the boot-module checker, so a future policy-only change could skip the DBDC build.
- Added the policy header and its regression test to both DBDC push and pull-request path filters. XY-C1 also watches the DBDC workflow definition, so these related workflow changes keep both target gates scheduled from the same commit SHA.
- CI trigger-only update; it does not change firmware code.

---

## 2026-12-29 — Guard module-probe errno conversion against INT_MIN

- Both verified module load and unload policies converted any negative probe result with `-loaded`. A callback returning `INT_MIN` (outside the valid negative-errno range) triggers signed integer overflow, rather than failing closed. The adjacent watchdog module policy already guards this exact boundary.
- Added a shared conversion helper mapping `INT_MIN` to `EIO` and retaining normal negative-errno translation. Added initial and postcondition regression cases for load and unload, and updated the workflow source contract to require all four conversions to use the guarded helper.
- Host regression uses GNU89 with ASan/UBSan; target firmware gates are checked separately for the resulting exact SHA.

---

## 2026-12-29 — Correct regex escaping in the refreshed IAPP/TPROXY checker

- A review of the newly committed source checker found that JavaScript patch-string escaping had doubled the Python raw-regex backslashes. This would have made the updated process-lifecycle check fail to match valid comma/whitespace-separated C arguments.
- Reduced the regex escapes to their intended single-backslash form before accepting the checker change. The production sources are unchanged; exact-head Actions remain the executable verification.

---

## 2026-12-29 — Refresh IAPP/TPROXY lifecycle integration contract

- The exact-head process-lifecycle workflow on 0a947e259d4b failed in `scripts/check_process_lifecycle_integration.py`, not in C compilation or runtime tests. Its source checker still expected the TPROXY step to execute `system("modprobe xt_TPROXY")` and carry a wait status.
- The implementation now uses `module_smart_load_verified("xt_TPROXY", NULL)`, captures the errno from the verified probe, logs the load/postcondition failure and aggregates the first start error with `rc_service_start_status_with_errno()`. Updated the checker to assert the verified-loader ordering and errno-aware aggregation while retaining the system-command checks for the IAPP restart and post-start test.
- No production C code changed in this correction. The process-lifecycle workflow must pass on the new commit; XY-C1/DBDC firmware runs on 0a947e2 remain separate source-SHA validation.

---

## 2026-12-29 — Run both target firmware gates when boot-module checker changes

- The XY-C1 workflow already includes `scripts/check_rc_boot_module_loads.py` in its push paths. The Wireless DBDC workflow did not, so a checker-only update could leave DBDC artifacts on an earlier commit even though the boot-module validation contract changed.
- Added the checker to both DBDC push and pull-request path filters, and made the XY-C1 gate trigger when the DBDC workflow definition changes. This keeps the two target firmware validation gates aligned on the same source SHA when the checker/path contract is updated.
- This is CI trigger wiring only; firmware build evidence must still be read from the resulting exact-head runs.

---

## 2026-12-29 — Fix boot-module checker errno assertion escaping

- Corrected the Python source-contract literal so it compares against the actual newline/tab sequence inside the verified-loader wrapper instead of a literal backslash sequence.
- No production code changed. Exact-head XY-C1 validation will exercise the corrected checker.

---

## 2026-12-29 — Align XY-C1 boot-module checker with shared verified loader

- The exact-head XY-C1 run for 43ae1c6c failed at `scripts/check_rc_boot_module_loads.py`, before firmware compilation. Its first assertion still expected the old inline `rc_module_load_verified(...)` in `rc.c`; the implementation had already moved that adapter to `common_ex.c` and routes both boot and wireless callers through `module_smart_load_verified()`.
- Updated the checker to follow the actual shared loader boundary, prototype and errno propagation; it now verifies hyphen-to-underscore normalization is applied to module-presence, refcount and parameter sysfs path builders, while preserving checks for checked boot-module callsites and result aggregation.
- The firmware build did not run on 43ae1c6c because the host contract step failed. A new exact-head XY-C1 action is required; L3 is still not verified.

---

## 2026-12-29 — Correct C null-character literals in module-name regression

- The first exact-head module workflow exposed an over-escaped '\\0' in the new normalizer and its invalid-input assertions; GNU89 -Werror correctly rejected these as multi-character constants before tests ran.
- Corrected all six literals to the C null-character '\0' form. This is a compile-only regression fix; normalization semantics are unchanged. Re-running the exact-SHA module, firmware and source contracts.

---

## 2026-12-29 — Normalize modprobe aliases before sysfs module probes

- Found production callers loading "sdhci-pltfm" and "mt7621-sd". modprobe accepts hyphen/underscore aliases, while the kernel exposes the canonical underscore spelling below /sys/module. The verified loader previously probed the literal hyphenated path and could report EIO even after a successful load.
- Added a bounded, validated module-name normalizer and applied it to module-presence, module-refcount and parameter sysfs paths. The modprobe argument remains unchanged. Added GNU89 regression cases for both real hyphenated boot modules, underscore preservation, invalid input and output truncation; the workflow source contract enforces use by all sysfs path builders.
- Exact-head RC module regression and XY-C1 firmware Actions are required for validation; no runtime hardware claim is made.

---

## 2026-12-29 — Verify halt-time hardware NAT module unload postconditions

- The halt-only hardware NAT teardown previously called the legacy boolean unload helper and discarded its result. That helper treated unreadable module refcounts like absence, so PID 1 could not distinguish an already-absent module from an unverified unload or a still-loaded module.
- Routed the halt call through the shared tri-state rc_module_unload_verified() policy and the sysfs loaded-state probe. The wrapper preserves the first precise status in errno; shutdown logs an unverified result but continues the halt path. The legacy helper remains available for compatibility.
- Extended the module-load workflow source contract to require wrapper wiring, errno propagation and the actual halt callsite, and to assert the existing busy/pre/post-probe-error regression cases. Exact-head module Actions are the validation gate; no firmware build or hardware test is claimed.

---

## 2026-12-29 — Gate WAN side effects and LED refreshes on current PHY samples

- Confirmed that `detect_link` could reuse a previously known WAN link value after a later PHY read failed. Product commits `3bb0fd4a4b46877d06f03e62180bcea23ba2750e`, `caf9f0c2e302ea8bcae814592942ce123b6e65ed`, `a0a45a6ed4367548714816d348bd6307cdf28a8e` and `fb7e875bb4496f1ce25a3c05655c0d304ba4784b` now gate WAN callbacks, AP aggregation, WAN-dependent LAN LEDs, and SIGHUP LED refreshes; AP/router mode changes force a new sample. Regressions cover stale-cache failures and LED mode gating.
- Exact fb detect-link #52628349328 PASS. HTTPD #52628349146, USB storage #52628349236, NVRAM #52628349230, process inventory #52628349148, WAN IPv4 #52628349225 and AP/router #52628349235 PASS. RC LED checker had a stale signature/test-file reference on fb (#52628349201); updated the workflow and verified RC LED #52628951769 PASS on a603. Exact a603 workflow-size #52628951729, AI handoff #52628951876 and HTTPD #52628951813 PASS.
- Product SHA fb XY-C1 #52628349185 and Wireless DBDC #52628349283 were still running at checkpoint. L3 remains PENDING until same-SHA XY-C1 build, TRX verification and artifact upload pass; hardware L4 NOT VERIFIED.

---
## 2026-12-29 — Restore the required handoff exhaustion checkpoint phrase

- Exact main push SHA `e7f48830f7fba7719a38a0a834015688176f772b` AI handoff run #52625113051 failed after passing the roadmap-size limit: `SESSION_HANDOFF.md` lacked the exact required `Before context exhaustion` phrase checked by `scripts/check_ai_handoff_docs.py`. This was a documentation-contract assertion, not a product-code/test failure.
- Restored the required execution wording in the live handoff opening paragraph and recorded the exact e7 failure. No product source, tests, firmware inputs or runtime behavior changed. Exact-head AI handoff validation for THIS COMMIT: PENDING; the seven other e7 push workflows passed.

---
## 2026-12-29 — Repair handoff documentation size regression

- Exact docs SHA `f16ad7e169515a28581093591fa07c23b4a0c826` AI handoff run #52624523005 failed at `scripts/check_ai_handoff_docs.py`: `REFACTOR_ROADMAP.md` was 132,556 bytes, above the 131,072-byte hard limit. This was a documentation-size regression, not a code/test failure. The other seven exact-head workflows (MiniUPnP SSDP/select/UDP/NFQUEUE/options, 802.1x and network/lease) passed.
- Compacted three completed historical roadmap summaries while preserving their product SHA, regression and firmware evidence. No routine snapshot archive was created; no product source or tests changed. The new exact-head AI handoff result is required before closing this repair.

---

## 2026-12-29 — Exact XY-C1 L3 build and current-main Actions verified

- Current product tree SHA `f136062044c0036fb9c47c73511f474293c11923` passed XY-C1 run #52621553025: Build XY-C1, TRX verification and artifact upload all succeeded. Artifact #18187921158 is `XY-C1-firmware-f136062044c0036fb9c47c73511f474293c11923`, 13,070,264 bytes, not expired, digest `sha256:eda837c434607e7a1430b4c8868c971d0943319cded2b390f23572374069df6b`.
- The product tree contains the IPv6 snapshot-before-global-flush correction and the storage whole-device restore correction. Current main `870824e58fc564b4aa91f738094b1a521f78154f` differs from f136 only in `SESSION_HANDOFF.md`, `dev_log.md`, and the wireless source checker; no product C/source changed after the successful firmware build.
- Exact 870 main push Actions 10/10 PASS: Wireless #52622285280, AI handoff #52622285358, HTTPD #52622285331, 802.1x #52622285371, MiniUPnP network/lease #52622285334, UDP #52622285336, select #52622285270, SSDP #52622285379, NFQUEUE #52622285475, and options #52622285496. L3 build/TRX/artifact is verified for this unchanged product tree; physical-router L4 remains NOT VERIFIED.
- Read-only audit of the remaining detect_internet signal dispatch and WAN pause notifier found no demonstrable defect; no speculative source change was made.

---

## 2026-12-30 — Align APCLI raw errno regression source markers

- Exact SHA `050c51a4a977fb3ca46193f01d50e134429e8314` Wireless #52622023073 passed MLME ordering and APCLI cleanup aggregate checks, then failed at `scripts/check_wireless_radio_control_error.py:513`. The checker expected positive equality expressions for `wireless_apcli_cleanup_interface_operation_status()` cases; the C regression intentionally places the negated expected-result comparisons inside its failure predicate: `(-1,EACCES) != -EACCES`, `(-1,ENODEV) != 0`, and `(-1,0) != -EIO`. Corrected the three source markers; no runtime or test logic changed.
- Exact 050 PASS: AI handoff #52622023401, 802.1x #52622023142, MiniUPnP options #52622023244, NFQUEUE #52622023203, network/lease #52622023155, select #52622023033, UDP #52622023099 and SSDP #52622023079. HTTPD #52622023100 was still running. Wireless needs exact-head rerun.

---

## 2026-12-30 — Correct APCLI errno regression checker polarity

- Exact SHA `282160acfd4dc479bd9ab57d2bfcbd41c06641c1` Wireless #52621697549 passed the updated MLME publish/failure-order contract, then failed at `scripts/check_wireless_radio_control_error.py:490`. The checker expected `==` fragments for `wireless_radio_startup_result_with_status(0,-ENODEV)` and `wireless_radio_startup_failure_errno(0,-ENODEV)`, but the actual C test intentionally writes these as `!=` conditions whose truth indicates regression failure. Corrected the checker to match the source exactly; production and test logic unchanged.
- Exact 282 PASS: AI handoff #52621697484, HTTPD #52621697384, 802.1x #52621697591 and MiniUPnP network/lease #52621697634, options #52621697577, UDP #52621697558, NFQUEUE #52621697575, select #52621697554 and SSDP #52621697494.

---

## 2026-12-30 — Generalize wireless MLME early-failure source contract

- Exact SHA `1efab18b1a7653d3b5c9deb150de0db216fe81f3` Wireless #52621209990 passed the guest/M2U and AP/802.1X checks, then failed in `scripts/check_wireless_radio_control_error.py` line 369. The checker expected the 2.4-GHz compact direct-return spelling for both bands, but the 5-GHz production function has a braced failure block returning `wireless_radio_startup_result_with_status(all_started, cleanup_status)`. Updated the contract to assert common behavior—sticky MLME status publication, failure gate, early return before main-AP bring-up—without requiring identical formatting/cleanup handling. No production C or test source changed.
- Concurrent f136062 checker updates align XY-C1/WAN-route snapshot-before-flush contracts; those exact-head Actions were queued/in progress and remain to be verified.

---

## 2026-12-30 07:02 UTC+8 — Update downstream IPv6 integration contracts for ordered flush

- The IPv6 runtime fix on `427451dd978f811feeb4530c4e04b98cf59d290a` intentionally replaced a direct `clear_all_addr6()` call followed by `reset_lan6_vars()` with `ipv6_restart_prepare_lan_address_flush(reset_lan6_vars, clear_all_addr6, &address_clear_status)`.
- Exact XY-C1 run #52620359278 failed in its “Verify LAN IPv6 NVRAM publication failures propagate” source checker because it still asserted the old direct reset call and `if (operation_status == 0)` pattern. Exact WAN route run #52620359353 failed because its checker still required `operation_status = clear_all_addr6();` inside `full_restart_ipv6()`. Both failures are stale integration contracts against the new helper, not failures in the sanitizer policy executable.
- Updated both workflows to check the helper callback arguments and production sequencing: the snapshot result gate precedes LAN reload, and reload is not conditioned on a successful global flush. Both existing path filters already include `ipv6_restart_policy.h` and its regression test; no new paths were required.
- Exact SHA `debc7b940bda81ab3761264a52476971739e4d48` IPv6 service-type #52620670124 PASS; AI handoff #52620670385 failed only because the verification-boundary heading was missing, which has since been restored. Exact-head downstream checker validation is pending; no firmware L3 claim.

## 2026-12-30 — Align guest-isolation invocation checker and restore verification boundary

- Exact SHA `7b125f9492bdfd158e2d91b6583a25b40aba0a51` Wireless #52620838539 passed the inline guest/M2U checker and AP/802.1X source checks, then failed in `scripts/check_wireless_radio_control_error.py` at line 340. The C regression is invoked as `test_guest_isolation_failure_preserves_errno() ||` in the short-circuit test suite, not as a standalone semicolon-terminated statement. Updated the assertion to match the actual invocation; product C and test behavior are unchanged.
- AI handoff #52620838501 on the same exact SHA failed because `SESSION_HANDOFF.md` lacked the required `## Verification boundary` section after a concurrent handoff rewrite. Rebuilt the live handoff with the current SHA-specific PASS/FAIL evidence, explicit validation limits and actionable next steps.
- Same SHA PASS: 802.1x #52620838538, HTTPD #52620838563, MiniUPnP network/lease #52620838552, options #52620838526, UDP #52620838536, NFQUEUE #52620838529, select #52620838512 and SSDP #52620838744. Wireless and AI handoff require exact-head reruns after this commit.

---

## 2026-12-30 06:33 UTC+8 — Align wireless errno checker with M2U test invocation

- Exact SHA `d0d4b8be0228ff4512a77ab4f497724240b86b83` Wireless run #52620494513 passed the updated wireless-radio-state inline checker, then failed at workflow step 25 (`scripts/check_wireless_radio_control_error.py:304`). A second, independent source checker still required `test_m2u_operation_errno_is_preserved_by_startup_result();`, while the test suite actually invokes it as `() ||` in `main()`.
- Updated that duplicate source contract to match the real short-circuit invocation. No firmware C source or C test behavior changed. Exact-head rerun is required for both Wireless radio state and the radio-control checker workflow.
- On exact SHA d0d4b8b, AI handoff #52620494393, workflow-size #52620494362, HTTPD #52620494522, 802.1x #52620494353, MiniUPnP network/lease #52620494482, UDP #52620494694, NFQUEUE #52620494328, select #52620494405, SSDP #52620494391 and options #52620494413 passed. Wireless #52620494513 failed only in the duplicate checker. XY-C1 #52620494538 was IN_PROGRESS at last poll.

## 2026-12-30 06:22 UTC+8 — Correct IPv6 source-checker newline markers

- Exact product/checker SHA `427451dd978f811feeb4530c4e04b98cf59d290a` IPv6 service-type run #52620359396 passed all ten GNU89/Werror/ASan/UBSan compile-and-run steps, including the new LAN snapshot-before-global-flush regression (`IPv6 LAN snapshot-before-global-flush policy: PASS`). The final integration source checker then failed at line 180 because the test-main signature was encoded as the literal characters `\\n` instead of a newline.
- The same checker extension had a second over-escaped branch delimiter (`\\n\\t`) that would not locate the IPv6 enable branch. Replaced the test signature with `"int" + chr(10) + "main(void)"` and the branch delimiter with actual Python newline/tab escapes. The assertions still verify helper callback order, the production call, fail-closed snapshot behavior, and reload after a flush error.
- On exact SHA 427451d, AI handoff #52620359348, DNSMasq #52620359277, 802.1x #52620359359, MiniUPnP options #52620359247, select #52620359300, UDP #52620359321, SSDP #52620359302, NFQUEUE #52620359382, network/lease #52620359402, AP/router #52620359281, Firewall Startup #52620359449, WAN DHCP callback #52620359368 and Process inventory #52620359270 passed. IPv6 #52620359396 failed only at the source checker; WAN route #52620359353 failed independently and requires its own log diagnosis. XY-C1 #52620359278, DBDC #52620359367, Process lifecycle #52620359442 and NVRAM audit #52620359316 were in progress at last poll. The checker correction requires exact-head revalidation.

## 2026-12-30 06:08 UTC+8 — Match M2U regression invocation in wireless checker

- Exact SHA `456782910b7c7f25a1bab59c0d0bbcdd67ed0e93` Wireless run #52620157556 passed the guest schedule compile/run and guest-isolation contract, then failed at inline Python line 238 because the M2U test invocation assertion expected a semicolon-terminated standalone call. `wireless_radio_policy.c` invokes `test_m2u_operation_errno_is_preserved_by_startup_result() ||` inside its short-circuit test suite. Updated the assertion to match that source form. The fixture root was already corrected in the preceding commit.
- No firmware C source or regression-test logic changed. The IPv6 caller-order fix was committed separately as `427451dd978f811feeb4530c4e04b98cf59d290a`; its IPv6 service-type run #52620359396 was queued at the time of this log entry and must be verified on that exact SHA.

---

## 2026-12-30 06:02 UTC+8 — Preserve LAN IPv6 across restart snapshot failures

- A caller-level ordering defect was found in `full_restart_ipv6()`: the IPv6-enable branch globally flushed `ip -6 addr flush scope global` before `reset_lan6_vars()` read/published the configured LAN address. If the coherent NVRAM snapshot failed, `reload_lan_addr6()` was skipped after the already-destructive flush, leaving the live bridge LAN IPv6 address removed.
- Added `ipv6_restart_prepare_lan_address_flush()`: it must complete the LAN snapshot/publication first and invokes the global flush only on success, keeping flush status separate. The production enable branch now uses it, preserves live addresses on snapshot failure, and still attempts LAN reload after a successful snapshot even when global flush reports failure.
- Added deterministic callback-order/error regressions for snapshot failure, successful snapshot with failed flush, and invalid callbacks; extended the IPv6 service-type source contract to pin helper semantics, main-call order, and unconditional reload after the gate passes. Exact GNU89/ASan/UBSan Actions validation is pending for the commit; no firmware L3 or physical-router L4 claim.

## 2026-12-30 05:47 UTC+8 — Fix wireless guest checker root variable scope

- Exact main SHA `dae66f413ed6cf434cbea507d7ecd56263d4d485` Wireless radio-state run #52619808068 failed in step 9 at Python line 235 with `NameError: name 'rc' is not defined`. This heredoc declares `root = Path("trunk/user/rc/src")`, not `rc`; the later M2U test-file read incorrectly referenced `rc`.
- Changed that single checker path to `root / "tests/wireless_radio_policy.c"`. The earlier guest-isolation test definition and `main()` invocation checks now use the actual C test invocation form. No firmware C source or test behavior changed.
- On exact SHA `dae66f413ed6cf434cbea507d7ecd56263d4d485`, AI handoff #52619808157 and workflow-size guard #52619808198 passed; MiniUPnP network/lease #52619808461, UDP #52619808016, NFQUEUE #52619808094, SSDP #52619807995, select #52619808066 passed. Wireless #52619808068 failed only at the undefined checker variable. HTTPD #52619808002, 802.1x #52619808043, MiniUPnP options #52619808062 and XY-C1 #52619808046 were in progress at last poll. This checker-only follow-up needs exact-head Wireless validation; no new firmware/L3 or router/L4 claim.

## 2026-12-30 — Match wireless guest-isolation test invocation form

- Exact main SHA `b528ec74c1dfd07ef8d345abbdefa467aa79b35b` Wireless run #52619374595 passed the checked guest AP schedule compile/run, then failed the inline source contract with `AssertionError` at Python line 163. The regression is called as `test_guest_isolation_failure_preserves_errno() ||` inside the C test-suite failure chain, not as a semicolon-terminated standalone call. The checker retains its function-definition assertion and now checks the actual invocation spelling.
- This repairs the second stale workflow assertion only; production C and regression test sources are unchanged. On exact base SHA b528ec7, AI handoff, workflow-size, HTTPD, 802.1x and the listed MiniUPnP checks passed. XY-C1 #52619374714 was actively cross-building at last inspection; inspect its final result separately. The new commit requires exact-head Wireless/AI/workflow Actions.

---

## 2026-12-30 05:34 UTC+8 — Fix wireless guest-isolation source-contract fixture

- Exact main push SHA `d49fe47ca98c1bf1cafe1da17808057684d77d8e` Wireless radio state run #52616568497 failed in the guest-schedule source-contract step with `NameError: name 'tests' is not defined`. The step loads `test` from `wireless_guest_schedule_policy.c` and `radio_test` from `wireless_radio_policy.c`; the asserted guest-isolation errno regression is present in the latter fixture, not the schedule test.
- Corrected both fixture assertions in `.github/workflows/wireless-radio-state.yml` to inspect `radio_test`. No product C source or test behavior changed. The checked guest-schedule GNU89/ASan/UBSan executable had already passed earlier in the same run; subsequent checks were skipped after the Python NameError.
- Exact-head HTTPD security #52616568593 and Process lifecycle #52616568636 passed on the base SHA. This commit's Wireless, AI handoff and other triggered push checks require exact-head verification. No local checkout/build was available; this was a source-level checker diagnosis. XY-C1 L3 and router L4 are not claimed for this commit.

## 2026-12-30 05:18 UTC+8 — Reject overflowing LAN IPv6 CIDR prefixes

- The LAN host-address validator accumulated an untrusted decimal prefix in `unsigned int` and only checked for values above 128 after multiplication. Long decimal strings could wrap (for example `4294967296` becomes 0 on the supported 32-bit target ABI) and be accepted as valid IPv6 address text. That undermined the fail-closed stored-address and DHCP callback validation.
- Changed the parser to check the next digit against the remaining 128 limit before multiplying. Extended the existing IPv6 snapshot regression with both wrap-to-zero and wrap-to-64 cases, a very long digit string, and a valid zero-padded /64.
- Added `lan6_host_address_text_policy.h` to both IPv6 workflow path filters and the exact dependency-set checker; the checker now enforces the overflow guard and its regression case. Exact-head GNU89/ASan/UBSan Actions verification is pending for the commit below.

## 2026-12-30 05:06 UTC+8 — Repair the remaining wireless APCLI declaration assertion

- Exact main push SHA `61f824120cfc5d4890e3777ea83899bb69a9b6c5` Wireless radio state run #52613242310 failed in the inline Python source contract at the RT APCLI cleanup declaration check. The production code now initializes the first-error accumulator as `int cleanup_status = 0, autoconnect_status;`; the checker still searched for the prior uninitialized declaration and stopped before later compile/regression steps.
- The follow-up main commit `a49f17fa623663365bf9817744d18ef0a6defb8c` corrected an adjacent APCLI cleanup contract but left this second stale declaration check. This commit updates it to the initialized declaration and retains the declaration-before-output-reset ordering check. Product source is unchanged.
- Run #52613704166 for exact SHA `a49f17fa623663365bf9817744d18ef0a6defb8c` was QUEUED at inspection; this correction requires its own exact-head push Actions validation.

## 2026-12-29 — Repair IPv6 workflow push/pull_request coverage

- Audited `.github/workflows/ipv6-service-type-stability.yml`: its push filter had 38 entries but only 36 unique paths (two duplicate DHCPv6 callback policy/test entries). The pull_request filter had 32 entries and omitted four tested dependencies: `wan6_dhcp_callback_snapshot_policy.h`, its regression test, `lan6_reset_snapshot_policy.h` and its regression test.
- Rebuilt both event filters from the same 36-path dependency list. Extended `check_ipv6_service_type_status.py` to require the exact dependency set, reject duplicates and assert push/pull_request list parity so future drift fails CI.
- Prior exact-head d1c964b Actions are all PASS. XY-C1 firmware L3 (build, TRX verification, artifact upload) and DBDC cross-build are verified separately on product-source SHA `c86ccbbe267760d2a9b9b84407f810a07dcacc8c`; physical-router L4 remains unverified.

## 2026-12-29 — Repair process lifecycle source checker fixture and workflow path parser

- Exact-head Process lifecycle #52604381870 reached the final integration checker after all preceding regressions passed, then failed because the checker asserted `test_process_inventory_reads_one_pid` against an undefined `process_pidfile_test` variable. The test is actually in `trunk/user/shared/src/tests/process_pidfile.c`; the checker now explicitly loads that fixture.
- The newly added service-workflow trigger parity check used over-escaped newline tokens, so its regex could not parse the workflow YAML. Replaced the regex with a small indentation-aware parser and retained exact eight-path completeness, uniqueness and push/pull_request parity checks.

## 2026-12-29 — Align service lifecycle push and pull_request dependency filters

- The service lifecycle ESRCH workflow's push trigger watched `common_ex.c`, `services_ex.c`, `services_usb.c` and `check_process_lifecycle_integration.py`, but the pull_request trigger omitted all four. The workflow's source-contract step reads the three caller files, so pull requests changing them could skip the lifecycle regression.
- Mirrored the complete eight-path allowlist across both events and added a source-level check that requires the exact tested dependency set, rejects duplicate paths and keeps push/pull_request filters identical.

## 2026-12-29 — Check target-count overflow before PID-file callback inspection

- ASan on exact SHA `b1dea87e60ee3f4159f1f40cda53425ebd2cc13f` found the new callback-selection helpers iterating the target array before the existing `count > SIZE_MAX / sizeof(*targets)` guard. The overflow regression intentionally passes a one-element stack address with a huge count to verify deterministic `EOVERFLOW`; the new helper read beyond it.
- Moved target callback selection after the overflow check in both notification and stop entry points. Oversized counts now return `EOVERFLOW` without dereferencing target entries; valid PID-file-only arrays still bypass the process-name scan callback. The source checker enforces this ordering.

## 2026-12-29 — Align PID 1 path assertions in process lifecycle integration

- The comprehensive Process lifecycle run reached the final integration checker after all preceding C/ASan/UBSan process, service and daemon regressions passed. It then raised `ValueError: substring not found` because two checker strings still expected `system("dev_init.sh")` although PID 1 now invokes `system("/sbin/dev_init.sh")` and `system("/sbin/dev_init.sh -l")`.
- Updated those two assertions to the absolute paths; the next exact-SHA run must verify the checker and the preceding PID-file-only callback tests.

## 2026-12-29 — Pass the lifecycle callback context in the PID-file-only test

- The first exact-head Service lifecycle run failed at compile time because the new notification regression supplied four arguments to a five-argument API. Added the fake callback context argument before `SIGUSR1`; production policy code was not implicated by this compiler error.
- The test remains unverified until the next exact-SHA GNU89/ASAN/UBSAN workflow completes.

## 2026-12-29 — Keep PID-file-only source assertion after its file load

- Moved the new service lifecycle regression-name assertion to the point after `policy_errno_test` is read by the integration checker. The prior insertion referenced the variable before assignment; no test result is claimed until exact-head CI completes.

## 2026-12-29 — Require only callbacks used by service lifecycle targets

- The public target APIs unconditionally required `ops->scan`, although `service_lifecycle_scan_target()` deliberately bypasses that callback for PID-file-authoritative targets and reads them through `ops->read_pidfile`. A valid all-PID-file target set was therefore rejected with EINVAL before any authorized work.
- The stop and notification APIs now require a process scan only if at least one target lacks a PID file, and require a PID-file reader whenever any target has one. Name-only and mixed target safety preconditions remain intact.
- Added a regression that runs both stop and notification using PID-file-only targets with `scan == NULL`, asserting zero scan calls, one intended signal, and successful lifecycle completion. The process-lifecycle integration checker now enforces the callback contract.

## 2026-12-29 — Validate PID-file test arguments before use

- Moved the PID-file test binary's `argc/argv/argv[0]` assertion to the start of `main()`, ahead of the new single-PID identity test that consumes `argv[0]`. This keeps the regression itself safe under malformed invocation.
- The targeted PID writer implementation remains in the preceding atomic commit; exact-SHA Process lifecycle Actions remain pending.

## 2026-12-29 — Read the current PID directly when publishing daemon PID files

- The root-run PID-file regression failed during `process_pidfile_write()` because the writer scanned every entry under `/proc` just to recover its own start time. A concurrently changing process could make the global fail-closed inventory return UNKNOWN/EAGAIN and block publication; the observed run stopped at PID 111 before the PID-file write assertions.
- Added `process_inventory_read_pid()` to validate one known PID with the existing stat/cmdline/stat identity reader. `process_pidfile_write()` now validates only `getpid()`, which is the sole identity needed for its record, and preserves UNKNOWN errors. This avoids allowing unrelated process churn to block a daemon's own PID-file publication.
- Added an ASAN/UBSAN regression for the targeted current-PID reader and invalid PID guard. The existing root PID-file writer test now exercises this narrower production path. Exact-SHA Process lifecycle Actions are required before claiming the failure closed.

## 2026-12-29 — Align PID 1 source contracts and trim the live roadmap

- Exact SHA `31423e25771273a81967816387bc03323ba30c8a` passed Process lifecycle inventory #52601651671 and multiple independent 802.1x/MiniUPnP/HTTPD/IAPP suites. PID 1 mdev security #52601651823 and AliyunDrive WebDAV #52601651780 both stopped at the stale `dev_init.sh` source-contract assertion; the production source uses the absolute `/sbin/dev_init.sh` path.
- Updated every remaining duplicate contract in `check_dev_init_boot.py` to require the absolute normal/low-RAM invocations. The same stale checker runs in both failing workflows.
- AI handoff validation #52601651836 found `REFACTOR_ROADMAP.md` exceeded its 131072-byte hard limit (132465 bytes). Removed only the three PID 1 notes just added by this session; the implementation facts remain in this log and `SESSION_HANDOFF.md`.
- Process lifecycle run #52601651810 independently failed in the root-run PID-file regression: the live procfs inventory returned UNKNOWN/EAGAIN for PID 111 while `process_pidfile_write()` was scanning for `pidfile-test`. This test/runtime failure remains under investigation; no Process lifecycle PASS is claimed for this SHA.

## 2026-12-29 — Preserve the executable mode of PID 1 device initialization

- The PATH-prologue update accidentally recreated the tracked `dev_init.sh` blob with Git mode `100644`, although this script is invoked directly by `system("/sbin/dev_init.sh")` and was tracked executable (`100755`). That mode would make PID 1's boot-critical script fail with `EACCES`.
- Restored the script mode to `100755` while retaining the trusted PATH prologue. Extended `check_dev_init_boot.py` to assert all execute bits are present, preventing future tree updates from silently removing the executable bit.
- This follow-up changes the Git tree mode; script contents remain unchanged.

## 2026-12-29 — Establish a trusted PATH inside PID 1 device bootstrap

- The prior PID 1 fix selected `/sbin/dev_init.sh` by absolute path, but the script itself immediately invokes external setup tools and calls `mtd_storage.sh load/fill` before `init_main_loop()` publishes its environment. An absolute script entry point alone did not make the bootstrap's child command resolution independent of inherited PATH.
- `dev_init.sh` now establishes and exports the firmware system path `/sbin:/bin:/usr/sbin:/usr/bin` at the top of the script, before any boot helper runs. This also ensures the required `mtd_storage.sh` calls resolve from `/sbin`.
- `check_dev_init_boot.py` requires the exact top-of-file PATH prologue, so future changes cannot move it below the early mount/storage operations. Exact-head Process/PID1/XY-C1 Actions remain the verification source.

## 2026-12-29 — Invoke PID 1 device initialization by absolute path

- `init_main_loop()` ran `system("dev_init.sh")` before installing PID 1's controlled `PATH`. The shipped script is installed as executable `/sbin/dev_init.sh`; resolving its bare name through inherited `PATH` could fail on a minimal environment or select a different same-name script.
- Both normal-RAM and low-RAM startup branches now invoke `/sbin/dev_init.sh` explicitly. This keeps the required mount/device/security bootstrap independent of inherited command-search state.
- Extended `check_dev_init_boot.py` to require the exact pair of absolute commands, preserving the ordering check that device initialization precedes `init_router()`. Existing Process lifecycle regression runs this checker; XY-C1 watches `init.c` for firmware validation. Exact-head Actions must be inspected before claiming verification.

## 2026-12-29 — Exercise VPN lifecycle lock release error paths

- The VPN lifecycle lock implementation already boundedly retries `fcntl(F_SETLK, F_UNLCK)` on EINTR, always attempts descriptor close after an unlock failure, preserves the first unlock errno, and reports close-only errors. Existing coverage exercised open/acquire EINTR but had no deterministic coverage for release.
- Added injectable defaults for the release `fcntl` and `close` syscalls and a focused C regression covering successful unlock after transient EINTR, retry exhaustion returning EINTR while still closing, unlock EIO taking precedence over a later close EBADF, and a close-only EIO after successful unlock.
- Extended the VPN lifecycle checker to enforce release/close/error ordering and require the new cases. The workflow now compiles this GNU89 lock regression with ASAN/UBSAN.
- No test has yet run on this follow-up SHA; inspect exact-head VPN Actions before calling the release paths host-verified.

## 2026-12-29 — Run OpenSSH persistence test through the shell interpreter

- Exact SHA `e10d22a90c2ab6a1211322fe860a365ff8845fc9` SSH detached-daemon run #52599412518 passed the SSH daemon policy, shared rollback-grace, lifecycle-lock and PID executable-identity regressions, then failed in the host-key persistence script before executing its assertions.
- The failure was `Permission denied` when the test directly executed `trunk/user/openssh/sshd.sh`. That tracked shell script is not executable, so the test must invoke it as `sh "$sshd_script" start` rather than depending on the file mode.
- This is a test-harness invocation correction only. The production `ssh-keygen -A -f "$dir_storage/ssh_host"` fix and separated default-prefix fixture remain unchanged. Re-run SSH detached-daemon startup/rollback on this follow-up SHA.

## 2026-12-29 — Generate OpenSSH host keys under persistent storage

- `sshd.sh::func_start()` configured `HostKey` files below `$dir_storage`, but invoked `ssh-keygen -A` without `-f`. OpenSSH therefore generated missing host keys under its default `/etc/ssh` prefix; the subsequent required-key validation looked in persistent storage and failed first startup when no migrated keys existed.
- Pass the filename prefix `$dir_storage/ssh_host` with `-A -f`, matching the configured RSA/Ed25519 paths rather than passing the directory itself.
- Strengthened the host-key persistence regression so its fake keygen uses a separate default prefix unless the exact `-A -f <storage>/ssh_host` invocation is supplied. The source checker requires both production argument and fixture assertions.
- Exact-head SSH detached-daemon startup/rollback Actions are triggered by the changed script, test and checker; no router L4 claim is made.

## 2026-12-29 — Test fail-closed USB modem node identity metadata

- The metadata parser requires all three fields (`pref`, `devnum`, `portid`), but existing C coverage exercised valid preferences, malformed values and duplicate keys without independently testing each missing-field case.
- Added a regression which removes each required field in turn and checks both public readers return `EINVAL`, reset device/preferred outputs and clear the caller's port-id buffer; the valid shared fixture is restored afterwards.
- Extended `check_modem_wan_start_status.py` to assert the parser's `!have_pref || !have_devnum || !have_port_id` gate and require the C regression definition/invocation. This also exercises the corrected inline WDM workflow source assertions on the new checker/test SHA.
- The prior SHA's USB modem workflow failed only at an outdated source assertion; this follow-up needs exact-SHA USB modem Actions.

## 2026-12-29 — Correct USB modem identity source-contract predicates

- Exact SHA `3d4b4f58d8f6cd45d137cda8e95a5fedabee342a` USB modem WDM/NDIS run #52595970169 reached the final source-contract step and failed at line 650: the production metadata parser correctly rejects any missing `preferred`, `devnum` or `port_id` field, but the checker accidentally omitted `!` before `have_pref`.
- The same checker still required raw `alarm(5);` in `on_deferred_hotplug_dev()`, although the ten retry branches had already moved to PID 1's `init_schedule_alarm_earliest(5U)` API. Updated the workflow to assert the correct three-field fail-closed predicate, exactly ten shared-helper call sites and no raw alarm.
- This is a workflow-only correction; the production parser and hotplug scheduler are unchanged. Exact-SHA USB modem identity Actions are required to verify the corrected contract.

## 2026-12-29 — Use PID 1 precise alarm scheduling for Optware result polling

- `rwfs_optware_schedule_result_poll()` was still implementing its own "preserve earlier deadline" logic by calling `alarm(5)`, reading only whole seconds remaining, and restoring with a second `alarm()`. It is called from PID 1's startup and deferred Optware retry paths, so this duplicated, lossy timer manipulation could replace an already armed fractional ITIMER_REAL deadline and introduce a cancellation window.
- Replaced the round-trip with `init_schedule_alarm_earliest(5U)`, the existing PID 1 helper which uses the shared precise getitimer/setitimer policy and bounded fallback. Removed the obsolete integer-second policy helper and its standalone unit case.
- Extended `check_rwfs_mount_integration.py` to enforce that the Optware poll uses the PID 1 helper and that the implementation is backed by `pid1_signal_alarm_schedule_earliest_with_fallback()`. Updated both duplicated storage workflow source contracts and `check_storage_safe_remove.py` assertions for the dispatcher/eject call sites.
- Exact storage, XY-C1, Process, NVRAM and DBDC Actions for the follow-up commit will be inspected by exact SHA. No local toolchain, firmware artifact or physical-router L4 is claimed.

## 2026-12-29 — Align HTTPD storage retry assertions with PID 1 alarm scheduling

- HTTPD Authentication/Security #52595970090 on exact SHA `3d4b4f58d8f6cd45d137cda8e95a5fedabee342a` failed at the final safe-eject storage source contract; its preceding HTTPD/security, storage-lock and lifecycle regression steps passed.
- The checker still required raw `alarm(5);` in the ejected-unmount, ejected-retry scheduler and deferred hotplug callback. The current source now routes these retries through `init_schedule_alarm_earliest(5U)` to preserve an earlier PID 1 alarm deadline.
- Updated the three HTTPD workflow assertions to require the new helper and forbid the obsolete raw call in each relevant source slice. No product C source changed.
- Exact-head HTTPD Actions are required to validate this checker-only correction.

## 2026-12-29 — Align modem/WAN source checker with PID 1 earliest-alarm policy

- Exact d604 SHA XY-C1 run #52595063698 reached the WAN source-contract step after the preceding 33 checks passed, then failed because `scripts/check_modem_wan_start_status.py` still required the removed raw `alarm(5);` text inside `on_deferred_hotplug_dev()`.
- This was a stale test expectation, not a compiler failure: all ten direct deferred branches and both transitive eject retry helpers now call `init_schedule_alarm_earliest(5U)` to preserve PID 1's shared earliest retry deadline.
- Updated the independent modem/WAN checker to require the ten direct calls and verify the two transitive eject helpers contain no raw alarms and each uses the shared earliest-deadline API. Exact new-SHA XY-C1 validation is required.
- The d604 storage workflow was cancelled when its transitive eject follow-up was pushed; its YAML syntax check and Process lifecycle inventory passed, and the NVRAM transaction audit passed. The successor storage workflow must run the full GNU89/ASAN/UBSAN and call-graph checks.

## 2026-12-29 — Preserve retry deadlines through ejected-storage rollback

- Followed the deferred storage call graph beyond `on_deferred_hotplug_dev()`: PID 1 also invokes `umount_ejected()` during SIGUSR1 notification handling and SIGALRM hotplug dispatch.
- On lock acquisition or unmount cleanup failure, `storage_schedule_ejected_cleanup_retry()` and `umount_ejected_locked()` each called raw `alarm(5)`. They could therefore overwrite a nearer mdev, Optware or notification deadline just like the ten direct dispatcher branches.
- Replaced both calls with `init_schedule_alarm_earliest(5U)`. Extended the storage caller-graph contract to cover the direct dispatcher and both transitive eject helpers; the existing PID 1 precise-deadline GNU89/ASAN/UBSAN regression remains in the same workflow.
- The first commit `d604a7786cee02d817e910340aefeafb386699be` passed storage workflow YAML validation #52595063629 and Process inventory/lifecycle #52595063620; its full storage suite #52595064009 was still running when this transitive fix was prepared.

## 2026-12-29 — Preserve PID 1 retry deadlines during deferred storage dispatch

- `init_main_loop()` handles a delivered SIGALRM by attempting mdev recovery and deferred Optware/notification work before calling `on_deferred_hotplug_dev()`. Those earlier operations can arm a nearer deadline for the same shared PID 1 timer.
- Ten retry/error branches in `on_deferred_hotplug_dev()` used raw `alarm(5)`, replacing that already scheduled deadline with five seconds. A storage marker/probe failure could therefore delay an unrelated earlier mdev or Optware retry.
- Switched all ten branches to the exported `init_schedule_alarm_earliest(5U)`, which keeps the earlier ITIMER_REAL deadline and its bounded fallback behavior. Added the existing precise PID 1 timer-policy GNU89/ASAN/UBSAN regression to the storage workflow and a caller-graph assertion forbidding raw alarms in this dispatcher.
- Parent watchdog pending-latch SHA `c3167265e5332f29249b0862d6a2e807fc6cd5f4` passed watchdog run #52594542153. The new storage/XY-C1 exact-SHA checks are pending; no local toolchain or physical-router L4 is claimed.

## 2026-12-29 — Retain scheduler reload invalidation after failed readback

- The timer-side marker clear can fail and its immediate readback can also fail. The first checked-readback fix preserved caches safely in that tick, but could then lose invalidation if a later successful marker read returned zero.
- Added a per-band pending latch set by a valid observed reload marker. It survives read errors and unconfirmed clears; a later checked zero read triggers cache invalidation, while a marker still set retries the clear.
- Added GNU89 policy tests for pending-state retention and later zero confirmation, plus exact source-order workflow contracts. This follows the manual cache-refresh readback fix on the current main parent.
- Exact-head watchdog, Process lifecycle and XY-C1 Actions are required; no local toolchain or router L4 is claimed.

## 2026-12-29 — Confirm reload-marker clearing before manual wireless cache publication

- The scheduler timer path now handles an NVRAM setter that reports a late close/lock-release error after its SET ioctl committed: exact SHA `5ad6880c3991e114db2de9b285e3d911fe874c27` passed watchdog-signal-stability run #52593462967, including the GNU89/ASAN/UBSAN wireless-state regression and both startup-probe errno checks.
- A second caller, `watchdog_update_wireless_cache()`, still returned immediately on every setter error. A committed clear could therefore leave the manual radio/guest signal path's in-memory cache stale after the persistent reload marker had already become zero.
- Reused the checked marker-readback policy before publishing the manually sampled radio/guest cache. Failed/unknown readback preserves both prior cache values; a confirmed zero permits the refresh. Added a state-publication regression and an exact source-order contract for this caller.
- Exact-head watchdog-signal-stability and XY-C1 Actions for this follow-up commit are required; no local toolchain or router L4 is claimed.

## 2026-12-29 — Confirm ambiguous watchdog scheduler reload-marker writes

- The wireless manual-control path explicitly documents that an NVRAM setter can fail after its SET ioctl committed (for example, close or transaction-lock release failure), and performs checked readback before deciding whether runtime reconciliation is safe.
- `watchdog_wireless_band_timecheck()` previously returned immediately on any `nvram_set_int_temp(reload_key, 0)` failure. If that error occurred after the clear committed, the marker was already zero but cached radio/guest notification state remained valid; the next tick would not see a reload marker and could suppress the required re-apply notification.
- Added a small policy helper that permits cache invalidation after a reported write error only when a checked readback confirms marker zero. Added GNU89 unit cases for committed-after-error, retained marker, readback failure and invalid marker, plus a workflow source-order contract. Production watchdog source uses the checked readback before invalidating caches.
- Exact-head watchdog-signal-stability Actions are required; no local toolchain is available.

## 2026-12-30 — Finish process lifecycle WAN callback contract correction

- Process inventory/lifecycle #52591689475 on exact SHA `98d67df257f8eeed9f1a33762da1535360c619a3` passed its preceding scanner, lifecycle, PID-bound cleanup and WAN startup integration checks, then failed at line 2684 of `check_process_lifecycle_integration.py` because one later assertion still demanded the old no-argument callback cleanup.
- Updated that final assertion to match the status-aware callback-cleanup API. The separate assertion for `wan_teardown_wpacli_callback_remove_allowed()` remains, so the selective callback lifecycle contract is not relaxed.
- No production source changed. Exact-head process lifecycle Actions must validate the corrected check.

## 2026-12-30 — Restore WAN route workflow YAML block indentation

- The WAN route workflow run #52592026587 on exact SHA `7dc9e71073d3f0c9980f5de0a7af6d2eaef47c37` completed failure without creating any jobs. The source file showed the newly inserted `callback_cleanup_status != 0` assertion at column 1, outside the Python `run: |` scalar.
- Re-indented that one assertion to match the surrounding block. No checker semantics or product source changed.
- Exact-head WAN route and AI handoff Actions must validate the corrected workflow/document checkpoint.

## 2026-12-30 — Fix remaining WAN route callback lifecycle assertions

- WAN route status #52591448416 on exact SHA `949f0d35b05d4cd78c03f90bfba9e51eb269b51f` failed in the inline source contract at the old no-argument callback-cleanup expectation.
- Updated `.github/workflows/wan-route-status.yml` to assert the exact conditional callback cleanup policy, the new `remove_cb_links(int remove_wpacli)` function signature, two startup `remove_cb_links(1)` calls, and the callback cleanup status before final status aggregation.
- This is a source-contract-only correction. WAN DHCP callback #52591448434 on the same SHA completed SUCCESS; exact-head WAN route and AI handoff checks are required for the resulting commit.

## 2026-12-30 — Correct process lifecycle callback source contract

- Process lifecycle regression #52590843628 on exact b099 SHA failed at `scripts/check_process_lifecycle_integration.py` line 2512 because the integration checker still searched for the old zero-argument callback cleanup.
- The checker now locates the status-aware callback-cleanup invocation and separately requires `wan_teardown_wpacli_callback_remove_allowed()`, retaining the ordering assertion after EAPOL/Kabinet stop.
- This is a checker-only correction; no C source changed. Exact-head process lifecycle Actions must validate it.

## 2026-12-30 — Align WAN DHCP and VLAN startup-cleanup checks

- WAN DHCP callback #52590843480 and WAN route status #52590843576 on exact checker SHA `b0997cf8f87ab53bfa4122cfb964fd976081c10d` failed at stale source contracts that still expected `remove_cb_links()` in startup rollback.
- Updated the two inline DHCP workflow assertions and `scripts/check_wan_vlan_setup.py` to require `remove_cb_links(1)`, which matches the current remove-all startup rollback semantics. No C source changed.
- Re-run both checks on this exact commit. Process lifecycle and XY-C1 validation on b099 were still in progress at the last inspection.

## 2026-12-30 — Restore mandatory handoff checkpoint section

- The checker-only handoff update on `1b76d6f5f4707d3ad2d1467e7f391c9e0a092838` inadvertently dropped the mandatory checkpoint and execution-rule sections while replacing the verification block.
- Restored the required sections verbatim and updated the parent marker. No product source was changed. Exact-head AI handoff validation is required for this correction.

## 2026-12-30 — Normalize MiniUPnP LAN probe close source contract

- MiniUPnP atomic configuration publication #52589773060 on source SHA `44abbd0bd864418255310cb25947d364d825b57a` failed because `check_miniupnpd_lan_interface_close.py` removed whitespace from the C function body but retained spaces inside the expected helper-call token.
- Updated the expected token to the compact form. This is a checker-only correction; production MiniUPnP close/error handling and the existing GNU89 regression remain unchanged.
- The correction requires exact-head MiniUPnP/HTTPD Actions on the resulting SHA. Other exact-44ab failures include an independent RC boot status aggregation C regression and XY-C1 cross-build failure, which remain open for diagnosis.

## 2026-12-29 — Align dependent WAN source contracts with selective callback cleanup

- Exact SHA `44abbd0bd864418255310cb25947d364d825b57a` exposed four stale downstream source contracts after `remove_cb_links()` became selective:
  - HTTPD security still expected zero-argument callback cleanup for WAN stop, old combined EAPOL locals, and the old startup-failure remove-all call.
  - WAN teardown had two inline assertions for unconditional callback unlink and the previous combined EAPOL declaration.
  - `check_wan_dns_read_status.py` expected the old zero-argument cleanup call in its compact stop function.
  - `check_modem_wan_start_status.py` expected the old zero-argument startup cleanup.
- Updated each contract to recognize the explicit `remove_cb_links(1)` startup cleanup and the status-aware WAN-stop invocation. The DNS checker now requires the full `wan_teardown_wpacli_callback_remove_allowed(ifdown_status,eapol_stop_status)` guard before first-error aggregation.
- The failures were Python source-contract failures; no production C runtime/test failure was reported in those traces. A fresh exact-head run is required to establish PASS.

## 2026-12-29 — Preserve WPA CLI action callback while authentication may remain live

- `auth.c::start_auth_eapol()` launches `wpa_cli` with `-a SCRIPT_WPACLI_WAN`, making that callback link part of the running daemon's event-handler contract.
- `stop_wan_locked()` intentionally preserves WAN authenticators when any managed interface fails to go down. It also treats an unsuccessful `stop_auth_eapol()` as an incomplete stop. The old unconditional `remove_cb_links()` nevertheless removed the WPA CLI action link in either case.
- Callback cleanup is now selective: startup aborts still remove every link; WAN stop preserves only `SCRIPT_WPACLI_WAN` unless both interface ifdown and EAPOL shutdown report success. Other callback links continue to be cleaned.
- Added a GNU89 policy truth table and source checks for the `-a` consumer, cleanup loop and ordered stop results. Exact-head WAN Actions are required; no local compile or hardware result is claimed.

## 2026-12-30 — Restore the mandatory handoff checkpoint after exact-head failure

- AI handoff documentation #52588303393 on exact SHA `9823442a1264e0d03648da6246a27fa7fc704b62` failed because the preceding SESSION_HANDOFF.md rewrite accidentally dropped the required `## Mandatory handoff checkpoint` heading and its exact conditional-edit sentence.
- Restored the mandatory accuracy-checkpoint section and the four execution-rule bullets. No validator was weakened. A fresh exact-head AI handoff workflow must confirm the repair.
- USB storage hotplug #52588303438 on the same SHA was still building BusyBox 1.24.2/Optware ash after its first 23 regression steps passed; the source-contract assertion is later in that run. The older #52587866020 run was cancelled by the subsequent checker correction commit.
## 2026-12-30 02:45 UTC+8 — Complete system-time cleanup source contract

- USB storage hotplug #52586559863 on exact SHA `ca48bb78e62b057a740d769077749d35f6e95838` reached the final checker after 65 successful steps but failed because the system-time persistence assertion did not match current production cleanup logic.
- The intermediate checker correction on `cf0e0bf7339b583eff72a2c237a0b448884e65f3` still contained stale compact tokens: `closestatus` instead of `close_status`, and `errno?errno:EIO` instead of `errno>0?errno:EIO`. It also did not assert both stream/descriptor close paths or all first-error merges.
- Updated `scripts/check_storage_safe_remove.py` to verify both close paths, normalized close/unlink statuses, three first-error aggregations, staged unlink and original-errno restoration. Product source unchanged; the new exact-head USB storage workflow must validate this checker-only correction. No local run is claimed.
- Independently, Process inventory/lifecycle #52587430553, Shared procps #52587430043 and process lifecycle inventory #52587430202 completed SUCCESS on source SHA `fcf1d29a7b6bdb6f3891a9d408ad45d96998c26e`, including the negative-result identity-revalidation regression under GNU89/ASAN/UBSAN.

## 2026-12-29 — Align system-time cleanup checker with first-error helpers

- USB storage hotplug #52586559863 on exact SHA `ca48bb78e62b057a740d769077749d35f6e95838` passed its C and integration checks but failed the final source contract. Production's temporary-file cleanup now obtains the unlink/close error through `rc_storage_time_restore_operation_status(-1, errno, EIO)` and combines it with the original write/publish errno using `rc_storage_time_restore_first_error()`; the checker still required a direct `errno ? errno : EIO` assignment.
- Updated the source contract to require both current helper calls and retain the existing staged-unlink, diagnostic and primary-errno restoration ordering. A new exact-head USB storage run is required; no PASS is claimed yet.

## 2026-12-29 — Revalidate negative process-inventory observations

- Fixed a P1 process-generation race in `proc_read_identity()`: empty cmdline, empty argv[0] and non-matching argv results previously returned ABSENT after only one stat sample. A PID could be recycled between that sample and cmdline collection, causing the scanner to miss the new generation.
- Added `proc_confirm_negative_identity()`: it re-reads cmdline and requires byte-for-byte stability, then parses a final stat sample and requires the original start-time, comm and truncation identity. Cmdline/stat changes return UNKNOWN/EAGAIN; confirmed process disappearance or a zombie/dead state remains ABSENT; other read/parse errors remain UNKNOWN with their errno.
- Added deterministic fake-proc regressions for empty cmdline, empty argv[0], normal non-match, truncated comm PID reuse, and cmdline mutation. Stable negative cases now assert both second cmdline and stat reads. Exact-head GNU89/ASAN/UBSAN Actions are the required test result; no local compile is claimed.

## 2026-12-29 — Correct storage persistence source contract after close-status addition

- USB storage hotplug stability #52584780636 on exact SHA `ceb3f5584b0ca68e3a7ad46b461e317989289532` passed the C regression set and earlier integration checks, then failed at the final `check_storage_safe_remove.py` assertion for `storage_save_time()`.
- Production correctly declares `saved_errno, cleanup_errno, close_status`; the source checker still required the previous two-variable declaration. Updated that exact token only. A fresh exact-head run is required; no PASS is claimed for this correction.

## 2026-12-29 — Align process lifecycle checker with XUPnP cleanup-status publication

- Exact-head Process lifecycle fail-closed run #52584781035 on `ceb3f5584b0ca68e3a7ad46b461e317989289532` stopped in `scripts/check_process_lifecycle_integration.py` because its XUPnP contract still required `dnsmasq_file_publish_pair()`. Production now intentionally uses `dnsmasq_file_publish_pair_with_cleanup_status()` so secondary close failures are observable.
- Updated the checker to require the cleanup-status API. The separate PID 1 emergency shutdown workflow #52584780632 completed SUCCESS on the same source SHA.
- Next source defect confirmed: process inventory negative identity branches can report ABSENT without rechecking the PID generation. A PID recycled to the target daemon between initial stat and cmdline can be missed; implement final stat validation and add deterministic race tests.

## 2026-12-29 — Yield PID1 wait-mask fallback to the child reaper after fork failure

- Confirmed a liveness defect in `init_main_loop()`: when queued-work mask construction fails and SIGCHLD installation is unavailable, the recovery-shell path relies on normal-context WNOHANG polling. If `run_shell()` then fails to fork, the branch slept and unconditionally continued its inner wait loop. With no published console child and no SIGCHLD handler, unrelated exited children could remain zombies while repeated shell starts failed.
- Added a narrow policy gate: when polling is active and no console child PID was published, break out of the wait loop so the outer loop performs its bounded child drain. Successful shell startup and handler-backed operation keep their existing paths.
- Added GNU89 policy cases for active polling with no PID / failed PID, a tracked shell PID, and polling disabled. Extended the PID1 source checker to require the gate after the shell attempt and before the unconditional `continue`. Exact-head Actions are the required test result; no local cross-toolchain result is claimed.

## 2026-12-29 — Normalize DNSMasq cleanup-status publisher contracts in both workflows

- DNSMasq #52582100363 and HTTPD #52582100372 on `d762e695200123eb6aa671e8e42b04555cb3f3a6` both passed their preceding focused C regression steps and then failed stale inline source contracts. Production `fill_static_ethers()` wraps the new publisher call after its opening parenthesis and now supplies `&publish_cleanup_status`; the former assertions expected the old one-line call / four-argument suffix.
- The DNS workflow's first follow-up only relaxed the function-name token on `6bf42f6`; it still missed the wrapped `fp` argument and cleanup-status pointer. Both workflow contracts now compare whitespace-normalized function bodies and verify the status-aware API and its output argument. Exact-head reruns are required.

## 2026-12-29 — Match the multiline DNSMasq status-aware call in the workflow

- Exact-head DNSMasq run #52582100363 on `d762e695200123eb6aa671e8e42b04555cb3f3a6` passed the staged-stream regression and XUPnP checker, then failed because the workflow token expected `dnsmasq_file_publish_set_with_cleanup_status(fp,` on one line. Production formats the call with `fp` on the next line.
- Relaxed the token to the exact function-call prefix; the existing source-order assertion still checks publication occurs before backup deletion.

## 2026-12-29 — Fix remaining static-host publisher token in DNSMasq workflow

- Exact-head DNSMasq run #52581674890 on `01dc717ced77ef65b647f67593d04caaac979add` passed the staged-file C regression and the XUPnP pair source checker, then failed later in the daemon-start contract. The workflow had two separate old API assertions: its final call-order assertion was updated, but an earlier token tuple still required `dnsmasq_file_publish_set(fp, ...)`.
- Updated the remaining token to `dnsmasq_file_publish_set_with_cleanup_status(fp, ...)`. The focused test call in `dnsmasq_file.c` remains on the legacy API intentionally as a compatibility regression.

## 2026-12-29 — Report rollback stream close failures through XUPnP pair publication

- `start_xupnpd_locked()` also uses the shared multi-file publisher through `dnsmasq_file_publish_pair()`. If the first member fails publication, the helper closes the unprocessed second Lua stream but previously discarded its `fclose()` result.
- Added a pair cleanup-status companion while preserving the existing pair APIs. XUPnP now logs the secondary close errno and keeps the original publication errno authoritative.
- Added an injected EACCES close-failure regression through the pair path, updated the XUPnP source checker to verify the companion and legacy wrapper, and corrected the DNSMasq workflow's stale assertion for `fill_static_ethers()`.

## 2026-12-29 — Correct XUPnP checker function-boundary escape

- Static review found the first checker-only repair encoded two literal backslashes before `n`; Python would search for the characters `\\n` rather than the source's actual line break.
- Reduced the two new slice delimiters to the single Python newline escape. The next exact-head DNSMasq run must verify both this checker and the later lifecycle contracts.

## 2026-12-29 — Update XUPnP source contract for publisher cleanup status API

- Exact-head DNSMasq run #52580178248 on `f97ab6d14b51a36c02d69334c722dbec1a123633` compiled and passed the new ASAN/UBSAN staged-file C regression, then failed at `scripts/check_xupnpd_config_pair.py`: it expected the old `dnsmasq_file_publish_set_with_ops()` implementation body to contain backup creation.
- The implementation now lives in `dnsmasq_file_publish_set_with_cleanup_status_ops()`, while the legacy API is an intentionally preserved wrapper. Updated the XUPnP checker to follow the new implementation and assert that the legacy wrapper still delegates with a null cleanup-status pointer. No production source changes in this checker-only repair.

## 2026-12-29 — Surface staged-stream close failures after DNSMasq set rollback

- `dnsmasq_file_publish_set_with_ops()` closed all still-unprocessed staged streams after an earlier member failed, but discarded `fclose()` results. The caller's FILE pointers were nulled, so `fill_static_ethers()` could not retry or report the secondary close failure.
- Added an opt-in cleanup-status API while preserving the primary publication errno and existing API compatibility. `fill_static_ethers()` now logs the first secondary close errno through its existing first-error policy.
- Added an injected close-failure regression: the first publication fails after rename, rollback restores its absent destination, the second stream close reports EACCES, and the API returns primary EIO plus separate cleanup EACCES. The DNSMasq checker now enforces the call, diagnostic and test contract.

## 2026-12-29 — Report MiniUPnP LAN probe socket close failures

- `miniupnpd_lan_interface_check_live()` silently discarded `close(socket_fd)` failures after either ioctl failure and an unsupported address family, and ignored the close result on the successful readiness path.
- Added a close helper that normalizes/logs the secondary close errno and preserves a primary ioctl/family error. A close failure after an otherwise successful probe now downgrades READY to UNAVAILABLE.
- Added pure policy regressions to the existing MiniUPnP daemon-policy test and a focused Python source-contract checker; wired the checker and policy header into both workflow path filters.

## 2026-12-29 — Cover system-time policy files in timezone PR triggers

- The timezone workflow's push path filter included `storage_time_file_policy.h` and `tests/storage_time_file_policy.c`, but its pull-request filter omitted both. A PR that changed only the new parser/durability policy or its regression would silently skip this workflow.
- Added both paths to the PR trigger and to `check_timezone_env.py`'s symmetric path-contract tuple. The exact-head timezone workflow #52578357052 passed on `eb31c6fdf6627275b623cc6b497f4fda1a6cd529`; this commit adds a source-contract check for the previously uncovered PR-trigger gap.

## 2026-12-29 — Align modem start contract with bounded PPP peer cleanup

- USB modem identity #52577884644 on `e239d26fa87f19aa958392c0e95950252645790f` and XY-C1 #52577252609 on `3c53717db3f27d262863866079fcec5a85f435dd` both stopped in `scripts/check_modem_wan_start_status.py`: its legacy assertion required raw `unlink(call_path)` although `launch_wan_modem_ras()` now uses the bounded EINTR-retrying `ppp_options_file_remove(call_path)` helper at all three cleanup sites.
- Updated the shared source contract to require exactly three helper calls and forbid raw unlink. No production code changes. Both USB modem identity and XY-C1 workflows include this checker path and should rerun on the new SHA.

## 2026-12-29 — Restore timezone workflow and policy files to their intended paths

- Recovered a path-to-content indexing error from the preceding system-time cleanup tree. The `rc.c` production cleanup patch remained intact; the policy header, test, Python checker, workflow, handoff and dev log had been assigned to the wrong target paths.
- Restored the original `storage_time_file_policy.h`, moved the existing C regression back to `tests/storage_time_file_policy.c`, and restored the checker/workflow/handoff/dev-log files to their proper paths.
- Corrected the storage-time checker delimiter to a single Python newline escape. The previous displaced-tree SHA is not considered validated; the exact-head timezone workflow on this recovery SHA is the required verification.

## 2026-12-29 — Check persisted system-time failure cleanup

- `storage_save_time()` ignored the close result for the temporary stream or descriptor after a failed write/sync/metadata setup, and did not retain a cleanup errno from the failed temporary-file unlink. That hid resource-cleanup failures while the primary system-time persistence error was returned.
- The failure path now checks stream/descriptor close and staged unlink, normalizes each secondary error, logs it, merges it with `rc_storage_time_restore_first_error()`, and restores the original write/sync/rename errno.
- Extended the first-error policy regression to include EBADF/EACCES close/unlink-style secondary failures; updated `check_timezone_env.py`; and added a GNU89 + ASAN/UBSAN storage-time policy test step and path triggers to the timezone workflow.

## 2026-12-29 — Fix DNSMasq static-host checker source delimiters

- Exact-head DNSMasq lifecycle run #52577014143 compiled the existing C policy steps, then the new Python contract failed before reaching its assertions: the checker source contained double-escaped newline tokens in both the `fill_static_ethers` signature and failed-label slicer, so it searched for literal backslash-n.
- Replaced the declaration anchor with the unique function signature fragment `fill_static_ethers(const char *` and corrected the failure-label literal to a single escaped newline. No production C or policy change.
- The DNSMasq lifecycle workflow must be rerun on this exact checker-fix SHA; the prior failed run is not counted as a pass.

## 2026-12-29 — Anchor USB PPP caller source contract without escaped newlines

- Static inspection found the newly added PPP workflow assertion used a double-escaped newline in Python string delimiters; it would search for literal backslash-n rather than the C source's line break.
- Changed the checker to slice from the stable `launch_wan_modem_ras(int unit)` definition through the next `usb_modem_wan_identity_set_value` symbol, avoiding newline escaping entirely. No production code changed in this checker correction.

## 2026-12-29 — Retry interrupted USB modem PPP peer cleanup

- `launch_wan_modem_ras()` used raw `unlink(call_path)` in all three cleanup branches: failed pppd launch, invalid modem-node metadata, and stale-peer removal. A single `EINTR` could leave a credential-bearing peer file behind even though the shared PPP cleanup helper already has bounded interruption retries.
- Replaced all three direct removals with `ppp_options_file_remove()`, preserving the original launch/metadata errno and retaining diagnostics for persistent cleanup failure.
- Extended the PPP options source contract to require the bounded helper at all three call sites and forbid raw `unlink(call_path)`. Its existing GNU99 regression exercises transient EINTR retries and the retry limit; exact-head Actions are the execution boundary because no local checkout/toolchain is available.

## 2026-12-29 — Report static DHCP staging stream-close failures

- `fill_static_ethers()` silently ignored `fclose()` failures for staged DHCP-hosts, `/etc/ethers` and hosts-static files on the failed preparation path. That hid secondary I/O/close failures while the caller was refusing to publish the incomplete generation.
- The error path now checks each close, normalizes and logs its errno, and merges it with the already captured preparation error through `dnsmasq_static_host_cleanup_errno()`. A close failure cannot overwrite the original NVRAM/validation/write/publish failure; the final function still restores the primary result errno.
- Added a pure cleanup-error policy regression for primary precedence, cleanup-only errno and EIO fallback; extended `check_dnsmasq_start_rollback.py` to require the checked close and diagnostic. The DNSMasq lifecycle workflow already compiles this test and runs this checker.

## 2026-12-29 — Check USB modem credential-stream close failures

- `write_pppd_ras_conf()` had the same unchecked `(void)fclose(fp)` error path when rejecting unsafe/oversized modem username or password text.
- Reused `ppp_options_file_abort_close()` to capture/log the secondary close errno while preserving the original credential-validation errno, then continued removal of the rejected peer file.
- Extended the PPP options workflow's existing production-caller contract to cover both WAN PPP and USB modem credential rejection. The header's compiled EBADF/success regression covers this shared helper; the exact-head PPP and USB-modem workflows must be inspected before claiming PASS.

## 2026-12-29 — Fix PPP abort-close source-contract whitespace

- Exact-head PPP options run #52575812021 compiled and ran the new C regression successfully, then failed only in the Python source contract. The checker normalized whitespace with `" ".join(...split())` but compared against a call token without the space immediately after the opening parenthesis, so a valid multiline call was rejected.
- The assertion now removes all whitespace from both sides before checking the complete call signature. No production C change was needed for this false-negative; rerun the exact-head PPP workflow after this checker fix.
- On parent SHA `fdcd4eabd9c8bd6f5bf7fea35d259bb1ee4606e8`, WAN route #52575811142, WAN DHCP #52575810932 and VPN lifecycle #52575811071 passed. XY-C1 #52575811581 and DBDC #52575811502 remained in progress; Process inventory #52575811298 remained in progress.

## 2026-12-29 — Check PPP options stream close after rejected input

- `launch_wan_pppd_locked()` discarded `fclose(fp)` in its `invalid_options` path. An I/O/close failure was invisible even though the primary option validation error was correctly returned.
- Added `ppp_options_file_abort_close()`: it relinquishes the stream exactly once, returns any secondary close failure and its errno separately, and restores the primary validation errno. The rejected-options cleanup logs the close failure and still attempts to remove the temporary credential-bearing options file.
- Extended the PPP options file regression to inject `EBADF` on close, verify the secondary errno is reported while the primary `EINVAL` remains, and verify successful close also preserves the primary error. The workflow source contract checks the production caller uses the helper.

## 2026-12-29 — Preserve errno across pre-unit WAN abort publication

- `wan_start_abort_with_error_state()` published the WAN error marker after an early failure but returned without restoring the cause's errno. In particular, `create_cb_links()` captured the PPP callback-storage errno, logged it, and then entered an NVRAM write path that could overwrite errno before returning to PID 1.
- The abort helper now normalizes/captures the original failure errno before publishing `wan0_err`, keeps the original status ahead of marker-publication failure, then restores the saved errno after the NVRAM update.
- Added a GNU89 service-start regression for `-1/errno`, positive status and fallback EIO precedence, plus a WAN source-order assertion covering capture → marker write → first-status selection → errno restore. Exact-head WAN route workflow is the validation boundary; no local toolchain is available.

## 2026-12-29 — Fix VPN prune checker failure-label delimiter

- Static review of the newly added VPN prune source contract found an over-escaped newline in the Python checker: it searched for the two-character text `\\nfailed:` instead of the actual newline-prefixed C `failed:` label. The assertion would fail before testing cleanup ordering.
- Corrected the source slicer to use the actual newline delimiter. No production source changed; the exact-head VPN run for the parent commit was still queued when this was caught.

## 2026-12-29 — Report VPN lease-prune cleanup failures

- Follow-up review found `vpns_prune_lease_file()` silently discarded failed `fclose()` operations on its source/temporary streams and failed `close()` operations on the source/temp descriptors after a prune error. A failed staged-temp unlink was logged but its errno was not normalized or merged.
- The failure path now checks and logs each outstanding stream/descriptor close and staged unlink. Cleanup errors are merged behind the primary parse/read/write/rename error, which is restored after diagnostics.
- Added a regression for primary `EINVAL` surviving `EIO`, `EBADF`, `ENOSPC` cleanup errors plus source-order checks for all resources. No local checkout/toolchain is available; exact-SHA VPN Actions must validate the change.

## 2026-12-29 — Report VPN lease append and rollback cleanup failures

- Follow-up source audit found that `append_vpns_lease_record()` ignored `fclose(reader)`, duplicate-descriptor `close()` and final append-descriptor `close()` failures on its error path. `rollback_vpns_lease_append()` also discarded its descriptor-close result after an earlier rollback error.
- Every cleanup operation is now checked, normalized to a useful errno, and logged. Rollback truncate/fsync failures remain visible; the original parse/write/rollback cause is restored after cleanup diagnostics and is not replaced by later close failures.
- Added a GNU89 policy regression for primary-error precedence across reader/dup/rollback/final-close cleanup and source-contract ordering for both failure paths. The existing VPN lifecycle workflow already watches these source/test/checker files. No local checkout/toolchain is available; exact-head VPN Actions are required.

## 2026-12-29 — Preserve AP bridge attach errors across startup rollback

- Five AP startup sites lost the concrete negative status from `wireless_bridge_membership_record()`: 5GHz main/guest, 2.4GHz main/guest and iNIC guest VLAN. Main VIF paths rolled back then returned aggregate `-EIO`; guest paths ignored the helper return or consulted only the aggregate flag. All five now gate on returned status and restore errno. Main-VIF rollback continues to report cleanup separately.
- Added `wireless_radio_startup_result_with_status()`, a GNU89 regression for bridge `EACCES` retention and aggregate EIO fallback, plus caller-side source-order contracts for all five paths.
- Parent `b10b58f...` MiniUPnP select/network/UDP/M-SEARCH/options checks passed; VPN lifecycle, Firewall, Process, HTTPD, AP/router, NVRAM and NFQUEUE were running, while XY-C1 and DBDC were queued. This fix awaits exact-SHA Actions; no local compile or firmware artifact is claimed.

## 2026-12-29 — Surface VPN lease-clear cleanup failures

- Follow-up audit found `clear_vpns_lease_file()` used `(void)fclose(input)` and `(void)close(lease_fd)` on its error path. It also discarded lease-lock release failure whenever an earlier parse/firewall/route error had already set `result = -1`.
- The cleanup now checks and logs stream close, raw descriptor close and lease-lock release failures. Cleanup errno is merged as a secondary failure, while the original lease/peer cleanup failure remains the returned errno; a cleanup-only failure converts a previously successful clear into failure.
- Added a regression for a primary `EOVERFLOW` surviving later stream-close `EIO`, lock-release `EBADF` and diagnostic errno clobber, plus source-order assertions for all cleanup operations. No local checkout/toolchain is available; exact-SHA VPN Actions must run the GNU89/policy tests.

## 2026-12-29 — Preserve VPN callback errors across lock-release failures

- Audited `ipup_vpns_main()`: missing/malformed peer identity, callback-mode snapshot failure and lease-lock acquisition failure all discarded lifecycle lock release results. Firewall-add and lease-append cleanup checked releases but logged an unnormalized zero errno.
- All early lifecycle releases are now checked. Unlock/close errors are normalized to `EIO` when errno is unset, logged explicitly, and merged through `vpn_server_callback_first_errno()` so the original validation or operation error remains authoritative. Firewall/append cleanup applies the same checked-release handling to both lease and lifecycle locks.
- Added a regression proving a primary `EINVAL` survives a later `EBADF` release failure and diagnostic errno clobber; expanded the source checker to require status checks and errno capture/restore ordering for each early/error branch. No local checkout/toolchain is available; GNU89/ASAN tests are not claimed. The prior macro-scope commit `fe50ecc...` has 38 exact-SHA Actions queued at last poll; this VPN commit's own exact-SHA Actions must be polled independently.

## 2026-12-29 — Fix non-GMAC2 IPTV callback logging link

- XY-C1 firmware validation on SHA `47af77071b7f88ddb63e1d2f1faf67d5a45116e5` failed during link with unresolved `RC_WAN_LOGMESSAGE` references in `wan_viptv_old_vlan_clear_identity()`, `wan_viptv_old_vlan_remove()` and `wan_viptv_old_vlan_restore_identity()`. Root cause: the errno-preserving macro was defined inside the `USE_GMAC2_TO_GPHY/USE_GMAC2_TO_GSW` preprocessor guard, while those IPTV callbacks compile for non-GMAC2 targets.
- Moved the macro to unconditional file scope after headers and before the GMAC2 guard. Extended `check_modem_wan_start_status.py` to require this placement while retaining the errno-preserving logger checks on all rollback/callback sites.
- No local checkout or cross-toolchain is available, so no local compile/test is claimed. Exact-SHA XY-C1 #52569203896 on `47af770...` failed at link before TRX/artifact upload. XY-C1 #52571037604 on `9fa0389...` was still running at last poll; that SHA's separate Wireless radio-state assertion failure was corrected by workflow-only commits `fbdf0ccc...` and now passes on current parent #52571530084. Current-parent XY-C1 #52571530163 is still in progress. This commit's exact-SHA Actions remain pending; no firmware artifact or hardware validation is claimed.

## 2026-12-29 — Preserve iNIC bridge attach errno and align WAN contracts
- On exact SHA `9fa0389a584dd8876f2c0fda5710e4a8cff9eff8`, Wireless radio-state #52571037720 passed the first stale call-shape contract and then failed at embedded Python line 1539: an old `if (!all_started)` assertion remained even though startup now uses the helper's concrete negative `operation_status`. Updated the YAML contract to require the explicit status gate and reject the obsolete boolean gate.
- Exact-SHA Wireless radio-state #52570563641 failed at embedded workflow Python line 1536 after the earlier wireless/interface policy, bridge-membership and AP-client snapshot regressions passed. Embedded YAML source checks still expected the direct iNIC bridge-helper call; after the production caller began assigning its negative return to `operation_status`, those checks became stale. Updated the workflow's source, ordering and status-gate assertions; this follow-up changes only test contracts.
- Wireless review found `wireless_bridge_membership_record()` left errno uncleared before the raw bridge ioctl, allowing stale errno to be used on a raw `-1` result. It now clears errno before the call. More importantly, `start_inic_mii()` ignored the helper's concrete negative status and overwrote it with generic `-EIO`; the caller now propagates the actual bridge error through rollback. The GNU89 policy regression models bridge `EACCES`, and the source checker guards both changes.

- Exact SHA `ccf2b741ee6a8aaf57bea4732389599461d1463e`: USB modem #52568833321 and Firewall #52568833534 reached the sysctl errno source contract, then raised `ValueError` because `compact_tokens()` removes the space in `return restart_status;`. The assertion now uses the normalized token `returnrestart_status;`.
- WAN route #52568833640 reached the static IPTV policy contract after the earlier VLAN rollback and startup checks passed. It failed because the checker still expected a direct `route_status_accumulate` return; the implementation deliberately attempts multicast after route failure, merges route/proxy statuses, then restores the first errno. The checker now asserts this exact ordered sequence.
- These are checker-only corrections; no production source was modified. GNU89/policy tests before the checker failures passed. Exact-head host/firmware results must be checked on the new commit.

## 2026-12-29 — Normalize multiline WAN errno source contracts

- On exact SHA `b1a36e047e16b12f61104733c2cb19d69feac4d4`, USB modem #52568315018 and Firewall #52568314791 failed at the final PPPoE diagnostic-order assertion: `compact_tokens()` removes whitespace inside C string literals, so the checker searched for a spaced diagnostic token that cannot exist in its normalized stream. It now orders the actual diagnostic against call/capture/status offsets in the raw extracted C function.
- WAN route #52568314852 passed preceding WAN and IPTV policy tests, then its publication-rollback assertion failed because the helper's errno-restoring return spans multiple lines. Its contract now checks the whitespace-free function body and requires the full publish → errno capture → rollback → status merge → errno restore path.
- The changes are source-checker-only. Exact-head host and firmware Actions must validate them; no product source behavior is changed.

## 2026-12-29 — Align WAN first-errno and IPTV publication rollback checks

- On exact SHA `49397ba5c941fa67460cf40c522add02b48d2886`, USB modem #52567954332 and Firewall #52567954278 advanced beyond the macro-boundary check but failed at a later assertion: `compact()` folds whitespace to spaces, while the source contract expected a whitespace-free C token stream. The first-errno expression is now checked with `compact_tokens()`.
- WAN route #52567954371 reached the IPTV publication policy check and exposed another stale assertion: the old check required a direct `route_status_accumulate` return. The actual policy captures the publication errno, performs VLAN rollback, aggregates status, then restores the first errno. The checker now requires those steps in the new order.
- These were source-checker mismatches, not production-source changes. The GNU89/policy regression steps before the failing assertions passed. Exact-head reruns are required; no firmware L3 or hardware L4 result is claimed.

## 2026-12-29 — Repair WAN errno and VLAN rollback checker contracts

- Exact SHA `bf97f750737f3ceed9690de4149fa16d5dd35815`: USB modem #52567465663 failed in `check_modem_wan_start_status.py` with `ValueError`; the macro slicer searched for literal backslash-n text rather than the actual blank-line delimiter in `net_wan.c`. The WAN route workflow #52567465742 failed a stale `check_wan_vlan_setup.py` assertion expecting a direct `return status;`, while the rollback now restores first errno through `wan_viptv_start_restore_failure_errno()`.
- Corrected both source contracts: slice the real macro boundary before removing C line continuations, and require the bridge rollback's first-errno merge/restore path. No production source changed.
- The preceding GNU89/policy regressions passed in both failing workflows before the final source assertion. Exact-head reruns are required. No same-SHA firmware artifact or physical hardware validation is claimed.

## 2026-12-29 — Fix checker normalization for errno-preserving WAN macro

- Exact-head Firewall #52567147465 on `5ff68f1...` reached the updated WAN regression and failed at the macro check. The implementation uses C preprocessor line continuations, whereas the checker passed the whole source through whitespace-folding `compact()`; its no-space token expectation could never match.
- The checker now isolates `RC_WAN_LOGMESSAGE`, removes backslash-newline continuations and compares normalized tokens. This is a test-contract correction only; no production source is changed.
- Re-run all exact-head host and firmware workflows after this correction. Same-SHA Build/TRX/artifact and hardware evidence remain unclaimed.

## 2026-12-29 — Preserve the first negative errno in system-control refresh

- The second `set_passthrough_pppoe(1)` caller is in `restart_all_sysctl()`. It previously logged relay errors and continued independent SMB fastpath work without preserving a raw `-1/errno` result. The same function also aggregates other operations that can use the negative errno convention.
- Added immediate first-negative errno capture for AP-mode lookup, conntrack, SYN-cookie configuration, IGMP/MLD, WAN stop, PPPoE relay and SMB fastpath. The first negative cause is restored before return after later logging/follow-up; positive status results retain existing first-status semantics.
- Added a regression for relay `ECONNREFUSED` surviving later fastpath `EIO` and diagnostic errno clobbering. The WAN checker now enforces immediate capture and final restore for every raw negative-capable status call in this function.
- No local checkout/toolchain is available. Validate via exact-head WAN/Firewall Actions and same-SHA XY-C1/DBDC build artifacts; no L3/L4 result is claimed.

## 2026-12-29 — Correct PPPoE WAN checker string-literal expectation

- Exact SHA `ca3ecc97188980dde31dc97e929213e3364e7523` Actions exposed a checker-only failure shared by Firewall Startup, USB modem identity, Process lifecycle regression and XY-C1: the normalized token stream preserves whitespace inside C string literals, while the new checker expected the diagnostic string with all spaces removed.
- The actual source diagnostic is `"PPPoE passthrough startup incomplete (status=%d)"`; corrected the checker expectation without changing production code. The GNU89 modem WAN policy test and preceding source checks passed before this final assertion failed.
- Re-run exact-head host/firmware Actions after the correction. DBDC was still in progress at the last poll; do not claim L3 without Build/TRX/artifact PASS on one identical SHA. No L4 test is available.

## 2026-12-29 — Preserve IPTV errno across rollback, multicast and diagnostics

- Follow-up review found the earlier `start_wan_internal()` capture was too late for some IPTV errors: `launch_viptv_wan()` logs before returning, and static startup continues into multicast after route failure. Both paths could replace the original raw `-1/errno` before the caller captured it.
- Added shared first-error/restore helpers to the IPTV startup policy. Static route, multicast and snapshot rollback now retain the first concrete errno; VLAN publish/rollback and old-VLAN remove/identity restore do the same. Bridge/VLAN rollback paths capture first errno before subsequent cleanup. IPTV diagnostics now use an errno-preserving log wrapper.
- Added regressions for route errno surviving multicast failure, multicast-only errno, snapshot failure surviving address clear, VLAN publication errno surviving rollback, and old VLAN removal errno surviving identity restoration, plus EIO fallback. The WAN checker now validates source/callback contracts and the compiled policy test registration. Exact-head Actions required; no local compiler, firmware or hardware validation claimed.


## 2026-12-29 — Preserve PPPoE passthrough startup errno before WAN return

- A second caller-backed gap remained at the tail of `start_wan_internal()`: `set_passthrough_pppoe(1)` returned a status that was aggregated, but its errno was not captured. The helper's launch/configuration paths can set errno, and a later remote-service result calculation or diagnostic could replace the raw `-1` cause before the WAN result reached PID 1.
- Clear errno and feed the immediate result into the existing WAN first-negative errno accumulator. Added a GNU89 policy regression for `ECONNREFUSED` surviving a later `EBUSY` clobber and the errno-less `EIO` fallback; the standalone checker now requires call/capture/status/log order. The Firewall workflow also watches this regression file directly.
- No local checkout/toolchain was available. Validate the policy test and checker with exact-head Firewall/USB/WAN Actions; verify XY-C1 Build/TRX/artifact on the same source SHA. No L3/L4 result is claimed.

## 2026-12-30 00:36 Beijing — Restore required handoff checkpoint wording

- Exact main SHA `7899f53dff40ba8e5629f74434f72c637a50e69c`: AI handoff documentation run `52565059989` failed because the live checkpoint used equivalent wording but omitted the exact required statement enforced by `scripts/check_ai_handoff_docs.py`.
- Restored the mandatory end-of-session accuracy-check sentence while retaining the rule that a document edit is conditional on material state change. This documentation-only governance repair changes no product source.
- Local validator was not run because no repository checkout is available in this session. Exact-head Actions must validate this correction; no L3/L4 claim.

## 2026-12-29 — Make IPTV startup errno source contract formatting-independent

- Exact main SHA `fa57fb93cd1ec59b41d234c484d0798248638391`: Firewall Startup #52564396051 and USB modem identity #52564395761 both passed their preceding policy and source checks, then failed at line 885 of `check_modem_wan_start_status.py`. Both failures had the same cause: the new IPTV error-capture call is formatted across lines after its opening parenthesis, but the checker matched a whitespace-sensitive fragment.
- Changed only the source checker to compare the IPTV call, first-errno capture, status aggregation and diagnostic order as normalized C tokens. The existing production errno fix and runtime regression are unchanged.
- Exact-head Firewall, USB modem and WAN regressions must pass on the correction SHA. XY-C1 Build/TRX/artifact are still required for L3; no physical-router L4 validation is claimed.


## 2026-12-29 — Preserve IPTV startup errno in WAN boot result

- Found a concrete gap in `start_wan_internal()`: `launch_viptv_wan()` is intentionally best-effort and its status is aggregated, but the call did not clear/capture errno. It can return raw `-1`; later WAN setup and logging can overwrite the original IPTV VLAN/client failure cause before PID 1 receives the final status.
- The caller now clears errno before IPTV startup and records the first negative `-1/errno` result immediately, without aborting core WAN startup. Added a regression for preserving `ENETDOWN` across later failures/diagnostics and the errno-less `EIO` fallback; the standalone source checker now enforces call/capture ordering.
- Exact-head WAN Actions are required for this change. No local GNU89 run, firmware build, or router test is claimed.


## 2026-12-29 — Align standalone WDS errno checker with first-error cleanup

- Exact-head Wireless run `52561014581` on `9d06ae4fe12f499460533d82c2bfff284d9cb130` passed compiled radio/guest policy tests and the earlier AP-client/DBDC contracts, then failed in `scripts/check_wireless_radio_control_error.py`. The standalone checker still searched for the removed generic startup-result merge and rejected the new `wireless_radio_shutdown_result_with_status(all_started, first_status)` flow.
- Reworked the WDS check to require snapshot failure capture, per-VIF and bridge first-error merges, final cleanup merge, status-bearing result, and errno restoration immediately before return for both bands. Production behavior and ABI are unchanged.
- Exact-head Wireless rerun is required. DBDC production cross-build and XY-C1 firmware validation from the product-source SHA `722edf694c34b7af28f232c0923a3ffe37c58e18` were still in progress at the last exact poll; no target build or router validation is claimed here.


## 2026-12-29 — Match WDS cleanup output checker to first-error merge

- The next exact-head Wireless run `52560473369` on `0cfc4e5a0ec1e6fa8c6f7e59f62f0ab0ca9eee4f` passed the policy executables and source checks through APCLI/DBDC peer restore, then failed at the WDS public cleanup-status contract. The workflow still expected direct assignment `*cleanup_failure_status_out=cleanup_status`, while the WDS implementation correctly merges the cleanup cause into the caller's existing status with `wireless_radio_status_merge()`.
- Updated that one stale assertion to require the first-status-preserving merge. Both 5GHz and 2.4GHz WDS functions were checked to confirm the merge is present; no production source changed in this commit.
- Exact-head Actions must rerun before this checker slice is considered green. No local target build or hardware test is claimed.

## 2026-12-29 — Align inline WDS snapshot contract with first-error result

- Exact-head Wireless run `52560068040` on `722edf694c34b7af28f232c0923a3ffe37c58e18` passed the compiled wireless radio/interface lifecycle policies and earlier source checks, then failed at the inline WDS source checker. It still required `wireless_radio_status_merge(-snapshot_status, result)`, the old generic-result merge removed by the first-error WDS implementation.
- Replaced that stale assertion with checks for the WDS snapshot failure becoming `first_status`, the first interface-UP and bridge-attach causes joining the same error accumulator, and the final status-bearing shutdown result. Verified both 5GHz and 2.4GHz production function bodies contain these markers before committing.
- Exact-head Wireless and DBDC/XY builds must rerun against this checker change. No local target build or router test is claimed.

## 2026-12-29 — Keep WDS bridge status local out of RT3352 MII builds

- The 2.4GHz WDS path omits bridge membership operations for RT3352 MII, so its bridge result local is now declared only for non-MII builds. This avoids an unused-variable warning in toolchains that promote warnings to errors; the WDS status/error flow is unchanged.
- Exact-head DBDC and XY-C1 builds remain the compile verification gate. No local target build or hardware test is claimed.

## 2026-12-29 — Repair WDS consumer checks and bound the session handoff

- Exact-head Wireless run `52559340266` on `0d8e06fb8dfb9e3af9821c72340cedeefdde6d96` ran the compiled wireless radio/interface lifecycle policy regression successfully, then failed in the guest teardown checker because it expected the former generic cleanup result. Updated that contract to require the cleanup context's first precise status.
- Exact-head Wireless restart marker run `52559340081` on the same SHA failed because the WISP identity checker still expected WDS' former generic startup-result merge and Boolean interface control. Updated it to validate the first-error status path.
- Replaced the stale, over-limit handoff with a bounded checkpoint containing the required Verification boundary, exact prior-SHA Actions, frozen backup and next tasks. The new main SHA requires fresh exact-head Actions; no local target build or hardware test is claimed.

## 2026-12-29 — Preserve WDS interface and bridge startup causes

- Implemented raw WDS VIF startup status/errno capture for all four indices on both radio bands. The first normalized interface-UP or bridge-attach failure is retained while the remaining configured WDS interfaces are still attempted, then returned after group rollback.
- Extended the shared startup-disable context to retain its first precise DOWN/detach error. Bridge-managed cleanup uses the status-returning stop helper; non-bridge-managed cleanup captures errno and treats an absent optional VIF as already down. Cleanup completeness remains independent from the primary WDS failure.
- Added a wireless-radio policy regression for first interface-UP errno, bridge-attach errno and first-error dominance. Updated the wireless workflow source contracts to validate raw WDS calls, ordering and exact cleanup status. Exact-head Actions are the verification gate; no local target build or hardware test is claimed.

## 2026-12-29 — Align main AP source checker with raw errno path

- Wireless exact-head run `52557755872` on `91dc065ea17bdb9388820510b24520a03b8f1a8b` passed earlier radio, bridge, guest and HW-NAT source contracts, then failed at `scripts/check_wireless_radio_control_error.py:248` because that checker still required `wif_control_success(main_ifname,1)` and synthetic `-EIO`.
- Updated the check to require errno clear, raw `wif_control()`, immediate errno capture, normalization, rollback with the original status, errno restoration and return before M2U. The MLME-before-VIF gate remains checked.
- Checker-only correction. The exact-head workflow must rerun; no local firmware build or hardware test is claimed.

