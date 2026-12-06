## 2026-12-06 — Align QMI hotplug source contracts with retry-safe CID removal

- Exact `828e6e14` USB modem WDM/NDIS workflow #47682245504 failed only in its inline discovery/NDIS checker: line 356 still searched `unlink(QMI_CLIENT_ID)` after the WDM REMOVE path had moved to `config_file_unlink_staged(QMI_CLIENT_ID)`.
- Exact `828e6e14` storage hotplug #47682245465 independently failed at line 103 of its embedded caller-graph checker for the same stale raw-unlink token. Updated both to require the bounded helper, reject raw CID unlink, and retain the pre-existing invalid-action guard ordering. `828e6e14` NVRAM audit #47682245559 PASS; its process inventory run #47682245480 PASS; the fail-closed process workflow is still running at this point. XY-C1 build run #47682245454 was in progress, so no hardware-level claim.
- This is source-contract-only for the QMI implementation already committed as `828e6e14`; shared helper runtime/fault injection remains covered by the storage-host regression. Hardware L4 NOT VERIFIED.

---

## 2026-12-06 — Align process-lifecycle workflow with retry-safe printer PID cleanup

- Exact `99bd5df4` process-lifecycle fail-closed run #47681809629 passed the earlier inventory steps but failed in its inline `Verify USB printer daemons require confirmed post-exec readiness` contract: it still required raw `unlink(pid_file)` and ordered the fork around that obsolete token.
- Updated the inline contract to require the shared bounded unlink helper, reject raw PID unlink, preserve the process-presence gate → helper cleanup → fork order, and assert the shared EINTR fault-injection test is present. Production code unchanged; this closes the second checker drift for the same 99bd5df4 code change.
- On exact `828e6e14`, Process lifecycle inventory #47682245480 PASS, HTTPD #47682245586 PASS, WAN DHCP #47682245475 PASS, AP/router #47682245484 PASS, WAN teardown #47682245592 PASS, PPP #47682245464 PASS, detect_link #47682245478 PASS, 802.1x #47682245602 PASS, select/UDP/NFQUEUE/AI/workflow-size PASS. USB modem #47682245504 still failed and is under investigation; USB storage #47682245465, NVRAM #47682245559, process fail-closed #47682245466, XY-C1 #47682245454 were pending at this checkpoint. Hardware L4 NOT VERIFIED.

---

## 2026-12-06 — Make QMI CID marker teardown EINTR-safe

- Two QMI teardown paths still removed the same CID identity marker with raw one-shot `unlink(QMI_CLIENT_ID)`: module reload's `remove_qmi_client_id_marker()` and WDM hotplug's exact-owner REMOVE reconciliation. A transient EINTR could abort module cleanup or leave the owner tuple partially retired even though the marker could safely be removed.
- Both paths now use `config_file_unlink_staged()`. WDM's existing fail-closed owner gate, global QMI session lock, status mapping and post-unlink CID/PDH verification remain in the same order; non-retryable errors still preserve recovery state. Added source contracts for the lock/gate/helper/status/verification ordering and ensured the shared EINTR fault-injection regression is tracked.
- USB-printer stale PID retry change is in `99bd5df4`; its first exact USB modem run `#47681809733` failed only because `check_usb_printer_nvram.py` expected raw `unlink(pid_file)`. The follow-up checker fix is in `aadb2dcc`. Exact QMI CI pending at this commit. Physical router L4 NOT VERIFIED.

---

## 2026-12-06 — Align USB printer checker with retry-safe PID cleanup

- Exact `99bd5df4` USB modem identity workflow #47681809733 reached `check_usb_printer_nvram.py`, then failed because its launcher ordering assertion still searched for raw `unlink(pid_file)` after the production stale-PID cleanup had moved to `config_file_unlink_staged(pid_file)`.
- Updated the checker to require process-presence gate → bounded unlink helper → fork order, reject raw unlink, and ensure the shared helper retry limit plus injected unlink regression remain present. This is checker-only; production cleanup was already committed in `99bd5df4`.
- Exact `99bd5df4` storage hotplug #47681809726, NVRAM audit #47681809713, XY-C1 #47681809730, HTTPD #47681809622 and process-lifecycle jobs #47681809629/#47681809618 were still in progress at the last poll; storage workflow validation #47681809621 PASS. Physical router L4 NOT VERIFIED.

---

## 2026-12-06 — Retry USB printer stale-PID cleanup after EINTR

- `start_usb_printer_daemon()` already refuses to remove a live PID marker until the process inventory is complete and ABSENT. Once that safety gate passed, it used a one-shot `unlink(pid_file)`: a transient EINTR needlessly aborted an otherwise safe printer daemon start.
- Routed stale PID removal through `config_file_unlink_staged()`. ENOENT remains idempotent; non-retryable errors still prevent the fork and preserve the original error. Added storage workflow source assertions to retain the process-inventory → safe cleanup → fork order and require no raw PID unlink.
- Storage-hotplug CI now also compiles/runs the shared injected unlink retry regression under ASan/UBSan and tracks its header/test in push and PR filters. Exact-head Actions pending. Physical router L4 NOT VERIFIED.

---

## 2026-12-06 — Finish HTTPD embedded VPN lease cleanup contract migration

- Exact `ef127fcc` HTTPD Security #47681328385 passed its earlier lease-prune check after the first workflow correction, then reached a second legacy assertion in the same embedded Python checker: it still required raw `unlink(VPN_SERVER_LEASE_FILE)` in `clear_vpns_lease_file()`.
- Updated this second assertion to require bounded helper removal for both the OpenVPN PID marker and VPN lease snapshot, and forbid raw `unlink()` inside the locked clear function. This matches the implementation's locked marker order and prevents the source contract from regressing to one-shot cleanup.
- Exact `ef127fcc` NFQUEUE #47681328363 PASS; workflow-size guard #47681328294 PASS; AI handoff contract #47681328282 PASS. HTTPD Security failed only at this second stale assertion. Physical router L4 NOT VERIFIED.

---

## 2026-12-06 — Update HTTPD workflow VPN lease-pruning contract

- Exact `3d1176ef` HTTPD Security #47680937951 failed at `Check VPN server lease pruning fails closed`, because its embedded source checker still demanded raw `unlink(temp_path)` after `vpns_prune_lease_file()` had moved to the shared bounded EINTR cleanup helper.
- Updated that embedded contract to require `config_file_unlink_staged(temp_path)`, forbid the raw unlink, and verify the shared helper's retry limit plus syscall-injected regression test. The workflow already watches all RC source and workflow paths.
- Exact `319feca0` starts fresh VPN lifecycle/OpenVPN credential runs after related checker updates; HTTPD Security was queued at last check. Physical router L4 NOT VERIFIED.

---

## 2026-12-06 — Align all OpenVPN cleanup source contracts with bounded unlink

- Exact `3d1176ef` Actions exposed three checker regressions from the new helper migration: OpenVPN lifecycle still expected raw hook/PID/lease/export-temp unlinks; OpenVPN credential checker evaluated `lease_clear` before defining it; and its RC clear contract likewise still referenced raw unlink.
- Updated the lifecycle checker expectations for server/client hook teardown, OpenVPN PID/lease marker clear, and previous client-export temp cleanup to `config_file_unlink_staged()`. Moved the no-raw-unlink assertions below both actual function-body extractions in the credential checker, avoiding the earlier `NameError`.
- Exact `3d1176ef`: process inventory SHA job #47680937960 PASS; VPN lifecycle #47680938038 FAIL only at stale `unlink(vpns_scr)` assertion; OpenVPN credential #47680937968 FAIL only at checker `NameError`; HTTPD auth #47680937951 also failed at an independent VPN lease-pruning checker assertion. New exact-head CI pending after these checker fixes. Router L4 NOT VERIFIED.

---

## 2026-12-06 — Complete EINTR-safe VPN temporary and marker cleanup contracts

- The exact `2d075f2e` VPN-server workflow exposed a malformed compiler continuation in the newly added shared unlink test step: the shell received a literal backslash argument. Rewrote the compile/run commands as single lines.
- The same exact SHA OpenVPN credential workflow found stale source-contract assertions expecting raw `unlink()` calls after the new helpers were adopted. Updated the client hook, OpenVPN lease clear, and RC lease clear expectations to the bounded helper; the next exact SHA will rerun both workflows.
- Also routed `vpns_prune_lease_file()` failure cleanup of its `/tmp` staged lease snapshot through `config_file_unlink_staged()`, and added an integration assertion. This retry is cleanup-only: the original lease operation errno remains restored before returning.
- Exact `1866cc21` VPN workflow was still running its initial OpenVPN unit steps at the last poll; its compile step is expected to fail until this workflow correction. Physical router L4 NOT VERIFIED.

---

## 2026-12-06 — Apply bounded unlink retry to OpenVPN cleanup paths

- The VPN lease clear now uses `config_file_unlink_staged()` for the PPP/OpenVPN lease marker paths. Review of the OpenVPN-specific restart/stop path found the parallel `openvpn_server_lease_clear()` still performed one-shot raw unlink for the PID marker and lease snapshot; the script hook removals and stale client-export cleanup did too.
- Routed all five OpenVPN unlink operations (server/client hook scripts, PID marker, lease snapshot, and prior export config) through the shared bounded EINTR helper. The server lease PID-before-snapshot ordering and lease-lock scope are unchanged.
- Extended `check_vpn_server_lifecycle.py` to reject any raw `unlink(` in `vpn_openvpn.c`, require all five helper calls, and enforce the locked lease-marker order. The VPN workflow already compiles/runs the shared syscall-injected EINTR regression from the previous slice. Exact-head Actions pending; physical router L4 NOT VERIFIED.

---

## 2026-12-06 — Make VPN lease marker cleanup EINTR-safe

- `clear_vpns_lease_file()` validated the persistent lease inventory, removed peer routes and held the shared lease lock, but then performed raw one-shot `unlink()` calls for the OpenVPN PID marker and lease snapshot. A transient `EINTR` aborted the clear/restart even though the files were safe to remove, leaving stale identity state.
- Switched both removals to the shared `config_file_unlink_staged()` bounded EINTR helper. The existing order is preserved: peer cleanup first, then OpenVPN PID marker, then lease inventory, all before releasing the lease lock; a non-retryable failure still aborts and preserves the errno.
- Extended the VPN source checker to require both helper calls and no raw unlink, and the VPN workflow now compiles/runs the shared unlink fault-injection regression under ASan/UBSan. Exact-head Actions pending. Physical router L4 NOT VERIFIED.

---

## 2026-12-06 — Exact-head storage hotplug regression green

- Exact main `aea4eab544dc616e757e2491c9667d0a6265cab8`: USB storage hotplug stability #47680181590 PASS after the checker loaded both `storage_home_link_policy.h` and `tests/storage_home_link_policy.c`. This closes the consecutive checker-only failures on 98c/bb961; the production readlink guard and GNU89 policy regression passed the full workflow.
- Exact-head XY-C1 #47680181362 PASS as host-only; firmware Build, TRX verification and artifact upload were skipped, so this is not L3. AI handoff #47680181376, HTTPD #47680181371, NFQUEUE #47680181461, MiniUPnP select/UDP #47680181343/#47680181401 and 802.1x #47680181338 PASS. Physical router L4 remains NOT VERIFIED.

---

## 2026-12-06 — Load home-link policy inputs in storage source checker

- Exact `bb9615ad` Storage hotplug run #47679894864 passed all preceding storage regressions and the media-link source contracts, then exposed a checker-only `NameError`: the newly added home-link policy assertions referenced `storage_home_link_policy` and `home_link_test` without loading those two files.
- Added explicit reads for `storage_home_link_policy.h` and `tests/storage_home_link_policy.c` alongside the other storage source inputs. No production code changed.
- Exact `bb9615ad` XY-C1 #47679894856 completed `success`, but all firmware Build/TRX/artifact steps were skipped (host-only); this is not L3. Exact `2cef8971` Process lifecycle #47679813731 PASS (141 steps). Physical router L4 NOT VERIFIED.

---

## 2026-12-06 — Normalize home-link readlink length contract

- Exact 98c188ed Storage run #47679591376 reached the final storage source checker; the production readlink bound, new symlink target policy and C policy regression were present, but the checker failed because it expected an uncast expression while the implementation correctly uses `(size_t)home_admin_link_length`.
- Normalized whitespace in the extracted function and updated the assertion to require the casted bound check. No production source behavior changed in this checker-only slice.
- Exact 98c Process inventory #47679591332 was cancelled by the follow-up commit before completion. Exact 2cef Storage #47679814123 and Process #47679813731 are queued/in progress; no exact-head conclusion yet. Physical router L4 NOT VERIFIED.

---

## 2026-12-06 — Confine descriptor-relative staged unlink to leaf names

- Review of `config_file_unlink_staged_at(directory_fd, stage_name)` found that it accepted any non-empty string. `../name` or `subdir/name` could escape the intended leaf entry even though the parent directory descriptor was pinned.
- The helper now rejects names containing `/`, plus `.` and `..`, with `EINVAL` before issuing unlinkat. Its production caller passes a basename from `config_file_open_parent_dir()`, so the stricter contract preserves the current call path while hardening future callers.
- Added GNU89 regression coverage with parent and nested sentinel files; invalid names must not reach the unlinkat syscall hook and neither sentinel may be removed. Both storage workflow source-contract copies require the guard and test marker. Physical router L4 NOT VERIFIED.

---

## 2026-12-06 — Preserve unrelated symlinks during storage home-link restoration

- Follow-up review found that the preceding lstat guard accepted every symlink at /home/admin, although only the managed /home/admin -> /home/root link may be replaced. A dangling or file-target symlink to an unrelated location could still be silently removed during USB eject cleanup.
- The production path now calls readlink without following the link and permits replacement only when the target bytes exactly equal /home/root, or when lstat confirms the path is absent. Unrelated symlinks and non-symlink nodes are preserved; readlink errors and oversized targets abort before unlink.
- Extended the GNU89 policy regression for the exact managed target, unrelated symlinks, EACCES/ENOENT/ENAMETOOLONG readlink failures, missing paths, regular/special entries and lstat failures. Updated the source checker and storage workflow to require lstat -> readlink -> exact target comparison -> policy gate -> EINTR-safe unlink -> symlink.
- Parent 53d3c0a71c350cfe4a173835160ce608ccb44de5; exact-head Storage sanitizer/source-contract and XY-C1 Build/TRX/artifact are pending. Physical router L4 remains NOT VERIFIED.

---

## 2026-12-06 — Finish process checker migration to EINTR-safe media rollback

- Exact 5f96aa8f Process lifecycle #47679131693 passed the updated first media-link contract block but then failed at a second legacy assertion in the same checker: it still required raw `unlinkat(link_directory_fd, link_name, 0)` in `create_mp_link_impl()`.
- Updated the duplicate media-create assertion to require both shared rollback helpers and forbid the raw unlink/unlinkat operations. This keeps the path and pinned-parent branches explicitly tested; the inventory first-error assertions remain.
- The exact e606 Storage run #47679220230 was still executing its independent regression sequence; the previous 5bce Storage run failed only at the now-updated `/home/admin` ordering assertion. Physical router L4 NOT VERIFIED.

---

## 2026-12-06 — Update home-link checker for bounded unlink retry

- Exact 5bce3b74 Storage hotplug #47679004177 passed the media-link rollback contract and C storage graph, then failed later in `check_storage_safe_remove.py` because a second assertion still searched for raw `unlink("/home/admin")` to order the lstat gate.
- Changed the ordering assertion to locate `config_file_unlink_staged("/home/admin")` instead, and explicitly require the raw unlink to be absent. This retains the destructive-replacement safety ordering while matching production's bounded EINTR retry.
- Exact 5bce XY-C1 #47679004090 PASS (host-only/no firmware input change; Build and TRX steps skipped, so not L3). 5bce Storage failed only at this stale source-contract lookup; exact 5f96 Process run #47679131693 was still running after the checker implementation update. Physical router L4 NOT VERIFIED.

---

## 2026-12-06 — Align process lifecycle source check with EINTR-safe media-link rollback

- Exact 5aef7082 Process workflow #47678807420 failed only in `check_process_lifecycle_integration.py`: the shared-library/RC integration check still demanded raw `unlink(link_path)` in `create_mp_link_impl()`, despite the production rollback moving to bounded EINTR-safe helpers.
- Updated the checker to require both pinned-parent `config_file_unlink_staged_at()` and fallback `config_file_unlink_staged()`, and reject the old raw unlink/unlinkat paths. The existing checks for incomplete inventory rejection and first-error preservation remain.
- Exact 5aef Storage #47678807270 also failed at its stale storage checker assertion; fixed separately in 5bce3b74. Exact 5bce Storage #47679004177 and XY-C1 #47679004090 were still in progress at this checkpoint. Physical router L4 NOT VERIFIED.

