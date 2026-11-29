## 2026-11-29 — Bound watchdog and firewall procfs read retries

- Parent main SHA: d0aa030f1acc11075319cec298a302e35d380e8c; frozen backup SHA: 72f4f157a084f8184b9597ca5bf334b8080e5807.
- Fixed unbounded EINTR retry loops in watchdog's /proc/<pid>/cmdline process-identity scanner and firewall's /proc/sys/net/ipv4/conf/<ifname>/rp_filter snapshot reader.
- Both now use the shared eight-consecutive-interruption budget. Watchdog clears the budget only after positive read progress; exhausting retries routes through the existing process-identity read-error path. Firewall treats exhaustion as a snapshot read failure so rp_filter rollback/rebuild logic cannot proceed on stale or unknown state.
- The watchdog and firewall workflows now run the shared GNU89/Werror ASan/UBSan retry-policy test and assert production integration. Exact-SHA Actions for these changes and the same-source XY-C1 firmware gate are pending.
- No L3/L4 claim; frozen backup untouched.

## First action for the next GPT

1. Verify this commit's exact-SHA firewall and watchdog workflows first, including their new source-contract checks and shared bounded-retry C regression.
2. Verify Storage hotplug, Process lifecycle, AI handoff and NVRAM audit on the exact same SHA; resolve any causal failures.
3. Verify XY-C1 Build, TRX and artifact upload on this same SHA before promoting the changed source to L3; then continue with another independent stability/security defect.

## Session boundary

Shared bounded EINTR accounting now covers USB printer exec pipes, SMB/Optware storage I/O, XUPnP and persisted-time I/O, plus watchdog and firewall procfs reads. New procfs integrations have not yet passed exact-SHA CI.

---

## 2026-11-29 — Align USB exec-pipe checker with shared retry constant

- Parent main SHA: 93118619634bbaa24e2493bb5cc78e55c27aba39; frozen backup SHA: 72f4f157a084f8184b9597ca5bf334b8080e5807.
- Fixed a stale storage-hotplug source-contract assertion: USB exec-pipe's max retry macro now aliases the shared RC_IO_MAX_EINTR_RETRIES constant, so the checker now verifies that alias rather than demanding a local literal 8U.
- Production fixes are unchanged: both XUPnP fsync retry budgets and persisted-time open/read retry budgets reset once before their respective I/O loops. The strengthened source-order assertions remain enabled.
- Exact-SHA Storage/Process/AI/NVRAM/XY-C1 checks pending; no L3 claim.

## First action for the next GPT

1. Check the next commit's exact-SHA Storage hotplug job; confirm both the C regression and the strengthened source contract pass.
2. Then verify Process lifecycle, AI handoff, NVRAM audit, and XY-C1 Build/TRX/artifact on that same SHA. Repair any causal failure with an atomic follow-up.
3. Move to another independent stability/security defect while remaining workflows are queued; preserve the frozen backup.

## Session boundary

Shared EINTR retry callers have been corrected and locally tested. One stale checker assertion was updated to recognize the shared constant; the latest exact-SHA workflow is still pending.

---

## 2026-11-29 — Correct bounded-I/O counter placement before CI gate

- Parent main SHA: 24e053545156581a34911ccbd3cf7fae038dfe80; frozen backup SHA: 72f4f157a084f8184b9597ca5bf334b8080e5807.
- A diff audit caught that the retry-counter resets in XUPnP fsync and persisted system-time open/read had landed inside the do-loops, unintentionally making their retry budgets unbounded; one of the two fsync loops also still used the legacy EINTR condition. Both implementation defects are corrected in this commit: each retry counter resets once before the individual I/O loop, and both fsyncs use the bounded shared helper.
- The Storage hotplug source contract now asserts reset-before-do ordering for all four affected call sites. No L3 claim was made for the intermediate commit. Local shared-policy and USB exec-pipe regressions pass; corrected exact-SHA Actions and XY-C1 gates are pending.
- Previous-parent Actions for 24e053 were still starting/running when superseded; use this commit's exact SHA for verification.

## First action for the next GPT

1. Check the corrected commit's exact-SHA Storage hotplug regression first; the added contract must pass both fsync and both persisted-time call-site order checks.
2. Then check Process lifecycle, AI handoff, NVRAM audit, and XY-C1 Build/TRX/artifact on this exact same SHA; repair causal failures before claiming L3.
3. Continue with a separate stability/security defect while any independent workflow remains pending. Never change the frozen backup branch.

## Session boundary

The caller retry-reset placement was audited and corrected before release verification. Both host C regressions pass locally; repository Actions and target firmware validation for the corrected SHA are pending.

---

## 2026-11-29 — Bound EINTR retries across RC configuration and result I/O

- Parent main SHA: af9aa6e453faed5cb3949b95428bd1aaa490bd89; frozen backup SHA: 72f4f157a084f8184b9597ca5bf334b8080e5807.
- Introduced a shared eight-consecutive-EINTR retry budget and reused it in the USB printer exec pipe. Applied it to Samba's private smbpasswd input writer, the asynchronous Optware result-pipe read/write, both XUPnP config fsyncs, and persisted system-time open/read. Successful progress resets the consecutive-interruption counter; persistent interruption surfaces as an error instead of hanging RC.
- Added a GNU89/Werror ASan/UBSan regression for bounded retries, progress reset, non-EINTR reset and NULL arguments. Local run PASS. Exact-SHA Storage hotplug, Process, AI, NVRAM and XY-C1 gates for this new commit are pending.
- Parent evidence: Storage #46214659219 PASS (USB pipe regression and whole caller-graph contract included); AI #46214659275 PASS; Process #46214659335 PASS; Process inventory #46214659239 PASS; USB modem #46214659299 PASS. Parent XY-C1 #46214659337 was in Build and NVRAM #46214659336 was auditing at last poll. Do not claim L3 until this commit's XY-C1 Build/TRX/artifact pass.
- The frozen backup remains untouched.

## First action for the next GPT

1. Check this commit's exact-SHA Storage hotplug, Process, AI, NVRAM and XY-C1 results; resolve the first causal failure and require XY-C1 Build, TRX verification and artifact upload on the same SHA.
2. Continue with another independent stability/security defect; keep the backup branch frozen and use complete-tree, expected-SHA non-force updates.

## Session boundary

The generic bounded EINTR policy is implemented in RC storage/configuration callers and USB printer exec-pipe I/O; both host policy regressions pass. Exact-SHA CI and target firmware verification are pending.

---

## 2026-11-29 — Bound USB printer exec-handshake EINTR retries

- Parent main SHA: 5b872acc7dd500a0d8646d05b5117907998d5f5b; frozen backup SHA: 72f4f157a084f8184b9597ca5bf334b8080e5807.
- Fixed an unbounded EINTR loop on both ends of the U2EC/LPRng close-on-exec status pipe. A repeated signal storm could otherwise hold the RC hotplug/startup path before daemon readiness, failure rollback and event retry handling.
- The production launcher now uses an injectable read/write-all policy with eight consecutive EINTR retries, progress-aware retry reset, short-EOF preservation and fail-closed handling of zero writes/errors.
- Added trunk/user/rc/src/tests/usb_printer_exec_pipe_policy.c; local GNU89/Werror ASan/UBSan compile/run PASS. The Storage hotplug workflow now compiles/runs it and asserts production wiring and push/pull path filters.
- Current main commit: this handoff-bearing commit (parent 5b872acc7dd500a0d8646d05b5117907998d5f5b). Exact-SHA Storage hotplug Actions and XY-C1 Build/TRX/artifact are pending. No L3/L4 claim.

## First action for the next GPT

1. Inspect this commit's exact-SHA Storage hotplug regression and AI handoff Actions; resolve any first causal failure.
2. Inspect its XY-C1 Firmware Validation job and require Build, TRX verification and artifact upload success before marking this source slice L3.
3. Continue with a separate stability/security defect; keep the backup branch frozen and use complete-tree, expected-SHA non-force updates.

## Session boundary

The USB printer exec-status pipe EINTR retry bound is implemented and locally host-tested. The repository Actions and same-source target firmware gate have not yet completed. Prior startup recovery, branch confirmation and PR #1 porting are already complete; do not repeat them.

---

## 2026-11-29 — Align DNSMasq source contract with port-53 handoff

