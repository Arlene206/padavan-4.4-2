## 2026-12-27 — Process inventory integration checker passes exact head

- The checker-only logger stop contract correction in eaa9fdf3c76a5f9c9ab8a8067f2119cb8c8f4276 passed the exact-head Process inventory workflow #52136705140.
- All 12 push workflows returned for eaa completed successfully; there were no failed or pending runs. Previous exact-head results remain: PID 1 notification #52136381304 and AI handoff docs #52136381220 passed on 38bf9960aa09ee6367a3f4dcc10ab2a52bd82beb; Logger #52134666163 passed on 0e7d03bc0afa14eabf61b68f34bd5c69781c0f1c; Crond #52135355028 passed on d20f33020451f6d255e9b90d9b6d2f92f8ed086c.
- The stale logger assertion is resolved. No source C change in eaa; no local checkout/build/test or firmware/hardware result is claimed. Next source slice: compare DBDC restart_wifi_wl() / restart_wifi_rt() rollback with the tested wireless restart policy and fix only a demonstrated caller/policy mismatch.

---

## 2026-12-27 — Align process-inventory integration checker with logger stop-specific finisher

- Exact-SHA Process inventory run #52136120486 on `6f98381226c7032a3053fc65ae8a168f95c2afc0` passed the process inventory consumers, daemon policies, shared-shell regressions and the first 129 checks, then failed only at step 130 (`Verify shared-library and RC integration boundaries`), `scripts/check_process_lifecycle_integration.py:5779`. The integration checker still expected `logger_lifecycle_lock_finish()` on `stop_syslogd()` and `stop_klogd()`; production intentionally uses `logger_lifecycle_stop_lock_finish()` to normalize the captured stop errno. Dedicated Logger tests/checker already cover this newer API.
- Updated the integration contract to verify each stop wrapper resets errno, invokes the unlocked stop, captures errno immediately, and calls the dedicated stop finisher; also checks the shared finisher normalizes via `rc_service_stop_failure_errno()` and releases the lifecycle lock. Production C unchanged; rerun Process inventory on this exact commit.
- Exact SHA `38bf9960aa09ee6367a3f4dcc10ab2a52bd82beb`: PID 1 notification queue #52136381304 PASS; AI handoff docs #52136381220 PASS; all 11 push workflows returned for this SHA completed SUCCESS. Logger #52134666163 on `0e7d03bc0afa14eabf61b68f34bd5c69781c0f1c` and Crond #52135355028 on `d20f33020451f6d255e9b90d9b6d2f92f8ed086c` also PASS on their exact repair SHAs. No local test/build claim.

---

## 2026-12-27 — Give PID 1 telnetd source checks a dedicated stop-finisher contract

- Exact-SHA PID 1 run #52135813182 on `ef0302af9ccb179d702a08b0ac94be4cb44d44a3` passed all GNU89/ASan policy tests, then failed the final Python integration checker because it still grouped `stop_telnetd()` with start/run wrappers and expected `telnetd_lifecycle_lock_finish()`. Public telnetd stop now intentionally clears errno, captures the stop result/errno, and calls `telnetd_stop_lifecycle_lock_finish()`; the dedicated telnetd checker already validates that contract.
- Removed only stop_telnetd from the PID 1 generic start/run loop and added explicit assertions for clear/call/capture/finish ordering, shared stop errno normalization, and lifecycle-lock release. Production code unchanged; the PID 1 workflow must rerun on this SHA.
- Process-inventory SSH checker repair landed as `6f98381226c7032a3053fc65ae8a168f95c2afc0`; its new exact run was queued at last check. Crond exact run #52135355028 and Logger exact run #52134666163 passed. The corrected handoff docs run on `44178d60a90f15cda21acff5467558701a97799f` was in progress at last poll. No local test claim.

---

## 2026-12-27 — Separate SSH stop contract in the process lifecycle source checker

- Exact-SHA Process inventory run #52135185771 on `91c034391e91fb1821d6610ccebc4249d9c70876` passed process-consumer inventory, daemon-policy checks, shared shell regressions and all earlier GNU89/ASan policy suites, then failed the SSH firewall policy checker at `scripts/check_sshd_firewall_status.py:303`. Its generic public-entry loop still required `sshd_lifecycle_lock_finish()` for `stop_sshd()`, but the production stop fix correctly uses `sshd_stop_lifecycle_lock_finish()`.
- Removed only `stop_sshd()` from the generic start/restart finisher loop. Added dedicated stop assertions for errno reset, stop call, immediate errno capture, dedicated finisher, shared errno normalizer and lifecycle-lock release. No production C change; process inventory workflow must rerun on this exact commit.
- The same outdated SSH expectation had separately failed PID 1 integration run #52134875323 and was corrected in `ef0302af9ccb179d702a08b0ac94be4cb44d44a3`. Exact Process inventory on 91c remained the only additional failing suite under investigation; no local test claim.

---

## 2026-12-27 — Restore mandatory handoff checkpoint sections after AI docs contract failure

- Exact-SHA AI handoff docs run #52135354981 on `d20f33020451f6d255e9b90d9b6d2f92f8ed086c` failed because the compact handoff rewrite had omitted the mandatory end-of-session accuracy checkpoint and the validator-required section headings. The checker requires the handoff itself to contain `Mandatory handoff checkpoint` and `The checkpoint is mandatory; a document edit is conditional.`, plus the canonical current-state, active-task, verification-boundary and first-action sections.
- Restored those required sections and the checkpoint rule in `SESSION_HANDOFF.md`, retaining the accurate SHA/CI snapshot instead of weakening the validator. The exact-head docs workflow must rerun on this commit.
- On d20, Crond #52135355028 passed all seven build/source-contract steps; AI docs #52135354981 failed only the handoff checkpoint contract. PID 1 checker repair commit `ef0302af9ccb179d702a08b0ac94be4cb44d44a3` was queued for PID 1 #52135813182 and AI docs #52135813167 at last observation. No local checkout/test claim.

---

## 2026-12-27 — Align PID 1 integration contract with the SSH stop-specific lock finisher

- Exact-SHA PID 1 notification queue run #52134875323 on `8536ab10583fb8533e174a17742288022f2c0f4e` passed the detached-worker, notification-batch, marker, enqueue, conntrack, optional-stop and SSH GNU89/ASan regressions, then failed only in the final Python integration checker. Its SSH stop assertion still required `sshd_lifecycle_lock_finish(lock_fd, status, "stop")`, but the production fix in the same SHA intentionally uses `sshd_stop_lifecycle_lock_finish()`.
- Updated the source-contract check to verify errno is cleared before `stop_sshd_unlocked()`, captured immediately after it, and passed into the dedicated finisher. It also verifies the finisher uses `rc_service_stop_failure_errno()` and lets lock-release failure replace only a successful stop. Production C is unchanged; rerun PID 1 Actions on this exact commit.
- On parent SHA `8536ab10583fb8533e174a17742288022f2c0f4e`, all compiled GNU89/ASan tests in this workflow passed; the only failed step was that stale integration assertion. PID 1 run #52135185987 on telnetd SHA `91c034391e91fb1821d6610ccebc4249d9c70876` was queued at last inspection. Crond checker correction at `d20f33020451f6d255e9b90d9b6d2f92f8ed086c` run #52135355028 and AI docs #52135354981 were pending/in progress; poll exact heads. No local test claim.

---

## 2026-12-27 — Scope crond legacy lock-finish checker to start and restart wrappers

- Exact-SHA Crond run #52134875060 on `8536ab10583fb8533e174a17742288022f2c0f4e` passed all three GNU89/ASan C regressions, the crontab identity/concurrency/symlink shell checks, then failed only in `scripts/check_crond_lifecycle.py:112`. Its generic wrapper loop still required `crond_lifecycle_lock_finish()` for `stop_crond()`, although production now correctly uses `crond_stop_lifecycle_lock_finish()`.
- The checker already has a dedicated stop-wrapper block that verifies errno reset, immediate stop result/errno capture, and the stop-specific finisher. Remove only `stop_crond()` from the older generic loop; retain start and restart wrapper checks. No production C change.
- Exact-SHA Process inventory #52134875215, SSH rollback #52134875454, networkmap #52134875233, infosvr #52134875476, and AI docs #52134875464 passed on the parent SHA. The crond checker correction triggers a fresh run; the parent crond failure remains recorded as a checker assertion, not a C failure. No local checkout/test claim.

---

## 2026-12-27 — Clear stale errno before telnetd stop and preserve it through lock release

- Caller-backed review found `stop_telnetd()` invoked `stop_telnetd_unlocked()` without clearing errno. Although `optional_daemon_stop_status()` captures and normalizes the command result, it could capture stale errno from an earlier operation; the shared lifecycle finisher then carried it through lock release.
- Public telnetd stop now clears errno before the stop/postcondition helper and uses a stop-specific finisher to preserve its normalized failure after lock release. A lock-release failure replaces only a successful stop; startup and manual-restart semantics are unchanged.
- Added GNU89 policy checks for success, operation errno, errno-less failure and positive shell wait status; the source checker verifies clear/capture/restore ordering. Exact-SHA telnetd Actions are pending; no local test claim.

---

## 2026-12-27 — Normalize public SSH stop errno across lifecycle lock release

- Caller-backed review found `stop_sshd()` still called `stop_sshd_unlocked()` without clearing errno. Its shared start/restart finisher preserves positive status or the ambient errno, so a stale errno could be reported after an errno-less stop failure, while an empty errno could escape without EIO.
- Added a stop-specific lock finisher that normalizes the captured operation result with `rc_service_stop_failure_errno()`, preserves that cause over lock-release cleanup, and lets lock-release failure replace only a successful stop. Public stop clears errno before invoking the operation. Existing start/restart finisher and restart's already-cleared stop phase are unchanged.
- Added GNU89 policy coverage for success, operation errno, errno-less failure and positive shell wait status, plus source-order assertions. Exact-SHA SSH Actions are pending; no local test claim.

---

## 2026-12-27 — Scope logger legacy finish checker to start wrappers

- Exact-SHA logger run #52134365978 on `9ed39602b2c1d699b7d28d0120e501ef519f7421` passed both GNU89/ASan policy binaries and the cross-process lock regression, then failed the Python source checker because its older generic loop still required `logger_lifecycle_lock_finish()` for syslogd/klogd stop wrappers.
- The stop wrappers now intentionally use `logger_lifecycle_stop_lock_finish()`; the checker already has a separate stop-specific contract block. Removed only the two stop wrappers from the legacy start/finish loop; start wrappers remain covered by the original assertion.
- This is a test-checker correction only. The logger Actions on the new exact SHA must rerun to verify the stop-specific assertions and firmware path contracts.

---

## 2026-12-27 — Normalize crond stop errno before inventory and lock cleanup

- Caller-backed review found both `stop_crond()` and the stop phase inside `restart_crond_unlocked()` invoked `kill_services()` without first clearing errno. A nonzero stop result with errno unset could inherit stale errno; the public lock finisher also accepted the raw status/errno pair without the shared EIO fallback.
- The public stop now clears errno, captures the operation result, and uses a stop-specific lock finisher based on `rc_service_stop_failure_errno()`; lock-release failure supersedes only a successful stop. The restart path also clears errno and normalizes the stop failure before its process inventory scan and diagnostics.
- Added GNU89 policy checks for success, real errno, errno-less failure and positive shell wait status; the source checker now verifies both public and restart capture ordering. Exact-SHA crond Actions are pending; no local test claim.

---

## 2026-12-27 — Normalize syslogd/klogd stop errno across logger lock cleanup

- Caller-backed review found the direct `stop_syslogd()` and `stop_klogd()` wrappers did not clear errno before `kill_services()`. Their shared finish helper only preserved a preexisting errno/status and did not normalize an errno-less failure, so stale errno or zero could escape after a nonzero stop result.
- Both wrappers now clear errno before the operation, capture it immediately afterward, and use a stop-specific lock-finisher that applies `rc_service_stop_failure_errno()`, preserves the normalized failure over lock-release logging, and lets lock-release failure replace only a successful stop. Start wrappers keep their existing status semantics.
- Extended the GNU89 logger policy regression for success, operation errno, errno-less failure and a positive shell wait status; updated the source-contract checker for capture-before-lock-release and restoration. Exact-SHA logger Actions are pending; no local test claim.

---

## 2026-12-27 — Preserve networkmap stop errno across lifecycle lock cleanup

- Caller-backed review found `stop_networkmap()` shared the infosvr stop-wrapper defect: it did not clear errno before `kill_services()`, then copied raw errno and returned after lifecycle-lock release. A stale errno could be mistaken for the stop result, while an errno-less failure could return without EIO.
- The wrapper now clears errno before invoking the stop, captures with shared `rc_service_stop_failure_errno()`, and restores normalized failure errno after lock cleanup; successful stop clears errno. Daemon stop and identity semantics are unchanged.
- Extended the GNU89 networkmap daemon policy regression and exact-source checker for success, real errno, EIO fallback and capture/restore ordering. The workflow already watches the shared status header. Exact-SHA Actions are pending; no local checkout claim.

---

## 2026-12-27 — Clear stale errno and normalize infosvr stop failure before lock release