---

## 2026-12-06 — Update storage safety checker for EINTR-safe mount rollback

- Exact 8f2e66c8 storage-hotplug #47678548459 failed in `scripts/check_storage_safe_remove.py` after all prior C test steps and the storage caller graph succeeded. The final source assertion still required raw `unlink(link_path)`, while production now uses `config_file_unlink_staged_at(link_directory_fd, link_name)` and `config_file_unlink_staged(link_path)`.
- Updated the checker to require both helper-based rollback branches, reject raw path/descriptor unlinks and continue to require `first_error` propagation. This makes the checker enforce the new EINTR-safe semantics instead of reverting to the legacy implementation.
- Exact 5a `/home/admin` cleanup tests and new helper tests were queued/in progress; exact 5a Storage #47678807270, XY #47678807252 and NVRAM #47678807313 still pending at last poll. Parent f06 NFS/Storage/storage-enable/Samba/NVRAM all PASS; its XY build still pending TRX/artifact. Physical router L4 NOT VERIFIED.

---

## 2026-12-06 — Retry managed home-link removal after EINTR

- A follow-on audit found the last raw unlink in `services_stor.c`: `restore_home_dir()` first protects `/home/admin` with an `lstat()` gate (only a managed symlink or a missing entry is replaceable), but then performed one direct unlink. EINTR could leave the stale managed link in place and fail storage teardown instead of restoring the canonical `/home/root` link.
- Switched the unlink to `config_file_unlink_staged("/home/admin")`, preserving the lstat/non-symlink safety check. Captures errno only when the helper fails; helper success on ENOENT stays success.
- Extended `config_file_sync_parent_path.c` with injectable path unlink regression for transient EINTR, bounded persistent EINTR with the path preserved, ENOENT idempotency and EACCES preservation. The parent commit's descriptor-relative unlinkat regression remains in the same fixture.
- Updated storage-hotplug source contract to require the helper, forbid raw `unlink("/home/admin")`, preserve source order after lstat preflight, and require both cleanup test cases.
- Parent f06 NFS #47678087103, Storage #47678086902, storage-enable #47678087078, Samba #47678086849 and NVRAM #47678087003 PASS. Parent 8f Storage #47678548459 queued, XY #47678548275 in progress before Build. Physical router L4 NOT VERIFIED.

---

## 2026-12-06 — Retry mount-link rollback after incomplete mount inventory

- `create_mp_link_impl()` creates a media link while scanning `/proc/mounts`, but only returns it after it validates the full stream. If a later row is malformed or read/close fails, it intentionally refuses the link and rolls back. That rollback used raw `unlinkat()` on a pinned parent or raw `unlink()` on the fallback path; EINTR could leave a rejected mount link visible.
- Replaced both raw calls with `config_file_unlink_staged_at(link_directory_fd, link_name)` and `config_file_unlink_staged(link_path)`. The preferred descriptor-relative path remains confined to the pinned directory. ENOENT succeeds idempotently, EINTR receives the shared bounded retry, and other errors propagate.
- Extended `config_file_sync_parent_path.c` with an injected unlinkat syscall seam. Regression covers transient EINTR success, bounded persistent EINTR with the symlink retained, ENOENT idempotency and EACCES failing once while preserving the symlink.
- Updated storage-hotplug source contract to require both shared cleanup helpers, prohibit raw path/descriptor unlinks in the rollback block and require the new regression.
- Parent f06: exact NFS #47678087103, storage #47678086902, storage-enable #47678087078 and Samba #47678086849 PASS. XY #47678086764 still at Build; NVRAM #47678087003 still at ioctl/kernel caller audit. Physical router L4 NOT VERIFIED.

---

## 2026-12-06 — Retry NFS exports staged-file cleanup interruptions

- The production `write_nfsd_exports()` had ten raw `unlink(staged_path)` attempts spanning custom symlink setup, generated exports output and failure cleanup. One site was an immediate second unlink after the first attempt failed. Transient EINTR could cause an avoidable export-generation failure or leave a private temporary exports file.
- Routed all nine distinct staged cleanup sites through `config_file_unlink_staged()`. The shared helper treats ENOENT as idempotent success, retries EINTR within eight interruptions and preserves non-EINTR errno. Removed the redundant second one-shot attempt because the helper already retries.
- Extended `nfsd-start-stability.yml` to require the shared helper include, require helper-based staged cleanup, and reject raw `unlink(staged_path)` in the production writer.
- Parent exact Samba #47677725454 PASS; its C regression covers transient EINTR recovery, bounded exhaustion with path preservation and EACCES propagation. Parent 2d XY #47677725507 and NVRAM #47677725559 were still in progress; no L3 claim. Physical router L4 NOT VERIFIED.

---

## 2026-12-06 — Retry interrupted unlinks in the production Samba journal

- Followed the previous passdb EINTR fix through the actual four-file transaction engine. `samba_config_transaction.h` maintained its own raw `unlink()` calls for first-run rollback, temporary journal cleanup, decision-marker removal and snapshot cleanup; therefore the new helper in `samba_passdb_policy.h` did not protect these production paths.
- Routed all 15 transaction-journal deletions through the existing `config_file_unlink_staged()` helper. It treats ENOENT as idempotent success, retries EINTR within the shared eight-interruption budget, and preserves non-EINTR errors while leaving the path intact after exhaustion.
- Added fault injection at the real `samba_config_transaction_restore_file()` call site: transient EINTR retries and removes the first-run passdb, retry exhaustion is bounded and preserves the file, and EACCES is returned after one attempt. The source checker now forbids raw `unlink()` in the production transaction header and requires the shared helper on all journal writer/rollback/cleanup paths.
- Parent `dc944a92fc2fc529f778b7e20d0e2878cc95b41d`; exact-head Samba host sanitizer/source contract and XY-C1 Build/TRX/artifact are pending. Physical router L4 remains NOT VERIFIED.

---

## 2026-12-06 — Fail closed on HTTPD mode reads before reboot and WAN NAT mode changes

- Extended manual-commit read protection to reboot handling: `ej_notify_services()` also used unchecked `nvram_get_int("nvram_manual")`. A backend error could collapse to auto mode and let reboot handling proceed with an incorrect durability decision. It now uses the checked getter and commit-mode policy; an unreadable setting cancels reboot without clearing dirty/restart state, while manual mode remains explicit.
- Fixed a second checked-consumer gap in `validate_asp_apply()`: setting `wan_nat_x` decided whether to update `sw_mode` via unchecked `nvram_get_int("sw_mode")`. A read error appeared as a non-AP mode and could force an AP into router mode. The new preflight reads `sw_mode` before writing `wan_nat_x`, aborts on error, preserves AP mode 3 and applies a mode update only for other modes after successful preflight.
- Added GNU89 policy cases for AP/non-AP decisions and NVRAM read-error rejection. Extended the HTTPD source contract to require both checked reads before side effects and prohibit the unchecked getters.
- Exact parent `c2ae1cad139941406e0c32020bd9047c1fbc5823` checks: XY path-detector workflow #47677017411 had not completed detector tests/target build at last poll; the descendant cf1 storage #47676668648, Process #47676668787, and NVRAM #47676668622 all PASS. Samba #47676668561 and HTTPD security #47676668644 PASS. New exact-SHA HTTPD/XY checks are pending. No new L3 or physical L4 claim.

---

## 2026-12-06 — Cover all RC source headers in the XY-C1 workflow trigger

- The previous commit added the missing Samba passdb header explicitly, but a broader audit of 41 local includes in `services_stor.c` found at least 18 additional production headers omitted from the top-level XY-C1 GitHub path filter. Examples include process inventory, storage locks/daemon policies, Samba and FTP policy headers, `notify_rc.h`, `nvram_linux.h` and `switch.h`.
- This was a genuine gate hole: the fail-safe Git-tree detector classifies unknown production paths as firmware inputs, but GitHub's top-level path filter runs before that detector. A production header omitted from the allowlist can silently skip XY-C1 entirely when changed alone.
- Replaced the one-off Samba header trigger with `trunk/user/rc/src/**`. The detector itself remains authoritative: every production RC source/header is build-required, while paths under `tests/` are host-only and skip the MIPS build.
- Extended `test_xy_c1_firmware_inputs.py` to require the wildcard exactly once, verify representative production headers classify as firmware inputs, and verify the RC test subtree remains host-only.
- Parent 05ca exact XY-C1 #47677017411 remained queued/in progress with detector test pending at last poll. Descendant cf1 NVRAM #47676668622, storage #47676668648 and Process #47676668787 PASS; cf1 XY #47676668933 remained at Build with TRX/artifact pending. Physical router L4 NOT VERIFIED.

---

## 2026-12-06 — Trigger XY-C1 validation for the Samba passdb production header

- The XY-C1 workflow uses a top-level GitHub `paths` allowlist before it can run `check_xy_c1_firmware_inputs.py`. The detector correctly classifies `trunk/user/rc/src/samba_passdb_policy.h` as a firmware production input, but the workflow path filter did not include it. Thus a header-only production change could bypass the target firmware build altogether; the dynamic detector cannot fail safe when its workflow never starts.
- Added the passdb policy header to the XY-C1 workflow's path trigger and added `test_samba_passdb_policy_header_triggers_xy_c1_build` to assert exactly one trigger entry and production-input classification.
- Parent history: Samba EINTR-cleanup fix b974 #47676609759 PASS, and descendant cf1 Samba #47676668561 PASS. Storage home-link sanitizer/source contract #47676668648 PASS; process inventory #47676668787 PASS; AI handoff #47676668546 PASS. Parent cf1 XY #47676668933 remained at Build, TRX/artifact pending; NVRAM audit #47676668622 was still in its raw userland/kernel audit step.
- This commit modifies the XY-C1 workflow itself, which is already a fail-safe build trigger; its exact-head run should therefore execute the Build/TRX/artifact gate. Physical router L4 remains NOT VERIFIED.

---

## 2026-12-06 — Preserve unexpected entries during storage home-link restoration

- Reviewed the complete physical-eject/safe-remove caller path into `restore_home_dir()`. Its directory probe followed symlinks and distinguished only directory from non-directory; a regular file or special node at the root-managed `/home/admin` path was therefore treated like a stale link and unconditionally unlinked before recreating `/home/root`. That could silently destroy unrelated data during a storage cleanup operation.
- Added an `lstat()` preflight: only an existing symlink or a confirmed-missing path may be replaced. Existing non-symlink entries now fail with `EEXIST`; unexpected probe failures preserve their errno (or `EIO`). Existing directories and symlinks resolving to directories retain their prior no-op behavior.
- Added GNU89 policy regression cases for symlink/missing acceptance, non-symlink refusal, and errno propagation; strengthened the storage workflow's production-caller ordering contract. Exact-head storage sanitizer/source-contract and XY-C1 Build/TRX/artifact results are pending. Physical router L4 remains NOT VERIFIED.

---

## 2026-12-06 — Bound EINTR retries for Samba passdb cleanup

- Direct `unlink()` calls in `samba_passdb_backup_file()` and first-run rollback returned immediately on transient EINTR. During rollback this could leave a new passdb in place and keep the paired transaction incomplete; backup staging could strand its private empty temporary file.
- Added `samba_passdb_unlink_retry()`: ENOENT is idempotent success, EINTR retries are capped at eight interruptions, and other errors are preserved. Backup staging and no-original rollback now use the helper; removed the redundant one-shot retry.
- Added an injectable unlink seam to `samba_passdb_policy.c`. Tests cover transient EINTR in backup snapshot staging and rollback, persistent EINTR bounded to nine calls with file retained, and EACCES failing on the first attempt without deleting the file.
- Extended Samba workflow source assertions to require the helper, retry budget, regression, and absence of raw unlink inside backup/restore call sites. Exact-head Samba host Actions are pending.
- Parent `1e7ad965e9663b1cbb66fc77a44ecfca897d8dd3`: AI docs #47676347637 and HTTPD shared-file safety #47676347520 PASS; HTTPD auth #47676347673, NVRAM #47676347656, Process #47676347525 and XY-C1 #47676347518 were pending/in progress. No L3 claim. Physical router L4 NOT VERIFIED.

---

## 2026-12-06 — Fail closed when HTTPD cannot read manual-commit mode

- Reviewed the HTTPD NVRAM commit caller after the MAC policy commits. `nvram_commit_safe()` used legacy `nvram_get_int("nvram_manual")`; that getter maps NVRAM backend failure to zero, so a failed read could be mistaken for automatic-commit mode and cause an unexpected flash persistence operation, violating the manual-commit setting.
- Changed it to use the existing checked `httpd_nvram_get_int_status()`. A new `httpd_nvram_commit_mode_status()` policy returns the original read error and permits commit only after a successful read showing manual mode is disabled; mode 1 still returns the existing deferred status. Both HTTPD call sites therefore keep their existing error/deferred handling.
- Extended the GNU89 HTTPD NVRAM commit regression for read success in both modes, missing-key default, negative backend error and errno-style status. The HTTPD security workflow now requires the checked preflight to precede the commit and rejects the unchecked getter. Exact-head HTTPD and XY-C1 Actions pending.
- The current tree also contains compact and colon-form MAC validation wired into both production converters; exact MAC workflow #47675817187 PASS on parent `1ee420a80e01dfab9fe6e04c12499b25c4fca767`. Exact parent XY-C1 #47675817200 was still before target Build step 44 at last poll; no L3 claim for that SHA. The new HTTPD source edit requires same-SHA Build/TRX/artifact validation. Physical router L4 remains NOT VERIFIED.

---

## 2026-12-06 — Wire compact MAC validation into the production formatter

- Exact parent `c7d2d400e00ee389f903e8f6ad3318412bcda351` MAC workflow #47675669935 failed at source-contract step 4 after its GNU89 ASan/UBSan C regression passed. The new compact-form policy and test were present, but `common_ex.c::mac_conv()` still had its original `strlen(mac) == 12` condition; the previous patch had not actually wired the helper into that production function. This was a real incomplete change, not a CI environment issue.
- Changed `mac_conv()` to validate raw compact source text before copying and removed the now-redundant post-conversion sentinel comparison. Strengthened the checker to require the production helper before the format loop and forbid the old length-only/output-buffer checks.
- Exact c7 XY-C1 #47675670001 was still pending before target Build step 44 at the last poll; exact MAC run #47675669935 failed the checker only. This production source correction therefore requires a fresh same-SHA XY-C1 Build/TRX/artifact result; L3 is not claimed. Local combined C policy ASan/UBSan test passed for both colon-form and compact-form valid/invalid cases.

---

## 2026-12-06 — Validate compact NVRAM MAC strings before formatting

- Parent `20bd6c350f65528ffea2c1ce672dbe8c6edfd8e6` strict colon-form MAC policy and tests are green on exact MAC workflow #47675424526; the XY-C1 #47675424610 was still building before its target Build step 44. The first attempt's failure at #47675230279 uncovered and corrected the missing delimiter/hex validation.
- Continued the same source-backed fix in sibling `mac_conv()`: it accepted any 12-character NVRAM value and copied it into colon-form output, so malformed hexadecimal characters could be published as a hardware address. Added a 12-character ASCII-hex policy that also excludes compact all-zero/broadcast sentinels; `mac_conv()` now rejects invalid source text before formatting. The shared regression covers valid, sentinel, null, short, non-hex and separator-containing compact forms, and the source checker enforces the call before the conversion loop.
- Local GNU89 `-Wall -Wextra -Werror` ASan/UBSan execution of the updated combined policy fixture is pending/recorded after the exact copied-source run; exact-head Actions for this commit are pending. Physical router L4 remains NOT VERIFIED.

---

## 2026-12-06 — Tighten MAC text validation after the first regression exposed a gap

- Exact `25861037576e4ce3315349f818bfeaa0c6e6bbfa` MAC workflow #47675230279 FAIL: the new test revealed that the first policy rejected length/sentinels but still accepted `00-11-22-33-44-55`. This is a real validation gap because `mac_conv2()` is defined for colon-separated hardware addresses and its conversion loop strips separators by fixed position.
- Extended `mac_address_text_conversion_allowed()` to validate all 17 positions: separators must be colons and the other 12 characters must be ASCII hex digits, then reject the all-zero and broadcast sentinels. Added malformed-hex and misplaced-separator regressions and strengthened the source checker to assert syntax validation exists.
- Other exact 258610 Actions at last refresh: process inventory #47675230080 PASS, AI docs #47675230321 PASS, workflow size guard #47675230127 PASS, MiniUPnP select #47675230101 PASS, USB modem #47675230086 PASS, PID1 mdev #47675230063 PASS, router-mode NVRAM #47675230112 PASS, crond #47675230116 PASS, EEPROM policy #47675230117 PASS, AP/router #47675230093 PASS, 802.1x #47675230106 PASS, WAN route #47675230130 PASS, WAN DHCP #47675230134, dnsmasq #47675230146 and MiniUPnP NFQUEUE #47675230172 PASS. Process lifecycle #47675230114, NVRAM audit #47675230255, USB storage #47675230266, watchdog #47675230073, MiniUPnP UDP #47675230261, firewall #47675230288 and HTTPD #47675230281 were still running/queued.
- Exact 258610 XY-C1 #47675230276 was still in progress before target build steps 44–46; no L3 result claimed for 258610. New parser correction Actions pending. Exact 7f parent XY-C1 #47673931116 had Build/TRX/artifact PASS (L3 only for 7f); physical router L4 remains NOT VERIFIED.