- Parent main SHA: `3217d55eca4832dbc9b0a41089fb5648d00e99fc`; frozen backup `72f4f157a084f8184b9597ca5bf334b8080e5807`.
- First exact-SHA DNSMasq lifecycle run #46213839324 found one stale assertion in `scripts/check_smartdns_dnsmasq_config.py:456`: it required a single unconditional `/sbin/restart_dhcpd` call before `smartdns_stop_process`. The new implementation deliberately uses a restart wrapper and branches ordering by saved listener port. The six newly added port-53 shell regression cases all executed and PASS before the checker failed.
- Updated the source-contract assertions to require the real restart wrapper, preserve non-53 reload-before-stop ordering, and separately require port-53 process-state check → verified SmartDNS stop → DNSMasq restart → restore-on-failure. No production source/test behavior changed in this follow-up.
- Exact parent commit `3217d55`: AI docs #46213839342 PASS; Process lifecycle #46213839260 PASS; DNSMasq lifecycle #46213839324 FAIL only on stale checker assertion; Process inventory #46213839282 and USB storage #46213839262 were IN_PROGRESS; XY-C1 Firmware Validation #46213839328 IN_PROGRESS. Check the new checker-fix SHA, then recheck pending product build and independent workflows.

## First action for the next GPT

1. Inspect exact-SHA DNSMasq lifecycle, AI docs, Process/inventory, USB hotplug and XY-C1 Build/TRX/artifact runs for this checker-only correction. If DNSMasq still fails, read the first causal log.
2. Recheck parent XY-C1 run #46213839328; Build/TRX/artifact were still pending at this handoff.
3. Continue with a separate repository stability/security defect after exact-SHA results; backup remains frozen, and main updates must use full atomic trees plus expected-SHA non-force leases.

## Session boundary

The SmartDNS port-53 production fix and six regression cases are already present in `3217d55`; all six cases passed in the exact DNSMasq job before its final stale source-check assertion. This commit changes only that assertion and the handoff/log. No XY-C1 L3 or physical-router L4 claim until the corresponding gates pass.

---

## 2026-11-29 — Avoid DNSMasq/SmartDNS port-53 bind collision on disable

- Parent main SHA: `aa3a4aa9c81bef42aa3b103b68b893e3da6a852d`; archival backup remains frozen at `72f4f157a084f8184b9597ca5bf334b8080e5807`.
- Confirmed a SmartDNS stop-order defect for saved upstream port 53. `Change_dnsmasq stop` removes the managed `port=0` directive, then the old path immediately restarted DNSMasq while SmartDNS still owned TCP/UDP 53. The repository's `restart_dhcpd()` is synchronous and verifies stop/start postconditions, so this was a real bind conflict, not a fire-and-forget command.
- Split the reload ordering by saved port: non-53 modes retain the existing reload-before-stop sequence so DNSMasq can still reach its SmartDNS upstream; port-53 mode removes the resolver override and firewall rules, verifies SmartDNS process state, stops it to release the socket, then restarts DNSMasq. If that restart fails, the previous SmartDNS instance is restored only if it was running before handoff, and the durable saved-state file remains for retry. Unknown process state aborts before stopping either service.
- Added `smartdns_dnsmasq_port53_stop_order.sh` with six cases: non-53 ordering, 53 handoff ordering, restore after restart failure, no resurrection of an already-absent daemon, fail-closed unknown process inventory, and non-53 failure retaining the live daemon. Local isolated shell fixture regression PASS; repository-wide SmartDNS Actions are pending on this commit.
- Parent USB/clock baseline `aa3a4aa`: exact Storage #46213065726, Process inventory #46213065734, AI docs #46213065708 and NVRAM audit #46213065746 PASS. Its exact XY-C1 Firmware Validation #46213065707 was still IN_PROGRESS at last poll. Earlier PID 1 clock commit `e38e64e` completed XY-C1 Build, TRX verification and artifact upload successfully; no physical-router L4 claim.

## First action for the next GPT

1. Inspect exact-SHA DNSMasq/SmartDNS lifecycle Actions and XY-C1 Build/TRX/artifact for this port-53 fix. Read the first causal job log if any check fails.
2. Recheck XY-C1 run #46213065707 for parent `aa3a4aa`; its host Storage, Process, AI and NVRAM gates already passed.
3. Continue another bounded stability/security defect after these checks; do not repeat the completed PPPoE, PID 1 clock, or USB sysfs slices. Keep backup frozen and use atomic complete trees with expected-SHA non-force updates.

## Session boundary

Startup recovery is complete and must not be repeated. Port-53 stop ordering is changed only for the saved SmartDNS port-53 handoff; non-53 reload behavior remains unchanged. New exact-SHA Actions are pending. Physical-router L4 remains unverified.

---

## 2026-11-29 — Enforce USB root-port identity boundaries

- Parent main SHA: `69521c463e6d7172dc4e07b2542e4412a34e5f0b`; archival backup remains `72f4f157a084f8184b9597ca5bf334b8080e5807`.
- Review of the newly added USB binding scan found that it still used an unbounded string-prefix comparison. A scan entry for `1-10:1.0` could be misclassified as a descendant of root port `1-1`; USB topology identifiers are hierarchical, so only exact, dot-descendant, or interface-colon boundaries may match.
- Added `usb_port_module_usage_port_matches()` and expanded the regression to verify that `1-1.3:1.0` / `1-1:1.0` match while `1-10:1.0` / `1-11.2:1.0` do not. The GNU89 `-Wall -Wextra -Werror` ASan/UBSan standalone harness passed. The prior incomplete-scan tri-state behavior remains unchanged.
- Exact-SHA Actions for parent USB fix `69521c4` have appeared: USB storage #46212952355 queued, XY-C1 #46212952430 queued, Process lifecycle #46212952306 in progress, AI docs #46212952363 in progress at the last poll. Previous clock commit XY-C1 #46212574710 remains in progress. Recheck both SHAs; no firmware L3 claim yet.

## First action for the next GPT

1. Inspect exact-SHA Storage hotplug, Process lifecycle, AI docs, and XY-C1 Build/TRX/artifact runs for this boundary follow-up; also finish XY-C1 run #46212574710 for parent clock commit `e38e64e`.
2. If any check fails, inspect first causal job log and repair the regression without weakening assertions.
3. Continue another independent stability/security slice once those test outcomes are known; keep backup frozen and use full-tree atomic commits with expected-SHA non-force main updates.

## Session boundary

Startup recovery remains complete. USB unplug inventory now distinguishes complete absence from incomplete sysfs scans and also enforces actual USB port-token boundaries. No target firmware L3 or physical-router L4 is claimed until exact-SHA build/TRX/artifact and hardware results respectively.

---

## 2026-11-29 — Preserve USB printer services on incomplete sysfs binding scans

- Parent main SHA: `e38e64eb4cfe02bd9db1506cd50f056cf60dc8d4`; archival backup remains `72f4f157a084f8184b9597ca5bf334b8080e5807`.
- Found a false-negative unplug path: `usb_port_module_used()` returned `0` for every `opendir()` failure and ignored `readdir()`/ `closedir()` errors. The deferred printer-unplug handler interpreted an inaccessible or incomplete sysfs inventory as “no printers remain”, stopped shared spoolers, and acknowledged the event even when other printers could still be bound.
- Added a checked tri-state sysfs directory policy: complete match => used, complete no-match or absent module directory (`ENOENT`) => unused, any other open/read/close/path/input failure => UNKNOWN. The wrapper restores errno after logging. Deferred unplug now leaves spoolers running and retains the durable event for retry when the scan is UNKNOWN. Module path components and snprintf length are checked.
- Added nine host regression cases covering match/no-match, absent module, permission denied, partial readdir failure, close failure, ENOTDIR, invalid/path-long module names, and invalid arguments. Local GNU89 `-Wall -Wextra -Werror` ASan/UBSan test executed successfully in an isolated host harness. Storage hotplug CI and XY-C1 firmware path filters include the source/header/test.
- Parent clock fix `e38e64e` validation: exact-SHA Process lifecycle regression #46212574836 PASS (includes the PID 1 clock regression), AI docs #46212574803 PASS, Storage hotplug #46212574805 PASS, NVRAM audit #46212574712 PASS, and the additional Process/HTTPD/PID1/watchdog/DNS/firewall/timezone/modem checks all PASS. XY-C1 firmware Build run #46212574710 remained IN_PROGRESS; its Build/TRX/artifact L3 gate is still pending.