- Caller-backed review of `stop_infosvr()` found two error-reporting gaps: unlike the sibling stop wrappers, it did not clear errno before `kill_services()`, so a stale errno could be mistaken for the stop result; it then copied raw errno, allowing a nonzero stop status with no errno to return without an explanatory errno.
- Added `infosvr_lifecycle_stop_errno()`: success returns zero, a real operation errno is kept, a positive errno-style status is used as fallback, and an errno-less negative failure becomes EIO. The public wrapper clears errno before stop, captures the normalized result before lock release, and restores it after cleanup. Successful stop clears errno.
- Extended the GNU89/ASan policy test and source checker with stale/missing errno, operation errno, positive status, success, and capture-before-release assertions. Exact-SHA infosvr Actions for this change are pending; no local test claim.

---

## 2026-12-27 — Align Samba errno regression with helper's errno-only contract

- Exact-SHA Samba run #52132857245 on `68a009c1e0594231e6af5f2caf77c1f41aa03e2e` passed the GNU89 builds and the earlier Samba policy binaries, then failed the added assertion expecting positive status `ETIMEDOUT` to override a nonzero operation errno `EACCES`.
- `rc_service_stop_failure_errno()` deliberately reports a nonzero operation errno when present; it is an errno normalizer, not a status-precedence helper. Corrected the regression to expect `EACCES`. The operation-error capture/restore across snapshot and lock cleanup remains covered.
- The Samba workflow must be re-run on the new exact SHA. AI handoff docs #52132857211, Process inventory #52132857198, HTTPD #52132857159, workflow size guard #52132857237, AP/router #52132857220, 802.1x #52132857224, and MiniUPnP option/network/select/NFQUEUE/M-SEARCH/UDP runs on 68a all PASS; NVRAM #52132857197 and XY-C1 #52132857254 were still in progress at last poll.

---

## 2026-12-27 — Correct the remaining Samba checker quote and assert positive status precedence

- Exact-SHA Samba run #52132485672 on `c455737e8b076291dad2dad8327c27d0b30d6c94` now parsed the Python checker but failed at the nmbd inventory-order assertion: the previous correction left an extra single quote after the function call, causing an unterminated string.
- Rewrote both nmbd and smbd ordering assertions with valid one-line Python expressions. Also extended the GNU89 errno policy test to verify that a positive operation status takes precedence over a stale errno, in addition to preserving a negative-status errno across both cleanup boundaries.
- Production C is unchanged in this correction. A fresh test-file-triggered Samba run will validate the corrected checker and policy regression together.

---

## 2026-12-27 — Compact stale handoff history below the enforced byte limit

- Exact-SHA AI handoff documentation run #52132193509 on `ee4ac936ec9e709c72531a32f15737da674580d6` failed because `SESSION_HANDOFF.md` had grown to 67,273 UTF-8 bytes, over the enforced 65,536-byte limit.
- Replaced repeated superseded checkpoints with one concise live handoff containing the mandatory cross-session contract, current main/backup identities, recent commit and exact-SHA Actions state, verification limits, and the next concrete action. Historical detail remains in `dev_log.md` and archived log parts.
- The compact handoff is approximately 6226 UTF-8 bytes; the new exact-SHA documentation workflow must confirm the size and contract.

---

## 2026-12-27 — Exercise Samba restart errno across both cleanup boundaries

- The Samba workflow checker syntax correction was committed at `8e1b3459694c350f8fdad39366e3406568d4b939`; that commit changed the workflow file itself but did not produce a Samba run in the observed push event set.
- Strengthened `test_stop_errno_survives_diagnostic_logging()` to capture a failing operation errno via `rc_service_stop_failure_errno()`, simulate both process-snapshot release and storage-lock release replacing it, and require the original operation errno to be restored afterward.
- This test-file change retriggers the Samba workflow so the corrected Python checker and production change can be checked together on a new exact SHA. No production code changed in this commit.

---

## 2026-12-27 — Repair Samba source-checker Python syntax

- Exact-SHA Samba share configuration run #52131991856 on `8d1ad6be1d5f0c9973efa5a903697de1ec8aa840` reached the new source-contract step and failed before evaluating assertions: two newly added multiline `assert ... < restart.index(...)` expressions each had one extra closing parenthesis.
- Corrected both nmbd/smbd inventory-order assertions to single-line expressions. This is a test-harness syntax correction; the `restart_nmbd()` implementation and errno contract are unchanged. The corrected workflow must be re-run on its own exact SHA.

---

## 2026-12-27 — Align DDNS lock checker with status-normalized errno handling

- Exact-SHA Process lifecycle fail-closed regression #52131435407 on `c74abef3546330d2748eaa1b9835c39e13fe26b4` completed every compile/policy check but the final source integration checker failed at `intsaved_errno=errno;` for `inadyn_lifecycle_lock_finish()`.
- The production helper intentionally normalizes errno from the operation result: success starts with zero, positive return statuses are errno values, and negative statuses use the saved errno or EIO. A failed lock release becomes the result only if the operation itself succeeded. The checker still required the older unconditional errno copy, so this was a stale assertion, not a production failure.
- Updated the checker to assert the current status/errno precedence, capture-before-release, release-error fallback, and final errno restoration. A separate prior-SHA #52130580603 failure at the old MiniUPnP saved-errno assertion is already corrected by the existing helper-aware contract; it will be rechecked on the new exact SHA.

---

## 2026-12-27 — Preserve Samba nmbd restart errno through diagnostics and storage unlock

- Caller-backed review found `restart_nmbd()` could return failure while losing its originating errno: inventory/config/reload failures were logged before capture, and the common exit released process snapshots plus the shared storage lock without restoring the operation error.
- Capture each specific failure before diagnostics, preserve it through failed-start rollback, and restore it after snapshot release and storage-lock cleanup. Storage-lock acquisition failure now also restores its errno after logging. Restart ordering, daemon postconditions and existing compensated-stop policy are unchanged.
- Extended the Samba GNU89 policy regression and exact-source Actions checker with cleanup-error and capture/restore ordering assertions. Exact-SHA Storage daemon stop errno #52130739805 on `3124122fb9c3261ff27a3b6560bbdff8f02fd885` PASSed; this Samba fix awaits its own exact-head Actions. No local full checkout or current-tree firmware L3/L4 claim.

---

## 2026-12-27 — Preserve legacy storage daemon stop errno across lock release

- The public Firefly, Transmission and Aria2 stop wrappers had the same caller-visible errno defect as the MiniDLNA wrapper: each returned immediately after `file_unlock()`, and each lock-acquisition failure logged before returning without restoring the original errno.
- Updated all three wrappers to normalize/capture lock failure before logging, capture each locked stop helper's errno before releasing the storage lock, and restore it after unlock. The strict PID/executable identity stop helpers, final-state checks and status values are unchanged.
- Extended `check_storage_service_stop_errno.py` with source-order assertions for all three public wrappers. The shared GNU89 storage policy executable already exercises the `rc_service_lifecycle_restore_errno()` helper; exact-SHA Storage Actions will validate the combined caller contract.

---

## 2026-12-27 — Preserve MiniDLNA stop errno across storage lock

- Caller-backed review found `stop_dms_locked()` already returns its inventory/kill failure in `errno`, but public `stop_dms()` returned directly after `file_unlock()`. The lock release (and the earlier lock-acquisition diagnostic) could clobber the authoritative stop cause before rc's caller observed it.
- Updated the wrapper to normalize/capture lock and stop errno before diagnostics/unlock, then restore it after the storage lock is released. Stop status and single-inventory semantics are unchanged.
- Added GNU89 coverage for the shared lifecycle errno restore helper and a source-contract check for lock-failure log/restore and stop-capture/unlock/restore order. Exact-SHA Storage daemon stop errno Actions must pass this wrapper slice.

---

## 2026-12-27 — Align miniupnpd lock checker with normalized errno helper

- Exact-SHA Process lifecycle regression #52130580603 on `92dea87adc20eb14c1744ab108025a38cfbcf5cf` passed its compile/test stages and failed the integration checker at the miniupnpd lifecycle lock contract.
- The C implementation already computes `saved_errno` through `miniupnpd_operation_errno(operation_status, errno)`, which preserves status/errno precedence, but the checker still required a direct `int saved_errno = errno;` assignment. Updated the compact source assertion to require the actual helper call. No production behavior changed.
- Re-run the process-lifecycle exact-SHA integration checker; inspect any subsequent failure before treating this workflow as closed.

---

## 2026-12-27 — Anchor storage unmount source contract to its definition

- Exact-main Storage daemon stop errno run #52130197567 on `82945f006c7d665526fb814f1835cb179916b57e`: the GNU89 storage policy regression executable passed; the source checker failed while locating the invalid-topology diagnostic in `umount_stor_path_range()`.
- Root cause: checker helper `body()` uses `source.rindex(signature)`; the short argument `umount_stor_path_range(` matched the later caller, not the function definition. The checker therefore inspected the wrong source block. Use the unique definition prefix `umount_stor_path_range(disk_info_t *disks_info,`.
- Checker-only correction. No product C or policy-test changes. Exact-main Actions for this correction are pending; no local full checkout or firmware L3/L4 claim.

---

## 2026-12-27 — Restore AP gateway route cleanup and preserve rollback errno

- Exact-SHA Actions on `1e37bea64f29b8e1b4db86a342d35caf08cbece7` exposed a real regression from the AP errno patch: the AP manual-mode default-gateway deletion block had been dropped while restructuring the preflight/rollback branch. The LAN DHCP deconfig checker failed because the legacy `is_valid_ipv4(ap_gateway)` cleanup path was no longer present; WAN route source-contract also still expected the old local declarations.
- Restored the AP gateway route cleanup after the DHCP/detector stop gates and before LAN teardown. Route deletion failure now captures errno before logging, restores it for `lan_ap_teardown_abort_restore()`, and preserves it through rollback.
- Updated WAN route source-contract assertions for the new monitor/pause errno locals and added checks binding AP gateway delete → errno capture → diagnostic → errno restore → AP rollback.
- The LAN GNU89 Werror ASan/UBSan policy test passed on `1e37bea`, while WAN DHCP callback failed at the missing AP gateway cleanup source assertion. Exact-SHA LAN DHCP, WAN route and LAN bridge workflows must be rerun on this repair commit.

---

## 2026-12-27 — Normalize legacy daemon diagnostics in storage errno checker

- Exact-main Storage daemon stop errno run #52129989315 on `074aac1c0407caa92ed2f0603d7c595d93bcd68e`: storage C policy executable PASS; checker passed FTP/Samba blocks and later failed while locating legacy DMS/Firefly/Transmission/Aria stop diagnostics.
- The checker normalizes complete function bodies by removing all whitespace, including spaces inside diagnostic string literals. Two shared `stop_text` values were still written with spaces, so their lookup cannot match the compacted source. Normalized both the process-state and process-identity diagnostic strings.
- Checker-only change. Re-run on the next exact SHA; continue through subsequent errors only when the log identifies a concrete stale source matcher.

---

## 2026-12-27 — Preserve first errno through final router LAN cleanup

- Caller-backed review found the router-mode nonfatal teardown sequence could return the correct first failure status while losing its errno: conntrack flush, route deletion, optional IPv6 cleanup and bridge shutdown each logged or proceeded to later cleanup without retaining the original cause.
- Captured normalized errno immediately after each operation and restored it after diagnostics. The final return now aggregates errno in the same chronological order as the existing first-failure status policy; AP rollback receives the captured errno across its recovery path as well. Teardown ordering and cleanup behavior are unchanged.
- Extended the GNU89 LAN policy regression with first-error precedence across conntrack/route/IPv6/bridge failures and strengthened the source-contract checker for capture-before-log and final restore order. Exact-SHA Actions are required before closure.

---

## 2026-12-27 — Correct normalized Samba diagnostic matcher

- Exact-main Storage daemon stop errno run #52129781643 on `b612585f77d3dabf0cea321efc53e15bf5bce6bf`: GNU89 storage policy regression PASS; the checker advanced past the FTP contract and then failed because its compacted Samba function had the diagnostic phrase normalized without spaces, while the assertion still retained spaces within the string literal.
- Updated the matcher to `oneormorerequestedSambadaemonsdidnotstop`. This remains checker-only; product source and test binary are unchanged.
- Run the storage stop-errno suite on the new exact SHA and continue fixing only concrete source-contract mismatches if any remain.

---

## 2026-12-27 — Fix whitespace normalization in storage errno checker

- Exact-SHA Storage daemon stop errno run #52128680041 on `dd91b3f9c471b5ddfea81b470a38f60f7ec78773`: GNU89 storage policy test PASS; checker failed because it compacts function bodies with `"".join(body.split())` but its new FTP/Samba log-message searches still included spaces inside the quoted component names.
- Updated the two source-contract strings to their normalized spellings (`FTPserver` and `SambaServer`). This is a checker-only correction; production code and the C regression remain unchanged.
- Re-run the storage stop errno workflow on the next exact main SHA to close this CI thread.

---

## 2026-12-27 — Preserve first error on router-mode AP DHCP refusal

- A narrow follow-up found the router-mode refusal path could overwrite an earlier old-LAN-address snapshot errno with the later AP udhcpc-stop errno, then lose that cause again in its diagnostic log.
- Captured the checked address-read errno before logging and used `lan_restart_abort_errno()` to preserve the chronological first failure when AP DHCP stop also fails. The refusal status and no-teardown behavior are unchanged.
- Added a focused GNU89 errno-precedence case and bound the checker to capture → log → restore order.

---

## 2026-12-27 — Correct LAN errno checker offset coordinates