---

## 2026-12-06 — Fix mac_conv2 sentinel filtering before conversion

- The legacy `mac_conv2()` helper checked `buf` for the all-zero and broadcast MAC sentinels immediately after setting `buf[0] = 0`. Those comparisons could never reject either address, so both sentinel inputs were copied into the compact hardware-address output instead of producing an empty value.
- Moved the source-text decision into `mac_address_conversion_policy.h` and made `mac_conv2()` validate `mac` before copying. A standalone GNU89 ASan/UBSan regression now covers valid unicast inputs, uppercase/lowercase broadcast, all-zero, null, empty, and invalid-length input. A source-contract checker ensures the production helper uses the policy before the conversion loop.
- Exact parent `7f689b47e9e8fe8726726706e4e87fe906d781a3` is now fully validated: USB NDIS identity #47673930885 PASS, WAN teardown #47673930871 PASS, firewall #47673930922 PASS, process inventory #47673931037 and lifecycle #47673930942 PASS, WAN route #47673930867 PASS, WAN DHCP callback #47673931065 PASS, AP/router consumers #47673930948 PASS, NVRAM transaction audit #47673930902 PASS, HTTPD security #47673930875 PASS, 802.1x #47673930894 PASS, PPP options #47673930958 PASS, detect_link #47673930906 PASS, MiniUPnP NFQUEUE/select/UDP #47673930913/#47673930869/#47673930923 PASS, and AI docs #47673931024 PASS.
- Exact parent XY-C1 #47673931116 PASS: Build XY-C1 step 44, TRX verification step 45 and artifact upload step 46 all succeeded. Firmware L3 is therefore verified for `7f689b47e9e8fe8726726706e4e87fe906d781a3`; no physical-router L4 claim.
- The new policy, host regression and firmware path-filter updates are committed atomically below; exact-head MAC policy and XY-C1 Actions are pending at handoff.

---

## 2026-12-06 — Include the tri-state NDIS policy in the production RC translation unit

- Exact parent `32fb8effde2da623ef049a91bc8f581db4cd366c` passed host-side modem/RC regressions but XY-C1 #47673182818 failed at step 44 while linking `rc`: four undefined references to `usb_modem_wan_interface_presence_status` from `launch_wan_usbnet` and `stop_wan_usbnet`. The helper is a `static inline` implementation in `trunk/user/shared/src/usb_modem_wan_policy.h`; the production caller had not included the header, so test translation units compiled while the firmware translation unit emitted an unresolved external.
- Added the shared policy header to `usb_modem.c`. The shared package installs all root `src/*.h` files through its `HEADERS := $(shell ls *.h)` rule, and RC already compiles with `-I$(STAGING_DIR)/include/shared`; no separate build-system manifest change is necessary.
- Strengthened `check_modem_wan_start_status.py` to require the production include, so the host source contract catches this regression before the target link.
- Exact 32fb host Actions: USB modem identity #47673182863 PASS; firewall startup #47673182901 PASS; process lifecycle #47673182876 PASS; WAN route #47673182861 PASS; WAN DHCP callback #47673182850 PASS; MiniUPnP NFQUEUE #47673182826, select #47673182880, UDP #47673182864, 802.1x #47673182883, HTTPD #47673182897 and AI docs #47673182837 PASS. XY-C1 #47673182818 FAIL at RC link step 44 for the missing header include; TRX verification and artifact upload were SKIPPED. The tri-state policy source change therefore has no firmware L3 claim yet.
- Exact-head Actions for this include correction are pending. Keep physical router L4 NOT VERIFIED.

---

## 2026-12-06 — Remove all source whitespace before checking NDIS probe calls

- Exact parent `020a0feeeb8d095000d904b40b02cb6513f9cbd0` exposed a second checker-implementation mistake: the attempted raw regex used doubled backslashes inside a Python raw string, so it matched literal `\\s` text instead of whitespace. The earlier exact-fc failures remain attributable to this shared checker and are not product regressions.
- Replaced regex matching with a simpler deterministic contract: remove all whitespace from each raw NDIS launch/stop function body and check the exact helper call, argument order, ENODEV sentinel and output pointer. The source call is now insensitive to line breaks, indentation and tabs without escape-sequence ambiguity.
- Exact 020a Actions at last observation: firewall startup #47673090024 IN_PROGRESS; process lifecycle #47673089850, AI handoff #47673089985, XY-C1 #47673089879 and USB modem identity #47673089958 QUEUED. No result is claimed. Exact b91 WAN interface teardown #47672562242 remains PASS; exact fc AI handoff #47672790953 PASS.
- The checker-only correction does not change firmware inputs. Refresh exact-head regression runs; an XY-C1 target build can only be claimed when its Build/TRX/artifact steps actually execute and pass.

---

## 2026-12-06 — Make NDIS interface-probe source contract whitespace tolerant

- Exact parent `fc38032d41e59a608c95ef5a34ff8beb4f48be9f` still failed USB identity #47672791106 because the first correction removed all spaces from the expected call while `compact()` actually collapses whitespace to single spaces. The source contract therefore remained mismatched; firewall #47672791037 and process lifecycle #47672790944 also failed when they invoked the same checker.
- Replaced the brittle literal comparison with a compiled whitespace-tolerant regular expression evaluated against each raw production function body. The checker still requires the exact helper, argument order, ENODEV sentinel, and output pointer in both launch and teardown paths.
- Exact fc AI handoff validation #47672790953 PASS and WAN route status #47672791013 PASS. USB identity #47672791106, firewall startup #47672791037 and process lifecycle #47672790944 failed only at the shared source-contract assertion after their preceding C regressions passed. XY-C1 #47672791012 stopped at the same host checker (step 28); Build/TRX/artifact were skipped.
- Exact b91 WAN interface teardown workflow #47672562242 PASS, including the tri-state USB modem presence regression. The new checker run and remaining exact-head Actions are pending.

---

## 2026-12-06 — Correct NDIS probe contract normalization and restore append-only dev log

- Exact parent `b91bf4839a9eb12e3d000739567f4fca98e4a7ba` USB modem identity workflow #47672562286 failed at `assert probe_contract in ndis`: the checker compacted source whitespace, but the expected call string still contained spaces. All C policy unit tests and earlier source checks passed. Normalize the expected call to the same whitespace-free form.
- Exact parent AI handoff workflow #47672562323 failed because the prior source commit accidentally replaced `dev_log.md` history with a single entry. Restored the full 83-entry file from parent 00db and prepended the b91 activity record, preserving the existing archive.
- WAN interface teardown #47672562242 PASS on b91. The tri-state policy unit test and production cleanup ordering passed that workflow.
- XY-C1 #47670948018 completed SUCCESS on exact product source `25b081cc60dda8abb70548a2eeb7fc787fab9f53`; Build XY-C1, TRX verification and artifact upload all PASS. Firmware L3 verified for 25b only; physical router L4 NOT VERIFIED.
- b91 XY-C1 #47672562249 and remaining host workflows were still pending/in progress at last observation; verify exact-head runs before any result claim.

---

## 2026-12-06 — Fix DHCPv6 DUID test include and udhcpc errno contract regression

- Exact parent `25b081cc60dda8abb70548a2eeb7fc787fab9f53` DHCPv6 config workflow #47670948156 failed only while compiling the new DUID-type test: `NULL` was undeclared because the test omitted `<stddef.h>`. Added the direct standard header include.
- Parent udhcpc status workflow #47670948101 had a second source-contract failure at the static assertion expecting `saved_errno = errno ? errno : EIO;`. Production packet code now snapshots errno before close and delegates deterministic fallback to `udhcp_socket_operation_errno`; the old assertion no longer matched the refactored implementation. Updated the checker to assert the helper contract and production call sites.
- Added GNU89 regression coverage proving nonzero operation errors are preserved, zero/negative missing errno becomes `EIO`, and successful operations return no error. The existing full udhcpc regression executable passed before the source checker failure; focused new policy tests and DUID parser test passed locally under ASan/UBSan.
- XY-C1 #47669807540 completed SUCCESS for exact source `23dc4bc4e915c15b4ed5a3c86a204eb87e0c2391`, including Build, TRX verification and artifact upload. Physical router L4 is NOT VERIFIED.
- On parent `25b081cc60dda8abb70548a2eeb7fc787fab9f53`, XY-C1 #47670948018 remained IN_PROGRESS with the staged-header contract PASS and target Build running; TRX/artifact were pending. NVRAM #47670948032, USB hotplug #47670948005, DHCPv6 IA #47670948266, WAN DHCP callback #47670947988, HTTPD #47670948068, process inventory #47670948016, AP/router mode #47670947984, MiniUPnP UDP #47670948040, NFQUEUE #47670948063, select #47670948097, 802.1x #47670948035, DHCPv6 script retry #47670948152 and workflow size guard #47670948195 all PASS.

---

## 2026-12-06 — Reject unsupported explicit DHCPv6 DUID type arguments

- The documented BusyBox DHCPv6 `-D LL|LLT` option silently ignored unsupported explicit values. Since DUID-LLT is the default, a typo such as `-D LLT ` unexpectedly selected a different persistent client identifier instead of failing fast.
- Added a shared DUID-type parser that accepts LL/LLT case-insensitively, leaves the output untouched on failure, and returns `EINVAL` for null or unsupported inputs. The production applet now terminates with an explicit diagnostic when a supplied `-D` value is invalid.
- Added GNU89 sanitizer regressions for valid, case-insensitive, empty, null and malformed values. Extended the BusyBox/RC shared-header staging probe, XY-C1 source checker and DHCPv6 DUID durability workflow to cover the new header, caller and regression test.
- Parent `23dc4bc4e915c15b4ed5a3c86a204eb87e0c2391`: AliyunDrive lifecycle #47669807559, Process inventory #47669807489, AI docs #47669807471, MiniUPnP NFQUEUE #47669807472, select #47669807452, UDP #47669807554, HTTPD #47669807499 and 802.1x #47669807528 all PASS. XY-C1 #47669807540 remained IN_PROGRESS with Build underway; TRX and artifact steps pending. No L3 claim for the parent SHA.

---

## 2026-12-06 — Recheck final no-image process snapshot after owner validation

- Parent `c07ba994a1d31e3865847991dfa652208ccafdb7` corrected the AliyunDrive source-contract matcher and malformed marker expression; exact lifecycle #47669553768 was still running when this entry was written. Syntax, QEMU CLI and lifecycle shell regression had passed; source-checker result pending.
- Review found an additional TOCTOU edge: after the owner check, the final stat read compared starttime but did not confirm the task was still a zombie/kernel thread. A PID recycled within the same starttime tick could otherwise pass a starttime-only check as a userspace process.
- Added a final `ald_pid_has_no_userspace_image` check after that last stat and deterministic procfs/pidof fixtures where the third stat reports a live process with the same synthetic starttime. Both paths must return UNKNOWN.
- Exact parent host workflows: select #47669553790, UDP #47669553831, NFQUEUE #47669553837, 802.1x #47669553883 and AI docs #47669553926 PASS; HTTPD #47669553791 IN_PROGRESS. Process inventory #47669132689 PASS on parent 4e.
- AliDDNS product source `ae68adcf725df08ef18308fc9a492b960291e317` passed XY-C1 #47667866384 Build/TRX/artifact. This AliyunDrive source requires its own exact-head lifecycle/process-inventory/XY-C1 results before L3. Physical-router L4 NOT VERIFIED.

---

## 2026-12-06 — Correct AliyunDrive no-image PID identity source checker

- Exact #4e1d36e lifecycle regression passed, including the new procfs-fallback and direct-pidof zombie→live PID-reuse cases. The source/RC checker failed because it compared helper call text across a shell continuation as one flat string and because new PASS markers had been inserted as extra require() arguments rather than boolean predicates.
- Reworked source matching around callsite arguments and order, two generation reads, fresh no-image state and UID comparison. Rebuilt the lifecycle regression marker conjunction with both new PASS messages as test predicates. Production launcher and shell tests unchanged in this checker-only correction.
- Process inventory #47669132689 and MiniUPnP UDP #47669132697 PASS on #4e. AliyunDrive lifecycle #47669132751: shell syntax/QEMU CLI/lifecycle/early-lock PASS; static checker failed only as above.
- AliDDNS firmware source `ae68adcf725df08ef18308fc9a492b960291e317` XY-C1 #47667866384 status success; confirm Build/TRX/artifact jobs before claiming L3. AliDDNS/host workflows from #3c93b86 also need refresh.

---

## 2026-12-06 — Revalidate identity before skipping a zombie/kernel-thread PID

- Found a TOCTOU gap in `ald_scan_proc_executable_pids()` and the direct `pidof` path: both skipped a PID immediately using cached zombie/kernel-thread state from one `/proc/PID/stat` read. If the numeric PID was reused by a live process after that snapshot, the process could be omitted and inventory falsely return ABSENT.
- Added `ald_confirm_no_userspace_identity()`: re-read the generation, require the fresh stat still represents no userspace image, validate UID, then re-read generation. Reuse, owner change or malformed metadata on an extant PID returns UNKNOWN; a genuinely vanished PID remains a benign procfs race.
- Added deterministic shell fixtures for zombie→live PID reuse in both procfs-fallback and direct pidof paths, each asserting UNKNOWN after two stat reads, and strengthened the source checker for the helper/call ordering.
- Parent `3c93b86a4bdd5004347ef8d30c79496f586d7011`: latest AliDDNS/host workflows from #476687786xx were pending at snapshot; separate AliDDNS XY-C1 #47667866384 remains Build-in-progress on product source `ae68adcf`, with TRX/artifact pending.
- Prior AliyunDrive lifecycle #47642662402/#47642662399 and product L3 #47557828202 passed on older SHAs only. Current source requires fresh lifecycle/XY-C1 validation. Physical router L4 NOT VERIFIED.

---

## 2026-12-06 — Align AliDDNS host regression markers with post-close fingerprint lifecycle

- Exact AliDDNS #47668277819 on `5b877e14cc2a6f6c4f2ba49b7733fc3307b8d0d2`: all shell/API/IPv4/IPv6/DNS/custom-script/lifecycle/fingerprint/CA/boot-status/HMAC regressions PASS. Python source checker failed at its generic marker list because it still expected the superseded single fingerprint NVRAM read/write PASS message.
- Updated the checker to require both the new read-only comparison/post-close persistence marker and the new close/write retry-order marker. Also corrected branch parsing to delimit actual source newlines, so enabled/disabled ordering assertions cannot accidentally inspect combined function tails.
- Parent SHA host workflows MiniUPnP select #47668277808, UDP #47668277769, NFQUEUE #47668277798, HTTPD #47668277762, AI docs #47668277717 and 802.1x #47668277847 PASS.
- XY-C1 #47667866384 for product source `ae68adcf725df08ef18308fc9a492b960291e317`: detector and all host compile/regression steps PASS; Build in progress, TRX/artifact pending at inspection. No new L3/L4 claim.
- AliyunDrive procfs review identified a possible zombie/kernel-thread PID reuse skip race; deterministic reproduction/fix is next independent reliability slice.

---

## 2026-12-06 — Update AliDDNS process-discovery source contract for exact error propagation

- Exact AliDDNS #47668036518 on `0ccb81d36e2c9bafa76d89445325fd3741c053a4`: all shell lifecycle, API, IPv4/IPv6, DNS, CA and retry-lock regressions passed. Python source contract failed only on its stale requirement that the two `aliddns_find_keeper_pids` callers collapse errors to status 1.
- Production now propagates exact process-inventory status with `aliddns_find_keeper_pids || return $?` without weakening fail-closed behavior. Updated the static contract to match. No firmware-source change in this checker/docs-only slice.
- AI handoff #47668036583 PASS; Process inventory #47668036586 PASS. XY-C1 #47667866384 for product-source SHA `ae68adcf`: detector PASS, Build running, TRX/artifact pending.
- Current firmware L3 not yet verified; older L3 at `d1d1abb...` only. Physical L4 NOT VERIFIED.