## First action for the next GPT

1. Check exact-head Storage hotplug regression, Process lifecycle regression, AI docs, and XY-C1 firmware Build/TRX/artifact for this USB tri-state commit. Resolve any failed job using its first causal log.
2. Also recheck XY-C1 run #46212574710 for clock commit `e38e64e`; its host Process/PID1 regressions already passed, but target Build/TRX/artifact was pending at this handoff.
3. Continue another bounded stability/security defect; do not repeat the closed PID1 clock or PPPoE slices. Keep the archival backup frozen and use atomic complete trees with expected-SHA non-force main updates.

## Session boundary

Startup recovery is complete. PID 1 clock error propagation is committed as `e38e64eb4cfe02bd9db1506cd50f056cf60dc8d4`; its exact-SHA Process regression passed, while target firmware L3 awaits XY-C1 Build/TRX/artifact. This USB follow-up is a separate main-only change; no physical-router L4 claim.

---

## 2026-11-29 — Propagate PID 1 early clock initialization errors

- Parent main SHA: `17a74d34249ac1f55f7f0ca3bf33a0dcf589962b`; frozen backup remains `72f4f157a084f8184b9597ca5bf334b8080e5807`.
- Confirmed an early-boot fault path in `init_time()`: return values from `time()`, `localtime_r()`, `mktime()` and `stime()` were ignored. A failed `localtime_r()` left stack `struct tm` uninitialized before `mktime()`; failed clock writes were silently treated as success, potentially leaving invalid wall time that breaks time-sensitive TLS/authentication.
- Added injectable checked clock policy: validates callback/year inputs, keeps a valid RTC clock when `USE_RTC_HCTOSYS` is configured, checks conversion and set operations, and returns the original errno or deterministic `EIO/EOVERFLOW`. `init_time()` logs/returns its status. PID 1 preserves that first early status while still attempting independent sysctl setup and passes the result through existing READY/DEGRADED aggregation; fatal device/NVRAM/signal gates remain unchanged.
- Added GNU89 ASan/UBSan regression for RTC preservation, fallback normalization, read/localtime/mktime/stime failures, errno fallbacks, `time_t -1` with clear errno, and invalid callback/year inputs. Wired test/source-order contracts into Process Actions and the production header into XY-C1 path filters. No local checkout is available, so local execution is NOT RUN; exact-head Process/AI/XY-C1 Actions are required.
- The parent AliDDNS fix on `17a74d3` was independently verified: Process #46212314153, AliDDNS #46212314166, HTTPD #46212314198 and AI docs #46212314124 PASS; XY-C1 #46212314159 is still IN_PROGRESS at handoff. This clock commit is based on that main head and preserves those changes.

## First action for the next GPT

1. Inspect exact-head Process lifecycle, AI docs, and XY-C1 Build/TRX/artifact for the clock commit. If a check fails, read the first causal log and correct the real defect.
2. Continue another bounded P1 startup-result propagation or stability/security defect with regression and exact-SHA CI; do not repeat the closed PPPoE/clock audits.
3. Keep backup `72f4f157a084f8184b9597ca5bf334b8080e5807` frozen; use complete atomic trees and expected-SHA non-force updates on main only.

## Session boundary

Startup recovery is complete and must not be repeated. This commit changes shipped PID 1 `init.c` and adds `pid1_clock_policy.h`; XY-C1 L3 is pending until this exact SHA's Build, TRX verification and artifact upload all pass. Physical-router L4 remains unverified.

---

## 2026-11-29 — Propagate AliDDNS failure-state persistence errors

- Parent main SHA: `6589ad6227bf9c845d272e1e4014953b56e46b57`; frozen backup remains `72f4f157a084f8184b9597ca5bf334b8080e5807`.
- Parent exact-head Process inventory/lifecycle #46212010518 PASS and AI handoff documentation #46212010540 PASS. Production XY-C1 firmware SHA `d0c76a0ee43526eea15d30021b109e054720ad77` has Build, TRX verification and artifact upload PASS; this AliDDNS change is independent and has its own shell/API regression gate.
- Found an AliDDNS failure-path defect: `aliddns_update_failed()` used unchecked raw `nvram set aliddns_last_act=...`, always returned generic 1, and its six callers discarded its result with `return 1`. If failure-status persistence itself failed, the UI could retain stale state and the actual NVRAM error was hidden. It now uses `aliddns_nvram_write_checked`, logs the persistence error, returns the exact NVRAM status, and all six callers propagate that status while preserving generic 1 when the status write succeeds.
- Added shell fault injection: an injected lookup failure plus `aliddns_last_act` NVRAM status 37 must return 37 and emit both the low-level and contextual error logs. The Python source contract checks the helper and all six caller returns.
- No local device/runtime claim. Exact-head AliDDNS API/shell Action is required for this slice.

## First action for the next GPT

1. Inspect the exact-head AliDDNS shell/API regression and integration contract; repair any failure at its cause.
2. Continue the P1 RC startup-result propagation queue with a bounded independent defect and regression.
3. Keep the frozen backup untouched; main-only complete-tree commits with expected-SHA non-force updates. Preserve exact SHA CI boundaries.

## Session boundary

Continue on `main`; startup recovery is complete and must not be repeated.

---

## 2026-11-29 — Correct PPPoE checker regex escaping

- Parent main SHA: `ecc229d305e0642e9ed79fcb09b581434fd4825e`; frozen backup remains `72f4f157a084f8184b9597ca5bf334b8080e5807`.
- Immediate review of the previous checker patch found its Python raw-regex pattern contained doubled backslashes, so it would match literal backslash sequences rather than whitespace. Corrected the pattern to use single regex escapes (`\s`, `\(`, `\)`) while retaining strict two-argument/call-terminator matching. This is a checker-only correction; production source is unchanged.
- Exact-head Process #46211968570 and AI handoff #46211968516 were IN_PROGRESS on parent SHA at the time of this correction. No local execution is available. Check exact-head push Actions for this commit before closing the PPPoE contract repair.
 
## First action for the next GPT

1. Inspect exact-head Process lifecycle and AI documentation runs for this regex correction. Read the first causal log if either fails; keep the two-argument call contract strict.
2. Continue the P1 RC startup-result propagation queue with a bounded defect from an independent service/module, plus regression and source-contract integration.
3. Preserve frozen backup; main-only atomic tree commits and non-force expected-SHA updates.

## Session boundary

Do not repeat startup recovery. The PPPoE product-source L3 boundary remains `d0c76a0ee43526eea15d30021b109e054720ad77` (Build/TRX/artifact PASS); this commit only changes the checker and project records. No L4 hardware validation is claimed.

---

## 2026-11-29 — Make PPPoE readiness contract formatting-independent

- Parent main SHA: `4ef2e05477cd039f489e80241cdb103731b8be57`; frozen backup remains `72f4f157a084f8184b9597ca5bf334b8080e5807`.
- Exact-head Process lifecycle run #46211802387 FAILED at `scripts/check_process_lifecycle_integration.py:667`. All preceding lifecycle, process-inventory, shell and host regression steps passed. The checker expected the two-argument `pppoe_relay_confirm_started(start_status, launch_errno)` call on one physical line, while production `net.c` correctly formats the second argument on the next line. Replaced the brittle substring match with a whitespace-tolerant regular expression; both arguments and the terminating call remain mandatory. No production C behavior changed.
- Exact-head AI handoff run #46211802360 PASS on parent SHA. XY-C1 production SHA `d0c76a0ee43526eea15d30021b109e054720ad77` run #46211092445 completed successfully, including Build XY-C1, TRX verification and artifact upload. That L3 evidence is for the `d0c76a0` product-source SHA only; this checker/doc-only correction changes no firmware input. No physical hardware L4 claim.
- This correction has not been executed locally because no checkout is available. Exact-head Process and AI Actions for the resulting commit must be inspected.

## First action for the next GPT

1. Inspect exact-head Process lifecycle and AI handoff push runs for this correction. If Process fails, read the first causal job log and repair the specific contract/test defect without weakening coverage.
2. Continue the P1 repository-wide RC startup-result propagation queue, selecting one bounded service/module outside the already completed PPPoE checker slice; add/execute its regression and source contract before committing.
3. Keep the backup frozen; only develop on `main`, with complete atomic trees and expected-SHA non-force updates.