- Exact-SHA LAN workflow #52129177323 on `e5ed87694368dec29c6611993ff4847f5fd6cc62`: the GNU89 `-Wall -Wextra -Werror` ASan/UBSan LAN restart policy executable passed. The integration checker alone failed because it compared DHCP call offsets measured against the full stop function with monitor/diagnostic offsets measured against an AP-branch substring.
- Corrected the checker to convert AP-branch positions back to the enclosing function's coordinate system before asserting DHCP stop → errno capture → detector stop capture → monitor resume capture → final log → errno restore order. No product source or regression policy changes.
- The new checker fix is on the next exact-main SHA; rerun LAN workflow and inspect source checker outcome.

---

## 2026-12-27 — Repair storage/Samba CI source-contracts after errno fix

- Exact SHA `20f9c54a8edb4361e5c08791929fdd21f51293ab` results: vsftpd config PASS, storage-enable PASS, shared POSIX lock PASS; Storage daemon stop errno #52128170877 failed only at stale `errno=stop_errno;` matcher, and Samba config #52128170638 failed before assertions due an extra indentation level in the newly inserted embedded Python checker.
- Updated `scripts/check_storage_service_stop_errno.py` to assert the new intended contract: retain normalized errno in a local, log with that value, then restore via `rc_service_lifecycle_restore_errno()` before return for FTP and Samba.
- Corrected the Samba embedded Python indentation. These are checker-only fixes; the production errno-preservation changes are unchanged. Both exact-SHA workflows must be rerun and pass before closing the storage slice.
- WAN PPP errno fix `78a452ba82bf87f55b0183630e6821494d1636db`: WAN interface teardown #52128480723 PASS; other unrelated exact-SHA runs remain queued/in progress and should be checked independently.

---

## 2026-12-27 — Preserve primary errno on aborted WAN PPP teardown

- Caller-chain review found `stop_wan_ppp_locked()` resumed the Internet detector after any failure, then returned `wan_teardown_abort_status()` without restoring the error from the failing teardown step. Several failure branches logged before returning, and detector resume could overwrite the original `kill_services()` / VPN / callback-fencing / NVRAM errno. The outer VPN lifecycle wrapper faithfully preserved the now-clobbered value.
- Captured the first failure errno before each diagnostic, normalized missing errno through the existing `wan_teardown_first_error_errno()` helper, and restored the primary (or, if there was no primary error, resume error) after compensating monitor recovery. Pause failure now likewise restores its cause after logging.
- Extended the existing WAN teardown errno regression and `wan-teardown-stability.yml` source-order assertions for all failure call sites and the abort/resume boundary. No teardown order or failure/rollback policy changed.
- Exact-SHA Actions from storage FTP/Samba errno changes on `20f9c54a8edb4361e5c08791929fdd21f51293ab` were queued/in progress at this edit; check those independent suites alongside the new WAN exact-SHA run.

---

## 2026-12-27 — Preserve storage FTP/Samba stop errno through logs and lock release

- Caller-backed review of `services_stor.c` found lost-errno paths: `stop_ftp_locked()` logged after computing its normalized failure but returned without restoring it; `stop_samba_locked()` logged after assigning the saved `kill_services()` errno, then returned. The public FTP/Samba wrappers also released the shared storage lock after failure without re-establishing the caller-visible errno, while FTP firewall refresh or a later Samba stop could overwrite an earlier FTP error.
- Corrected the locked helpers to restore saved errno after diagnostics. Public and combined wrappers now preserve the first failure errno across optional firewall reconciliation, subsequent Samba cleanup, lock release, and lock-acquisition diagnostics. Status aggregation and daemon-stop policy remain unchanged.
- Extended the GNU89 Samba policy regression's simulated logger/lock-release clobber coverage and the Samba workflow's source-order checks for the real FTP/Samba call paths. Exact-SHA Samba Actions must pass before this slice is closed.
- DNSMasq declaration-contract correction is on main SHA `4841dbef37dd8c0f95b30bac85d7c417593d026f`; its exact run #52127782124 was still in progress when this work began.

---

## 2026-12-27 — Refresh DNSMasq restart declaration contract

- Exact-main DNSMasq run #52127497197 on `ab9ed7f61911676dd55a1bcbec99357f3321dc8b` passed through the restart stop-error capture check, then failed in the embedded source checker at Python line 692.
- The checker still asserted the pre-existing local declaration `stop_status, stop_postcondition, arp_status;`; the current production function explicitly includes the already-implemented saved errno local: `stop_status, stop_errno, stop_postcondition, arp_status;`. Updated the source contract to match the current declaration. No production source change.
- The checker now has three successive stale source-shape expectations corrected (explicit ARP branch, whitespace-normalized helper invocation, and restart local list). Validate the next exact-main run and continue only for any further concrete stale contracts.

---

## 2026-12-27 — Normalize DNSMasq restart checker whitespace contract

- Exact-main DNSMasq run #52127035381 on `58abd15e6d4ac563e71e6860739a3352faf54cce` passed the corrected stop-error regression and explicit ARP snapshot branch checks, then failed at the final restart source contract (Python line 616).
- The assertion searched for `dnsmasq_primary_error_errno(stop_status, stop_errno)` as one contiguous source string, but the production call is line-wrapped. Changed the assertion to check the already whitespace-normalized `restart_compact` view; behavior and production source are unchanged.
- This is a checker-format mismatch, not a DNSMasq lifecycle defect. The next exact-main run must complete all C regressions and the full Python source-contract gate before closure.

---

## 2026-12-27 — Preserve Samba nmbd stop errno across diagnostics

- Exact-main DNSMasq checker follow-up is on commit `58abd15e6d4ac563e71e6860739a3352faf54cce`; its DNSMasq regression was queued at handoff time and the corrected source-contract now checks the actual explicit ARP snapshot branch, not the removed ternary spelling.
- Caller-backed review confirmed `kill_services()` in `common_ex.c` normalizes its lifecycle errno and restores it after its own inventory diagnostics, but `stop_nmbd()` immediately called another `logmessage()` on failure and returned without restoring errno. Samba rollback callbacks and stop callers could therefore receive a clobbered errno even though the underlying service-stop helper had preserved it.
- Updated `stop_nmbd()` to capture the normalized stop errno before logging and restore it afterward; added a GNU89 regression case for the shared stop-error/diagnostic-restore contract and a Samba workflow source-order assertion. No stop status or daemon policy semantics changed.
- The exact unit and Samba workflow for the resulting commit remain to be checked. Current main has no local full checkout; compile the focused Samba daemon policy test using GNU89 + `-Wall -Wextra -Werror` + ASan/UBSan where possible, then inspect exact-SHA Actions.

---

## 2026-12-27 — Align DNSMasq checker with explicit ARP snapshot branch

- Exact-main DNSMasq run #52126662254 on `88c937063fab77f9498e9b361ce1bb1f9fdc0284` passed the corrected GNU89 restart-policy regression and preceding lifecycle tests, then failed only in the final embedded source checker (Python line 312).
- The checker still expected the old ternary `arp_status = snapshot_status ?`, while the production implementation now uses explicit `if (snapshot_status) { arp_status = snapshot_status; } else { arp_status = arpbind_clear(previous_ethers); }` control flow. Updated the source contract to verify both explicit branches and their order; no production C source changed.
- The corrected status-selection unit assertion from the preceding commit is now verified PASS in this exact run. The new main SHA must pass the full DNSMasq run before this slice is closed.
- Continue independent P1 caller-backed RC service review while Actions run; the next identified candidate is Samba `stop_nmbd()` errno preservation across its diagnostic log, subject to verifying the full stop-call contract first.

---

## 2026-12-27 — Correct DNSMasq stop errno regression contract

- Exact-main run #52125965617 on `566a4b6374d469d9975f31f01416edae774c219b` failed at the GNU89 DNSMasq restart-policy regression after preceding DNSMasq cleanup, publication, and snapshot checks passed.
- The failing expectation was wrong: `dnsmasq_primary_error_errno()` deliberately treats a positive operation status as authoritative, so cleanup status `EIO` must win over stale `errno=ENOSPC`. Corrected the C assertion and the workflow's embedded source contract together; no product source changed.
- A focused GNU89 `-Wall -Wextra -Werror` ASan/UBSan harness for the exact status-selection helpers passed after the correction. The full repository test and source checker are queued on the resulting main SHA; inspect that exact-head Actions before treating the slice as closed.
- Current main's next engineering task remains P1 caller-backed RC/service-lifecycle review; do not repeat the already corrected logger, HTTPD, telnetd, MiniUPnP, Inadyn, or DNSMasq saved-errno paths.

---

## 2026-12-27 — DBDC dual-board firmware L3 and current-main handoff

- Live main before this documentation checkpoint: `6d3bcc4ce6e9925b260bdb497f8eb72311aa7108`; frozen backup: `72f4f157a084f8184b9597ca5bf334b8080e5807`, untouched.
- XY-C1 and both DBDC board families on production source SHA `4310a2e4fedeb52cc4dded401c86cd278c70caac` each completed firmware cross-build, TRX validation and artifact upload. XY-C1 artifact #17980109403 (13,050,123 bytes); JCG-836PRO #17980586961 (21,637,571 bytes); JCG-Q10Pro #17980192372 (18,522,757 bytes).
- Firmware L3 is verified for these three boards at 4310; no hardware L4 is claimed.
- This entry snapshots exact-SHA workflow state for current main `6d3bcc4ce6e9925b260bdb497f8eb72311aa7108`; see SESSION_HANDOFF.md for run IDs/status and the comparison against the firmware source baseline.
- No new high-confidence defect was confirmed in the final bridge-startup source review; do not convert speculative observations into changes.

---

## 2026-12-27 — Repair process-lifecycle errno contract and refresh exact-SHA build status

- Exact production SHA `4310a2e4fedeb52cc4dded401c86cd278c70caac` exposed a stale source assertion in `scripts/check_process_lifecycle_integration.py`: it expected literal errno zero for the WL/RT 802.1X start diagnostics even though `services.c` correctly passed the errno saved immediately after each start call. Updated the checker in `72bc5ce2bf4d098cd44ef50eff54a5d345a4b0dc` to expect `rc_service_start_failure_errno(status_var,errno_var)`; no product C source changed in this commit.
- The failing process-lifecycle run #52119389122 on 4310 was a checker-contract failure. The corrected exact-head process-lifecycle workflow #52119872201 on 72bc passed. The other 72bc exact-head runs also passed: HTTPD #52119872022, Service lifecycle ESRCH #52119872045, and LLTD daemon lifecycle #52119872112.
- Firmware CI on 4310: XY-C1 #52119389186 completed full Build + TRX verification + artifact upload; artifact #17980109403 (`XY-C1-firmware-4310a2e4fedeb52cc4dded401c86cd278c70caac`, 13,050,123 bytes). JCG-Q10Pro DBDC cross-build/TRX/artifact passed in #52119389142; JCG-836PRO was still building at the last poll.
- Current main remains `72bc5ce2bf4d098cd44ef50eff54a5d345a4b0dc`; its product firmware inputs are unchanged from 4310 (only the process integration checker and handoff/development log changed after that production SHA). XY-C1 firmware L3 is therefore verified for the current product-source tree; no hardware L4 is claimed.

---

## 2026-12-27 — Preserve original wireless authenticator errno in boot diagnostics

- In `start_services_once()`, both wireless-band 802.1X startup paths already captured `wl_auth_start_errno` / `rt_auth_start_errno` immediately after their start calls, but passed literal `0` to `rc_service_start_failure_errno()` when formatting the startup-abort diagnostic. A negative operation status with a saved errno such as EACCES was therefore reported as fallback EIO.
- Both diagnostics now consume the saved operation errno. Added workflow source-order assertions (start call → errno capture → diagnostic) and a C regression assertion that `rc_service_start_failure_errno(-1, EACCES)` preserves EACCES.
- Commits: `41e522dda49aa6bf724e2871d75c6bfbfab14efb` (source + workflow contract), `4452aacec33985a38b45d5184d50ed05e92a15dd` (negative-status errno unit assertion).
- Exact SHA `4452aace`: Process inventory `#52119097978`, HTTPD `#52119097995`, MTD `#52119098008`, NVRAM `#52119098025`, WAN route `#52119097998`, AP/router `#52119097986`, and USB hotplug `#52119098002` succeeded. XY-C1 `#52119097977` was host-only (Build/TRX/artifact skipped). The dedicated Process fail-closed run `#52119098038` was cancelled, but its `Compile and run RC boot service status aggregation regression` step (job `161159660488`) had already completed SUCCESS, so the new `(-1,EACCES)` C assertion did execute and pass.
- No local native compile or MIPS/TRX build was performed in this environment; C regression execution above is from GitHub Actions.

---

## 2026-12-27 — Complete mdev SIGCHLD polling contract update

- The first exact-head rerun #52118264985 on `8cda801147d35551663769ff20ea8b84b48c8319` passed the policy helper/test assertion but exposed a second stale source-order contract in the same embedded workflow: it still searched for the one-argument `run_shell(0,pid1_signal_console_shell_async_allowed(sigchld_handler_status))` call.
- The live `init.c` call now passes both `sigchld_handler_status` and `pid1_sigchld_reap_polling`; updated both the boot assertion and launch-order anchor to match the two-argument fail-closed polling API. This changes only the CI contract, not PID 1 runtime code.
- Exact-head mdev run after this second checker correction: pending.

---

## 2026-12-27 — Align mdev PID 1 contract with SIGCHLD polling fallback