---

## 2026-12-06 — Isolate AliDDNS fingerprint retry fixture from later lock tests

- Exact AliDDNS #47667866431 on `ae68adcf725df08ef18308fc9a492b960291e317`: shell syntax, signed API, IPv4/IPv6, DNS lookup and custom-script tests PASS. The new fingerprint persistence/retry assertions also PASS, including close failure, write failure and close → write → start order. A later pre-existing retry-lock symlink test then failed because the integration fixture's `aliddns_restart` / `aliddns_close` stubs were still installed in the shared shell.
- Wrapped the integration test in a subshell so the function overrides and NVRAM fixture mutations cannot leak into following lifecycle assertions. Production source from `ae68adcf` is unchanged.
- XY-C1 #47667866384 for source SHA `ae68adcf` was in progress; Build/TRX/artifact not yet confirmed. AI docs #47667866475 status to be refreshed at next inspection.
- Firmware L3 only on the earlier exact SHA `d1d1abbdbcb2368921c83f97a8aae5dfd417c186`; physical L4 NOT VERIFIED.

---

## 2026-12-06 — Commit AliDDNS fingerprint only after keeper stop succeeds

- Caller-backed defect: `aliddns_get_status()` persisted the new configuration fingerprint before `aliddns_check()` closed the previous keeper. A failed close therefore left the new fingerprint stored; later checks saw no config delta and stopped retrying the stale keeper. The caller also collapsed NVRAM read errors to status 1.
- Separated fingerprint comparison from persistence. Both enabled and disabled reconfiguration paths now close the old keeper first, then use the checked NVRAM writer to commit the fingerprint, and only then start a replacement. Read, close, and write statuses propagate unchanged.
- Added lifecycle regressions for read-error propagation, failed close leaving the fingerprint unchanged, failed NVRAM write blocking launch, and subsequent retry with close → write → start ordering. Updated the source checker and roadmap.
- Parent `eede25a60aae20a18e6605ffe145a4ad7e2aa97f`: Wireless #47666770866, AI #47666770897, HTTPD #47666770882, 802.1x #47666770936, NFQUEUE #47666770922, UDP #47666770904, select #47666770923 and workflow-size #47666770944 PASS. XY-C1 #47666770941 host-only SUCCESS; Build/TRX/artifact SKIPPED. Exact-head AliDDNS/XY-C1 results for this source commit pending.
- Firmware L3 remains verified only for prior exact SHA `d1d1abbdbcb2368921c83f97a8aae5dfd417c186`; physical-router L4 NOT VERIFIED.
- PR #1 preservation review complete: CA/HMAC code is already present through ancestor `74b66ff960457379518d13c723c44a3515e6a228`; no missing code was ported.

---

## 2026-12-06 — Correct GPIO radio contract for ambiguous NVRAM write errors

- Exact-head Wireless #47666568064 on `3dca4ec7980b39cbd1351548733e58b484f184f1`: policy/runtime C checks and detailed guest AP checks passed; GPIO integration failed because its radio markers still required `return-saved_errno`. The production radio path instead performs checked readback after setter failure, gates runtime reconciliation on the persisted target, and preserves `write_failure_errno`.
- Updated the GPIO radio integration contract to check write-error → checked readback → target gate → explicit RT/WL runtime operations → primary setter-error return. The six button-route checks and dedicated radio/guest regressions remain intact.
- AI docs #47666568204 and workflow-size #47666568043 PASS on `3dca4ec`. XY-C1 #47666568051 was in progress, Build pending, TRX/artifact pending. Prior product L3 is only #47663976954 on exact SHA `d1d1abbdbcb2368921c83f97a8aae5dfd417c186`; physical L4 NOT VERIFIED.

---

## 2026-12-06 23:25 CST — Repair GPIO guest integration and mandatory handoff checkpoint contracts

- Base main SHA: `9baaa9d6ccf4a784c590de243d88033463a430fa`. Exact-head Wireless #47666283451 passed steps 3–15, then its duplicated GPIO guest assertion block failed on the stale `return-saved_errno` expectation. The detailed checked read/write/readback ordering contract is already enforced by step 13; the GPIO-specific step now verifies both-band checked-transaction integration and retains all six button-route and radio-toggle assertions without duplicating the brittle guest ordering checks.
- AI handoff validation #47666283396 failed because the live handoff checkpoint omitted the contract's literal mandatory checkpoint sentence, and the handoff heading used `## Cross-session execution mandate` instead of the required `# Cross-session execution mandate`. Restored both exact governance markers while retaining the anti-churn rule.
- On this SHA, select-bounds #47666283364, MiniUPnP UDP #47666283326, and NFQUEUE #47666283309 PASS; workflow-size guard #47666283470 PASS. 802.1x #47666283412, HTTPD #47666283541 and XY-C1 #47666283478 were pending at this check; Build/TRX/artifact results are not inferred.
- These are checker/handoff contract corrections only; no product source change or new L3/L4 claim. Physical-router L4 remains NOT VERIFIED.
- Resulting commit: THIS COMMIT.

---

## 2026-12-06 23:22 CST — Align GPIO guest contract with checked NVRAM reconciliation

- Base main SHA: `6c223a6838ba81e07127b8324f80383a7ac1c353`. Product runtime behavior is unchanged by this checker-only slice.
- Exact-head Wireless push #47666057717 passed steps 3–15, including the updated dedicated guest NVRAM contract, then failed at GPIO Wi-Fi toggle step 16. Its duplicated guest marker list still expected `return-saved_errno`; current production uses checked persisted-value readback, `write_failure_errno`, explicit per-band runtime results and primary-error preservation.
- Updated the GPIO contract to retain all six button-routing checks while requiring the current guest read/plan/write/readback/runtime/error ordering. The existing readback policy regression must be both defined and invoked.
- On the same SHA, AI handoff #47666057632 and workflow-size guard #47666057644 PASS; iNIC, watchdog, and wireless restart-marker regressions PASS. XY-C1 #47666057634 was still in cross-build setup; other process/NVRAM/HTTPD/USB workflows remained in progress at inspection.
- Exact-head verification of this correction is pending. No L3/L4 result is inferred; physical-router L4 remains NOT VERIFIED.
- Resulting commit: THIS COMMIT.

---

## 2026-12-06 — Match guest NVRAM readback contract to multiline C call

- Exact-head Wireless #47665296351 on `6e0e8f9877d953c2641a437f9cfb6936d5294d75` passed the GNU89 policy/runtime tests and all guest dispatch ordering checks, but the final source contract raised `ValueError: substring not found` at Python line 323. The checker searched for the full readback call on one line; production formats `wireless_nvram_get_int_status(` and `&persisted_guest_on` across two lines.
- Changed the contract to locate the readback function after the failed setter and independently locate the persisted-value argument after that call, then require both to precede the runtime gate and reconciliation. No production source was changed.
- The guest runtime dispatch contract now checks explicit per-band `operation_status` assignment and the final `write_failure_errno` return using its last occurrence. The prior AI documentation checker has passed on the immediate parent.
- Exact-head Wireless and AI handoff reruns are pending for THIS COMMIT.

## 2026-12-06 — Correct guest source-contract return ordering and handoff rule

- Wireless #47665140459 on exact `0f0380487f56880c520c47911020a1f0a9da0178` passed the C policy/runtime tests and preceding source checks, then failed at inline Python line 255. The contract found the early fail-closed return before reconciliation; the later primary-errno return must be checked with `rindex` after runtime control.
- Corrected that order assertion. AI handoff #47665140435 failed because the rewritten handoff omitted the bootstrap-required literal `Before context exhaustion`; restored it in the cross-session mandate.
- Production XY-C1 L3 remains verified on exact production SHA `d1d1abbdbcb2368921c83f97a8aae5dfd417c186` via #47663976954 (Build/TRX/artifact PASS). The current documentation/workflow descendants do not alter firmware source. L4 NOT VERIFIED.

## 2026-12-06 — Complete wireless guest write-error contract alignment

- Wireless #47664919030 on `18712a5` failed at inline Python line 245: after fixing the stale errno token, the next assertion still expected a one-line ternary return. The production guest function intentionally records per-band runtime status, reconciles, then preserves the original setter error.
- Replaced the obsolete guest contract with ordered checks for checked initial read, plan, setter, checked target readback, runtime gate, selected band reconciliation and primary errno return. No production behavior changed.
- XY-C1 #47663976954 on exact production SHA `d1d1abbdbcb2368921c83f97a8aae5dfd417c186`: Build/TRX/artifact all PASS. Artifact is 12,956,260 bytes, SHA256 `06ba3027fba168a965517d33b472d9535b7627ceb4d2b6d28695154ac0b8d34c` (L3 only). Exact Wireless rerun pending; physical L4 NOT VERIFIED.

## 2026-12-06 — Align wireless guest write-error source contract

- Exact-head Wireless run #47664436697 on `d93532d43a41e409b1987b59cfc32978d338ef21` passed C policy/runtime tests and preceding source checks after the indentation repair, but the final embedded Python contract failed at line 244 (workflow line 484). The compact guest-control contract still expected the old `saved_errno` name; `manual_change_guest_status()` correctly uses `write_failure_errno`, matching the later detailed radio/guest contract.
- Updated the two stale compact guest assertion/order entries to check `return-write_failure_errno;`. No production source behavior changed.
- AI handoff #47664436612 completed SUCCESS on the parent. XY-C1 #47664436620 concluded SUCCESS as a workflow but Build, TRX verification and upload steps were SKIPPED because the descendant changed CI/docs only; it is not a firmware L3 build result. Product-source run #47663976954 must be checked separately against its own SHA.
- The corrected Wireless exact-head rerun is pending publication.

## 2026-12-06 — Reconcile wireless runtime after ambiguous NVRAM flag writes

- `nvram_set_int()` may report failure after `NVRAM_IOCTL_SET` committed, because close or transaction-lock release can fail afterward. Manual radio/guest controls previously returned immediately, skipping runtime reconciliation despite a possibly persisted target.
- After setter failure, both callers now use fresh checked readback. Runtime control proceeds only when the requested boolean is confirmed; mismatch/read error fails closed, while the original setter errno remains primary. Added GNU89 policy regression for successful writes, commit-after-error, mismatch and failed readback.
- Exact-head `d1d1abb`: policy binary printed PASS; Wireless #47663977003 overall FAIL due to Python source-contract indentation; AI docs #47663977276 FAIL due to roadmap size (131,624 > 131,072); Process #47663976974 PASS. XY-C1 #47663976954 Build in progress, TRX/artifact pending; NVRAM audit #47663976962 pending. THIS COMMIT fixes both blockers; exact-head reruns pending. L4 NOT VERIFIED.

## 2026-12-06 — Keep restore save barrier on private cleanup failure

- The successful `func_restore()` tail started `rstats`, removed the save-lock marker, and then ignored failures from deleting the uploaded restore archive and extracted private staging directory. A failed cleanup therefore returned success while sensitive restore input or extracted configuration could remain on tmpfs, after the save barrier had already been released.
- Reordered the final transaction postcondition: remove both private restore artifacts first; if either removal fails, return failure and retain the save barrier plus rollback snapshot. Release the save marker only after archive and extraction cleanup both succeed. Rollback snapshot cleanup stays best-effort so a failed cleanup preserves the old copy rather than damaging the active restored tree.
- Added integration fault injection for both archive-removal and extraction-directory-removal failures. Both cases require nonzero status, active restored tree intact, save marker retained and rollback snapshot preserved. Existing MTD workflow runs the complete restore transaction harness and source checker.
- Parent MTD absolute/relative seek fixes are green on exact SHA `f74bb214ecb3ba9edd19ad7608a8d5bf16475e45`: run #47662680145 SUCCESS. This restore cleanup slice's exact-head Actions are pending publication.

## 2026-12-06 — Normalize errno-less MTD relative-seek failures

- Exact-head MTD writer workflow #47662505831 for `8657523ea7ebda58471da154c5bf1e532b15f584` completed SUCCESS after the absolute SEEK_SET EINTR retry and JFFS2 append integration. During follow-up review, the shared `mtd_seek_relative()` helper still returned a raw lseek failure without clearing inherited errno or supplying EIO if a callback failed without setting errno.
- Hardened relative skips without retrying them: clear stale errno, issue exactly one SEEK_CUR, preserve a real failure errno, and normalize errno-less failure to EIO. Retrying remains intentionally disabled because repeating a relative offset could move the flash cursor twice if completion is ambiguous.
- Added a fault-injected errno-less SEEK_CUR regression that starts with stale EACCES and requires EIO plus exactly one callback. Existing MTD storage workflow already tracks the policy, test and checker. Local host sanitizer test and exact-head integrated Actions are pending for this follow-up.

## 2026-12-06 — Retry interrupted absolute MTD writer seeks

- The MTD writer routed primary partition and dump/verify absolute reposition operations through `mtd_seek_absolute()`, but that helper was single-shot. The JFFS2 append path in `mtd_write_jffs2()` bypassed it entirely with raw `lseek(outfd, mtdofs, SEEK_SET)`. EINTR could abort a recoverable flash append while positioning the existing filesystem tail.
- Extended the shared absolute-seek policy to retry only EINTR within the existing bounded MTD retry budget, clear stale errno before each attempt, preserve hard failures, normalize errno-less failures to EIO, and keep verifying the exact returned offset. JFFS2 append now uses the same helper. Relative SEEK_CUR bad-block/page skips remain single-shot because retrying them could advance the flash cursor twice if completion is ambiguous.
- Added fault-injected transient-EINTR recovery and bounded-exhaustion tests. The storage source contract now requires JFFS2 append to use the shared absolute policy and prevents a raw SEEK_SET regression. Existing MTD workflow path filters cover the changed policy, test, JFFS2 source and checker. Local GNU89 ASan/UBSan host regression PASS; exact-head Actions are pending publication.
- XY-C1 firmware Build/TRX/artifact and physical-router L4 remain separate verification gates.

## 2026-12-06 — IGMPproxy patch 103 hunk-count repair and validation

- Exact-head IGMPproxy run #47661043860 first exposed malformed patch 103 hunk counts; a later checker-side hunk-count contract was added to prevent recurrence.
- Patch 103 validation run #47661584039: completed/success, head 7c991a901b091f7e287e666254e2ee2a9ae6aab1. Exact commit match to `7c991a901b091f7e287e666254e2ee2a9ae6aab1`: true.
- XY-C1 #47661584179: in_progress/pending, head 7c991a901b091f7e287e666254e2ee2a9ae6aab1; exact source match: true.
- Current main when recorded: `7c991a901b091f7e287e666254e2ee2a9ae6aab1`; frozen backup: `72f4f157a084f8184b9597ca5bf334b8080e5807`. No hardware L4 claim.

## 2026-12-06 — Complete IGMPproxy patch 103 hunk accounting

- Review of the first hunk-count correction commit `01837ece6b1b0cdcb257b372f5f9675f717c675a` found three residual metadata errors before using its in-progress Actions result: the second function's declaration hunk still counted one nonexistent context line, and two new-side offsets omitted the earlier declaration insertion. Corrected those and recalculated the second function declaration offset.
- Added a checker-side unified-diff hunk parser and invoke it on patch 103. It checks old/new context/addition/deletion counts and rejects a new hunk/file header before the declared span completes. This specifically prevents recurrence of the malformed-patch failure that stopped exact run #47661043860 before compile/tests.
- Exact-head IGMPproxy #47661436093 on parent `01837ece6b1b0cdcb257b372f5f9675f717c675a` was still running at last poll; its result cannot validate this corrected tree. New patch application, production compile, GNU89 ASan/UBSan and source contract are pending for THIS COMMIT.
- XY-C1 #47661436101 also belongs to `01837ece6b1b0cdcb257b372f5f9675f717c675a`; its firmware build remains a separate exact-SHA gate.

## 2026-12-06 — Correct IGMPproxy patch 103 hunk lengths

- Exact-head IGMPproxy workflow #47661043860 failed during upstream patch application. Patch 103's first declaration hunk applied with fuzz, but the second hunk was rejected as malformed because old/new line counts did not match the hunk body.
- Recounted the six interface-ioctl hunk lengths; declaration hunks were already valid. This is a patch-format-only repair; production logic and policy tests are unchanged.
- Exact-head validation of this correction is pending. XY-C1 #47661043906 is tied to production-source SHA `7e394e91c7208d7a3756a2cb057277ec223fc861`; Build/TRX/artifact status must be checked separately.

## 2026-12-06 — Fail closed on IGMPproxy interface-detail ioctl errors