## Session boundary

Startup recovery is complete and must not be repeated. Live main is fetched before every write; the active product-source L3 boundary remains `d0c76a0ee43526eea15d30021b109e054720ad77`, not the checker-only descendant.
 
---

## 2026-11-29 — Restore Process integration and AI log gates

- Parent main SHA: `775507fbeb3ea4e0ed45a8378a0906a5aeb35756`; frozen backup remains `72f4f157a084f8184b9597ca5bf334b8080e5807`.
- Process lifecycle run #46211253269 failed only at the aggregate source checker: it still expected the old one-argument `pppoe_relay_confirm_started(start_status)` call. The production caller now passes `launch_errno`; all preceding scanner, storage and lifecycle tests completed successfully. Updated the exact assertion to match the two-argument implementation.
- AI documentation run #46211253289 failed because `dev_log.md` had accumulated 235 dated entries, exceeding the 119-entry ceiling. Per the batch-of-100 policy, this checkpoint archives the oldest 200 complete records into parts 042 and 043, preserving their original record bodies and chronological order; the root keeps its newest 35 records plus this checkpoint (36 total).
- XY-C1 production validation #46211092445 is scoped to the PPPoE production SHA `d0c76a0ee43526eea15d30021b109e054720ad77`; at last observation Build was still running and TRX/artifact steps were pending. No firmware-pass claim is made.

## First action for the next GPT

1. Check the exact-head Process lifecycle source checker and AI handoff documentation run after this commit; fix only any remaining concrete failure.
2. Check XY-C1 Build, TRX verification and artifact upload for production SHA `d0c76a0...`; do not transfer its result to another source SHA.
3. Continue an independent source-level stability/security fix while unrelated Actions are pending. Keep the backup frozen and use complete trees plus expected-SHA non-force updates.

## Session boundary

Continue on `main`; startup recovery is complete and must not be repeated.

---

## 2026-11-29 — Repair PPPoE rollback integration checker

- Parent main SHA: `d0c76a0ee43526eea15d30021b109e054720ad77`; frozen backup remains `72f4f157a084f8184b9597ca5bf334b8080e5807`.
- Exact-parent Process lifecycle regression #46211092408 FAILED only at the aggregate Python integration checker: it hard-coded the pre-change one-argument signature for `pppoe_relay_confirm_started(int launch_status)` and expected the removed `return wait_status;` path. The dedicated PPPoE policy regression and its new production-caller source contract both PASS; the dozens of earlier process/lifecycle tests also PASS. This correction uses the existing C-aware function extractor, asserts the new two-argument signature, rollback flow and identity-validated stop callback, and removes the obsolete expectations.
- Exact-parent Process inventory job #46211092452 PASS; AI handoff #46211092456 PASS; DNSMasq lifecycle #46211092407 PASS. XY-C1 #46211092445 has passed the PPPoE-MWAN changed-input contract and was still building; TRX validation/artifact upload had not yet run. WAN route, WAN DHCP, firewall, NVRAM, HTTPD and USB-storage workflows were still in progress at the last poll.
- The PPPoE production rollback state machine remains unchanged in this checker-only slice. New exact-head Process integration/CI and exact-source XY-C1 Build/TRX/artifact outcomes are still required.

## First action for the next GPT

1. Check the exact-head Process integration checker and full lifecycle job after this correction; repair any remaining stale contract at its cause.
2. Verify the in-progress XY-C1 Build, then TRX validation and artifact upload for the production `net.c` SHA `d0c76a0...`; do not mark L3 until all exact-source stages pass.
3. Continue a separate proven stability/security fix while any independent Actions remain pending; retain the frozen backup and non-force expected-SHA tree commits.

## Session boundary

Continue on `main`; startup recovery is complete and must not be repeated.
---

## 2026-11-29 — Retry interrupted BusyBox procfs directory reads

- Parent main SHA: `91e45d261131fd527ae48393c8fc29acd37253b1`; frozen backup remains `72f4f157a084f8184b9597ca5bf334b8080e5807`.
- Parent exact-head BusyBox procps stat/I/O regression #46210353541 PASS. Process lifecycle #46210353581 had its BusyBox open/read policy test step PASS and was finishing post-checkout; Process inventory #46210353523, AI docs #46210353527, NVRAM audit #46210353531, USB storage #46210353553 and XY-C1 #46210353513 were still IN_PROGRESS.
- Found a second reliability gap in BusyBox 1.24's procps enumerator: direct `readdir()` on `/proc` (and optional task directories) treated signal-interrupted reads as EOF and could return partial process results. Added bounded eight-interruption readdir retries, explicit EOF/error distinction, errno preservation across scanner cleanup, and made `find_pid_by_name()` discard its partial PID list on a terminal enumeration error. Fault-injection covers retry recovery, retry exhaustion, EIO propagation, clean EOF errno reset and invalid callbacks. The Process workflow checks both directory-stream call sites and the fail-closed PID-list gate.
- This supplements the preceding open-retry fix; exact-head Process and XY-C1 Build/TRX/artifact for the new combined source SHA remain required. No target build or router L4 claim yet.

## First action for the next GPT

1. Check the exact-head BusyBox procps readdir/open tests and the shared process open/close fault-injection tests; correct any actual failure.
2. Verify XY-C1 Build, TRX and artifact upload on the exact production SHA; do not transfer the parent SHA's results.
3. Continue one independent verified cross-subsystem fix, keep the backup frozen, and commit complete trees with expected-SHA non-force updates.

## Session boundary

Continue on `main`; do not repeat startup recovery.
---

## 2026-11-29 — Exercise cyclic FT hash-chain corruption bounds

- Parent main SHA: `5acc4530ecb025d4cd318a1d7075ad17a6e503d4`. On this SHA, IAPP lifecycle #46208422805 and AI handoff #46208422767 passed; process inventory #46208422747 passed. XY-C1 firmware #46208422743, NVRAM #46208422741 and Process fail-closed #46208422762 were still running at last poll. Full state: Process lifecycle inventory - 5acc4530ecb025d4cd318a1d7075ad17a6e503d4 #46208422747: success; XY-C1 Firmware Validation #46208422743: in_progress; NVRAM transaction boundary audit #46208422741: in_progress; Process inventory and lifecycle fail-closed regression #46208422762: in_progress; Ralink IAPP daemon firewall lifecycle regression #46208422805: success; AI handoff documentation contract #46208422767: success.
- Extended the real helper regression with a deliberately cyclic two-node bucket. Both bounded append and bounded unlink must refuse a missing target within the supplied capacity and preserve all links; this protects the daemon against an accidental/corrupt cycle becoming a CPU hang.
- The IAPP workflow already compiles and runs this test under GNU89 with ASan/UBSan; the source checker now requires the cycle case. This follow-up changes tests/checker/docs only, not shipped C behavior.
- Exact-head IAPP and AI checks for THIS COMMIT pending. No router/hardware L4 claim.

## First action for the next GPT

1. Inspect exact-head IAPP host/ASan/UBSan and XY-C1 MIPS optional-event-log jobs; then verify exact-head firmware Build/TRX/artifact because the previous source commit changed product C.
2. Check whether the parent XY-C1/NVRAM/Process jobs finished, but do not treat their results as this test-only descendant's direct evidence unless they are explicitly attached to the descendant SHA.
3. Continue with the next concrete P1 stability/security defect in a different subsystem and keep the backup frozen.

## Session boundary

Continue on `main` only; use atomic tree/commit and expected-SHA non-force updates.

---

## 2026-11-29 — Preserve FT station identity when the client cache is full