- Exact-head mdev security run #52118005722 on `c74f0ca3c14176dac80123adc45fa5b2aa06ef7f` failed at its embedded source contract: it still expected detached console shells to require an installed SIGCHLD handler, although PID 1 now explicitly permits async console mode when its bounded polling fallback is active.
- Updated the workflow contract to require the two-input `pid1_signal_console_shell_async_allowed(sigchld_handler_status, reap_polling)` semantics and the corresponding `test_console_shell_async_mode_uses_handler_or_polling` regression. Runtime C source and tests are unchanged in this checker-only correction.
- Process lifecycle #52118005665 and HTTPD security #52118005665? The Process run is independently tracked as #52118005710 and passed; HTTPD #52118005665 passed. Exact-head mdev rerun after correction: pending.

---

## 2026-12-27 — Close host regressions and refresh cross-session checkpoint

- Main code/checker baseline before this documentation checkpoint: `3207259f3e556cbfd9d6b027d374ebf82943a2da`; frozen backup remains `72f4f157a084f8184b9597ca5bf334b8080e5807`.
- Wireless AP rollback (M2U failure and uncertain main-VIF bring-up), Shadowsocks duplicate nat/mangle restore prevention, and DHCPv6 IA Reply error aggregation were implemented in separate atomic source/test/checker commits. The exact source/host results are recorded in SESSION_HANDOFF.md and REFACTOR_ROADMAP.md.
- DHCPv6 IA #52114707610 and AI handoff #52114707651 PASS on `3207259`. Process #52114566322, USB storage #52114566410, and NVRAM #52114566305 PASS on production SHA `dddea3d`. Wireless #52112653858 PASS on `755f4cd`; Shadowsocks #52113125398 PASS on `66daf8c`.
- XY-C1 #52114566284 for production SHA `dddea3d` is still IN_PROGRESS at Build XY-C1; no TRX/artifact result and no current L3 claim. No router L4 result. Initial DHCP checker failure #52114566318 on `dddea3d` was a raw multiline source assertion; the checker-only fix in `3207259` is now green on exact-head run #52114707610.
- Next task: poll the outstanding exact-source XY-C1 run; continue independent P1 RC/PID 1 and service-lifecycle review while pending. No new source defect was assumed in the storage or remaining IA timerless cleanup paths during this pass.

---

## 2026-12-27 — Normalize DHCPv6 IA source-order assertion

- The first exact-head DHCPv6 IA run for `dddea3da19b1aa046f8ad8e189af01ca8f816b6b` passed every GNU89/ASan/UBSan C regression, including both new cleanup retry tests, but failed in the Python source checker because it searched for a multi-line C function call as a single raw substring.
- Changed that source-order contract to inspect the whitespace-compacted `update_ia()` body, consistent with other checks in the same script. No production code or C test changed.
- Parent SHA: `dddea3da19b1aa046f8ad8e189af01ca8f816b6b`. Exact-head Actions after checker correction: pending.

---

## 2026-12-27 — Propagate DHCPv6 IA teardown failures to Reply retry

- Found two ignored `remove_ia()` results inside `update_ia()`. On an authentication-state allocation failure, the client discarded the IA and continued with a zero aggregate status; similarly, an invalidated IA whose kernel address/prefix cleanup failed was retained as `cleanup_pending` but the containing Reply could still be acknowledged and its configuration callback run.
- Authentication-state failure now contributes its original errno to the Reply result, while cleanup failure is logged and remains independently retryable. Invalidated-IA cleanup now normalizes and aggregates its failure. Both prevent accepting a Reply when required local state retirement did not complete.
- Added GNU89 policy tests for authentication failure with successful/failed compensation and invalidated-IA cleanup retry; extended the exact-source checker to require both remove-result gates.
- Parent SHA: `e9b91d027d088c797a763c683f8f4dae6ad26af5`. Exact-head DHCPv6 IA/Process/AI Actions: pending; no local MIPS/TRX or hardware result claimed.

---

## 2026-12-27 — Fix compacted RStats signal assertion in process integration checker

- Exact-head Process inventory/lifecycle run #52113311726 on `72e413af717c4086ac11160d799f4c39b756133c` passed all process scanner, PID identity, service lifecycle, wireless, bridge, notification, and detached-exec regressions. Its final integration checker failed because it searched the raw `services.c` source for a single-line `process_pidfile_signal(...)` call, while the production call is intentionally formatted across multiple lines.
- The checker already validates the compacted notifier ordering and now also validates the RStats signal call against that same whitespace-normalized function body. This is a checker-only correction; production source is unchanged.
- Parent SHA: `72e413af717c4086ac11160d799f4c39b756133c`. Exact-head Actions after correction: pending.

---

## 2026-12-27 — Update process lifecycle checker for the RStats notifier move

- Investigated Process inventory/lifecycle run #52112303788 on `5bf4bf5535eda1555ad748f870413bdcb4b3b99c`. All preceding process inventory, detached startup, shared-library, LAN/bridge, wireless and service policy regressions passed; the final integration checker failed at line 1414 because it still expected the time-change SIGHUP call inside `rstats.c`.
- The actual RStats fix moved `notify_rstats_time()` into `services.c` so it can hold the lifecycle lock, read `rstats_enable` through the checked NVRAM API, await validated daemon readiness, and then signal the PID/start-time identity. Updated the cross-module checker to assert that ownership and ordering, confirm the daemon continues to publish its PID from `rstats.c`, reject legacy unsafe signalling, and verify the disabled-service/error policy regressions.
- Checker-only repair; no production code changed. Parent SHA: `66daf8c22cce61b82bb71fdc5b5bc14cf7311e91`. Exact-head Process lifecycle and related Actions: THIS COMMIT.

---

## 2026-12-27 — Prevent duplicate Shadowsocks nat/mangle restore rules

- Reviewed `gen_include()` end-to-end. The full `iptables-save` snapshot selected every `SS_SPEC_` rule, including nat/mangle, then `extract_rules nat` and `extract_rules mangle` appended those table-specific rules again. The generated script uses `iptables-restore -n`, so it does not flush existing tables; replaying duplicate rule blocks can install duplicate proxy rules.
- The full snapshot now retains only non-nat/mangle tables. nat/mangle rules are supplied only by their dedicated snapshots. Distinct full-save-only/table-only markers check that each nat/mangle table and rule occurs once in the generated/runtime restore stream. AWK failure injection checks status propagation, last-good-file preservation and staging cleanup.
- Parent SHA: `755f4cd4d764986aadd1933239a8925074f351da`. Source/host regression and exact-head Actions: pending.

---

## 2026-12-27 — Update wireless workflow contract for generalized AP rollback

- Exact-head Wireless radio state regression #52112303770 on `5bf4bf5535eda1555ad748f870413bdcb4b3b99c` reached the guest schedule/source-order step, then failed because its embedded workflow contract still named the previous bridge-attach-only rollback helper and policy. The AP rollback helper is now intentionally generalized: main-interface bring-up, bridge attach and post-attach M2U failures all use the same tested interface-down compensation policy.
- Updated the workflow contract to check generic rollback, uncertain main-VIF bring-up rollback, M2U failure cleanup, MLME fail-closed ordering and the dedicated M2U regression marker. No production behavior changed in this checker-only commit.
- Parent SHA: `5bf4bf5535eda1555ad748f870413bdcb4b3b99c`. Exact-head Actions after correction: pending.

---

## 2026-12-27 — Align guest isolation source contract with main-AP rollback

- Exact-head Wireless radio state regression #52112130677 on `aac43c87fe2b56e2b5a561aee7849b9c7c57a5db` failed in `scripts/check_guest_lan_isolation_status.py`: its AP-start checker still expected the old inline main-AP M2U expression. The source now stores the M2U status, rolls back the main VIF, and exposes rollback incompleteness to `init_bridge()`; the existing guest-VIF M2U expression remains inline.
- Updated the source contract to verify the new main-AP assignment and fail-closed rollback call while preserving the independent guest AP assertion. Production code and runtime C tests are unchanged in this follow-up.
- Parent SHA: `aac43c87fe2b56e2b5a561aee7849b9c7c57a5db`. Exact-head Actions after correction: pending.

---

## 2026-12-27 — Repair compact-token assertion in RStats CI contract

- The exact-head RStats workflow for `9fab3e8e9a75f621894735408f162f9690a30027` failed in the deferred-dispatch source contract. The checker removed all whitespace from `notify_rstats_time()` and then searched for a token that still contained spaces, so the assertion was unsatisfiable despite the expected return path being present. Aligned the assertion token with the compacted source representation.
- Regression: the existing `rstats-stability` job reruns its GNU89 tests and the complete deferred-dispatch/atomic-storage source contract.
- Parent SHA: `9fab3e8e9a75f621894735408f162f9690a30027`. Exact-head Actions: pending.

---

## 2026-12-27 — Include RStats notification policy in pull-request triggers

- Post-commit trigger audit found the new RStats policy header was included in the push filter and workflow's watched-path contract, but not the pull-request filter. Added the missing PR path so edits to the policy run the same GNU89/ASan/UBSan and source-contract suite before merge.
- Parent SHA: `3e0f97e95b21adc1a57d013520053132383e911d`. Exact-head Actions: THIS COMMIT.

---

## 2026-12-27 — Make optional RStats time notifications respect service state

- Found a concrete optional-service mismatch: `start_rstats()` and `restart_rstats()` honor the checked `rstats_enable` setting, but the `RCN_RESTART_TIME` path called `notify_rstats_time()` which unconditionally signalled `/var/run/rstats.pid`. With RStats intentionally disabled (or not started), an ordinary time update therefore reported ENOENT and failed even though no RStats work was required. A concurrent start could also be visible before its validated PID file was published.
- Moved the RC notifier alongside RStats lifecycle management. It now acquires the same lifecycle lock, reads `rstats_enable` through the checked NVRAM API, treats confirmed disabled configuration as a successful no-op, and when enabled runs the existing bounded start/readiness gate before sending the PID/start-time-bound SIGHUP. Lock release and config/start/signal failures retain their status.
- Added GNU89/ASan/UBSan policy regressions for disabled no-op, checked-config failure, readiness failure, and PID-file signal errno normalization; the RStats workflow now checks lifecycle-lock/config-gate/readiness/signal order and watches the new policy header.
- Parent SHA: `e9f9051ef96f6044e5161061a044a647b91c77a6`. Exact-head Actions: THIS COMMIT. No local router build or hardware test is claimed.

---

## 2026-12-27 — Update process lifecycle integration contract for injectable monitor signalling

- Exact-head Process inventory and lifecycle fail-closed regression #52110242409 on `89abc14e884f3df61ff34c528daeee3febca5439` failed in its final source-contract step only: `check_process_lifecycle_integration.py:1376` still required direct SIGUSR1/SIGUSR2 calls inside `detect_internet.c`. The production wrapper now delegates to the injectable policy helper; callbacks own the PID-file signal and bounded readiness wait.
- Updated the cross-module checker to verify the PID-file callback, readiness callback, policy helper's signal/wait/re-signal order and the runtime regression presence. No product behavior changed in this checker-only repair.
- Parent SHA: `b015699f9ad7845647948bb9a471a7a5c6902209`. Exact-head Actions: THIS COMMIT.

---

## 2026-12-27 — Exercise the monitor PID-file signal retry at runtime

- Follow-up test review found that the publication-race regression only unit-tested the ENOENT predicate; the actual signal → readiness wait → one-shot retry and errno preservation were protected only by a source-text assertion.
- Moved that small orchestration into an injectable policy helper and kept the production wrapper bound to `process_pidfile_signal()` plus the existing bounded readiness wait. Added GNU89/ASan/UBSan callback tests for no-retry success, non-ENOENT failure, ENOENT wait/retry success, readiness timeout, retry failure and invalid callbacks; the workflow now checks the source wiring and exact ordering.
- Parent SHA: `89abc14e884f3df61ff34c528daeee3febca5439`. Exact-head Actions: THIS COMMIT. No local toolchain or hardware result is claimed.

---

## 2026-12-27 — Retry failed Internet-monitor state reset promptly after resume

- Found a lifecycle inconsistency in `di_on_sigusr1()`: it discarded the result of `di_reset_state()` and always armed the configured probe delay after resume. Startup already uses a one-second retry cadence when state reset/NVRAM publication fails; resume could otherwise leave the previously published Internet state stale for the full user-configured delay (which may be much longer).
- Resume now captures and logs the reset result, still reloads settings and delay safely, then selects a one-second retry whenever reset publication failed. The normal configured delay remains unchanged after a successful reset, and the delay is clamped to at least one second.
- Added host-policy regression coverage for failed reset, positive/negative status, normal delay and lower-bound cases; strengthened the embedded source contract to require reset result handling before settings/delay and the policy-controlled timer.
- Exact-head Actions for this change are pending. No local firmware build or hardware result is claimed.

---

## 2026-12-27 — Fix detect_internet checker local-variable regression

- Exact-SHA Actions for `43e3500e17c9ab71eeb6ea1dbb1907130e9c8123`: GNU89/ASan policy binaries, checked host policy, detached-daemon readiness and NVRAM retry tests all passed; the embedded source-contract step failed with `NameError: compact_notify_run is not defined`. The replacement had removed the old assignment while retaining later assertions that consume it.
- Restored the compact source variable assignment before those assertions. The workflow checker—not production C—caused this failure. Parent SHA: `0b3f7ca22b06fffa5c3f6e3617f5a9294ed55b1d`; exact-head Actions: THIS COMMIT.
- No target hardware or local router build is claimed.

---

## 2026-12-27 — Keep failed pause readiness visible after RUNNING was observed