- `rebuildIfVc()` and `buildIfVc()` checked the SIOCGIFCONF inventory boundary, but still only logged failures from SIOCGIFNETMASK, SIOCGIFFLAGS and (for point-to-point interfaces) SIOCGIFDSTADDR, then consumed the corresponding `ifreq` output as though it were valid. A transient ioctl failure could therefore publish an uninitialized/partial mask or flags and build multicast VIF state from invalid interface metadata.
- Added a small errno policy that ignores stale errno on successful ioctls, preserves a real positive errno on failure, and falls back to EIO if a failing syscall did not set errno. All six startup/rescan call sites now stop before reading failed output, close the temporary socket, and return the captured error.
- Added GNU89 policy regressions for success, preserved errno, zero/negative errno fallback and unusual negative ioctl results. Added a source contract for all six ioctl output-use boundaries; the checksum-pinned upstream workflow applies patch 103 after patches 100–102 and compiles the patched production source.
- Parent `e664626c862ae104938527298cab682e15158792`: LPRng CheckPC #47660294481 PASS; NVRAM transaction boundary #47660294451 PASS. CheckPC expanded race tests are now committed at parent `b7b28de504d3cefa55b11c87e6b50dc05b4c0bc2`; exact-head checks for that follow-up are pending. XY-C1 #47660294475 remains tied to production-source SHA e664 and has been pending Build. Exact-head IGMPproxy validation for THIS COMMIT is pending.

## 2026-12-06 — Pin CheckPC non-ENOENT and EEXIST race failures

- After the production CheckPC fix's integrated LPRng Actions job passed on `e664626c862ae104938527298cab682e15158792` (#47660294481), extended the regression around its fail-closed boundaries: a denied `stat()` must preserve EACCES and must not call `mkdir()`; recursive failure must restore the caller's mutable path buffer; an EEXIST race won by a regular file must return ENOTDIR rather than be accepted.
- GNU89 `-Wall -Wextra -Werror` host compile and ASan/UBSan runtime passed, including the new denial, path-restoration and raced-file cases.
- The integrated LPRng Actions run for this test-only follow-up and exact-head XY-C1 build are pending at publication. Parent CheckPC production SHA `e664626c862ae104938527298cab682e15158792` had LPRng Checkread/Checkwrite/CheckPC Actions #47660294481 PASS. Parent XY-C1 #47660294475 remained IN_PROGRESS at Build XY-C1; TRX verification and artifact upload had not completed. No L3 or physical-router L4 claim is made.

## 2026-12-06 — Repair recursive LPD lockfile-directory creation

- `checkpc -f` called `mkdir_path()` only after `stat()` reported the configured LPD lockfile directory missing, but `mkdir_path()` recursed only when `stat(path)` succeeded. A genuinely missing directory was therefore silently left absent; an existing directory incorrectly fell into redundant `mkdir()` calls and failed with EEXIST.
- Replaced the inverted recursive helper with a recursive policy: existing directories are idempotent, missing parents are created in order, non-ENOENT stat failures and non-directory components fail closed, and an EEXIST race is accepted only after rechecking that the path is a directory. The existing Fix-only caller gate and stat()-based directory-symlink compatibility are preserved.
- Added GNU89/ASan/UBSan regression coverage for nested creation, idempotence, regular-file obstruction, directory symlink compatibility, concurrent EEXIST creation and invalid inputs. Local host compile/run PASS. The source contract and integrated LPRng GitHub Actions checks for THIS COMMIT are pending at publication.
- `checkpc` is excluded from the current LPRng `TARGET` / active `ALL_OBJS`; this improves the source utility but does not establish firmware L3 for that binary. Physical router/hardware L4 remains NOT VERIFIED.

## 2026-12-06 — Close UDPXY listener descriptor zero on setup failure

- `setup_listener()` used `if (lsock)` when cleaning up a socket after bind/listen/setup failure. File descriptor 0 is valid, so when standard input was closed and `socket()` returned 0, that failed listener leaked. When `socket()` returned -1, the condition was also true and attempted `close(-1)`, potentially overwriting the original socket error.
- Reused the existing `udpxy_fd_is_present()` sentinel policy (`fd >= 0`), initialized the local listener to -1, and preserved the primary errno across diagnostics and cleanup.
- Extended the existing UDPXY source contract to require the descriptor-presence cleanup guard and errno restoration. The existing fd-presence GNU89 ASan/UBSan test already exercises descriptor 0; the workflow includes the changed production source and checker.
- Parent `4101508cba62a6c01eeb81622ddb8e787fdb87ba`: networkmap #47659519599 PASS, AI handoff #47659519558 PASS, HTTPD #47659519621 PASS, 802.1x #47659519565 PASS, MiniUPnP select #47659519623 PASS, UDP #47659519635 PASS, NFQUEUE #47659519644 PASS. NVRAM #47659373373 and process inventory #47659373360 PASS on source parent `b3a0f26`. XY-C1 #47659373398 remains IN_PROGRESS at Build; TRX verification/artifact upload not verified.
- Exact-head UDPXY Actions for THIS COMMIT pending at publication. No firmware L3 or hardware L4 claim.

## 2026-12-06 — Update networkmap socket-policy output contract

- Exact-head networkmap workflow #47659373423 compiled and ran all GNU89 ASan/UBSan regressions successfully, including the new UDP request-send test. The broader lifecycle/source checks passed.
- The final checker failed only because an existing assertion still expected the previous test PASS label, while the test now prints the expanded label including exact UDP request semantics. Updated the expected output token; no production or test behavior changed.
- Exact-head Actions for THIS checker-only follow-up are pending at publication. Parent AI handoff #47659373393 and MiniUPnP NFQUEUE #47659373372 are PASS.

## 2026-12-06 — Retry interrupted networkmap ASUS and NBNS UDP requests

- The ASUS IBOX-info and NBNS discovery paths each used a one-shot `sendto()`; a transient `EINTR` aborted the probe even though the sockets already had bounded send/receive timeouts.
- Added a shared exact-datagram wrapper with a bounded eight-retry EINTR budget. Only a complete datagram succeeds; an unexpected short positive result becomes `EIO`, and other errors are preserved. Both request paths now use the wrapper before waiting for a reply.
- Added an AF_UNIX datagram regression for interrupted-then-success, single full delivery, exact retry exhaustion/no delivery, short-send rejection, non-EINTR errors and invalid arguments. Extended the networkmap source checker; its existing workflow tracks all changed source/test/checker paths.
- Parent `3434742e9e779cb342ba2bb9c3be9b11b6f7c21b` exact-head Actions: networkmap #47658929721 PASS, AI handoff #47658929795 PASS, HTTPD #47658929836 PASS, 802.1x #47658929838 PASS, MiniUPnP select #47658929793 PASS, UDP #47658929762 PASS, NFQUEUE #47658929767 PASS. The earlier XY-C1 run #47658753297 remains IN_PROGRESS at Build; TRX verification and artifact upload are not yet verified.
- Exact-head networkmap validation for THIS COMMIT is pending at publication. No firmware L3 or physical-router L4 claim.

## 2026-12-06 — Retry interrupted networkmap UDP discovery requests

- The ASUS IBOX-info and NBNS discovery paths each used a one-shot `sendto()`; an interrupted datagram send aborted the probe even though the socket was already configured with bounded send/receive timeouts. The failure was local, not evidence that the peer was absent.
- Added a common exact-datagram sender with a bounded eight-retry EINTR budget. Only a full-length send succeeds; a short positive result is rejected as `EIO`, and other send errors remain intact. Both ASUS and NBNS request paths use it before waiting for replies.
- Added an AF_UNIX datagram regression for interrupted-then-success, exactly-once delivery, retry exhaustion with no datagram, short-send rejection, non-EINTR error preservation and invalid arguments. Extended the existing networkmap checker; its workflow already covers the policy, tests, production function file and checker.
- Parent `3434742e9e779cb342ba2bb9c3be9b11b6f7c21b` exact-head networkmap #47658929721 PASS, AI handoff #47658929795 PASS, HTTPD #47658929836 PASS, 802.1x #47658929838 PASS, MiniUPnP select #47658929793 PASS, UDP #47658929762 PASS, and NFQUEUE #47658929767 PASS. Exact-head validation for THIS COMMIT pending at publication.

## 2026-12-06 — Align networkmap ARP checker with the retry wrapper

- Exact-head networkmap workflow #47658753198 ran every GNU89 ASan/UBSan regression successfully, including the new interrupted-ARP-send test, but failed its final production source contract.
- The checker still required the old direct `sendto(raw_sockfd, ...)` call after the implementation had correctly moved to `networkmap_arp_sendto_exact()`. Removed the stale positive assertion; retained both the new helper-presence contract and a negative assertion forbidding the old one-shot call.
- Production source and runtime regression were already green; this commit repairs only the stale checker contract. Exact-head networkmap and XY-C1 Actions for THIS COMMIT are pending at publication.

## 2026-12-06 — Retry interrupted networkmap ARP probes

- `sent_arppacket()` issued a one-shot AF_PACKET `sendto()`. A transient `EINTR` marked a healthy peer probe as locally failed and deferred it to the longer retry interval, rather than sending the frame.
- Added bounded EINTR retry for the link-layer datagram and require an exact full-frame result; unexpected short sends become `EIO`. Production ARP probing now uses the helper, while existing probe accounting still increments the missing-response counter only after a successful full send.
- Added GNU89 ASan/UBSan coverage for interrupted-then-success delivery, exact retry exhaustion/no datagram, short send, non-EINTR error preservation and invalid arguments. Exact-head networkmap workflow and firmware XY-C1 are pending at publication; no firmware L3 or physical-router L4 claim.

## 2026-12-06 — Retry interrupted U2EC UDP discovery replies

- After hardening GETIP datagram parsing, the discovery response still used a single-shot `sendto()`; a transient `EINTR` caused a valid discovery request to receive no reply. A short positive result was also not distinguished from a complete datagram send.
- Added a bounded EINTR retry wrapper for the atomic UDP response and normalize unexpected short sends to `EIO`. The production GETIP responder now routes through the wrapper.
- Added a GNU89 host regression for interrupted-then-success, exact retry exhaustion, no datagram emitted after exhausted failures, and invalid arguments. Focused U2EC send test passed locally under ASan/UBSan; exact-head Actions are pending at publication.

## 2026-12-06 — Reject truncated U2EC UDP discovery datagrams

- The discovery worker received only five bytes from UDP with plain `recvfrom()`; an oversized datagram such as `GETIP<suffix>` was therefore silently truncated and accepted as the valid `GETIP` command. Datagram boundaries must be validated as messages, not as stream prefixes.
- Added an exact-length receive helper using Linux `MSG_TRUNC` so the kernel reports the original datagram length, rejects both short and oversized payloads with `EMSGSIZE`, and retries only bounded `EINTR`. The production discovery socket now uses it and resets the peer-address length before each accept.
- Added AF_UNIX datagram regressions for exact-token success, short/oversized rejection, interrupted receive recovery, retry-budget exhaustion and invalid arguments. Extended the U2EC source contract; its existing workflow already watches the policy, production source, test and checker for push and pull requests.
- Host GNU89/ASan/UBSan focused test: PASS. Exact-head U2EC workflow and XY-C1 validation: THIS COMMIT (pending at publication). Physical-printer/router L4 NOT VERIFIED.

## 2026-12-06 — Preserve Checkwrite directory errno when stdin is closed

- Review of the new EISDIR path found a follow-on edge case: when the opened target received descriptor 0 (stdin was closed), Checkwrite() still called dup() even after marking the target invalid. The code then copied ambient errno over the saved EISDIR, so the original deterministic-error fix was lost on that descriptor layout.
- Added a small tested predicate so descriptor 0 is duplicated only while Checkwrite status remains successful. Failed directory/fstat/nonblocking paths now close the original descriptor directly and cannot overwrite the saved error via dup().
- Added GNU89 ASan/UBSan regression for fd 0 on success, fd 0 on failure, and nonzero descriptors; strengthened the source checker to prove production integration and that the test is called from main().
- Parent fd4271abc0768da28cba70cb0f60a661b684abf4 LPRng host workflow #47657201438 PASS (source contract, compile, runtime). Parent process inventory #47657201414 PASS; HTTPD #47657201453 PASS; 802.1x #47657201392 PASS; MiniUPnP select/NFQUEUE/UDP #47657201475/#47657201376/#47657201430 PASS. NVRAM #47657201508 was still running. The XY-C1 build #47657053526 is still on older main 1bf56255 and remains in Build; it does not validate this new production edge. Physical-router L4 NOT VERIFIED.

## 2026-12-06 — Invoke the LPRng Checkwrite directory-errno regression

- Exact main `1bf56255`: LPRng Checkread/Checkwrite workflow #47657053403 passed its source checker but failed compilation under `-Werror=unused-function`; the new directory-errno regression existed but was not called from `main()`.
- Wired the test into the host test runner and extended the source checker to require that invocation. The failure was test integration only; the production `EISDIR` path itself compiled past the source-contract stage.
- Exact-head LPRng and XY-C1 runs for THIS COMMIT are pending at publication. Parent XY-C1 #47657053526 belongs to `1bf56255` and cannot verify this follow-up tree. Physical-router L4 NOT VERIFIED.

## 2026-12-06 — Return EISDIR for rejected LPRng Checkwrite directory targets

- `Checkwrite()` already rejects directory descriptors after `fstat()`, but left its saved error unchanged from the successful `open()`; it could therefore return `-1` with stale or zero errno. Callers such as printer-device checks then report a misleading error (including “Success”).
- Added a small policy that records `EISDIR` for directory targets while preserving the caller's saved errno for accepted non-directory targets. The production Checkwrite path uses the policy before descriptor cleanup and final errno restoration.
- Added a GNU89 ASan/UBSan regression for deterministic directory errors, success-path errno preservation and invalid policy arguments. The existing LPRng Checkread/Checkwrite workflow already tracks the source, policy header, test and checker in both push and pull-request filters.
- Exact-head LPRng and XY-C1 validation: THIS COMMIT (pending at publication). Firmware L3 requires Build, TRX verification and artifact upload on the same source SHA. Physical-router L4 NOT VERIFIED.

## 2026-12-06 — Fail closed when an implemented MTD unlock operation fails

- The NAND write loop ignored every MEMUNLOCK ioctl result and proceeded to MEMERASE. In this kernel's mtdcore, mtd_unlock() returns -EOPNOTSUPP only when the device has no unlock callback; other errors represent an actual failed unlock or invalid range. Ignoring EIO/EINTR/etc. could therefore proceed to erase without establishing the requested unlock precondition.
- Added a narrow policy: successful unlock and EOPNOTSUPP (device does not implement unlock) are accepted; every other failure aborts before MEMERASE, preserves its errno, and normalizes errno-less failures to EIO. The ioctl is not retried; destructive erase semantics remain unchanged.
- Added GNU89 ASan/UBSan fault-injection tests for supported, unsupported, EIO, errno-less and EINTR cases, plus a production source-order contract proving the unlock gate precedes MEMERASE. Both push and pull_request filters track the policy and test.
- Parent main was 10fbc62a2a95b34d8c82a8751b1257477cdfb97b. Exact-head Flash MTD #47655857532 PASS (including /proc/mtd parser and all prior MTD retry tests); EEPROM MTD #47655857376 PASS; AI handoff #47655857451 PASS; process lifecycle #47655857598 PASS; process inventory #47655857411 PASS; NVRAM #47655857370 PASS; HTTPD #47655857530 PASS; AP/router #47655857495 PASS; MiniUPnP select/UDP/NFQUEUE #47655857436/#47655857564/#47655857646 PASS; 802.1x #47655857457 PASS. Exact-source XY-C1 #47655857721 remains in progress at Build XY-C1 before this new unlock slice. Physical-router L4 NOT VERIFIED.

## 2026-12-06 — Retry interrupted /proc/mtd discovery reads

- mtd_dev_idx() used fopen()/fgets() to enumerate /proc/mtd. A signal-interrupted stdio read could prematurely end enumeration and misreport a present flash partition as missing, while the adjacent /dev/mtdN open and device reads already used bounded EINTR retries.
- Replaced stdio enumeration with an incremental line parser backed by process_io_open_with_retry() and process_io_read_with_retry(). It preserves lines across short/chunked reads, skips an overlong line without desynchronizing following entries, returns ENOENT only after a complete scan, and preserves hard read errors.
- Added six fault-injected cases: EINTR then chunked success, overlong-line recovery, missing partition, hard read failure, exact bounded EINTR exhaustion and missing callback. Flash MTD source contract now checks procfs integration and both workflow path filters include the new policy header.
- Parent main was d4c6a6bc7dd3575dc38eca00fff6e33ae48de74b. Exact parent Flash MTD workflow #47655503872 PASS (including workflow dependency coverage), AI handoff #47655503914 PASS, EEPROM MTD #47655252205 PASS and HTTPD #47655252210 PASS. Parent XY-C1 #47654923041 remains IN_PROGRESS at Build; it predates the procfs change and cannot validate it. New exact-head MTD and XY-C1 checks are required. Physical-router L4 NOT VERIFIED.