- Parent main SHA: `dfd9ae2477c432df16ff88047b7d0b3f936fb429`. The current QMI follow-up is green: USB modem run #46207711529 and AI handoff run #46207711526 passed on exact SHA `dfd9ae2...`. IAPP baseline run #46169864077 passed on `a3d886a...`, including the Linux lifecycle/source-contract job and optional XY-C1 MIPS event-log compile; the IAPP code is unchanged between that baseline and this parent.
- Found a concrete cache/notification ordering defect in `IAPP_SIG_Process()`: FT association and reassociation ignored the nullable return from `mt_iapp_ft_client_insert()`. When the fixed FT table was full or inconsistent, the daemon still sent ADD/MOVE notifications and L2 updates despite having no local station-to-radio mapping. Subsequent FT key requests could not resolve the station's interface. Both event paths now return failure before peer/L2 publication when identity cannot be recorded.
- Added an ASan/UBSan GNU89 regression for full-table exhaustion, stale-link clearing, bounded hash append, and unlink integrity. The IAPP source contract pins the null-return gate before both outgoing notification and L2 update paths.
- Exact-head IAPP + XY-C1 verification for THIS COMMIT is pending. Physical 11r roaming and multi-AP hardware L4 remain NOT VERIFIED.

## First action for the next GPT

1. Inspect exact-head IAPP lifecycle/source-contract and optional XY-C1 MIPS event-log compile for THIS COMMIT; fix any actual failure without relaxing cache-before-notify ordering.
2. Inspect exact-head XY-C1 firmware Build/TRX/artifact checks, because this commit changes shipped IAPP source. Do not inherit parent green runs.
3. Continue the next cross-subsystem high-severity stability/security defect. Preserve the frozen backup and keep source commits atomic.

## Session boundary

Continue on `main` only; preserve the backup branch unchanged. Use a complete Git tree and expected-SHA non-force main update.

---

## 2026-11-29 — Repair QMI owner-reservation check scope

- Parent main SHA: `f21ac401d0f48ab22eaaefd0e36636e2269dcf12`. Exact-head USB run `#46207571317` failed at the final "Verify QMI client IDs are only kept after atomic publication" Python contract step with `NameError: name 'qmi_control_function' is not defined`; the new C/GNU89 ASan/UBSan regression binary step passed. AI handoff run `#46207571331` passed. Other parent run states at inspection: AI handoff documentation contract#46207571331=success; USB modem WDM/NDIS physical identity stability#46207571317=failure.
- The previous repair changed the identifier but did not notice that `qmi_control_function` is defined in a different workflow step (separate Python process). The failing step now extracts `qmi_control_function` itself and computes its own `qmi_start_at` before checking owner-marker absence and owner retirement order. Assertions remain strict; no production source or test logic weakened.
- Exact-head USB and AI checks for THIS FIX must be inspected. Firmware build/TRX/artifact status for the relevant production-source SHA must also be checked independently.

## First action for the next GPT

1. Inspect exact-head USB #462 (new run) and AI handoff; ensure the C/ASan/UBSan test and full source checker both pass.
2. Check the matching XY-C1 build, TRX and artifact runs; do not transfer parent PASS/PENDING results.
3. Continue with a fresh cross-subsystem stability/security defect from the roadmap after the QMI CI contract is green. Frozen backup remains unchanged.

## Session boundary

Work on `main` only; preserve backup unchanged. Use atomic Git trees/commits and non-force expected-SHA ref updates.

---

## 2026-11-29 — Repair USB source-contract checker for QMI start-reservation guard

- Parent main SHA: `31631a7f8120d8afd61da94d43c44f85b8ce6b52`. The exact-head USB Actions run `#46207458057` failed only in the final Python source-contract step: `NameError: name 'qmi_control' is not defined`. The GNU89 modem identity/metadata regression step, which executes the newly added QMI teardown/interleaving/pending-start filesystem tests, completed successfully. Other exact-head runs at this check: AI handoff documentation contract#46207458047=success; Process lifecycle inventory - 31631a7f8120d8afd61da94d43c44f85b8ce6b52#46207458039=success; USB modem WDM/NDIS physical identity stability#46207458057=failure; XY-C1 Firmware Validation#46207458133=in_progress; NVRAM transaction boundary audit#46207458194=in_progress; HTTPD Authentication and Security Regression#46207458046=success.
- Root cause: the checker had already named the extracted function `qmi_control_function`; the newly added owner-reservation source assertion referenced the nonexistent local name `qmi_control`. Fixed both references without changing production code or weakening ordering checks.
- Exact-head Actions for THIS FIX must be inspected before treating the QMI test slice as verified. The parent's XY-C1 run was still in progress at last poll; do not attribute parent results to this fix.

## First action for the next GPT

1. Inspect exact-head USB modem and AI handoff Actions for THIS FIX; confirm the Python source contract passes and that all C/ASan/UBSan regression steps remain green.
2. Inspect exact-head XY-C1 build, TRX check and artifact upload. Parent run `#46207458133` is not evidence for this fix.
3. Continue a separate cross-subsystem stability/security issue from the roadmap after exact-SHA results; keep the backup branch frozen.

## Session boundary

Continue on `main` only. No force pushes. Use complete multi-file Git trees and expected-SHA ref updates for atomic commits.

---

## 2026-11-29 — Verify pending QMI start preserves rollback identity

- Parent main SHA: `f955244fbba32ba8ef076048cd118ccae4c8d6f7`. Exact-head Actions at start of this slice: XY-C1 Firmware Validation#46207361169=in_progress; NVRAM transaction boundary audit#46207361139=in_progress; AI handoff documentation contract#46207361187=success; USB modem WDM/NDIS physical identity stability#46207361164=success; Process lifecycle inventory - f955244fbba32ba8ef076048cd118ccae4c8d6f7#46207361123=success; HTTPD Authentication and Security Regression#46207361142=success; do not attribute them to this commit.
- Added an on-disk ambiguous-start regression using the production `modem_qmi_status_file_publish_pending()` and strict status reader. It proves a pending nonnumeric PDH keeps the saved WDS CID and USB owner, makes the failed start require rollback, and remains retryable with the same CID when rollback stop fails. The test also pins the dispatcher rule that an owner reservation is retired only after both markers are positively absent.
- Extended the USB workflow contract to assert the production pending-marker → uqmi request → PDH read → ambiguity classification → rollback ordering and the marker-gated owner retirement.
- Exact-head USB/AI/XY-C1 Actions for THIS COMMIT are pending; no local host or hardware result is claimed.

## First action for the next GPT

1. Inspect exact-head USB modem and AI handoff Actions for THIS COMMIT; repair any compile, ASan/UBSan, or source-contract failure at the causal step.
2. Inspect exact-head XY-C1 firmware build, TRX validation and artifact upload. If pending, continue independent security work rather than waiting.
3. Audit the ALIDDNS API transport / CA bootstrap security issue noted in the closed PR and roadmap. Compare main directly, identify any still-live AccessKeySecret exposure through OpenSSL `-hmac` argv or insecure CA bootstrap state, and make a source-level fix with a regression if confirmed. Keep the frozen backup unchanged.

## Session boundary

Continue on `main` only; preserve backup branch unchanged. Record exact SHAs and results, not inherited branch or parent status.

---

## 2026-11-29 — Exercise interleaved two-modem WDM ADD/REMOVE ownership

- Parent main SHA: `1a2439af8ebe6d5a76dfccd7cae0924e492407df`. Exact-head Actions at the start of this slice: NVRAM transaction boundary audit#46207183471=in_progress; USB modem WDM/NDIS physical identity stability#46207183499=success; AI handoff documentation contract#46207183505=success; Process lifecycle inventory - 1a2439af8ebe6d5a76dfccd7cae0924e492407df#46207183485=success; HTTPD Authentication and Security Regression#46207183487=success; XY-C1 Firmware Validation#46207183474=success. Do not transfer those parent results to this commit.
- Added an on-disk two-device interleaving regression: same-owner WDM ADD and REMOVE while PDH exists preserve the CID; foreign-device ADD/REMOVE are rejected by owner arbitration; foreign REMOVE remains rejected after PDH is absent; only the exact physical owner's REMOVE may clear the stale CID and retire the owner after both markers read as absent.
- Extended the USB workflow to execute the interleaving test and assert that production WDM hotplug uses the shared lock, then re-reads both markers before removing the owner.
- Host test/CI for this commit is pending. No local test or router/hardware result is claimed.

## First action for the next GPT

1. Inspect exact-head USB modem and AI handoff Actions for THIS COMMIT; fix the first causal regression or contract failure.
2. Check XY-C1 build, TRX and artifact on this exact source SHA; parent results are not inherited. If still running, continue independent work.
3. Extend QMI start rollback and WDM ADD/REMOVE races using state transitions that prove ambiguous-start CID/PDH/owner markers remain recoverable. Physical multi-modem/hub and real uqmi hardware validation remain NOT VERIFIED.