- Follow-up review found the initial retry still passed a failed readiness wait through `detect_internet_pause_error()`, whose legacy ENOENT/ESRCH suppression could turn an unconfirmed RUNNING monitor into a successful pause. Confirmed ABSENT is already handled by the new inventory gate; once RUNNING was observed, signal/readiness failures must propagate.
- Removed the second, errno-only absence shortcut. Updated policy regression and source contract to require ENOENT/ESRCH from a failed pause attempt to remain errors; only the tri-state inventory ABSENT branch may no-op.
- Parent SHA: `43e3500e17c9ab71eeb6ea1dbb1907130e9c8123`. Exact-head Actions: THIS COMMIT.

---

## 2026-12-27 — Close detect_internet startup/PID-file signal race

- Concrete race: `process_inventory_scan()` can observe the detached monitor after `daemon()` but before `process_pidfile_write()`. Resume previously sent SIGUSR1 immediately and returned ENOENT; pause treated ENOENT as harmless absence, so an AP/LAN teardown could proceed while a live startup-in-progress monitor had not received SIGUSR2.
- Added a shared signal helper: retry only the ENOENT publication window after bounded stable-PID-file readiness, preserving status/errno. Pause now checks tri-state process inventory first, treats only confirmed ABSENT as a no-op, fails closed on UNKNOWN, and uses the same readiness retry for RUNNING.
- Added GNU89 policy regression and workflow source-contract checks for one-shot retry and pause inventory gating. Parent SHA: `69dfac4558bc70b2a79c21f0306a311edd11c9da`. Exact-head Actions: THIS COMMIT. No local full checkout or target hardware test is claimed.

---

## 2026-12-27 — Fix XY-C1 APCLI cross-build failure

- XY-C1 build run #52107662375 on `e83ece921cc679d29f07a0808ccd0c6d29606e31` failed while compiling `net_wifi.c`: `start_wifi_apcli_rt_internal()` used `cleanup_status` in its radio-off cleanup branch but had no local declaration. The 5 GHz APCLI implementation already declares this variable; the 2.4 GHz implementation did not.
- Added the missing local and moved the cleanup-output initialization after the complete declaration block, preserving GNU89 declaration ordering. Added a source-contract assertion so this function must declare `cleanup_status` before its first statement.
- This is a compile fix plus a source-regression guard; exact-head XY-C1/DBDC and workflow Actions will validate it. No local firmware build or device result is claimed.

---

## 2026-12-27 — Update the remaining embedded iNIC force-disable contract

- Exact-head Wireless radio state run #52107996512 on `90629243d883983c05ac9345a1d0578e7bb729d6` reached the RT3352 iNIC source gate and failed with `ValueError: substring not found` in the force-disable ordering check. A second embedded checker in the same workflow still expected the pre-fix local variable `cleanup_status` for interface shutdown and `operation_status` for switch/RGMII cleanup.
- Updated that remaining checker to require the explicit `interface_cleanup_status`, `isolation_cleanup_status`, `rgmii_cleanup_status`, combined rollback status and the cleanup-status output merge into the bridge gate; it also requires the bridge regression test and continues to forbid unconditional detach/early return.
- The preceding current-SHA checks passed through the AP-client snapshot contract; the exact new workflow rerun will validate this source gate.

---

## 2026-12-27 — Align iNIC force-disable source gate with explicit cleanup results

- Exact-head Wireless radio state run #52107662520 on `e83ece921cc679d29f07a0808ccd0c6d29606e31` passed the policy binaries and preceding source checks, then failed at the embedded iNIC source assertion requiring `wireless_radio_status_success(operation_status)`.
- The force-disable fix deliberately split the shared status variable into `isolation_cleanup_status` and `rgmii_cleanup_status` so each independently attempted operation's result is retained and passed into the bridge cleanup aggregate. The old assertion no longer matched this more explicit source contract.
- Updated the workflow gate to require both explicit success-status aggregations. No production C changes in this checker-only repair.

---

## 2026-12-27 — Propagate incomplete forced iNIC disable into the LAN bridge gate

- Found a fail-closed gap in `start_inic_mii()` when `inic_disable=1`: the code correctly attempted guest/main VIF shutdown, switch isolation and RGMII disable, and returned a failed primary status if any step failed, but did not publish that teardown failure through `cleanup_failure_status_out`. `init_bridge()` deliberately treats optional radio-start errors separately from incomplete rollback, so it could otherwise bring up `br0` after an unverified iNIC force-disable.
- The force-disable path now captures all three cleanup results, keeps attempting later steps, normalizes/aggregates them with `wireless_inic_start_cleanup_failure_status()`, and merges any failure into the AP cleanup channel consumed by `bridge_setup_status`. Reset still runs regardless.
- Added a policy regression proving force-disable cleanup reaches the bridge status channel and preserves an earlier failure. Updated both wireless and iNIC source-contract checks. Exact-head Actions are pending; no local GNU89/ASan, MIPS/TRX or hardware result is claimed.

---

## 2026-12-27 — Follow AP/router-aware iNIC guest shutdown in source contracts

- Exact-head Wireless radio state run #52106758197 and iNIC signal lifecycle run #52106758109 on `fb420c2a0b10c25426fd7f4f902d18b2f09401cf` failed only in their final shutdown source assertions: both still searched for the removed fixed `wireless_stop_interface(IFNAME_INIC_GUEST, IFNAME_INIC_GUEST_VLAN)` call. Production `stop_wifi_all_rt()` now delegates guest teardown to `wireless_guest_rt_ap_rollback(&guest_cleanup)`, which selects the verified AP/router bridge port and attempts both candidate ports when mode is unknown.
- Updated both contracts to require the shared rollback call, its status reset/result aggregation, and the absence of the old fixed-VLAN call. Production C behavior is unchanged in this checker-only commit.
- Other observed exact-head checks on the parent: wireless auth rollback #52106758159 PASS, restart marker #52106758114 PASS, process inventory #52106758190 PASS, workflow size #52106758194 PASS. DBDC cross-build, XY-C1 build and remaining checks were still pending/in progress at the last poll. No local GNU89/ASan, MIPS/TRX or hardware result is claimed.

---

## 2026-12-27 — Keep the MII guest rollback declaration GNU89-compatible

- Follow-up source review found the new `guest_cleanup` status object had initially been declared after executable statements in `stop_wifi_all_rt()`. Moved it into the function's top declaration section under `USE_RT3352_MII`, preserving the branch behavior while keeping the C source GNU89-compatible.
- Extended the wireless source contract to assert the rollback status object is declared in the stop function. Exact-head Actions remain pending.

---

## 2026-12-27 — Use the AP/router-aware iNIC guest cleanup during radio restart

- Found a related shutdown mismatch in `stop_wifi_all_rt()`: RT3352 MII always passed `IFNAME_INIC_GUEST_VLAN` to `wireless_stop_interface()`, but the established guest bridge policy maps AP mode to `IFNAME_2G_GUEST` and router mode to `IFNAME_INIC_GUEST_VLAN`. A restart from AP mode could therefore stop the iNIC guest VIF but leave its actual bridge port attached.
- Reused `wireless_guest_rt_ap_rollback()`, which already selects the correct port from a checked AP/router mode snapshot and attempts both candidate ports when mode is unknown. Its down/detach/verify errors are folded into the whole-radio shutdown result, so restart aborts rather than treating incomplete cleanup as success.
- Existing `wireless_guest_isolation_policy.c` regression `test_rt_rollback_bridge_plan_covers_unknown_mode()` covers AP, router, and unknown-mode candidate selection; existing rollback policy tests cover all-step attempts and failure aggregation. Updated the wireless source contract to require the shared rollback path and forbid the fixed-VLAN teardown.
- Exact-head Actions are pending. No local GNU89/ASan, MIPS/TRX, or hardware result is claimed.

---

## 2026-12-27 — Stop the RT3352 guest VIF before inactive-mode bridge cleanup

- Found a fail-closed teardown gap in `start_wifi_ap_rt_internal()`: the WDS-only/APCLI-only/radio-off branch removed `rai0.1` from br0 directly in router mode, without first confirming that the iNIC guest VIF was down; AP mode skipped this guest cleanup branch entirely. The existing guest policy already provides the correct AP/router bridge-port mapping.
- Changed the RT3352 branch to call `wireless_stop_interface()` with `wireless_guest_rt_interface_ifname()` and `wireless_guest_rt_bridge_ifname(is_ap_mode)`, so it downs the guest VIF first and detaches only after success. The shutdown result contributes to the sticky startup status and is merged into the cleanup-status output without overwriting an earlier failure.
- Updated the wireless workflow contract for both AP internal variants. Exact-head Actions are pending; no local GNU89/ASan, MIPS/TRX or hardware result is claimed.

---

## 2026-12-27 — Align the remaining iNIC force-disable workflow contract

- Wireless radio state run #52105531529 on `e29079a2f966e8d34fef38efa13c5e8d1df1cfc0` passed the policy/source checks and failed in a second embedded workflow contract that still expected the old force-disable comment and direct `wif_control_success()` shutdown. The source now uses the shared down-before-detach helper in both enabled-start rollback and explicit iNIC-disable paths.
- Updated that remaining contract to require the shared helper, its `all_started` status channel, and continued isolation/RGMII/reset ordering; it also explicitly forbids the previous unconditional bridge detach.
- The iNIC signal lifecycle run on the same source line passed after its stale signature assertion was corrected. Exact-head wireless rerun is pending.

---

## 2026-12-27 — Keep iNIC force-disable bridge detach behind confirmed shutdown

- A follow-up review of the other `start_inic_mii()` branch found the same unsafe detach ordering when `inic_disable` is set: it aggregated the interface-down result but still called `wireless_bridge_membership_record(..., 0)` even after down failed.
- Replaced that direct detach with the shared `wireless_startup_disable_interfaces()` path. It keeps `rai0` attached on an unconfirmed down, aggregates the failure into the force-disable result, and still proceeds to switch isolation, RGMII disable and reset cleanup. Tightened the wireless workflow contract to prohibit the old unconditional detach.
- Exact-head Actions for the new source/checker contract are pending; no local GNU89/ASan, MIPS/TRX or hardware result is claimed.

---

## 2026-12-27 — Update iNIC signal checker for the extended private rollback contract

- Exact-head iNIC signal lifecycle run #52105283111 on `ba8b06fe5d8097dfe3e9d3f73d5d437044be1f89` passed both GNU89/ASan iNIC policy binaries and lifecycle-lock tests, then failed in `scripts/check_inicd_signals.py:385` because its source locator still expected the pre-extension three-argument `start_inic_mii()` signature.
- Updated that checker locator to the new private four-argument signature; no production behavior changed. Wireless radio-state regression #52105283377 already PASS on the parent SHA.
- Exact-head reruns are pending. No full local checkout, MIPS/TRX or hardware result is claimed.

---

## 2026-12-27 — Gate RT3352 iNIC bridge readiness on complete startup rollback

- Found a fail-closed gap in `start_inic_mii()`: after enabled-iNIC startup failed, the rollback logged but ignored `rai0` down/detach, switch-isolation and RGMII-disable failures. It also attempted bridge detach unconditionally, even when interface-down had not been confirmed. The enclosing AP path returned only the primary startup error, so `init_bridge()` could miss incomplete iNIC teardown and still expose `br0`.
- Reused the shared bridge-managed interface shutdown helper, which detaches only after confirmed interface-down (and treats an absent interface as already stopped). Attempted switch isolation and RGMII shutdown independently regardless of earlier cleanup failures, preserved the primary startup errno, and merged rollback incompleteness into the AP cleanup-status output consumed by the bridge gate.
- Added a pure status-policy regression for all-success, positive errno normalization, first-error retention, and separation from the primary startup error; updated the wireless source-contract workflow for the new private signature and teardown order.
- Changes are committed atomically; exact-head host Actions are pending. This environment has no full source checkout, so no local GNU89/ASan result, MIPS/TRX build, or physical-router validation is claimed.

---

## 2026-12-27 — Wireless rollback fail-closed continuation

- Main baseline: `cd454d315d0e97eb09762f849a2456982d998160`.
- Frozen backup ref observed: `72f4f157a084f8184b9597ca5bf334b8080e5807`.
- Continued APCLI/WDS/AP startup cleanup-status propagation into `init_bridge`; public legacy entry points remain source-compatible.
- Regression scope: independent cleanup status after primary startup failure; positive rollback errors normalize to negative errno; bridge startup rejects incomplete rollback.
- Guest-LAN, process-lifecycle, and wireless-radio source checkers were updated to track the new wrappers/contracts. Source checks should compare meaningful tokens rather than whitespace-sensitive one-line call strings.
- CI for the exact baseline SHA is recorded in `SESSION_HANDOFF.md`; no PENDING run is represented as PASS.
- Target hardware validation was not performed in this environment.

---
## 2026-12-27 — Inspect iNIC health-monitor startup in the internal AP implementation

- iNIC signal workflow #52104042489 on parent `1d1e0308dec2` failed at `scripts/check_inicd_signals.py:218`: it looked for `start_inicd()` inside the public `start_wifi_ap_rt()` wrapper, which now forwards to the internal AP implementation.
- Updated the checker to inspect `start_wifi_ap_rt_internal(int radio_on, int *cleanup_failure_status_out)`, where the required health-monitor launch and its result aggregation actually live. Public API compatibility and all other iNIC source checks remain unchanged.
- Exact-head Actions for this checker-only commit are pending. No product C changes, local firmware build, or hardware result are claimed.