## 2026-12-06 — Enforce MTD workflow path-filter dependency coverage

- The Flash MTD workflow already watches `flash_mtd.c`, its ioctl retry policy/header test, the shared `process_io_retry_policy.h` used by `mtd_dev_open()`, and its source checker in both `push.paths` and `pull_request.paths`.
- The Python source contract checked MTD implementation details but did not verify those workflow triggers. A later path-filter edit could silently drop the shared helper and cause its changes to skip the MTD regression.
- The checker now parses top-level event sections and requires all five production/helper/test/checker paths under both `push` and `pull_request`. This is checker/docs-only; no firmware production source changed.
- Production MTD tree `55d633c50c3ef380fa723e435a5746e1bbcc9239`: Flash MTD #47654922934 PASS; shared-stdio #47654922918 PASS; Process lifecycle #47654922969 PASS. Exact head `da353116f933791018a978ef03eca50d3d7ee4cc`: EEPROM MTD #47655252205 and AI handoff #47655252194 PASS. XY-C1 #47654923041 remains at Build; TRX/artifact pending. HTTPD #47655252210 was still running.

## 2026-12-06 — Synchronize EEPROM/MTD source contract with absolute seek helper

- The exact-head EEPROM MTD workflow #47654923122 passed its NAND mapping, read-policy, GNU89 and sanitizer regressions but failed only at the production integration source assertion: the checker still expected raw lseek(SEEK_SET) calls after flash_mtd.c was safely migrated to process_io_lseek_set().
- Updated the production contract to require the bounded SEEK_SET helper for normal and NAND read offsets and to require process_io_retry_policy.h inclusion. No production source was changed in this checker-only repair.
- Flash MTD exact-source regression #47654922934 PASS, including the absolute-seek fault-injection cases. AI handoff #47655092054 PASS after reducing REFACTOR_ROADMAP.md to 130952 UTF-8 bytes. XY-C1 #47654923041 remains IN_PROGRESS at Build XY-C1; TRX/artifact pending.
- This EEPROM source-contract repair requires a fresh exact-head EEPROM MTD workflow PASS. Physical-router L4 NOT VERIFIED.

## 2026-12-06 — Repair roadmap hard-size regression in AI handoff validation

- Exact-head AI handoff checks #47654665691 and #47654923036 both failed for the same deterministic reason: REFACTOR_ROADMAP.md measured 131086 UTF-8 bytes, 14 bytes above the 131072-byte hard limit. The Python checker and handoff archive integrity steps were not reached past this size guard.
- Corrected the AliDDNS roadmap row: removed a duplicated phrase, replaced stale “target mv -T check pending” wording with the completed BusyBox 1.24 target contract #47654665763 PASS, and clarified that XY-C1 L3/physical-router L4 remain unverified. The revised roadmap measures 130952 UTF-8 bytes, below the hard cap.
- This is a documentation/size correction only; no production source or test behavior changed. The new exact-head AI handoff workflow must still PASS before the handoff contract is considered verified.
- Parent main was 55d633c50c3ef380fa723e435a5746e1bbcc9239. Exact current MTD host workflow #47654922934 PASS, including new absolute-seek GNU89/ASan/UBSan regressions and source contract. XY-C1 #47654923041 remains IN_PROGRESS before Build/TRX/artifact completion. Physical-router L4 NOT VERIFIED.

## 2026-12-06 — Retry interrupted absolute MTD seeks without repeating relative offsets

- Review found five MTD read/write/verification paths still called lseek(SEEK_SET) directly. EINTR therefore aborted an otherwise recoverable MTD operation during verify-read, NAND read, normal read, erase-block backup or write positioning.
- Added a shared process_io_lseek_set() helper that accepts only an absolute offset and hard-codes SEEK_SET; only EINTR is retried, using the existing eight-interruption budget. No SEEK_CUR/SEEK_END API is exposed, so retries cannot advance the file position twice. All five flash_mtd.c call sites now use the helper.
- Extended the GNU89 fault-injection suite with transient interruption recovery, exact retry exhaustion, hard-error non-retry and invalid-callback tests. The Flash MTD workflow now watches process_io_retry_policy.h for both push and pull_request events and the source contract requires all five production call sites and all four test invocations.
- Parent main was 715136f222055054c4cc05ee79fd5243f98c4e8f. Exact parent Flash MTD host #47654110960 PASS, EEPROM MTD #47654110949 PASS, Process lifecycle #47654110987 PASS, process inventory #47654111000 PASS, NVRAM #47654110915 PASS and AI handoff #47654111002 PASS. Parent XY-C1 #47654110988 remains IN_PROGRESS at Build XY-C1, with TRX/artifact pending; it predates the new absolute-seek retry and cannot validate this change. Exact-head MTD and XY-C1 checks are required. Physical-router L4 NOT VERIFIED.

## 2026-12-06 — Validate AliDDNS atomic lock rename against target BusyBox mv

- AliDDNS retry-lock publication uses `mv -fT -- stage target` to replace the destination pathname as one entry rather than following a raced symlink. Its shell lifecycle test runs on Ubuntu and exercises host GNU `mv`, not the router's BusyBox applet.
- Audited the checked-in BusyBox 1.24 implementation: `CONFIG_MV=y`; `mv_main` parses short option `T` in `getopt32(argv, "finvT")`; `OPT_NO_TARGET_DIR` forces the two-argument destination path; the normal rename path calls `rename(source, dest)`. Added a source contract to keep these target semantics aligned with the AliDDNS writer.
- Added `coreutils/mv.c` to the AliDDNS workflow push path filter so changes to the target applet rerun the contract. This is checker/workflow-only; no BusyBox or AliDDNS production source changed.
- Existing AliDDNS injected-symlink lifecycle regression passed #47653083753 on the repaired production source. New target-BusyBox contract is pending its exact-head workflow.
- Exact main `465b255deea8320207ccdfd69071881ce91cd27d`: Flash MTD #47654110960, EEPROM MTD #47654110949, NVRAM #47654110915, process lifecycle #47654110987, process inventory #47654111000, HTTPD #47654110910, 802.1x #47654111109, AP/router #47654111007, MiniUPnP UDP/select/NFQUEUE #47654111048/#47654110963/#47654111100 and AI handoff #47654111002 PASS. XY-C1 #47654110988 remains IN_PROGRESS at Build; TRX/artifact pending.

## 2026-12-06 — Retry interrupted MTD device opens and tighten ioctl fault coverage