## Session boundary

Continue on `main` only; preserve the frozen backup branch unchanged. Inspect exact-SHA Actions, complete a safe slice, and keep the next task precise.

---

## 2026-11-29 — Add on-disk QMI teardown retry-state regression

- Parent main SHA: `0484a170307ced6e1ba7dbc775d44525fe0217a0`. The prior fork/flock regression is verified on this parent: AI handoff documentation contract#46206768767=success; Process lifecycle inventory - 0484a170307ced6e1ba7dbc775d44525fe0217a0#46206767958=success; USB modem WDM/NDIS physical identity stability#46206768037=success; HTTPD Authentication and Security Regression#46206768002=success; XY-C1 Firmware Validation#46206768172=success; NVRAM transaction boundary audit#46206768115=success. The two-device owner-preflight parent `d0a9ab1...` had its exact-head USB, AI, Process, HTTPD, NVRAM and XY-C1 checks PASS.
- Added a filesystem-backed GNU89 regression using the actual QMI status-file reader and persisted owner-file helper. It models stop-network failure, PDH unlink failure, client-ID release failure, client-ID marker unlink failure, a surviving marker that blocks owner removal, and the fully successful cleanup case. Failed stages prove the saved WDS CID and physical owner remain readable for retry; a retry after PDH removal still selects the same persisted CID.
- Extended the USB workflow contract to pin the regression invocation and the production stop → PDH unlink → CID release → CID unlink → positive marker-absence → owner removal order.
- No local host execution or target build is claimed. Exact-head USB/AI/XY-C1 Actions for THIS COMMIT must be inspected; L3/L4 remain unverified.

## First action for the next GPT

1. Inspect exact-head USB modem and AI handoff Actions for THIS COMMIT; repair any first causal failure without weakening the retention checks.
2. Inspect exact-head XY-C1 and NVRAM runs when useful. The parent's NVRAM/XY-C1 runs must not be attributed to this commit.
3. Continue executable interleaved WDM ADD/REMOVE and QMI start/stop coverage, especially failure rollback and marker retention; then trigger and inspect XY-C1 firmware/TRX/artifact validation on the resulting production-source SHA. Physical multi-modem/hub and real uqmi L4 remain NOT VERIFIED.

## Session boundary

Continue only on `main`; preserve the frozen backup unchanged. Finish the current safe slice, inspect exact-SHA Actions and leave the exact next action before context exhaustion.

---

## 2026-11-29 — Add cross-process QMI flock serialization regression

- Parent main SHA: `d0a9ab1ba74fd62ab877595dccc447da80115b47`. The preceding owner-arbitration filesystem regression is committed as `d0a9ab1ba74fd62ab877595dccc447da80115b47`; inspect its exact-SHA Actions before treating the new test as verified.
- Extended the GNU89 node-file regression to fork a competing process against the real `modem_qmi_session_lock_acquire()` lock file. The child first proves nonblocking exclusive flock is denied while the parent owns the helper lock, then blocks on exclusive flock; the parent proves no acquisition notification arrives before unlock and that the child acquires afterward. This tests actual cross-process serialization, not only the policy predicate.
- The USB workflow source contract pins the test's invocation and both lock acquisition modes. No local test run or target build is claimed.

## First action for the next GPT

1. Inspect exact-head USB/AI Actions for this lock-contention regression. Fix compile/test/source-contract failures at the causal step.
2. Inspect exact-SHA Actions for parent `d0a9ab1...` if not already complete; the two-device filesystem preflight test must pass before extending further.
3. Continue with a rollback-retention regression that simulates failed stop/PDH/CID cleanup and proves saved physical owner and WDS CID markers remain available for retry. Then rerun XY-C1 build/TRX/artifact checks on the current source SHA.

## Session boundary

Before context exhaustion, finish a bounded source slice, commit atomically, inspect exact-SHA Actions and leave the exact next task. Continue on `main`; preserve the frozen backup and never force-push.

---

## 2026-11-29 — Add executable two-device persisted QMI-owner regression

- Parent main SHA: `5b8b88ec4b7635b9fac0dfbbbeb9a5855898212a`. The escaped-newline correction `5b8b88ec4b7635b9fac0dfbbbeb9a5855898212a` is verified: USB modem #46206333013 PASS and AI handoff #46206332987 PASS, both on that exact SHA.
- Extended the GNU89 filesystem regression to write/read real owner metadata and exercise `modem_qmi_owner_session_preflight()` for two distinct physical identities. It verifies active CID/PDH ownership rejects the other modem (EXDEV), an ownerless legacy marker fails closed (EIO), unreadable/malformed owner records are rejected, and a different modem can claim only after both global markers are confirmed absent.
- The USB workflow now asserts this integration test is registered. No local test run is claimed; the exact-head Actions for this test commit must run it.
- XY-C1 run #46205901306 remains IN_PROGRESS on ancestor source `37ea1d49a8bb70c488b23bd385cd987d06f2b6b6`, currently stuck at the `Cross-build XY-C1 firmware` job; its result is not inherited by this commit. Process inventory #46205901253 PASS only on that same ancestor SHA. L3 is not claimed; physical multi-modem/QMI L4 remains unverified.

## First action for the next GPT

1. Inspect exact-head USB and AI Actions for this two-device regression; diagnose any C compile/assertion or source-contract failure.
2. Keep checking XY-C1 #46205901306 at its own `37ea1d4...` SHA for actual build completion, TRX check and artifact upload; do other source work rather than waiting.
3. Add executable lock/transition coverage for rollback retention and interleaved WDM ADD/REMOVE, then trigger XY-C1 build/TRX/artifact validation on the updated source SHA.

## Session boundary

Before context exhaustion, finish a safe slice, commit atomically, inspect exact-SHA Actions and leave the precise first task here. Continue on `main`; keep the backup branch read-only and never force-push.

---

## 2026-11-29 — Fix escaped newline in USB QMI helper-boundary contract

- Parent main SHA: `76cacdab09b051b67e380be809a6334d58adf5d7`. Exact USB run #46206136901 failed at source-contract step 32 with `ValueError: substring not found`; the preceding 31 test and source-contract steps passed. The stop-helper boundary strings had double-escaped newlines, so Python searched for literal backslash+n instead of the actual C source newlines.
- Corrected both search strings to a single Python newline escape. Production source is unchanged.
- Exact `76cacda...`: USB #46206136901 FAIL at the malformed boundary lookup; AI handoff #46206136814 PASS. The separate XY-C1 run #46205901306 remains IN_PROGRESS on ancestor source `37ea1d4...`: its 37 preparatory steps passed and `Build XY-C1` is still running; TRX verification and artifact upload are pending. Process inventory #46205901253 PASS on `37ea1d4...`. No L3 result or hardware L4 is claimed.
- This checker correction has not yet run.

## First action for the next GPT

1. Inspect exact-head USB and AI Actions for the newline-search correction; fix the first causal failure if the source-contract block reveals another stale assertion.
2. Recheck XY-C1 #46205901306 through completed firmware build, TRX validation and artifact upload; keep its `37ea1d4...` source SHA as the verification boundary.
3. With USB source contracts green, add executable persisted-owner integration tests for two physical USB identities, lock contention/serialization, interleaved WDM add/remove, and rollback retention. Then run XY-C1 validation on the current integrated source SHA.

## Session boundary

Before context exhaustion, finish a safe source slice, commit atomically, inspect exact-SHA Actions and leave the precise first task here. Continue on `main`; keep the backup branch read-only and never force-push.

---

## 2026-11-29 — Move USB workflow QMI stop contract to lock-held helper