---

## 2026-12-27 — Preserve normalized spaces in multiline wireless source assertion

- The follow-up exact-head Wireless run #52104403774 showed the prior checker edit still failed: `init_bridge_compact` is built with `" ".join(init_bridge.split())`, which collapses newlines to one space rather than deleting all spaces. The previous expected string omitted spaces and therefore did not match the normalized production call.
- Corrected the assertion to compare against the actual normalization contract while retaining exact operation label and cleanup-status arguments. The failure gate and status aggregation assertions remain unchanged; this remains a checker-only repair.
- The new SHA's exact-head Actions are pending. No product source, local full-checkout, MIPS/TRX, or hardware result is claimed.

---

## 2026-12-27 — Match multiline AP rollback records in wireless source checker

- Exact-head Wireless radio state run #52104041924 on `1d1e0308dec2` failed only at `scripts/check_guest_lan_isolation_status.py:570`: the checker searched a whitespace-sensitive one-line `rc_bridge_init_record()` expression, while `net_lan.c::init_bridge()` correctly formats the call across lines.
- Reused the checker's existing whitespace-compacted `init_bridge` view for that assertion. The exact operation label, cleanup-status variable, failure gate, and bridge-setup aggregation checks remain enforced; no product C source changed.
- This is a checker-only regression repair. The new SHA's exact-head Actions are pending; no local full-checkout, MIPS/TRX, or hardware result is claimed.

---

## 2026-12-27 — Fail closed LAN bridge after incomplete APCLI startup rollback

- APCLI startup rollback could fail to bring an interface DOWN while intentionally preserving bridge membership; init_bridge() recorded only the primary startup error and did not feed rollback completeness into the br0-up gate. Guest isolation rollback does not own APCLI.
- Added independent cleanup-status results to internal APCLI startup routines while preserving existing public start_wifi_apcli_{wl,rt} APIs. init_bridge() keeps optional APCLI startup errors non-fatal when cleanup succeeds, but blocks LAN bridge activation when interface-down or bridge-detach cleanup is incomplete.
- Added policy regressions and wireless-radio-state source-contract assertions. Exact-SHA Actions pending. No local firmware build or hardware result claimed.

---

## 2026-12-27 — DHCPv6 IA teardown reactivation and stale prefix-cleanup marker

- Audited the IA teardown/retry path after the exact-head Process lifecycle and AI handoff runs passed on `beed5a48a9d7`.
- Fixed two state-transition defects in `dhcp6c_ia.c`: (1) an IA retained after failed kernel cleanup could be reused by a late Reply with the same IAID, republishing prefixes that its parent IA cleanup marker would later delete; `get_ia()` now refuses reuse with EBUSY and `update_ia()` propagates the error so the Reply event retries. (2) an independently cleanup-pending prefix could be successfully regranted but retain its old delete marker; an infinite-lifetime refresh removes the watchdog timer, allowing timerless cleanup to delete the active prefix. The marker is now cleared only after full address/prefix reconciliation succeeds.
- Added GNU89 policy regression cases and source-checker ordering/contract assertions. The existing DHCPv6 IA publication workflow watches all changed source, policy test, and checker paths; exact-head Actions pending. No local target build or hardware test claimed.

---

## 2026-12-27 — 修正 IAPPD stop checker 对 return status 的二次空白误判

- 父 SHA f2d040ea7d99d7d15963196f148710e262b9f1cf 的 Process run #52097604483（job 161090803232）在 step 132 失败，traceback 为内嵌 Python line 322。前一条 IAPPD 命令断言（line 318）已经通过。
- 第二条旧断言在 "".join(iappd_stop.split()) 生成的 compact 文本中查找含空格的 "return status;"；空白压缩必然删除该空格。生产源码真实返回语句正确，errno capture 和 system-command status normalizer 也正确。
- 将 return statement 检查改为匹配 raw function body；其余 compact 状态检查保留。无产品 C 源码修改。从当前源文件抽取函数体执行的等价静态断言通过；新 SHA exact-head Actions 待核验。

---
## 2026-12-27 — 修正 IAPP stop 命令 checker 对 C 字符串空格的误处理

- 父 SHA `3fa0e60aa930e14724a5695633c3fac470d3ef69` 的 Process run #52097067727（job `161089085863`）在最终集成 Python 脚本 line 318 失败。
- `services.c::stop_ralink_iappd_script()` 实际语句为 `wait_status = system("/usr/bin/iappd.sh stop");`；旧 checker 把压缩后的 `iappd_stop_compact` 与含字符串内部空格的命令比较，必然失败。
- 改为对 raw `iappd_stop` 匹配该 statement；errno 捕获、`rc_service_system_command_status()` 与 status return 断言保留。产品 C 源码未修改。
- 同 SHA AI handoff #52097067677 PASS；新 SHA exact-head Actions 待核验。

---

## 2026-12-27 — 修正 SkipDB 命令断言压缩 C 字符串字面量的问题

- 父 SHA `f2b36fc88fcb2dc2c041eafc77b70ebf304d3a7e` 的 Process run #52096570382（job `161087565465`）156 steps 中仅 step 132 失败，traceback 为内嵌 Python 第 308 行。
- 该行先对 `skipdb_body` 调用 `"".join(split())`，再要求匹配含空格的 shell 字符串 `"/usr/sbin/skipd -d /etc/storage/db"`；压缩必然删除字符串内部空格。实际 `services.c::start_skipdbv2()` 的 raw wait status、errno capture 和 system-command normalizer 顺序正确。
- 将 command assertion 改为对原始 `skipdb_body` 匹配；保留 compact 状态归一化与 rollback 检查。无产品 C 源码变更。父 SHA AI handoff #52096570431 PASS；新 SHA exact-head Actions 待核验。

---

## 2026-12-27 — 移除 HDD tune checker 的双重转义正则

- 父 SHA `04a4d8bbd6b2375292d18bb45284682c439c4709` 中 HDD tune checker 的 raw regex 使用了双重反斜杠，不能匹配源代码空白。该问题在新提交 Actions 运行前静态复核发现。
- 本次改为 exact compact expression 比较 `rc_service_system_command_status(hddtune_wait_status, hddtune_errno)`，并用有序 `index()` 验证诊断的三个实参；避免 regex 转义风险。
- 无产品 C 源码变化；未声称本地 Python 测试通过。新 SHA exact-head Actions 待验证。

---

## 2026-12-27 — 对齐 HDD tuning system(3) wait-status 检查契约

- 父 SHA `84ef1978255cfb715769e1d23156c3054a7459d1` 的 Process run #52096048743（job `161085785317`）仅在最后 RC integration boundary 检查失败，traceback 指向 `check_process_lifecycle_integration.py:5508`；其余 155 个步骤通过。AI handoff #52096048806 PASS。
- `rc.c::notify_rc()` 实际使用 `hddtune_wait_status = system("/sbin/hddtune.sh")`，捕获 errno 后调用 `rc_service_system_command_status(hddtune_wait_status, hddtune_errno)`，诊断记录 normalized status/raw wait status/errno，再合并 action result。旧 checker 错误要求 raw system wait status直接落入 `hddtune_status` 并调用 start-status helper。
- 修正 `scripts/check_process_lifecycle_integration.py`，增加 raw wait status、errno normalizer 实参与三字段日志参数顺序断言；无产品 C 源码变化。新 SHA exact-head Actions 待核验。

---

## 2026-12-27 — 修正 IAPP/TPROXY first-error 顺序断言的索引空间

- 父 SHA `55d6fec9e3e8420730f641d1f49d67437ec98896` 的 Process run #52095568411 执行完 156 步，最后在 `check_process_lifecycle_integration.py:4162` 失败。
- checker 用 raw C block 的 `normalize_at` 与 compact block 的 `aggregate_at` 比较偏移，索引空间不一致。实际 `services.c::start_services_once()` 的三条命令均在日志诊断后执行 `rc_first_service_start_status()`。
- 改为在 raw `iappd_boot[log_end:]` 上用 whitespace-tolerant regex 定位 aggregate，再比较 raw offsets；保持函数、变量和先后顺序严格校验。产品 C 源码未修改。
- 同 SHA AI handoff #52095568314 与其余独立工作流 PASS；Process 唯一失败为本项 checker offset assertion。新 SHA exact-head CI 待验证。

---

## 2026-12-27 — 修正跨行日志参数正则的转义

- 父提交 `6802d4aaad0ebaeae3fc435698f7defd380420d7` 中 Python raw regex 被写成双反斜线，不能匹配实际空白字符；本次改为正确的 `r"\s*,\s*"`。
- 该断言仍精确校验 normalized status、raw wait status、errno 三个实参顺序；不改产品 C。
- 前一修正 commit 的 exact-head Actions 尚未在本次写入前取得最终结论；新 SHA Actions 待核验。

---

## 2026-12-27 — 修正 IAPP/TPROXY 日志参数断言对跨行 C 调用的处理

- 父 SHA `709f17a96355b50a274ff0fa14cb48fa3f085326` 的 Process run #52095104086 执行完 156 steps，最后在 checker 第 4149 行失败；AI handoff run #52095104156 PASS。
- C 源码三字段诊断按 status、raw wait status、errno 顺序传参，但 C 调用将最后参数分行；旧断言错误要求完整参数列表物理上处于同一行。
- 将 checker 改为使用空白容忍的正则断言，仍严格验证三个变量及参数次序。无产品 C 源码变更。

---

## 2026-12-27 — 修正 PID 1 system 命令检查器对 C 字符串空格的误处理

- 父 SHA `eaa163674eb34cc9aa5fc7eb78e00a7f1f0b3055` 的检查器对 system 命令参数调用 `"".join(command.split())`，会误删 C 字符串字面量 `"modprobe xt_TPROXY"` 中的空格。
- 修改 `scripts/check_process_lifecycle_integration.py`：raw source 匹配三条命令及 errno clear/capture 顺序，normalizer 与 first-status aggregate 分别 compact 验证，并对照当前 `services.c::start_services_once()` 三个真实调用块确认。
- 无产品 C 源码变更；无本地 checkout，未声称本地测试通过。新提交 exact-head Process/AI handoff Actions 待验证。

---

## 2026-12-27 — 对齐 start_services_once IAPP/TPROXY raw wait-status checker

- SHA `f2410a03270ef601ef5755aef90c4d2193ca704c` 的 Process run #52094373337（job `161080365612`）完成前 129 步后，在最后的 RC integration checker 失败：`check_process_lifecycle_integration.py:4107` 查找旧的 `iappd_restart_status = system(...)`。
- 实际 `services.c::start_services_once()` 的 IAPP restart、`modprobe xt_TPROXY` 和 IAPP post-start test 均使用独立 raw wait-status 变量，紧接捕获 errno，以 `rc_service_system_command_status()` 归一化，并输出 normalized status/raw wait status/errno，再通过 `rc_first_service_start_status()` 保留 first error。
- 将 checker 更新为验证三个命令完整的 clear/call/capture/normalize/diagnostic/first-error 顺序，并排除旧的 start-status normalizer 假设。产品 C 源码未修改；新 SHA CI 待核验。
- 同 SHA AI handoff #52094373319 PASS；其余关联回归工作流 PASS。未执行本地完整 checkout/编译。

---

## 2026-12-27 — 对齐 copyscripts.sh raw wait-status checker 契约

- 父 SHA `e93c208dbd7170cbdff2a47ece81656facb58394` 的 Process run #52093867229（job `161078764061`）在最后的 RC integration checker 失败：`check_process_lifecycle_integration.py:3519` 因旧式 `copyscripts_status = system(...)` 查找不到当前源码而抛出 ValueError。
- 实际 `rc.c::init_router()` 使用 `copyscripts_wait_status = system(...)`、立即保存 errno、调用 `rc_service_system_command_status()`，诊断输出 normalized status/raw wait status/errno，并把 normalized status 纳入 `boot_services_status` first-error 聚合。旧断言混用了 daemon start-status normalizer；产品实现无需修改。
- 修正 checker 以验证当前变量、system wait-status normalizer、errno/raw wait status 参数传递、三字段日志和聚合顺序；补充明确的 raw 参数断言。
- 本记录随本提交写入；新 SHA 的 Process 与 AI handoff exact-head CI 待核验。未执行本地完整 checkout/编译。

---

## 2026-12-27 — 对齐 802.1X KickStaRssiLow shell wait-status checker 契约

- Process run #52090905566（失败 SHA `360030d395e8dd9e549db52814a4f67667c0b67c`，job `161069229487`）在 RC integration checker 中报错：`5GHz KickStaRssiLow command must preserve errno`。
- 实际 5GHz 与 2.4GHz `start_8021x_*` 均先设 `errno=0`，调用 `doSystem()`，立即保存 errno，再用 `rc_service_system_command_status()` 归一化 raw `system(3)` wait status。旧检查错误使用 `rc_service_start_status_with_errno()`（daemon/eval start wrapper），属于过时 source contract。
- 更新 `scripts/check_process_lifecycle_integration.py` 的共同双频段断言，继续验证调用和 errno 捕获顺序；没有修改产品 C 代码，不声称本地测试通过。
- Parent main SHA：`9bbfb06e042c02ae23437e59f38c59ee4491f577`；新提交的 Process 与 AI handoff exact-head Actions 待验证。

---

## 2026-12-27 — Process lifecycle 暴露 5GHz KickStaRssiLow errno 检查失败