- The new metadata-ioctl helper passed its exact-host workflow (#47653871105), but the first commit's regression omitted one explicit errno-less failure assertion, and the new helper/test paths had not both been added to the workflow pull_request filter (push was covered).
- Tightened the fault-injection test to verify a negative ioctl callback with errno left zero becomes EIO. The same fixture now exercises the shared bounded process_io_open_with_retry() contract with transient EINTR recovery, the full retry bound and immediate hard-error propagation.
- mtd_dev_open() now opens /dev/mtdN through the repository's existing bounded process_io_open_with_retry() helper. A transient signal during open no longer aborts EEPROM/flash access immediately; non-EINTR errors still return without retry.
- Corrected the Flash MTD workflow pull_request path filter and extended its source contract to require the production open call uses the bounded helper. Parent main was 397a7b5a35c08a47ec029d9e342e222428892063; exact parent Flash MTD #47653871105 PASS and EEPROM MTD #47653871099 PASS. Parent XY-C1 #47653870975 was still IN_PROGRESS before this open-path change; fresh exact-head firmware validation is required. Physical-router L4 NOT VERIFIED.

## 2026-12-06 — Bound retries for interrupted read-only MTD metadata ioctls

- MEMGETINFO and MEMGETBADBLOCK are read-only metadata probes. Their single-shot ioctl calls treated a transient EINTR as a hard MTD open or bad-block-map failure, even though repeating these queries has no erase/write side effect.
- Added one shared wrapper for those two read-only requests only: clear errno per attempt, retry EINTR at most four times after the initial call, preserve hard errors, normalize errno-less failures to EIO, and preserve the positive bad-block result. Destructive MEMERASE and MEMUNLOCK remain direct, non-retried calls.
- Added GNU89 fault-injection coverage for immediate success, interrupted-then-success (including positive result), exact retry exhaustion, hard-error non-retry, and invalid callback. The test was compiled and run locally with ASan/UBSan: PASS. Exact-head host/source-contract and XY-C1 Build/TRX/artifact checks are required; none are claimed yet.
- Parent main before this slice: 390e922d9ecdf11f59a7709e85264171bae020a5. Its AliDDNS transport/lifecycle-lock #47653083753, process inventory #47653083725, process lifecycle umbrella #47653083705, AI handoff #47653083772, HTTPD #47653083773, 802.1x #47653083784, and MiniUPnP UDP/NFQUEUE/select #47653083742/#47653083681/#47653083841 all PASS. Parent XY-C1 #47653083824 was at Build XY-C1 (TRX/artifact pending) before this production change, so it is not evidence for the new source. Frozen backup remains read-only; physical-router L4 NOT VERIFIED.

## 2026-12-06 — Correct AliDDNS retry-lock race regression fixture and PID-unique staging

- The first exact-head AliDDNS run #47652722188 reached the lifecycle race regression after shell syntax, signed API, IPv4, IPv6, DNS and custom-script checks passed. It failed at the sentinel comparison because the test wrote the two-character sequence backslash-n instead of a newline; the reported target-content mismatch was a fixture false negative, not proof that rename followed the symlink.
- Review of the committed production blob also found the stage candidate had .stage.$.<attempt> instead of including shell PID $$. The Git text API replacement-string expansion interpreted $$ as one literal dollar while constructing the commit. Use a replacement callback for literal dollar-bearing shell source and require the PID sequence in the Python source contract.
- This follow-up restores .stage.$$.$attempt and changes the sentinel to a real newline. The injected symlink immediately before mv -fT -- still checks that the victim content is unchanged, final lock is a regular file, and stage directory is cleaned.
- Exact c4a0919 workflow #47652722188: API transport, public IPv4, WAN IPv6, DNS lifecycle and custom-script steps PASS; lifecycle lock step FAILED at that fixture. New exact-head AliDDNS run is the gate for this correction. Exact c4a XY-C1 #47652722159 was in progress before Build; TRX/artifact pending.

## 2026-12-06 — Publish AliDDNS retry cooldown through an atomic no-follow rename

- `aliddns_restart_lock_write()` previously validated the destination with `-L`, `-f` and `stat`, then opened the live path using shell redirection. Sticky writable parents are intentionally supported; another user can create a symlink after the checks and before the redirection, causing the privileged process to truncate the symlink target.
- Replaced check-then-open publication with a bounded private sibling stage directory (`umask 077`, exclusive `mkdir`), regular-file/owner/link/mode checks, and same-filesystem `mv -fT --` exact-target rename. A destination symlink planted after validation is replaced as a directory entry and is never followed. Existing FIFO, pre-existing symlink, hard-link, foreign-owner and unsafe-parent rejection remain.
- Added a deterministic race fixture that injects the symlink at the exact rename boundary, checks the outside victim remains byte-for-byte intact, verifies the countdown becomes a regular file, and confirms the private stage directory is removed. Extended the Python source contract.
- Exact parent `fc735a1632613805b12be5116b165ff39756b1ef`: XY-C1 detector regression PASS and MIPS Build #47652060835 IN_PROGRESS; TRX/artifact pending. AI handoff #47652060823, HTTPD #47652060912, MiniUPnP select #47652060920, UDP #47652060846, NFQUEUE #47652060848 and 802.1x #47652060891 PASS. AliDDNS exact-head workflow is triggered by the changed script and will validate the lifecycle/race regression.

## 2026-12-06 — Make DUID staged-header contract changes require a target build

- The XY-C1 workflow runs `scripts/check_dhcp6c_duid_header_staging.py` before the MIPS build, but the firmware-input detector classified `scripts/check_*` paths as host-only. Consequently, correcting a failing production-header/build contract could yield a host-only PASS without rebuilding the firmware that consumes those headers.
- Added this DUID staging checker to `FIRMWARE_VALIDATION_CHECKERS`, the fail-safe set that forces the actual XY-C1 MIPS build, and extended `test_firmware_validation_checker_changes_require_a_build` to lock in that classification. The detector itself and its unit-test contract already trigger builds.
- Exact parent `5a54053b18d2931bc461e28e73efc5a302b12004`: XY-C1 #47651914841 was IN_PROGRESS at cache setup; DUID checker and build detector had not executed. AI handoff #47651914828 PASS. Earlier DHCPv6 publication #47651719420 PASS; production DUID retry source remains `7b3086a297748173c1d70e5790e1b394f95c8d04`.
- This validation-policy change deliberately triggers a fresh full MIPS Build/TRX/artifact gate for the tree containing the DUID production fix. No local MIPS build or L3 result is claimed.

## 2026-12-06 — Update XY-C1 DUID probe source contract and handoff checkpoint

- Exact XY-C1 #47651543775 on production SHA 7b3086a failed before firmware compilation at step 11, Verify DHCPv6 DUID staged-header contract. The staged-header checker still asserted the old single-shot `dhcp6c_duid_hwid_probe_errno(probe_errno, errno)` call; the new read-only SIOCGIFHWADDR loop uses a bounded EINTR retry helper and records the final `probe_status` instead.
- Updated the checker to normalize whitespace and assert the ordered retry-counter reset, errno clear, hardware ioctl, bounded EINTR helper and probe-error preservation. It also requires both new GNU89 host regression test cases and the shared four-retry policy constant.
- Exact docs/checker SHA ea849288 DHCPv6 publication workflow #47651719420 PASS after compacting the wrapped inline C-call matcher. Its AI handoff run #47651719435 failed because the handoff omitted the exact mandatory end-of-session checkpoint sentence; the handoff now carries the full requirement in the expected form.
- This follow-up changes only checker/documentation files; DUID production source remains 7b3086a. The new XY-C1 host contract and firmware build/TRX/artifact gates are pending.

## 2026-12-06 — Normalize wrapped DHCPv6 DUID source-contract matching

- Exact production run #47651543782 on 7b3086a passed the GNU89/ASan/UBSan policy compile and DUID regression, then failed only at the final inline source-contract assertion. The BusyBox error-preservation call wraps after its opening parenthesis, while the checker compared a literal with no intervening whitespace.
- Updated the checker to remove whitespace from the extracted C loop before comparing the same function name and arguments. Retry bounds, errno fallback, first-hard-error behavior and the other publication assertions remain enforced; no production C or test behavior changes.
- Exact-source XY-C1 #47651543775 was still in progress at the cache step; Build, TRX verification and artifact upload had not started. This checker-only child does not alter firmware inputs, so that same-source gate remains applicable.

## 2026-12-06 — Bound retries for interrupted DHCPv6 DUID interface queries

- BusyBox `gethwid()` called read-only `ioctl(SIOCGIFHWADDR)` once for each interface. A transient signal interruption was retained as a hard probe error; when no later interface succeeded, DUID acquisition failed even though the hardware-address query is safe to retry.
- Added a per-interface retry counter and a four-retry bound for `EINTR` only. Each attempt clears errno first, errno-less failures normalize to EIO, success clears stale errno, and all non-EINTR errors continue through the existing expected-miss/first-hard-error policy unchanged.
- Added GNU89/ASan/UBSan host regressions for the exact retry bound and non-retryable errors, and extended the DHCPv6 workflow's BusyBox source contract to require bounded retry and preservation of the existing errno path. No local compilation is claimed; exact-head Actions and the new same-SHA XY-C1 Build/TRX/artifact gate are pending.
- Parent `0485234e646573c826f50f8cfd83faa7548c15e0`: AI handoff #47651333731, MiniUPnP select #47651333757, UDP #47651333732, NFQUEUE #47651333794 and 802.1x #47651333684 PASS. Ralink source XY-C1 #47651174784 was still IN_PROGRESS on earlier firmware source `46500bf`, so it does not validate this DUID change.

## 2026-12-06 — Record Ralink IAPP startup cleanup host validation and pending firmware gate

- Exact source commit `46500bf82774dc6c9fe1c9bcbe30f3f0727995a0`: `ralinkiappd signal-safe termination` #47651174833 PASS; IAPP daemon firewall/lifecycle #47651174791 PASS, including the optional XY-C1 MIPS event-log compile; process inventory #47651174767 PASS; AI handoff #47651174775 PASS.
- The new `IAPP_Task()` startup error-path cleanup is host/L2 validated. XY-C1 firmware workflow #47651174784 remained IN_PROGRESS; Build, TRX verification and artifact upload were pending at this checkpoint. Firmware L3 is not claimed until those exact-head stages pass.

## 2026-12-06 — Close Ralink IAPP sockets when startup MAC discovery fails

- `IAPP_Task()` successfully opened the UDP/TCP/raw/ioctl sockets and the Linux raw-driver pipe, then called `mt_iapp_get_wifi_iface_mac()`. If that discovery failed, the task jumped directly to `label_err` and bypassed the normal `IAPP_SocketClose()` path, leaking every descriptor acquired during startup.
- Added normal-context descriptor cleanup before the failed-MAC-discovery return. Signal-handler behavior and the successful event-loop shutdown path remain unchanged.
- Extended `check_ralinkiappd_signal_safety.py` to require socket initialization before MAC discovery and require `IAPP_SocketClose()` before the early return. The existing GNU89 ASan/UBSan harness runs this source-contract regression.
- Parent `0b9624817004ca40940b32badf73f6eb663474dd`: storage-hotplug #47650328960, process/HTTPD/802.1X/MiniUPnP and AI handoff checks PASS. The earlier Ralink baseline `ae148514211eb53deb2d39723beeee0fde3dcdf8` passed IAPP lifecycle #46571658979, signal-safety #46571658418, and XY-C1 #46571658373 including Build/TRX/artifact. The new startup cleanup change needs fresh exact-head IAPP and XY-C1 validation.

## 2026-12-06 — Align safe-remove contract with descriptor-pinned media publisher

- Exact `8c9736b2fd3ac265187986e3a0201615c3ab5538` storage-hotplug #47650026296 passed the first 57 job steps and then failed only in `scripts/check_storage_safe_remove.py`: its final shared-publisher contract still expected `create_mp_link_status(dest_dir, staged_path, ...)` followed by pathname `rename(staged_path, link_path)`.
- Production now pins the validated parent directory and uses `create_mp_link_at()`, staged inode validation, `renameat()`, identity-checked `unlinkat()` cleanup, then `config_file_sync_fd(directory_fd)`. Updated the source contract to require every descriptor-relative safety/durability boundary and the helper's name-validation policy; no production logic or existing regression assertion was weakened.
- Exact `8c9736b2` process umbrella #47650026209 was IN_PROGRESS at step 86 with no failed step. Its XY-C1 #47650026248 completed HOST-ONLY (firmware build skipped for a docs/checker-only commit). The production-source XY-C1 #47649516572 on `f55e7392` was still building; TRX/artifact not yet complete.

## 2026-12-06 — Correct Python newline escapes in storage mount-link checkers

- Exact process umbrella #47649516620 on production/source commit `f55e73922639bfce7ad9c268ef621e0c5a7d9366` failed at `check_process_lifecycle_integration.py` because the C function selector contained two literal backslashes before `n`; Python therefore searched for the characters `\\n` instead of the newline separating `static int` and `create_mp_link_impl(`.
- Exact storage-hotplug #47649700115 on `4622e6b8afc5b8fe0701b05e481a67eefaa76935` failed at step 58 for the same defect in `check_storage_safe_remove.py`; both the implementation signature and public-wrapper signature were over-escaped.
- Replaced those three selectors with a single Python newline escape. Existing inventory parsing/errno/rollback assertions are retained, and the compatibility wrapper remains checked separately. No production C source changed in this checkpoint.
- XY-C1 #47649516572 on production source `f55e7392` was still in Build at last poll; the scripts/docs-only `4622e6b8` run #47649700046 was HOST-ONLY and skipped Build/TRX/artifact.

## 2026-12-06 — Update storage safe-remove mount-inventory source contract

- Parent `bccb4101c41c68ed6cc588dfb3c874ee41d835bf` storage-hotplug #47649324474 passed the fixed staged-inode media-link test, then failed later at step 58 in `scripts/check_storage_safe_remove.py`: it still extracted the old public `create_mp_link` function body, while the inventory implementation was refactored into `create_mp_link_impl`.
- The checker now inspects `create_mp_link_impl` for mount parsing, decoded target paths, type checks, error preservation, incomplete-inventory rollback and boolean return; a separate assertion ensures the public compatibility wrapper delegates to that implementation. No production behavior changes.
- Parent `f55e73922639bfce7ad9c268ef621e0c5a7d9366` had storage-hotplug #47649516790 and process umbrella #47649516620 queued, process inventory #47649516692 in progress and XY-C1 #47649516572 in progress. This follow-up requires exact-head reruns.

## 2026-12-06 — Persist storage media-link publication in its pinned parent

- Added `config_file_sync_fd(directory_fd)` immediately after successful `renameat()` in `storage_media_link_publish()`. The symlink entry is only treated as published when the containing directory has passed its bounded EINTR-safe fsync; fsync errors are propagated, preventing the daemon launch on a non-durable link.
- Reuses the same validated parent descriptor throughout; no pathname re-resolution is introduced. This follows the existing `config_file_sync.h` durability rule that syncing file/target data does not persist a renamed directory entry.
- Updated both storage-hotplug and process-lifecycle source contracts to require atomic publish before parent sync. Parent `bccb4101` storage #47649324474 and process #47649324496 were still in progress when this follow-up was prepared; process inventory #47649324470 and AI handoff #47649324509 had passed. This production-source follow-up needs fresh exact-head CI and XY-C1.
- The earlier `aa297c4` test/checker failures were traced to filesystem inode reuse in the substitution test and a stale checker function selector; both corrections are in `bccb4101`.

## 2026-12-06 — Make storage-link race regression deterministic and refresh parser selector

- Exact parent `aa297c4c98af777cf3daece9863ba339917f7915` storage-hotplug #47648987010 passed the earlier hotplug policies and failed the new staged-inode substitution test: unlinking the original symlink freed its inode, which the filesystem immediately reused for the replacement, so comparing `st_dev/st_ino` did not detect substitution. The test now renames the original staged symlink to a retained name before creating the replacement, guaranteeing distinct live inode identities, then removes both safely.
- Process fail-closed #47648986882 passed many preceding policy and integration checks but failed at the existing mount-inventory contract because the checker still selected the old `int create_mp_link(` body. The inventory implementation is now `static int create_mp_link_impl(`; updated the checker selector to inspect that implementation without weakening its mount parsing, complete-inventory, errno or rollback assertions.
- These are test/checker-only corrections; production source is unchanged. Exact-head storage-hotplug and process workflows must pass on the resulting commit before this publication change is accepted. XY-C1 #47648986973 remains IN_PROGRESS on parent `aa297c4` and does not validate a child commit.

## 2026-12-06 — Pin storage media-link publication to its verified parent

- `storage_media_link_publish()` checked `/mnt` with before/after pathname snapshots but still created, verified, renamed and removed its temporary symlink by pathname. The last snapshot and `rename()` remained separate path lookups, leaving a parent-replacement race window; rollback repeated the same path lookup.
- Opened the destination parent via `config_file_open_parent_dir()`, validated the pinned directory with `fstat()` and the existing root-owned/non-writable policy, and then kept all staged-link creation, inspection, atomic publication and cleanup on that descriptor using `symlinkat()`, `fstatat()`, `renameat()` and identity-checked `unlinkat()`. The mount-inventory parser and removable-volume target policy are unchanged.
- Added real filesystem host regressions for parent rename/replacement, existing regular-file preservation, existing-symlink replacement and staged-inode substitution. The storage-hotplug workflow compiles them under GNU89 + ASan/UBSan; the storage and process source-contract checkers now require descriptor-relative operations. Exact-head CI is pending.
- Parent `68c9c9ef4b355dca7e9afc1fe67efd4297b4fe17`: DHCPv6 config/DUID #47648403808, process inventory #47648403851, AI #47648403888, NVRAM #47648403890, WAN DHCP/routes/static DNS/IA, HTTPD, 802.1x and MiniUPnP regressions PASS. XY-C1 #47648403940 remained IN_PROGRESS on the parent source; it does not validate this commit.

## 2026-12-06 — Correct Firefly errno assertion after whitespace compaction

- The process-lifecycle integration checker failed on parent `491d45417fe510208f4523498ec42fb44b355fbc` at its Firefly configuration-directory error-propagation assertion. It built `itunes_config_compact = "".join(itunes_config.split())`, which removes every whitespace character, but then searched that compact string for `return config_status` (containing a space). The assertion was therefore impossible even though production correctly executes `errno = config_status; return config_status;`.
- Corrected only the compact-string expectation to `errno=config_status;returnconfig_status;` and documented why the return token has no separator in that representation. No product code changed. The workflow is path-triggered by this checker, so the new main SHA will rerun the full process fail-closed regression.
- Parent `e1a90d51038992a6a725b648f79aed0fc3bf939b`: DHCPv6 config/DUID retry suite #47648403808 PASS, process lifecycle inventory #47648403851 PASS, AI handoff docs #47648403888 PASS; XY-C1 #47648403940 was IN_PROGRESS. The separate process inventory-and-lifecycle fail-closed regression #47648068046 on parent `491d4541` failed solely at this checker assertion; rerun after this change.

## 2026-12-06 — Bound interrupted cleanup retries for DHCPv6 DUID files

- `net_wan6.c` still used raw one-shot `unlink(duid_file)` in three places: clearing a stale `/tmp/dhcp6c_duid` before exclusive creation, cleaning up after `fdopen()` failure, and cleaning up after a write/close failure. An `EINTR` could leave stale or incomplete state and make the next exclusive create fail.
- Reused the existing `config_file_unlink_staged()` helper at all three sites. It treats `ENOENT` as already clean, retries `EINTR` up to the shared bound, and returns the final errno; the existing DUID error-precedence policy still preserves the primary creation/write/close error over any cleanup failure.
- Added a direct GNU89 host regression that injects more `EINTR` results than the configured retry limit, asserts the exact `MAX_UNLINK_EINTR_RETRIES + 1` syscall attempts and preserved `EINTR`, then verifies successful cleanup on a subsequent call. Extended the DHCPv6 workflow source contract to require all three helper call sites and actual execution of the exhaustion test. Production MIPS firmware validation requires same-SHA XY-C1 Build/TRX/artifact PASS.
- Parent main `491d45417fe510208f4523498ec42fb44b355fbc`: AI handoff #47648068012, MiniUPnP UDP #47648067992, LLTD lifecycle #47648068024, HTTPD #47648067978, NFQUEUE #47648067952, 802.1x #47648068091 and MiniUPnP select #47648067998 PASS; process inventory/lifecycle #47648068046 was IN_PROGRESS. Firefly XY-C1 #47647429825 remained IN_PROGRESS on older `328839a8`; that status does not cover this new DUID source.

## 2026-12-06 — Refresh Firefly lifecycle checker and rotate development log

- The Process lifecycle integration checker still required the removed raw `mkdir(conf_path, 0755)` call after Firefly startup gained no-follow `/etc` and `/etc/storage` preflight plus validated leaf creation. Replaced that stale expectation with ordered source assertions for both parent checks, safe leaf preparation, fail-closed status propagation and publication-before-launch.
- Process run #47647429742 on `328839a8df1756e3b6f6709386f4f0ac809abea7` failed only at that obsolete checker assertion; all preceding process/lifecycle and compiled policy tests passed. The corrected checker is queued for exact-head validation.
- AI handoff run #47647524203 on `1b780fcf6bb2c2597a06357a59182ac8d6b853f0` reported the root log at 120 records. Preserved the oldest 100 complete records verbatim in `docs/dev-log/2026/12/part-062.md`, retained the newest 20, and updated the archive index with the new shard's Git blob SHA.

## 2026-12-06 — Align DHCPv6 and WAN source contracts with staged cleanup helper

- Exact code tree `26b10ab0f49ea978abf3a87f0be68624b9a573b1` (retained by docs-only descendant `e9386ce01bd727e5e1a9b47094f674a480605fb0`): DHCPv6 config publication, DUID safe-file, hardware-identity errno and boolean-flag GNU89/ASan/UBSan test steps all PASS. Its final checker failed only because it searched for `config_file_unlink_staged(path)`; the actual helper declaration is `config_file_unlink_staged(const char *path)`.
- WAN DHCP callback tests on the same code tree all passed before its last source-contract step hit stale literals for raw `fdopen(fd, "w")` and `unlink(staged_path)`. Production deliberately uses the injectable `DHCP6C_CONFIG_FILE_FDOPEN(fd, "w")` wrapper and three bounded `config_file_unlink_staged(staged_path)` cleanup calls. Corrected only those workflow expectations; no production source or test logic changed in this checker follow-up.
- Exact `26b10ab`: AI handoff #47647171275 PASS, HTTPD #47647171223 PASS and MiniUPnP NFQUEUE #47647171324 PASS. DHCPv6 #47647171352 and WAN callback #47647171374 FAILED only at stale integration-checker strings after their compiled regression steps succeeded. Require exact-head reruns for both workflows.

## 2026-12-06 — Validate Firefly config directory before creating it

- \`run_itunes_with_enable_state()\` called \`mkdir("/etc/storage/firefly", 0755)\` and accepted \`EEXIST\` before the INI publisher performed its own no-follow parent validation. A symlinked \`/etc/storage\` could therefore redirect this preliminary privileged directory-creation side effect even though later config publication would reject the parent.
- Added \`firefly_config_directory_status()\` and \`firefly_config_directory_prepare()\` using \`lstat()\`, exact owner validation and rejection of group/world-writable directories. Startup now verifies \`/etc\` and \`/etc/storage\`, creates or validates the Firefly leaf, and only then proceeds to configuration publication.
- Added GNU89/ASan filesystem regression coverage for normal creation, owner mismatch, writable parent, final-component symlink and symlinked parent; extended the existing source-contract workflow to enforce preflight ordering and removal of raw \`mkdir(conf_path)\`. Exact-head Firefly host and XY-C1 firmware Actions pending; router hardware L4 NOT VERIFIED. Parent main: \`e9386ce01bd727e5e1a9b47094f674a480605fb0\`.

## 2026-12-06 — Verify DHCPv6 DUID bounds regression on exact commit

- Exact source SHA `2b6ca5d211816f08b4bad15eddffa07838fe57fa` completed DHCPv6 client configuration durability workflow #47646651820 with SUCCESS. Its integrated GNU89 AddressSanitizer/UndefinedBehaviorSanitizer DUID safe-file regression and source-contract assertions passed.
- RFC 9915 total DUID length is 3..130 octets; parser and safe-open file size limits were updated together. Firmware hardware L4 remains NOT VERIFIED.

## 2026-12-06 — Retry interrupted cleanup of staged DHCPv6 configurations

- DHCPv6 config staging bypassed the shared bounded cleanup helper: `fdopen()` failure, file flush/fsync failure and rename failure each called raw `unlink()` once, silently leaving a private stage behind if interrupted. `config_file_sync.h` already provides `config_file_unlink_staged()` with bounded EINTR retries and idempotent ENOENT handling.
- Routed all three cleanup paths through the shared helper and preserved the original operation errno. Added injectable `fdopen()`/unlink regressions for failed stream setup + FD closure, bounded cleanup retries after file sync and rename failures, and a persistent unlink error that must not replace the primary EIO. Exact-head DHCPv6 ASan/UBSan and source-contract Actions required.
- Parent main `5eb4922fa72ba50fee394d751ece41571a0b7826`: DNSMasq static-host directory/lifecycle workflow #47646774291 PASS; firewall branch gate #47646774286 PASS; HTTPD #47646774490, MiniUPnP select #47646774414/NFQUEUE #47646774338/UDP #47646774393, LAN bridge #47646774618, AP/router #47646774342, Samba #47646774368, miniupnpd atomic config #47646774287, Inadyn #47646774274, WAN DHCP callback #47646774336, WAN route #47646774441, AI #47646774329, process inventory #47646774433, workflow-size #47646774339 and 802.1x #47646774506 PASS. NVRAM #47646774208, XY-C1 #47646774349 and process umbrella #47646774404 were IN_PROGRESS at last read.

## 2026-12-06 — Reject symlinked or writable DNSMasq static-host directory components

- `fill_static_ethers()` previously ignored `mkdir_if_none("/etc/dnsmasq/dhcp", "755")`. That helper uses `stat()` while walking the path, so an existing symlink to a directory was accepted; the subsequent unique stage and atomic rename could publish DHCP host data through the redirected parent.
- Replaced the recursive helper call with two checked one-level directory preparations (`/etc` → `/etc/dnsmasq` → `/etc/dnsmasq/dhcp`). Each parent and result is verified with `lstat()`, required to be a directory owned by the effective service UID, and rejected if group/world writable. The gate runs before any staging file is opened; failures preserve the existing outputs.
- Added host filesystem regression coverage for a valid hierarchy, missing-path policy, writable directories, a final-component symlink and a symlinked parent. The DNSMasq source-contract workflow now pins validation-before-staging. Exact-head host Actions and XY-C1 Build/TRX/artifact are pending; physical-router L4 remains NOT VERIFIED. Parent main: `2b6ca5d211816f08b4bad15eddffa07838fe57fa`.
## 2026-12-06 — Correct DHCPv6 DUID total-length bounds to RFC 9915

- Review found `get_duid()` interpreted the RFC's 128-octet maximum identifier as the maximum total DUID size. It therefore accepted invalid 1- and 2-octet DUIDs and rejected legal 129- and 130-octet DUIDs. The safe-open path independently capped on-disk payload size at 128 bytes.
- RFC 9915 section 11.1 defines a DUID as a 2-octet type code followed by a 1..128-octet identifier, so the complete DUID is 3..130 octets. Added one shared length predicate and aligned both `get_duid()` and safe-open prefix+payload file-size bounds to it.
- Added GNU89 regressions for invalid 0/1/2 and 131/65535 values, valid 3/130 boundaries, a too-short 2-octet persisted DUID, the maximum legal 130-octet DUID, and a 131-octet on-disk payload. Adjusted the existing fixture to use a minimally valid 3-byte DUID; extended the DHCPv6 source contract.
- Parent `9ccf414cba51809839970896de800cb0604068f5`; LAN bridge #47646217914 PASS on `2f5896cb`. Firewall startup branch run #47646446254 was IN_PROGRESS before this change. Exact-head DHCPv6 ASan/UBSan and source-checker run pending. Firmware L3 verified on `50a42fe`; physical-router L4 NOT VERIFIED.

## 2026-12-06 — Pin firewall failure branch against unconditional WAN start

- Review of the broad firewall startup source contract found that it asserted `firewall_startup_status` is evaluated before `start_wan()`, but did not explicitly pin the branch relationship. That left a narrow fail-closed regression gap: moving the one `start_wan()` call outside the successful `else` branch could satisfy the old ordering assertion.
- Added an exact source contract requiring the only `wan_start_status = start_wan()` call to live inside the success branch, absent from the firewall failure branch, while the failure branch disables IPv4 forwarding. No product source changed.
- Exact `2f5896cb8d72f55bb7384afab728a712fa17c0fa`: LAN bridge #47646217914 PASS with GNU89/ASan/UBSan bridge and EINTR wait tests; MiniUPnP NFQUEUE #47646217938, select #47646217951, UDP #47646218000, HTTPD #47646217927, 802.1x #47646217891 and AI handoff #47646217837 PASS. XY-C1 #47645108979 on product source `50a42fe36957c60317ef6f0649f3819c1b385f08` has Build/TRX/artifact all PASS; L3 VERIFIED on that SHA, physical-router L4 NOT VERIFIED. This firewall workflow contract needs exact-head validation.

## 2026-12-06 — Require the Single-MAC WAN-readiness regression to execute

- The new `65cae68d` bridge source contract correctly pins VLAN2 create → record → guarded WAN-readiness accumulation and keeps that failure out of required LAN bridge setup. The exact LAN bridge workflow #47645935339 passed, as did the exact-commit HTTPD, MiniUPnP UDP/select/NFQUEUE, 802.1x and AI handoff jobs.
- Tightened one final test-source guard: it previously matched the single-MAC readiness test's function name, which could still match if a future edit removed its invocation from `main()`. It now requires the exact `test_single_mac_wan_vlan_provisioning_is_part_of_wan_readiness();` call, so the compiled GNU89/ASan/UBSan test must actually execute that policy case.
- XY-C1 #47645108979 on product source `50a42fe36957c60317ef6f0649f3819c1b385f08` has now completed successfully: Build, TRX verification and artifact upload all PASS on that same SHA. Firmware L3 is VERIFIED for that source; physical-router hardware L4 remains NOT VERIFIED. The new invocation-only checker commit needs its own exact-head LAN workflow result.

## 2026-12-06 — Pin Single-MAC CPU VLAN2 result into WAN readiness

- Review found a caller-coverage gap, not a confirmed production logic defect: the GNU89 bridge policy test covered `rc_bridge_init_wan_readiness_accumulate()` error precedence, and `init_bridge()` currently feeds the CPU VLAN2 creation result into `switch_wan_status`, but the source checker only required the VLAN2 operation to be recorded as optional. It would not catch a regression that removed the actual readiness accumulation.
- Extended `scripts/check_bridge_init_waits.py` to require router-mode Single-MAC VLAN2 create → bridge diagnostic record → guarded `switch_wan_status` accumulation in that order, and to ensure this WAN-only prerequisite is not incorrectly added to the required LAN bridge status. The existing helper error-precedence test is also pinned by the checker. Production code is unchanged.
- Validation baseline: exact MTD workflow #47645404337 PASS on `c8d4caf0552b8c4de8c0343df586f9c6ee9f0d91`; exact HTTPD #47645450105 PASS on `f324b8df1294daea7c0b615cae1519599425735d`, as did MiniUPnP UDP/select/NFQUEUE, 802.1x, AI handoff and workflow-size guard. New LAN bridge workflow requires exact-head validation. XY-C1 #47645108979 on product source `50a42fe36957c60317ef6f0649f3819c1b385f08` was still building; TRX/artifact pending. Firmware L3 for that source is not yet claimed; router hardware L4 remains NOT VERIFIED.

## 2026-12-06 — Align HTTPD Samba ACL trust-boundary check with checked reader

- Exact HTTPD run #47645191276 on main `54c83205402d93508f59a64731cbfc8703e4e924` passed its preceding storage/NVRAM/PPP/FTP and HTTPD policy checks, then failed at the Samba folder-writer contract: it still required exactly one direct `get_permission()` call and assignment, although the production writer now routes account lookups through `samba_read_acl_permission_status()` and propagates real metadata failures before publishing config.
- Updated only the HTTPD workflow contract to inspect a whitespace-normalized folder writer, require exactly one checked account ACL snapshot call, and reject direct account `get_permission()` calls in that writer. The Samba-specific workflow on the same parent passed (#47645191304).
- Concurrent MTD checker-order fix is `c8d4caf0552b8c4de8c0343df586f9c6ee9f0d91`; exact current MTD validation is pending. Hardware SMB/router L4 NOT VERIFIED.

## 2026-12-06 — Fix MTD source-checker declaration order

- Exact main `50a42fe36957c60317ef6f0649f3819c1b385f08` ran the MTD ASan/UBSan exact-read/NAND mapping regression, GNU89 policy regression, and atomic EEPROM file publication regression successfully. The final integration checker failed only with `UnboundLocalError`: `write_close = write_body` appeared before `write_body = function_body(...)`.
- Moved the existing write-function extraction immediately before close-result assertions and removed its later duplicate assignment. No source behavior or regression expectation changed.
- On descendant `54c83205402d93508f59a64731cbfc8703e4e924`, Samba #47645191304 PASS; HTTPD #47645191276 exposed a separate stale assertion expecting direct `get_permission()` rather than the new checked ACL reader. That is the next independent checker repair. Flash MTD ioctl cleanup #47645109031 PASS. Router hardware L4 NOT VERIFIED.

## 2026-12-06 19:54 CST (UTC+8) — Remove cross-step helper dependency from Samba checker

- Exact Samba run #47645032005 on `b8df7ba1` passed the GNU89 compile/regression stage, staging/service assertions, and fastpath checks. Its final ACL contract Python step failed with `NameError: function_body is not defined`; each YAML `run:` block is a separate Python process, so it cannot call the helper defined in the preceding step.
- Replaced those helper calls with step-local `str.split()` extraction bounded by the known C function signatures and unindented closing braces. The same errno/guest/user/staging/test assertions remain in place. This is another checker-only correction; exact-head Samba rerun pending.
- Concurrent MTD close-diagnostic correction `50a42fe3` is now main. Samba hardware L4 remains NOT VERIFIED; do not infer firmware L3 from an in-progress XY-C1 run.
## 2026-12-06 — Correct MTD close-failure diagnostic newline escapes

- A post-commit source read found three new MTD close-failure diagnostics contained two backslashes before `n` in the C source, which would print a literal backslash-n rather than terminate the log line.
- Corrected the source strings to use the normal C `\n` escape and hardened the Python integration checker to require the read/write diagnostic strings and reject doubled backslash escapes. The operation-status and errno behavior is unchanged.
- Exact parent `7509cb060fc5a66e983196d83b843b340a146090` had MTD read/mapping #47644876887, MTD ioctl cleanup #47644876777 and XY-C1 #47644876847 IN_PROGRESS. Fresh exact-head validation is required. Firmware L3 remains verified on `a67b4cb` and `ac7341e1`; hardware L4 NOT VERIFIED.

## 2026-12-06 19:47 CST (UTC+8) — Update Samba ACL writer contract for checked reader

- Exact Samba run #47644923699 on `79348afe` compiled and ran the host regression stage before failing in the older source checker. Its line-233 assertion still required `write_smb_conf_unlocked()` to call `get_permission()` directly and line 234 required assigning that raw result; the implementation now correctly routes account reads through `samba_read_acl_permission_status()` and keeps the underlying `get_permission()` call inside that checked helper.
- Updated the legacy workflow assertion to require exactly one checked per-account reader call and zero direct `get_permission()` calls in the writer. No product source or host test behavior changed. Exact-head Samba workflow rerun is required.
- The same `79348afe` libdisk share-list output safety workflow #47644923576 PASS. XY-C1 #47644923739 was pending at last read; prior XY-C1 #47644489772 on `39961a3b` was still building. Hardware SMB/WINS behavior and L4 NOT VERIFIED.
## 2026-12-06 19:42 CST (UTC+8) — Keep last-good Samba config on ACL metadata errors

- `write_smb_conf_unlocked()` consumed guest and per-user `get_permission()` results as ACL rights without distinguishing an absent folder record from a failed metadata read/parse. Duplicate/malformed records and EACCES/EIO could therefore be converted to right 0 and a fresh deny-all/partially denied config could replace the last-good smb.conf.
- Added an explicit status policy: valid rights pass; `-1/ENOENT` remains a no-grant deny; other errors and out-of-range results abort staged publication. Both guest and account call paths now release the folder/account lists, preserve errno, log the failure and reach the existing staged-file discard path.
- Added GNU89 host regression cases for normal rights, missing record, EACCES/EIO/EEXIST, unset errno and invalid rights, plus Samba workflow source contracts proving both ACL reads use the checked helper and the writer has no direct `get_permission()` call. Parent main: `2ff07be4221c7d2cd9490813328fcfbbafecb993`. Exact-head Samba host CI and XY-C1 are pending; hardware SMB/WINS L4 NOT VERIFIED.
## 2026-12-06 — Preserve MTD read/write failures reported by close()

- Review found both `flash_mtd_read()` and `flash_mtd_write()` ignored `close(fd)` and returned the preceding I/O status unconditionally. On Linux, close can report delayed I/O/flush errors; for a firmware/EEPROM MTD transaction, returning success despite a failed close hides the final device error.
- Added an explicit close-result status policy: successful reads now return `FLASH_MTD_READ_STATUS_CLOSE` (-7) on close failure; successful writes return `FLASH_MTD_WRITE_STATUS_CLOSE` (-8). If an earlier read/write operation failed, its status and errno remain primary and a secondary close failure is logged separately.
- Added GNU89 policy regressions for success, close-only failure, and primary-error precedence for both read and write. Extended the production source checker to require close-result handling in both functions. Exact-head MTD workflow pending.
- Concurrent parent `2ff07be4221c7d2cd9490813328fcfbbafecb993` corrected the AliDDNS lifecycle-checker selector after #47644489752 exposed a test-variable mismatch; the shell lifecycle suite and hostname-default regressions passed. Its exact-head AliDDNS #47644735594 and related docs/HTTPD/802.1x/MiniUPnP runs were still pending at last read. Firmware L3 remains verified on `a67b4cb` and `ac7341e1`; physical router L4 NOT VERIFIED.

## 2026-12-06 — Correct AliDDNS hostname-default regression source contract

- Exact parent `39961a3b9b7cac2622c8392173d123305e9c2e43`: AliDDNS push run #47644489752 reached shell syntax and every host regression; the new hostname-default lifecycle case itself passed. The final Python source contract then failed because its new assertion searched the API transport test variable (`test`) instead of the lifecycle test variable (`lifecycle_test`).
- Corrected only the checker’s test-source selector; all three injected backend-failure cases, logging assertions, in-memory `www` fallback and production source requirements remain unchanged. This is a validation-contract correction, not a product-source behavior change.
- On exact parent SHA, process inventory #47644489817 PASS; process inventory/lifecycle #47644489759 and XY-C1 firmware #47644489772 were IN_PROGRESS at last inspection. AliDDNS #47644489752 FAILED solely at the misplaced marker lookup after the lifecycle shell suite passed. Revalidate the corrected checker on the new exact main SHA; firmware hardware L4 remains NOT VERIFIED.

## 2026-12-06 — Make AliDDNS hostname-default persistence observable

- Startup defaults missing hostnames to `www` in memory for the current update run, but the three persistent writes (`aliddns_name`, `aliddns_name2`, `aliddns_name6`) called `nvram set` directly and silently discarded backend failures. This was inconsistent with the same file’s checked/logged default writes for interval and TTL.
- Replaced those direct calls with `aliddns_nvram_write_checked ... || :`. The fallback remains deliberately nonfatal after the in-memory variable is set, so a transient NVRAM write failure does not suppress the current DNS update; the checked writer now emits the backend error instead of hiding it.
- Added lifecycle coverage for successful writes, injected status-65 failures across all three keys, logging, and preservation of the current in-memory `www` value; the Python source contract pins assignment-before-persist and the explicit nonfatal fallback.
- Before this change: current main `b7972ae102e682c26b6516011d83cae1ad6590e1` had exact-head DHCPv6 #47643385826, AI #47643385412, file-size guard #47643385456, 802.1x #47643385425, MiniUPnP select #47643385506, NFQUEUE #47643385328, UDP #47643385365 and HTTPD #47643385330 all PASS. Production `ac7341e1` DHCPv6/WAN/NVRAM/process checks PASS and XY-C1 #47643303124 passed Build/TRX/artifact. Production `a67b4cb` XY-C1 #47642662373 and AliyunDrive QEMU/lifecycle #47642662402 also PASS. Frozen backup unchanged. Exact-head AliDDNS validation for this change pending; router hardware L4 NOT VERIFIED.

## 2026-12-06 19:19 CST (UTC+8) — Correct DHCPv6 cleanup checker delimiters

- The production DUID cleanup change is in `ac7341e170d9b2d64233517ecb2876d915e1337f`. A review of the added workflow checker found its Python `.split()` delimiters were over-escaped and would search for literal backslash sequences rather than the real C source boundaries.
- Replaced those delimiters with unique source sentinels (`duid_write_status = 0;` and `errno = duid_error;`) to isolate the two cleanup blocks without embedded newline/tab escape ambiguity. No production source or test expectation changed in this checker-only correction.
- On exact ac7341, DHCPv6 publication #47643303139 and the related regression matrix were IN_PROGRESS at last read; fresh exact-head validation is required. XY-C1 #47643303124 also remained IN_PROGRESS. Hardware L4 NOT VERIFIED.

## 2026-12-06 19:18 CST (UTC+8) — Report DHCPv6 DUID cleanup failures without losing the primary error

- Review of `start_dhcp6c()` found both DUID setup failure paths (`fdopen()` failure and short/failed `fwrite()`/`fclose()`) ignored the return value of cleanup `close()`/`unlink()`. A failed unlink could leave an incomplete file at `/tmp/dhcp6c_duid`; the caller did fail startup, but the leftover artifact and cleanup failure were not reported, making subsequent safe-file rejection difficult to diagnose.
- Both branches now capture cleanup statuses/errno, report non-ENOENT removal failures, and route the result through the shared `dhcp6c_duid_failure_errno()` policy so cleanup cannot replace the original operation error. The DHCPv6 publication workflow's source contract now verifies both paths; the shared DUID policy regression already covers primary-vs-cleanup errno precedence and runs under GNU89, ASan and UBSan.
- Parent main `a67b4cb0d1dba9899ea5fada914f25140d9b50d7`. Exact a67 AliyunDrive #47642662402 PASS (QEMU, lifecycle and source/RC); process inventory #47642662399 PASS; AI #47642662403 PASS; HTTPD #47642662407 PASS; 802.1x #47642662408 PASS; MiniUPnP NFQUEUE #47642662362, select #47642662386 and UDP #47642662392 PASS. XY-C1 #47642662373 remained IN_PROGRESS at Build, TRX/artifact pending. De576 AliDDNS #47642372114 and process inventory/lifecycle #47642372179 PASS. Exact-head DHCPv6 publication Actions pending. Router hardware L4 NOT VERIFIED.