- Parent main SHA: `d364dd36951d7ea0cf36b8159384af02bc473557`. Exact USB #46206018725 failed at step 32, `Verify QMI client IDs are only kept after atomic publication`; the first 31 compile/regression/source-contract steps passed. Embedded Python line 237 was stale: it still bounded the stop implementation from the public dispatcher through `mbim_control_network()`, while the stop code now lives in `qmi_control_network_stop_locked()`.
- Updated the USB workflow contract to inspect the public dispatcher separately (global lock → saved physical identity → owner preflight → owner write → start) and the dedicated lock-held stop helper for WDS CID/PDH/stop/release ordering.
- Exact SHA `d364dd3...`: USB #46206018725 FAIL only at that stale contract, AI #46206018655 PASS. Parent `37ea1d4...`: Process inventory #46205901253 PASS; AI #46205901269 and Firewall #46205901268 PASS; XY-C1 #46205901306 reached the actual `Build XY-C1` stage after 37 preceding steps passed, but was still running at last inspection. USB #46205901285 failed earlier at the private credential checker, which was updated in `d364dd3...`; this source-tree checker failure is separate.
- This workflow contract correction has not run yet. The source build on `37ea1d4...` may reach L3, but its exact result must be verified before any claim; no physical QMI/hub L4 is claimed.

## First action for the next GPT

1. Inspect exact-head USB Actions for the workflow-contract correction. Check the pending XY-C1 run on `37ea1d4...` through build, TRX and artifact upload; retain the SHA boundary in any L3 statement.
2. Verify Process inventory and XY-C1 on the checker-updated source SHA after their relevant workflows are retriggered. Diagnose the first real compile or regression failure rather than stopping at source-contract updates.
3. Add executable QMI owner/lock integration regressions for two physical devices, lock serialization, rollback retention and interleaved WDM add/remove.

## Session boundary

Before context exhaustion, finish a safe slice, commit atomically, inspect exact-SHA Actions and leave an actionable first task here. Continue on `main`; the backup remains read-only and no force push is permitted.

---

## 2026-11-29 — Align private-credentials checker with serialized QMI dispatcher

- Parent main SHA: `37ea1d49a8bb70c488b23bd385cd987d06f2b6b6`. Exact USB #46205901285 failed at step 20 (`Verify QMI modem credentials never enter process arguments`), after the private credential parser, staging integration and sanitizer regressions passed. The Python traceback points to `scripts/check_uqmi_private_credentials.py:43`, which still searched for the PDH cleanup statement in public `qmi_control_network()`; that logic now resides in `qmi_control_network_stop_locked()`.
- The same checker still expected rollback to recurse through the public dispatcher (`qmi_control_network(control_node + 1, 0)`), which would deadlock under the new global flock. Updated it to assert the public lock/physical-owner gate and the already-locked stop helper, while preserving all exact WDS CID/PDH cleanup order checks in the locked helper.
- Exact SHA `37ea1d4...`: USB #46205901285 FAIL only at this stale source checker; AI #46205901269 PASS; Firewall Startup #46205901268 PASS. Process inventory #46205901253 and XY-C1 #46205901306 were still IN_PROGRESS at the last exact-SHA snapshot. No local/target test claim yet.
- This checker correction has not yet run. L3 remains unverified until XY-C1 progresses through actual firmware/TRX/artifact stages; no physical QMI L4 claim.

## First action for the next GPT

1. Inspect exact-head USB, Process inventory and XY-C1 Actions for the credential-checker correction; read first failing job logs.
2. Once shared source contracts pass, confirm XY-C1 reaches actual compilation, TRX validation and artifact upload. Then add executable multi-device owner/lock transition tests.
3. Preserve the frozen backup and keep QMI owner/marker handling fail-closed.

## Session boundary

Before context exhaustion, finish a bounded source slice, commit atomically, inspect its exact-SHA Actions and leave the precise next task here. Continue only on `main`; never force-push.

---

## 2026-11-29 — Update QMI source checker for the lock-held stop helper

- Parent main SHA: `4c08212e4d175157793415619ed5fd533c85da38`. Exact USB run #46205754332 FAILED after all 13 GNU89 and preceding WDM/NDIS source-contract steps passed; the new WDM owner/lock source contract also passed. The remaining failure was the inherited `scripts/check_modem_wan_start_status.py:1637` assertion searching for `get_qmi_handle(QMI_CLIENT_ID)` inside the public `qmi_control_network()` dispatcher. The QMI stop body was deliberately extracted into `qmi_control_network_stop_locked()`; this is a checker path mismatch, not a failed production regression.
- Updated the checker to validate the public dispatcher's lock → physical identity → owner preflight → owner persistence → start order, verify rollback calls the already-locked stop helper, and run the persisted-WDS-CID stop/cleanup assertions against `qmi_control_network_stop_locked()`.
- Exact SHA `4c08212...`: USB #46205754332 FAIL at the stale stop-body location; AI handoff #46205754326 PASS. The ancestor `06436d8...` had HTTPD #46205642725 PASS and NVRAM #46205642870 PASS, while Process inventory #46205642794 and XY-C1 #46205642768 failed at this same checker assertion. Those workflows must re-run on the new checker SHA; no firmware compile was reached on the failing XY-C1 attempt.
- This checker-only source update has not yet been tested. Hardware QMI and physical two-modem L4 remain unverified.

## First action for the next GPT

1. Inspect exact-head USB, Process inventory and XY-C1 Actions for the checker-fix SHA; also verify HTTPD/NVRAM/AI runs when triggered. Read the first causal log if any source contract remains red.
2. Once the shared checker passes, let XY-C1 reach the actual firmware/TRX/artifact stages; do not call the prior checker-only XY failure a target build failure.
3. Add an executable two-device QMI owner/lock integration regression covering interleaved start/stop/add/remove, rollback retention, owner mismatch and serialization. Keep all production ownership checks fail-closed.

## Session boundary

Before context exhaustion, finish one safe source slice, commit atomically, inspect exact-SHA Actions and leave the exact next task here. Continue on `main`; keep the backup read-only and never force-push.

---

## 2026-11-29 — Correct first integration source-contract failure

- Live source commit: `06436d802b1cb783d30d7e38c2736d07147a1ceb`. The USB modem workflow compiled and passed its GNU89 modem identity/metadata regression and earlier policy tests, then failed the WDM source contract because an inherited assertion still expected three separate per-node metadata unlink call sites. The integrated handler deliberately funnels all failure/remove paths through one shared `remove_metadata` label, so the correct invariant is at least one centralized unlink call.
- This follow-up changes only that stale source-contract count from `>= 3` to `>= 1` and removes a duplicate status-header assertion. It does not weaken production checks; owner-lock ordering, per-event fail-closed paths and metadata cleanup remain asserted.
- Exact source SHA `06436d8...`: USB run #46205642776 FAIL at the stale count assertion. All twelve preceding unit/regression steps passed, including the expanded lock inode tests and the new QMI owner cleanup policy test. Exact-head HTTPD #46205642725, XY-C1 #46205642768, NVRAM #46205642870, Process inventory #46205642794 and AI handoff #46205642764 were in progress at the last observation.
- This checker correction has not yet run. No target build or hardware test is claimed.

## First action for the next GPT

1. Inspect exact-head Actions for the checker-correction commit. Fix any newly exposed failures at their first causal assertion/job.
2. Once USB, HTTPD, Process and NVRAM host checks pass, add interleaved two-modem start/stop/add/remove and rollback-retention tests; verify XY-C1 firmware/TRX/artifact on the source SHA.
3. Preserve fail-closed handling for ownerless/malformed markers and never clear another modem's global CID. Physical QMI/WDS/hub L4 remains unverified.

## Session boundary

Before context exhaustion, commit one complete safe slice, inspect exact SHA Actions, and keep this handoff pointed at the next concrete implementation/verification task. Continue on `main`; keep the backup read-only and never force-push.

---

## 2026-11-29 — Integrate global QMI owner and lock into production paths

- Parent main SHA: `d3e1b38a883c5d1801ae4ba2d37dc8bad3496d03`; frozen backup `backup/pre-plugin-overhaul-2026-11-14` remains `72f4f157a084f8184b9597ca5bf334b8080e5807` and must remain read-only.
- This atomic source slice wires the persistent `MODEM_QMI_SESSION_LOCK_PATH` flock into QMI start/stop and WDM add/remove. The QMI wrapper reads the WDM node's saved portid+devnum and CID/PDH/owner state under lock, rejects ownerless or cross-device state, and writes fresh ownership before WDS CID allocation. Start rollback uses an already-locked stop helper to avoid recursive flock.
- Stop removes owner only after stop-network, PDH cleanup, exact CID release and positive confirmation that CID and PDH markers are both absent. WDM ADD never clears a global CID. WDM REMOVE uses saved node identity and may reconcile only the exact owner's CID when PDH is confirmed absent; ambiguous or unreadable state is preserved. Lock open uses `O_NOFOLLOW|O_NONBLOCK` and rejects non-regular/multi-link objects.
- GNU89 policy regressions cover owner-gated REMOVE, ADD rejection, owner mismatch and malformed/unreadable markers. The USB workflow pins lock/identity/preflight/publication ordering and non-recursive rollback. Predecessor SHA `d3e1b38a883c5d1801ae4ba2d37dc8bad3496d03` had USB #46205371155 PASS, Process #46205371182 PASS and AI #46205371158 PASS; HTTPD #46205371146, XY-C1 #46205371152 and NVRAM #46205371178 were pending at last check.
- This source commit's exact-head Actions remain to be checked. No local test, XY-C1 firmware/TRX, live QMI or physical multi-modem validation is claimed.