- Exact SHA `360030d395e8dd9e549db52814a4f67667c0b67c` 的 Process run #52090905566（job `161069229487`）失败，CI 报告：`5GHz KickStaRssiLow command must preserve errno`。
- 尚未据此认定产品源码缺陷或测试断言过时；下一步必须核对 `net_wifi.c` 两个频段的 KickStaRssiLow 调用、errno 保存/恢复与具体 checker 表达式。
- 本记录不声称该项已修复，也不把该 SHA 的失败扩散到其他提交。

---

## 2026-12-27 — 对齐 LAN full_restart_lan IAPP wait-status contract

- Process regression #52090390835 on SHA 7832016f60fc3e26e898bc44ef096865963ae095 completed its 156-step job and passed all earlier checks, then failed at check_process_lifecycle_integration.py:2103.
- The stale checker expected iappd_restart_status = system(...) and rc_service_start_status_with_errno(). Actual net_lan.c::full_restart_lan() uses iappd_restart_wait_status, clears errno before system(), captures errno immediately, normalizes with rc_service_system_command_status(), and logs normalized status/raw wait status/errno before aggregating the result.
- Aligned the regression assertion with the current raw-wait/errno/normalizer/diagnostic order. No product source change; the restart failure remains included in LAN restart's first-error aggregation.
- Parent SHA: 7832016f60fc3e26e898bc44ef096865963ae095. Exact-head Process rerun pending.

---
## 2026-12-27 — 对齐 LAN DHCP lease IAPP wait-status source contract

- Process regression #52089958521（SHA f5a4a0a）已通过 firmware-update shutdown hook 新断言，随后在 `check_process_lifecycle_integration.py:2012` 失败。
- 实际 `net_lan.c::udhcpc_lan_bound()` 使用 `iappd_wait_status = system(...)`、errno capture 和 `rc_service_system_command_status()`，失败时记录 normalized status/raw wait status/errno；旧 checker 仍匹配旧的 iappd_status 赋值及旧 normalizer 名称。
- 更新 checker 以检查当前调用变量、errno clear/capture/normalization 顺序和三字段日志；lease 已提交后 IAPP restart 失败仍只记录诊断，不返回 ancillary failure。无产品源码修改。
- Parent SHA：39714e047397ffe77af0c831ff05ccec17d5a754；新的 Process regression exact SHA 待验证。

---

## 2026-12-27 — 修正 hw_nat diagnostic compact-string assertion

- Wireless radio state #52089815794（SHA c480b1503bf458e6381dd5b185ea7feadba9d234）已通过 hw_nat command/wait-status/rollback 顺序断言，随后因 diagnostic string check 失败。
- check_wireless_radio_control_error.py 检查的是经过 compact() 的 wif_control() 函数体，诊断字符串内部空格同样被删除。将期望字面量改为 "%s:hardwareNATregistrationfailedfor%s(status=%d,wait_status=%d,errno=%d)"；用当前 net_wifi.c 紧凑源码比对通过。
- 没有产品源码修改；Parent SHA：f5a4a0ac9c908ec9a628dbba78417480c745b9d7；新的 Wireless radio state Actions 待验证。

---

## 2026-12-27 — 对齐 firmware-update shutdown hook 的 wait-status checker

- Process regression #52089406412（SHA `f8d44f016c4d65687c7f10fb2ebda4902cb121b3`）通过 buffered-write、Firefly、MiniDLNA、storage、PID identity、VPN、udhcpc、firmware snapshot 等多项合同后，在 `check_process_lifecycle_integration.py:1790` 失败。
- 实际 `flash_firmware()` 中的自定义 shutdown hook 已使用 `script_wait_status`、立即捕获 `script_errno`，通过 `rc_service_system_command_status()` 得到 `script_status`，并将 errno 纳入 abort/rollback。旧 checker 仍要求裸 `int script_status = doSystem(...)`。
- 更新 checker 检查 errno clear → raw wait call → errno capture → normalization → failure gate 顺序、三字段诊断以及停止 IGMP proxy 前失败门；同样将后续顺序引用改为真实 `script_call`。没有修改产品源码。
- Parent SHA：`c480b1503bf458e6381dd5b185ea7feadba9d234`；新的 Process exact-head Actions 待验证。

---

## 2026-12-27 — 修正 wireless hw_nat compact-source matcher

- Wireless radio state #52089406479（SHA `f8d44f016c4d65687c7f10fb2ebda4902cb121b3`）通过前面的 wireless radio/backend checks，最后在 `check_wireless_radio_control_error.py:107` 因 `hw_nat_call` 字符串匹配失败。
- 根因是 checker 对 C 函数体执行 `compact()`，删除字符串字面量中的空格；期望值却保留 `"iwpriv %s set hw_nat_register=%d"`。将期望形式改成 compact source literal `"iwpriv%ssethw_nat_register=%d"`。用当前 `net_wifi.c` 源片段人工比对确认两者一致；没有修改产品代码。
- Parent SHA：`95654aa325148c84c6638dedeb2337a110e43485`；新的 wireless exact-head Actions 待验证。

---

## 2026-12-27 — Rotate the rolling developer log window

- Preserved the oldest 100 of the 120 dated root records verbatim, reordered chronologically in `docs/dev-log/2026/12/part-087.md`; the archive contains 96243 UTF-8 bytes and is indexed by its Git blob SHA.
- Kept the newest 20 prior entries in `dev_log.md`; this rotation checkpoint is the newest 21st entry. No engineering history was deleted or rewritten.
- Current code baseline: `f8d44f016c4d65687c7f10fb2ebda4902cb121b3`. Exact-head CI: WAN DHCP callback #52089406464 SUCCESS; MiniUPnP select/parser/NFQUEUE, LLTD and ESRCH race regressions SUCCESS; Process inventory #52089406412, XY-C1 #52089406474 and HTTPD #52089406428 were still in progress at the last poll. Wireless radio state #52089406479 failed in the new checker at `hw_nat_call_at` due to a stale compact-source literal; the next source slice corrects that test expectation, not the already-normalized product code.
- AI handoff check #52089406581 failed because the root log hit 120 entries; this batch rotation restores the 20–119 root-window rule.

---

## 2026-12-27 — 对齐 modem 与无线 hw_nat 的 CI source contracts

- Process regression #52088905991（SHA a9affd05）失败于 IAPP stop checker。checker 对 helper body 执行全 whitespace removal，再搜索含有 shell argument space 的 /usr/bin/iappd.sh stop 字面量；这是断言本身错误。本提交用原始 helper 验证 system 命令，等待状态/errno/normalization 的顺序继续在紧凑代码上断言。
- WAN DHCP callback #52089081602（SHA e6160c55）失败于 NDIS checker 的 combined require。C source 的 ifconfig string 与空白归一化方法不匹配；本提交在原始函数体中依次查 errno clear、wait-status call、errno capture、normalizer、failure gate，并独立确认原始 ifconfig format 和 diagnostics。
- Wireless radio state #52088628096（SHA bb81cd94）失败于 workflow 两处 inline guards 仍期望旧 raw hw_nat doSystem() assignment；本提交按产品代码当前的 hw_nat_wait_status / errno / wireless_radio_command_error_status / rollback order 更新。
- 无产品源码修改；Parent SHA：650f0ab1f6cfec790fb763eb509b2df9fe17b958；更新后的 Process、WAN、Wireless exact-head Actions 待验证。

---

## 2026-12-27 — 修正 Wireless hw_nat 与 NDIS checker 的过时源码预期

- bb81cd94 Wireless radio state #52088628096 FAIL：workflow 旧 inline guards 仍要求 int hw_nat_status = doSystem(...)，并要求后续紧凑 source check 直接包含裸 doSystem("iwpriv ...")。实际产品实现已保存 raw wait status/errno 并使用 wireless_radio_command_error_status() 归一化，再向回滚传递负 errno。本提交更新这两个 guard，保留 errno 顺序、诊断与回滚检查。
- bb81cd94 的 USB modem identity / Process 回归因旧 check_modem_wan_start_status.py 断言 raw ifconfig 调用失败；a9affd05 已更新为 normalized ifconfig sequence，USB modem identity #52088906039 SUCCESS。
- a9affd05 WAN DHCP callback #52088905995 进一步暴露 check_usb_modem_dev_wan_status.py 精确匹配 normalizer 空白的问题：C 函数调用跨行。本提交用 whitespace-compacted body 验证 call/capture/normalization/failure order，且仍要求命令字符串和三字段失败日志。
- Parent SHA：e6160c55208923ad25ecf9b7c67dd72873e80f8b；本提交无线、WAN 与 Process exact-SHA Actions 待验证。

---

## 2026-12-27 — 对齐 NDIS ifconfig wait-status checker 的多行调用契约

- `91f7e4bc...` 的 Process regression #52088313132、WAN DHCP callback #52088313140 和 USB modem identity #52088313083 均因 stale checker 停在 NDIS ifconfig 行匹配：产品实现已改为多行 `interface_wait_status = doSystem(`、保存 errno、调用 `rc_service_system_command_status()`，但两个 checker 仍寻找旧的单行 `interface_status = doSystem(...)`。
- 确认 `launch_wan_usbnet()` 在 MTU read、MiniUPnP migration、identity publish 之后执行 ifconfig normalizer，再进入 firewall/DHCP startup；失败时日志记录 normalized status、raw wait status 与 errno。
- 更新 `check_usb_modem_dev_wan_status.py` 和 `check_modem_wan_start_status.py`，按照函数体实际结构验证 errno clear/capture、wait-status normalization、diagnostic 与生命周期调用顺序；没有产品源码修改。
- Parent SHA：`bb81cd9488bf60ea993b129934cd1d26971db784`；本提交触发的 exact-head Actions 待验证。

---

## 2026-12-27 — 归一化 hw_nat 无线接口注册的 raw wait status

- 扫描 `net_wifi.c` 时发现 `wif_control()` 在接口 UP 后调用 `iwpriv ... hw_nat_register`，将 `doSystem()` 的 shell wait status 原样传入接口回滚 policy；例如子进程 exit 1 的 wait status 256 会作为错误状态外泄，而不是无线 RC 层的负 errno 状态。
- 现先清 errno、保存 raw wait status/errno，调用既有 `wireless_radio_command_error_status()`（system 调用失败保留具体 errno，子进程失败为 `-EIO`），再将 normalized status 交给原有 interface rollback。日志同时保留 normalized status、wait status、errno；回滚及日志之后恢复 errno。
- 更新 `scripts/check_wireless_radio_control_error.py`，要求检查实际 hw_nat 调用的清理/捕获/归一化顺序、传递至回滚的状态及 errno 恢复。既有 `wireless_radio_policy.c` 已覆盖 normalization helper 边界。
- Parent SHA：`91f7e4bcdb9e05f5b2f308c018d6b3c94cf4af49`；新 wireless-radio-state exact-SHA Actions 待验证。

---

## 2026-12-27 — 更新 IAPP stop helper 的 Process source contract

- Process regression #52087766049（exact SHA `2ee54af9c294fb94e8cf3894cecf2a5bf66141ca`）在 `scripts/check_process_lifecycle_integration.py:1693` 因检查 stop group 内直接出现 `system("/usr/bin/iappd.sh stop")` 而失败。
- 当前 `services.c` 已将命令封装为 `stop_ralink_iappd_script()`，helper 清除 errno、保存 raw wait status/errno，并用 `rc_service_system_command_status()` 归一化；`stop_services()` 通过该 helper 调用。产品实现正确，问题仅是 checker 落后。
- 更新 Process source contract 检查 helper 调用、命令本身和 errno/归一化顺序；未改变产品源码。
- Parent SHA：`f62b550e0c73cd80649dc4f993803935a80c87e7`；新 SHA Process regression 待验证。

---

## 2026-12-27 — 对齐 PID 1 dev_init wait-status source checker

- Process regression #52087312374（exact SHA `fbc4179d21b8dc259735152ef5686182d8ab2afd`）于 `scripts/check_process_lifecycle_integration.py:87` 抛出 `ValueError: substring not found`。
- `init.c::init_main_loop()` 实际用 `dev_init_wait_status = system(...)` 捕获 raw wait status、保存 errno，再调用 `rc_service_system_command_status()`；integration checker 仍按旧 `dev_init_status = system(...)` 和 `rc_service_start_status_with_errno()` 搜索。
- 将 checker 的命令、errno capture 及 normalization source contract 同步到当前 PID 1 实现；与 `scripts/check_dev_init_boot.py` 的既有断言一致。仅修改测试脚本，不修改 PID 1 产品代码。
- Parent SHA：`7958126e5a1e8026b101fa4a58222869860cdeb8`；新 SHA Process Actions 待验证。

---

## 2026-12-27 — 同步 storage checker 的 _eval 返回值文档契约

- USB storage #52086697707（SHA `3e4215530d057920f3230cd1bd365ed9150f59c0`）在前 64 个步骤成功后，于 caller-graph checker 第 1249 行因旧 `_eval()` 注释短语断言失败。
- 实际共享头文件 `trunk/user/shared/src/shutils.h` 的现行契约为 `command exit code, or errno if execution/waiting fails`；此前旧注释文本已更新，`_eval()` 实现与 errno 行为未被该断言覆盖或判定为有缺陷。
- 将 storage workflow 的 source-contract 断言更新为现行头文件文案；无产品源码修改。
- Parent SHA：`fbc4179d21b8dc259735152ef5686182d8ab2afd`；新 SHA 的 storage Actions 待验证。

---

## 2026-12-27 — 恢复 Process workflow 并修正 PID 1 MTD source contract