## First action for the next GPT

1. Fetch live `main`, then inspect USB modem, HTTPD, Process, NVRAM, AI handoff and XY-C1 Actions filtered to that exact head SHA. Diagnose the first failed job and fix it without weakening assertions.
2. Once host regressions pass, add integration tests for interleaved two-modem start/stop/add/remove, rollback retention and lock sequencing; run XY-C1 firmware/TRX/artifact validation on the same source SHA.
3. Physical hub/two-modem and live QMI WDS stop/reconnect tests remain unverified; do not claim L4.

## Mandatory cross-session checkpoint

Before context exhaustion, finish a safe source slice, commit atomically, inspect exact-SHA Actions, and leave the exact first task and verification boundary here. Continue on `main`; never force-push or modify the frozen backup.

---

# Session Handoff

## 2026-11-28 — Test QMI lock-file object validation

- Extended the GNU89 modem metadata regression to reject a symlink lock path, a FIFO lock path and a hard-linked regular lock file. The tests verify symlink targets are not opened or changed and that non-regular/multi-link objects fail closed.
- The existing mutual-exclusion test still confirms a second descriptor cannot take the flock until the first lock is released. Exact-SHA USB workflow will compile and run the expanded regression.
- Current implementation status and previous SHA-specific validation remain in the sections below.


## 2026-11-29 — Repair the exact-head USB QMI owner-helper validation failures

- Repository: `Arlene206/padavan-4.4-2`; development branch `main` only. Live base SHA for this correction: `aa794c2dfc38d7374e83fef98e74861920d1f725`. Frozen backup `backup/pre-plugin-overhaul-2026-11-14` remains `72f4f157a084f8184b9597ca5bf334b8080e5807`; it is read-only.
- The QMI owner-helper commit `eb8bb17bc142fe5a8f07b99fe920ade664bd528b` exposed a real defect: its owner writer accepted an invalid USB port path because the shared identity predicate checked only non-empty text + devnum. Follow-up `aa794c2dfc38d7374e83fef98e74861920d1f725` fixed that predicate, added 1..63 ASCII port-id validation and corresponding regressions, moved the persistent flock path under protected `/tmp/modem`, made owner removal ENOENT-idempotent, and updated CI contracts.
- Exact push Actions for `aa794c2...`: USB modem #46204447831 FAIL at embedded Python indentation (the C identity test passed); HTTPD #46204447827 FAIL at a stale checker expecting old positive devnum syntax (all preceding steps including USB metadata C regression passed); AI handoff #46204447807 PASS; Process inventory #46204447834 PASS; NVRAM #46204447798 and XY-C1 #46204447835 were IN_PROGRESS at last check.
- This follow-up fixes only those two checker defects. No production source semantics are changed.

## Current repository state

- Live development branch: `main`. The current active source/helper baseline before this checker repair is `aa794c2dfc38d7374e83fef98e74861920d1f725`; the frozen archive branch is unchanged.
- `modem_node_file_read_identity()` securely returns USB portid + devnum from the same root-managed metadata record. The common validator now matches the parser's 1..63 ASCII alphanumeric, hyphen, dot, underscore alphabet.
- `modem_qmi_owner_file.h` supplies owner-record read/write/remove and the persistent no-follow flock path `/tmp/modem/qmi-session.lock`. `modem_qmi_owner_session_preflight()` fails closed when CID/PDH state exists without a matching saved owner.
- The owner policy and lock are still only helper-level. Production `qmi_control_network_start()`, `qmi_control_network()` and `mdev_wdm_main()` do not yet consume the owner/lock.
- Existing WDM hotplug logic preserves the global WDS CID whenever PDH is present or cannot be inspected, but still lacks physical-owner arbitration. Global `/tmp/qmi-client-id` and PDH markers therefore remain vulnerable to cross-device interference until the owner/lock are wired through every QMI start/stop/hotplug transition.
- No open PR work remains to port. Keep the frozen backup untouched.

## Active task

1. Verify the checker correction on the exact pushed main SHA: USB modem WDM/NDIS policy suite, HTTPD security suite, and AI documentation contract.
2. Diagnose/fix any remaining failure before declaring the helper foundation validated. Confirm the USB source-contract block executes after the GNU89 C test.
3. After exact helper CI passes, integrate a single shared lock and persisted physical owner into QMI start, stop and WDM add/remove:
   - Resolve current physical portid + devnum from trusted topology/metadata before owner comparison; do not infer the old session's owner from the newly appearing cdc-wdm node.
   - Serialize all global CID/PDH/owner state transitions on `MODEM_QMI_SESSION_LOCK_PATH`.
   - Avoid nested acquisition in QMI start rollback (rollback must call an internal already-locked stop implementation or otherwise preserve one lock ownership).
   - Before start allocation, inspect CID + PDH status and owner status; if state exists or is ambiguous, require exact saved owner match. Persist the owner before `--get-client-id`/WDS allocation.
   - Before stop, require the saved owner to match the physical device selected for the session. A different device, absent owner with marker state, unreadable marker, or malformed owner must fail closed and preserve CID/PDH/owner.
   - Remove owner only after network stop, PDH cleanup, exact WDS CID release and CID marker cleanup all succeed. Never unlink the persistent lock inode.
   - WDM remove/add must not clear another modem's active CID. For an absent PDH, reconcile CID and owner only under the same global lock and only when ownership can be established safely.
4. Add policy and integration regressions for interleaved two-modem add/remove/start/stop, owner mismatch, ownerless legacy markers, malformed/unreadable markers, rollback retention and lock sequencing. Preserve GNU89/target compatibility.

## Verification boundary

- Parent `aa794c2dfc38d7374e83fef98e74861920d1f725`: USB modem run #46204447831 FAIL at workflow Python indentation after C identity regression passed; HTTPD #46204447827 FAIL at a stale checker string after the USB metadata regression passed; AI handoff #46204447807 PASS; Process inventory #46204447834 PASS; NVRAM #46204447798 and XY-C1 #46204447835 IN_PROGRESS at last inspection.
- The checker-repair commit has not been tested yet. Exact-head Actions for the new SHA are required.
- No local test run is claimed because there is no checked-out working tree in this session.
- L3 is confirmed only for the previously recorded SHA `74fa07c1c98a633660a453e15d4a6a51b7f4f001f`; do not transfer it to descendant source. No physical QMI/WDS/multi-modem/router L4 test is claimed.

## Exact first action for the next GPT

1. Fetch live `main`, then the exact-head USB modem, HTTPD and AI handoff push runs for that SHA.
2. If either host workflow fails, read its first causal job log and fix the source-contract or regression failure without weakening coverage.
3. Once the owner helper validation is green, implement the QMI global owner/lock integration described above as the next bounded production slice.
4. Continue on `main` only; preserve the backup branch and never force-push.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Every session MUST inspect live repository state and compare this checkpoint against source baseline, exact-head Actions, validation boundary, blockers and exact first action. If these facts remain accurate, do not make a documentation-only commit.

## Cross-session execution mandate

Before context exhaustion, complete a safe bounded source slice, publish the atomic commit, inspect exact-SHA Actions and leave the next GPT an accurate first action.



Every logical task must be completed as one atomic main commit: create all changed blobs, one complete tree and one commit, then update `main` non-forced using its exact expected parent SHA. Never publish partial per-file commits. PASS continues; FAIL is diagnosed and fixed; PENDING permits independent work without idling. Preserve the frozen backup. Never fabricate tests, commits, Actions results, firmware artifacts, target builds or hardware validation.