- Process lifecycle #52086564650（SHA `d365a19d4bda19f7b3c9baea26a9ede4c2cab085`）在 `scripts/check_process_lifecycle_integration.py:67` 因 MTD wait-status source assertion 过时而失败；`init.c::handle_sig_fatal()` 实际已使用 `mtd_unlock_wait_status`、errno capture 和 `rc_service_system_command_status()`。
- 原提交 `d24f15b7...` 的 Git tree 路径映射错误，把 Python checker 内容写入了 `.github/workflows/process-lifecycle-regression.yml`，未更新实际 checker；因此 Process run #52087021132 没有创建 job，AI handoff #52087023977 也因 workflow 缺少 push/pull_request filters 失败。
- 本提交从完整父版本恢复 process workflow YAML，并把 MTD contract 修改写入正确的 `scripts/check_process_lifecycle_integration.py`；路径过滤器对 push 和 pull_request 都保留。无产品源码修改。
- Parent SHA：`d24f15b7d8b908fe4cdb9569f43a4ddb49983205`。新 SHA Process 与 AI handoff Actions 待验证。

---

## 2026-12-27 — 对齐 PID 1 MTD fatal-handler wait-status checker

- Process lifecycle #52086564650（exact SHA `d365a19d4bda19f7b3c9baea26a9ede4c2cab085`）已通过此前的 firmware-update snapshot/selective-rollback 回归及相关源检查，最终在 `scripts/check_process_lifecycle_integration.py:67` 失败。
- `init.c::handle_sig_fatal()` 当前执行 `mtd_unlock_wait_status = system(...)`，捕获 `mtd_unlock_errno`，调用 `rc_service_system_command_status()`，并在日志中同时报告 normalized status、raw wait status 和 errno。integration checker 仍要求旧的 `mtd_unlock_status = system(...)` 与 `rc_service_start_status_with_errno()`。
- 将 source contract 与同仓库 `check_dev_init_boot.py` 的现行断言对齐，检查 errno 清零 → wait-status 调用 → errno 捕获 → system-command normalization → 完整诊断参数顺序。仅修改 checker，不修改 PID 1 产品代码。
- Parent SHA：`3e4215530d057920f3230cd1bd365ed9150f59c0`。新 SHA Process Actions 待验证；无本地 checkout，不声称本地执行 checker。
  
---

## 2026-12-27 — 统一 USB printer hook 顺序断言的索引坐标

- USB storage #52086291937（SHA `02806aad405c8a55b1706c2617785ff56114f944`）在 printer hook checker 最后顺序元组失败，前置声明、errno clear 检查均已通过。
- 失败原因是比较 `hook_errno_clear_at` / `hook_command_at`（相对完整 `printer_start`）与 `hook_launch.index(...)`（相对子切片 `hook_launch`）的偏移量，坐标基准不一致。
- checker 现在统一从完整 `printer_start` 计算 errno capture、normalization、failure gate、aggregation 的绝对位置，并在同一坐标系中比较；hook 子切片仍负责校验局部语句确实存在。无生产代码修改。
- Parent SHA：d365a19d4bda19f7b3c9baea26a9ede4c2cab085。当前 run fail 是 source-checker 索引逻辑问题，需新 SHA Actions 验证。

---

## 2026-12-27 — 修正 firmware-update rollback checker 的函数名参数

- Process inventory/lifecycle run #52086049989（SHA `7e7445422cd4ab04a12d4c193e349921fe9900c9`）中 firmware-update snapshot 和 selective rollback regression 本身 PASS，随后 inline checker 抛出 `AssertionError: missing function definition: flash_firmware(void)`。
- 根因已明确：`c_function_body(source, function_name)` 内部自行追加 `(` 搜索函数定义，调用端却传入了含括号的 `flash_firmware(void)`，实际搜索字符串成为 `flash_firmware(void)(`。`rc.c` 中 `static int\nflash_firmware(void)` 定义存在且无需改产品源码。
- 将 checker 参数改为裸函数名 `flash_firmware`，让 helper 匹配真实定义并保留前一行 `static` 声明校验。新 SHA 的 Process lifecycle workflow 待验证。
- Parent SHA：02806aad405c8a55b1706c2617785ff56114f944。此为 CI source-checker false failure，产品 rollback policy test 已经 PASS。

---

## 2026-12-27 — 修正 USB printer hook errno-clear 顺序检查边界

- USB storage #52085513995（SHA `7013c1cc085b5f52031da627fcd8792a25b1bb59`）继续在 caller graph step 失败。对照 traceback 行号与该 SHA 的 exact workflow/source 后，失败实际来自 `assert "errno = 0;" in hook_launch`，不是声明检查。
- `hook_launch` 子切片从 `hook_wait_status = doSystem(...)` 开始，因此不会包含该命令之前的 `errno = 0;`。生产 `exec_printer_daemons()` 在 hook 分支中先清 errno 再执行命令，逻辑正常。
- checker 改为在完整 `printer_start` 函数体定位 command 前最近的 errno clear，再断言 clear → wait-status call → errno capture → normalization → failure gate → aggregation 顺序。只改测试契约，不改产品代码。
- Parent SHA：7e7445422cd4ab04a12d4c193e349921fe9900c9。新 SHA storage workflow 待验证。

---

## 2026-12-27 — 归一化 VPN client up/down hook 的 shell wait status

- 检查确认 `ipup_vpnc_main()` / `ipdown_vpnc_main()` 是 RC applet `ip-up.vpnc` / `ip-down.vpnc` 的返回函数；RC dispatcher 将 applet 返回值经 `rc_timezone_command_result()` 返回。
- 两个 callback 曾将 `doSystem()` 的原始 `system(3)` wait status 传给 `route_status_accumulate()`；child exit 1 的 raw wait status 常见为 256，若作为 applet exit status 返回，会被低 8 位截断为 0，导致调用者误判成功。
- 新增 `vpn_client_callback_script_status()`：清空 errno、捕获 raw wait status 与 errno、经 `rc_service_system_command_status()` 归一化为 errno-style status；up/down 使用相同 helper，既有 down cleanup 次序不变。新增回归覆盖 0/256/15/-1+errno，并扩展 VPN source checker 与 workflow path filters。
- Parent SHA：7013c1cc085b5f52031da627fcd8792a25b1bb59。本提交尚未运行；无本地完整 checkout，不声称本地测试通过。

---

## 2026-12-27 — 修正 USB printer hook 声明检测的函数体切片误差

- USB storage #52084956111（SHA `468d5abf40aebd866f40243bc9f1a0022d7df3c2`）的 caller graph 检查在 line 491 失败；前置 RWFS/MTD、daemon 与 stop policy regression 均通过。
- 第二次检查表明 `services_usb.c` 中声明 `int hook_wait_status, hook_errno;` 确实存在，但 `function_body()` 生成的 `printer_start` 片段未稳定包含该局部声明（嵌套函数体抽取边界不适合检查作用域声明）。
- 将该声明断言改为在完整 `services_usb.c` 源文件文本中检查；命令调用及 errno normalization 顺序仍在 hook 子片段中检查。纯 checker 修复，不改产品代码。
- Parent SHA：cb0d4c9f4dc8fad6579da67655ed0e35b9987958。新 SHA USB storage workflow 待验证。

---

## 2026-12-27 — 同步 GPIO 与 firmware-update wait-status source contracts

- Exact SHA `468d5abf40aebd866f40243bc9f1a0022d7df3c2` 的 Shared `_eval` workflow #52084956026 SUCCESS：GNU89/ASan/UBSan 的 redirection、signaled-child normalization、synchronous wait cleanup 与 source contract 全部通过。
- GPIO lifecycle #52084956162 的 C policy binaries 全通过，最后 checker 失败于 `check_gpio_btn_lifecycle.py:205`：它仍要求 `WEXITSTATUS(status)` 直接出现在 `_eval()`，而产品现在正确委托给 `shutils_eval_wait_status_result()`。checker 改为验证 helper 集成以及 WIFEXITED/WEXITSTATUS/EIO policy；GPIO workflow path filter 同步新增 helper 头文件。
- Process lifecycle #52084462649（parent SHA `08969a061364341d5f1778264add9e835734b8a1`）在 firmware-update service snapshot regression 的 inline Python line 340 失败：checker 对 C 源先删除所有空格，再查找包含空格的 shell 字符串，导致 iappd/ddnsto 两个合法启动命令都匹配失败。改为在原始函数体检查 wait-status 命令和 normalization 顺序，保留命令参数内部空格。
- 本提交只修正两个 source checker/workflow contract，不改产品 C；准确 SHA Actions 待验证。未本地运行 checker。

---

## 2026-12-27 — 修复 _eval 被信号终止子进程返回 raw wait status

- 审查 `shutils.c::_eval()` 发现同步子进程退出处理仅对 `WIFEXITED` 解码；否则直接返回 `waitpid()` raw status。SIGTERM 的状态值通常为 15，会被调用者误认成 errno 15。
- 新增 `shutils_eval_wait_status_policy.h`：正常退出保留 `WEXITSTATUS`；子进程非正常终止统一返回并设置 `EIO`。`_eval()` 公共返回边界使用该策略，waitpid 本身错误仍保留实际 errno。
- 新增真实 fork/waitpid regression：正常 exit 0/7 保留，SIGTERM → EIO；扩展 shared-eval workflow 的 GNU89 + ASan/UBSan 步骤和 source checker，并更新 API 返回契约。
- Parent SHA：a2290586381568dee9c365f75372062cd7583bd3。无本地完整 checkout，未声称本地编译/运行；由新 SHA Actions 验证。

---

## 2026-12-27 — 修正 USB printer hook checker 的声明切片边界

- USB storage run #52084185922（SHA `122f000e08f0e168a35cdc415c095b6977fcea57`）的 storage caller graph 仍在 printer hook contract assertion 失败；前序 RWFS/MTD、Optware、storage eject、printer daemon regression 与 source graph assertions 均通过。
- 根因是 checker 先将 `hook_launch` 切片起点设为 `hook_wait_status = doSystem(...)`，随后错误地要求该切片包含位于命令之前的局部声明 `int hook_wait_status, hook_errno;`。
- 将声明断言改为检查完整 `printer_start` 函数体；wait-status command、errno capture、normalization、error gate 与 first-status aggregation 仍只在 hook 子切片中按顺序检查。不改生产源码。
- Parent SHA：`08969a061364341d5f1778264add9e835734b8a1`。Actions 已通过的独立步骤不因该 checker 修正重新解释；新 SHA storage workflow 待验证。

---

## 2026-12-27 — 对齐 Ralink IAPP stop checker 与 wait-status wrapper

- Process lifecycle #52084185863（SHA `122f000e08f0e168a35cdc415c095b6977fcea57`）通过 Process inventory、GNU89/ASan/UBSan policy tests 和 Ralink IAPP shell regression 后，失败于 `scripts/check_optional_app_start_status.py:218`。
- 产品 `services.c` 已将直接 `system("iappd.sh stop")` 放入 `stop_ralink_iappd_script()`，捕获 raw wait status 和 errno，再由 `rc_service_system_command_status()` 归一化；`stop_services()` 通过 `RECORD_SERVICE_STOP` 调该 helper。旧 checker 仍期望 macro 直接包含 system()，因此错误失败。
- 更新 checker 校验 stop_services 的 helper 调用以及 helper 的 errno 清零、wait-status 捕获、归一化、errno 恢复和返回顺序；不改产品实现。新 exact-head Process Actions 待运行。
- Parent SHA：`5d514fb1f76421eff5ca906e512d75085430dc52`。未本地执行 Python checker。

---

## 2026-12-27 — 对齐 OpenVPN TAP bridge checker 与命令状态归一化

- OpenVPN PID-file authority #52083738706（产品 SHA `2fdef56385d87273dc4cce09eb2418a63834de2b`）在 missing PID-file authority 和 shared procfs argv regression 后通过，但 TAP bridge step 的 checker 因 `openvpn_tapif_stop()` 已不再直接 `return doSystem(...)` 而抛出 ValueError。
- 生产函数现在先清零 errno，捕获 `doSystem()` 的 raw wait status 与 errno，再返回 `openvpn_command_wait_status(status, command_errno)`；该 helper 使用 `rc_service_system_command_status()` 将系统 wait result 转为 errno-style status。旧 checker 仍期待 raw direct return。
- 更新 `scripts/check_openvpn_tap_bridge_status.py`，保留 interface-down → bridge detach → failure propagation 顺序断言，并检查 remove-device command 的 errno clear、wait-status capture、normalized return 顺序；不改产品 C。
- Parent SHA：`122f000e08f0e168a35cdc415c095b6977fcea57`。无本地 checkout，未声称本地执行 Python checker。

---

## 2026-12-27 — 修正 PID 1 wait-status checker 的多行参数匹配

- `b949287...` 的 Process inventory/lifecycle #52083799440、PID 1 mdev #52083799409、AliyunDrive lifecycle #52083799396 均因同一条 checker 断言失败。
- `rc.c::init_router()` 的 copyscripts 日志参数跨多行排版；前次 checker fix 用连续原始字符串检查三项参数，Actions 抛出 AssertionError。wait-status/errno capture 和 `rc_service_system_command_status()` 顺序断言都已通过。
- 对 logger 参数片段去除空白后再比较，保留完整参数检查；不改 PID1 产品 C。由本提交重新触发相关 exact-head workflows。
- Parent SHA：1bfee51885e3c5f72e280fd09cd759a87206c98a。本地未运行 Python checker。

---

