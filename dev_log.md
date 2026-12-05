## 2026-12-05 UTC — Use an unsigned 32-bit MDIO command-busy mask

- The RAETH MII manager repeated `1 << 31` / `0x1 << 31` as the active-command and autoneg-polling bit mask. These are signed-int shifts whose conversion to a signed 32-bit value is implementation-defined; the hardware fields are explicitly 32-bit.
- Centralized all 19 call sites on `MDIO_BUSY_BIT (1U << 31)` in the timeout policy header. Added a GNU89 ASan/UBSan assertion for the exact high-bit value and strengthened the existing MII source checker to enforce unsigned-mask use.
- The Switch CLI workflow already watches `mii_mgr.c`, the timeout policy header/test and the checker. Exact-head result pending; no hardware behavior is claimed.

## 2026-12-05 UTC — Make Samba transaction metadata errors deterministic

- The shared Samba transaction lock and both V1/V2 journal readers combined `fstat()` syscall failure with invalid file-type/owner/mode checks, then selected `errno` after the compound condition. Successful POSIX calls do not clear errno, so a caller's stale EINTR/EACCES could leak as the reported metadata error.
- Split each branch: failed `fstat` preserves its syscall errno (or EIO if absent); successfully inspected but invalid metadata now sets EINVAL deterministically. Added FIFO lock-path and directory-valued journal-state regressions that seed EINTR first and assert EINVAL from both journal readers.
- Added the regression names to `check_samba_transaction_durability.py`; Samba stability workflow must validate exact head. No Samba files are published if lock/journal metadata validation fails.

## 2026-12-05 UTC — Guard WAN IPv6 6rd recovery against concurrent DHCP writers

- `wan6_publish_6rd_snapshot()` previously released the original transaction and then restored all previous values unconditionally under a new lock. A newer DHCP event could publish a valid 6rd tuple between those transactions, only to have the delayed failure recovery overwrite it.
- The production fix captures the complete post-compensation tuple while the first transaction lock is still held. Recovery acquires a fresh transaction and calls `dhcp_lease_nvram_restore_if_current()`; only an unchanged complete tuple is eligible for restoration. Read failure or a newer tuple prevents writes.
- Added a 6rd workflow source contract for the production compare-and-restore call and in-lock snapshot ordering, bound to the existing `test_dhcp_lease_nvram_restore_if_current_protects_newer_writer` regression. WAN DHCP callback run #47538309132 passed on exact source SHA `7e3622170bd93a7b102d8c7b8f2b8b0921abe8ec`.
- Exact 7e362 6rd run #47538309034 passed both C policy compile/run steps and SIT rollback integration, then failed only because the new checker used a nonmatching comment delimiter while extracting the helper. This commit corrects that checker boundary. Exact-head 6rd rerun required; no router L4 claim.

## 2026-12-05 UTC — Align storage safe-remove checker with bounded hotplug retry

- On exact source/test SHA `07309af3fadf4666126ca8936200dedbad810485`, the new `Compile and run storage hotplug notification failure regression` passed under GNU89 + ASan/UBSan, and the whole storage caller-graph / operation-lock step passed.
- The storage workflow then failed only in the later `scripts/check_storage_safe_remove.py` contract: it still required `notify_rc_status(event_name)`, `errno = saved_errno` and the final queue error to appear inside the outer `queue_storage_hotplug_notification()` body. Those operations now correctly live in the two callbacks; the wrapper delegates to the tested one-retry policy and logs retry acceptance or persistent failure.
- Updated the checker to verify both callback implementations, their errno reset, the tested bounded retry policy, and persistent-error logging/return. No production or test behavior changed; exact-head storage rerun required.
- Firmware XY-C1 #47537890542 on the same `07309af3fadf4666126ca8936200dedbad810485` is IN_PROGRESS: Build XY-C1 running; TRX verification and artifact upload pending. NVRAM audit #47537890499 is also IN_PROGRESS. Process inventory #47537890536, workflow-size #47537890544, HTTPD #47537890447, MiniUPnP NFQUEUE/UDP/select #47537890473/#47537890477/#47537890625, AP/router #47537890457, AI handoff #47537890461 and 802.1x #47537890500 PASS on this exact SHA.

## 2026-12-05 UTC — Retry transient storage hotplug notification failures

- Confirmed a recovery gap: generated `/etc/mdev.conf` invokes `mdev_sd`/`mdev_mmc` as BusyBox mdev command handlers, but BusyBox's `system(command)` path does not propagate a configured helper's nonzero exit status. Therefore returning failure from the storage helper does not make mdev retry a lost PID 1 notification.
- Storage hotplug performed only one `notify_rc_status()` attempt even though RC exposes `rc_notify_schedule_deferred_hotplug_retry()` for short-lived event handlers. A transient queue failure could leave a successfully mounted disk unannounced, or a removed disk's mounts/swap unprocessed.
- Added one bounded retry through the existing RC helper for both plug and unplug notifications. PID 1 callers retain alarm-backed retry semantics; short-lived mdev handlers get one additional queue attempt. Persistent failure still returns nonzero and logs both attempts.
- Extended the gnu89 ASan/UBSan policy test with callback-count, event-preservation, retry-success, retry-failure and invalid-input cases; added a CI source contract proving the production wrapper uses both tested callbacks. Exact-head storage Actions required.
- Parent main: `ca3e98c29ce3e502894f428567414fc7366aa6f7`; no filesystem mount/eject semantics changed.

## 2026-12-05 UTC — Validate the lock-scoped ZeroTier restart from storage checks

- USB storage hotplug run #47535597685 on `ec96288b1f03b37470b48d986419c348eb06081c` failed only in `scripts/check_storage_safe_remove.py`: its C source contract still expected `restart_zerotier()` to call `stop_zerotier()` and `start_zerotier()` separately. The C wrapper correctly delegates to `/usr/bin/zerotier.sh restart` so the complete selector/stop/optional-start operation remains under one flock.
- Updated the storage checker to require the wrapper delegation, checked enable selector before stop, preservation of stop status, disabled-mode no-start gate, a single start after successful stop, FD-9 flock acquisition/release, and the existing selector/stop/start failure regression fixture. No production source changed.
- PID 1 notification checker now passes on exact SHA `82cb1e6f7d0c1d24aad7a6a7457a725edeed4617` (#47536820074). Process lifecycle #47536397337 and process inventory #47536397281 pass on `8118933795e185017cc58a12a822aac401709715`; NVRAM audit #47536397300 also passes on that SHA. XY-C1 #47536397383 remains in progress on 8118933: detector PASS, Build running, TRX verification and artifact upload pending.

## 2026-12-05 UTC — Add the existing ZeroTier restart delegation to PID 1 checker

- PID 1 notification run #47536583071 on `5b5cac1c132b7f30ab84446dc5d21d3ed0630f78` passed the SSH dual-backend checks and SSH-specific restart wrapper, then failed on the next generic restart-dispatch assertion.
- The restart list also includes ZeroTier, whose public `restart_zerotier()` intentionally delegates to the lock-owning shell command `eval("/usr/bin/zerotier.sh","restart")`, rather than calling `start_zerotier()`. The static checker lacked this existing special case and incorrectly fell through to the one-call restart rule.
- Added an explicit ZeroTier restart assertion for the shell transaction and forbade the old `return start_zerotier()` fallback. Removed the unreachable SSH branch from this list; the full SSH dual-backend restart contract is checked separately.
- Process inventory/lifecycle on `8118933795e185017cc58a12a822aac401709715` passed; XY-C1 #47536397383 was still in progress. PID 1 workflow reruns on this checker-only commit.

## 2026-12-05 UTC — Special-case SSH dual-backend restart in PID 1 static contract

- Exact PID 1 notification workflow #47536171871 on `f4b78d58f446cb2a1b7f6f5827bf67d5e051db4b` passed the new SSH dual-backend assertions, then failed in the generic restart-dispatch loop's assertion that every restart body must contain `return start_<name>();`.
- The SSH restart implementation intentionally differs: `restart_sshd_unlocked()` gates stop on tri-state inventory, verifies previous daemon absence, launches the NVRAM-selected backend via `start_sshd_with_mode(sshd_mode)`, reconciles the firewall, and returns the selected start status. The detailed SSH-specific checker already covers this behavior; the generic one-backend assertion was inappropriate.
- Added an SSH-specific loop branch requiring dual-backend stop/start gating, firewall refresh and status propagation while retaining the generic assertion for all other services.
- Process inventory/lifecycle and XY-C1 Actions on `8118933795e185017cc58a12a822aac401709715` were still running at last poll; this checker-only commit triggers a new PID 1 workflow run.

## 2026-12-05 UTC — Reject torn procfs cmdline snapshots across exec

- `proc_read_identity()` previously read stat → cmdline → stat. This brackets a PID generation but does not detect `execve()` of a different script under the same interpreter: PID, starttime and comm can remain unchanged while argv0/argv1 changes. The scanner could then accept a cmdline snapshot from a process image that no longer owns the PID.
- Preserve the exact initial cmdline bytes, re-read `/proc/PID/cmdline`, and require identical length and byte content before the final stat identity check. Changed arguments return UNKNOWN/EAGAIN. If the second cmdline read reports disappearance, a stat recheck distinguishes a gone PID from unreadable metadata.
- Added an injected regression that changes argv on the second cmdline read while keeping stat comm/starttime stable. It asserts UNKNOWN/EAGAIN and an empty partial snapshot. Updated fault-injection allocation count because the scanner now retains an exact temporary cmdline copy until verification.
- Parent PID 1 notification queue #47536171871 was IN_PROGRESS after the dual-backend checker update. Exact Process/Inventory and XY-C1 checks for this source change are pending; older L3 remains tied only to SHA `230139b058d09540c98972d4210937a5dbe08c44`.

## 2026-12-05 UTC — Align PID 1 SSH source contract with Dropbear/OpenSSH dual inventory

- Exact PID 1 notification workflow #47535597690 on `ec96288b1f03b37470b48d986419c348eb06081c` failed in its inline source checker after the dedicated SSH rollback workflow #47535597438 passed. The first stale assertion expected `process_inventory_scan()` directly inside `sshd_process_presence()`; the implementation now separates per-name scans, both-backend aggregation, and the public tri-state accessor.
- Further stale assertions expected the deleted binary-presence selector, single-backend start postcondition, and unlocked stop/restart bodies under the public wrapper names. Updated the PID 1 checker to verify: both process names are scanned and merged fail-closed; NVRAM mode maps to Dropbear/OpenSSH; idempotence requires selected RUNNING plus alternate ABSENT; mode switching stops both before relaunch; readiness confirms selected RUNNING and alternate ABSENT; stop targets both names; public start/stop/restart hold the lifecycle lock while unlocked implementations preserve internal serialization.
- The checker also verifies both exact launcher forms, timeout rollback, restart absence gating, firewall refresh and policy regression dispatch. Production SSH source and policy tests are unchanged.
- Parent `234de363943378934fcf8ecdf5c6b64c198c1503` Process umbrella #47535895339 was IN_PROGRESS; its sibling MiniUPnP, 802.1x and AI runs passed. XY-C1 on source SHA ec962 remained IN_PROGRESS at last poll and is not inherited by this checker-only change.

## 2026-12-05 UTC — Synchronize SSH firewall checker with dual-backend lifecycle

- Exact SSH startup/firewall workflow #47535597438 on `ec96288b1f03b37470b48d986419c348eb06081c` passed its policy build/run, cross-process lifecycle-lock regression and detached-start rollback/source contract.
- The broad Process lifecycle umbrella #47535597469 on that same SHA failed only in the later `scripts/check_sshd_firewall_status.py` source contract: lines 136 onward still required the removed single-backend `sshd_start_allowed(state)`/single-process readiness path and lines 194–218 still referenced deleted `sshd_process_name_for_binaries()` helpers. Earlier umbrella checks, including scanner/identity, process inventory, service all-target preflight and detached-daemon policy regressions, all passed.
- Updated that independent firewall/source checker to assert selector-to-backend mapping, both-backend tri-state aggregation, alternate-daemon absence before accepting startup, and stop targeting for both names. Product code and policy tests are unchanged in this checker-only follow-up.
- WAN route status #47535597612 and AI handoff #47535597392 passed on exact SHA ec962. XY-C1 #47535597584 on ec962 was still building; TRX verification and artifact upload pending.

## 2026-12-05 UTC — Keep SSH backend inventory aligned with the selected daemon

- Confirmed a concrete dual-backend bug in `trunk/user/rc/src/services.c`: process selection preferred `dropbear` whenever `/usr/bin/dropbearmulti` existed, even when `sshd_enable=2` selected OpenSSH. The Dropbear package installs its binary unconditionally; the OpenSSH package independently installs `/usr/sbin/sshd` when enabled, so both can be present. In that configuration, SSH readiness/stop/restart could inspect the wrong daemon and report absence while the other listener remained active.
- RC process inventory now checks both `dropbear` and `sshd`, merges them fail-closed (UNKNOWN from either remains UNKNOWN), and stop targets both known backends. Startup is idempotent only when the configured backend alone is RUNNING; a stale alternate backend is stopped and verified absent before launching the selected backend, and readiness requires the selected one RUNNING with the alternate ABSENT.
- Added GNU89 policy regressions for both-mode selection, dual-backend state aggregation, and wrong-backend idempotence; updated the source contract. Exact SSHD Actions are required on this commit. This is an RC daemon-selection fix, not a change to either SSH package's daemon implementation.
- Parent main: `fd80e75ed5eb6179faaa21d0e99865b3caa2cdc0`; frozen backup remains untouched.

## 2026-12-05 UTC — Correct newline matching in ZeroTier shell-function extractor

- The first shell-aware extractor in `111ebf457a89b7f5eb68eb25627822d660ae7c00` used an over-escaped Python string and searched for literal backslash-n tokens instead of line breaks. That would still report shell functions unterminated.
- Replaced the escaped patterns with `chr(10)` boundaries so function extraction uses actual newline followed by a standalone `}` and newline. The C function parser remains unchanged.
- This is a checker-only correction; production lock and restart code plus the shell regression are unchanged. Run the ZeroTier lifecycle checker again on this exact SHA.

## 2026-12-05 UTC — Make ZeroTier static checker extract shell functions safely

- Exact ZeroTier run #47534340600 on `a73b459e11a972364f68f5a099983b87fb4285de` passed shell syntax, the full lifecycle/orbit tests, flock inode/FD/concurrency regression and restart preflight/order tests.
- The static checker then failed while extracting `zerotier_lifecycle_lock_prepare()`. Its generic parser understands C strings/comments but not shell's nested double quotes inside command substitutions (for example `"$(stat ... "$zt_lock_dir")"`), so the function body was incorrectly reported as unterminated.
- Added a dedicated line-delimited shell-function extractor for the lock, dispatcher, restart and read-enable functions. It uses the actual standalone `}` line boundary and leaves the stricter C parser in place for C sources. Production ZeroTier source/test logic is unchanged.
- Exact ZeroTier and WAN source-contract reruns are required for this checker-only correction; Process source repair `230139b` has its own queued exact-SHA regression.

## 2026-12-05 UTC — Prevent stale argv0 from matching the next procfs PID

- `procps_scan()` reuses its `procps_status_t` for each numeric /proc entry. The old implementation released `sp->argv0` only after stat parsing, inside the cmdline-read branch. If PID N had a valid argv0 and PID N+1 failed stat/path parsing before that branch, the returned record contained PID N+1 with PID N's argv0.
- `find_pid_by_name()` has a basename(argv0) fallback, so this stale field could falsely append an unrelated PID to a name match and expose it to kill/pidof callers.
- Added `pids_scan_reset_argv()` to free the prior string and clear argv length immediately after validating the next numeric PID entry, before path construction or stat reads can break. Removed the later duplicate free.
- Added a C89 + ASan/UBSan helper regression for release/length reset and idempotency, plus a workflow source-order assertion that reset precedes all per-PID early exits. Exact Process and XY-C1 validation is pending on the new SHA.

## 2026-12-05 UTC — Update ZeroTier static check for deliberate FD 9 closure

- Exact ZeroTier lifecycle #47534185537 on `f5ea6919933fbf00ced8765fb9414e346a0f0b91` passed shell syntax, all bounded lifecycle tests, the unsafe-lock validation/concurrency group and checked-enable restart status/order regression.
- The subsequent source checker failed because `scripts/check_zerotier_lifecycle.py` still searched for the pre-lock launch text `$PROG $args $config_path >/dev/null 2>&1 &`. Production now correctly uses `$PROG $args $config_path 9>&- >/dev/null 2>&1 &` so the daemon cannot inherit FD 9 and hold the lifecycle lock.
- Updated only the static checker to recognize the descriptor-closed launch command. Production and test files are unchanged. Exact ZeroTier + WAN checker rerun is required on this commit.

## 2026-12-05 UTC — Correct failed-enable restart trace expectations

- On exact SHA `2b818325535583475364115153abb82b94d8fab2`, ZeroTier lifecycle #47534046534 passed shell syntax and the new stable-inode/concurrency regression, then failed the restart regression.
- Root cause was a test expectation, not production code: the mocked `nvram get_checked zerotier_enable` appends `read` to the trace before returning an injected failure or invalid value. The test correctly expects no stop/start side effects but incorrectly expected an empty trace.
- Updated the two assertions to require the trace to equal exactly `read`, proving the selector read occurred and neither stop nor start ran. Production ZeroTier and RC source are unchanged; rerun the full lifecycle suite on the new SHA.

## 2026-12-05 UTC — Use real sleep in ZeroTier lock contention regression

- ZeroTier lifecycle run #47533843476 on `8732911a45ef59c12b83c45dcb6fed09e4667ec7` passed both shell syntax checks, then failed in the new lock serialization test. Earlier ZeroTier lifecycle/orbit cases in that same script had passed; source-contract and WAN-status steps were skipped after test failure.
- Diagnosed the host fixture interaction: the existing test harness overrides `sleep()` to append to a log and return immediately. The new lock contention helper correctly retries while the first caller holds FD 9, but its retry loop was intercepted by that no-delay stub and expired before the first 250ms critical section ended.
- Updated only the new lock-test subshell to use real `/bin/sleep`, leaving the old deterministic sleep logger intact for prior tests. Added a diagnostic print of the observed critical-section sequence on ordering failure. Production ZeroTier source is unchanged; exact-head rerun is required.

## 2026-12-05 UTC — Serialize ZeroTier start, stop and restart transactions

- A concrete concurrency gap remained in ZeroTier's multi-step lifecycle: public start/stop shells could interleave while changing identity/configuration, firewall checkpoints and owned static-route manifests. RC restart launched stop and start as separate commands, leaving an interleaving window.
- Added a stable mode-0600 lock inode under sticky /tmp, exclusive creation with umask 077, owner/mode/link-count/type checks and bounded BusyBox flock descriptor locking. Missing flock or unsafe inode state fails closed. The daemon closes FD 9 so it cannot retain the launcher lock after startup.
- Added one restart operation that reads zerotier_enable with nvram get_checked before stopping, rejects invalid state, preserves a healthy daemon on read failure, and performs stop plus optional start under one lock. RC restart dispatches this single command.
- Added host regressions for symlink/hard-link/permissive inode rejection, descriptor reservation, missing-flock fail-closed behavior, bounded contention, concurrent callers, action status and lock release, plus restart state/order/error propagation. The source checker asserts BusyBox applet availability, all dispatcher paths, child FD closure and RC's single-command restart. Workflow filters now include BusyBox config/source and explicit shell syntax checks.
- Parent Process lifecycle #47532929728, Process inventory #47532929819 and AI handoff #47532929739 passed on 38d780f. Later process comm-boundary commits ddde6d6 and 79b82db were still awaiting exact-head Process/XY validation at last poll. New ZeroTier exact-head CI and XY-C1 Build/TRX/artifact remain to be checked; no L3 or L4 claim is made.

## 2026-12-05 UTC — Synchronize process comm-boundary static checker

- Exact Process run #47533296509 on `e13e59e4e002cecdbfa73b30972dd74a9cd95d42` compiled and executed the process inventory C sanitizer regression, then failed in the following Python source checker, which still asserted the obsolete `comm_length > sizeof(comm)-1` condition and removed test name.
- Parent `ddde6d62811042453f5ff4b925e8445fb89a6156` already implements the conservative full-width comm gate and dispatches matching/mismatching long-script argv1 tests, plus exact-15 ambiguous comm rejection and argv0-confirmed match.
- Updated the static checker to require the >= 15-byte potentially truncated condition, argv1 fallback, comm-only fail-closed gate and all four regression names. Only workflow contract and handoff/devlog changed in this commit.
- Parent XY-C1 #47533392231 and other Actions were queued/in progress at last poll. The new commit must be validated on its exact SHA, including Process and XY-C1.

## 2026-12-05 UTC — Require argv identity for full-width Linux comm fields

- The initial 15-byte comm fix marked full-width fields as potentially truncated, but its unconditional comm equality fallback still accepted a 15-byte requested name from comm alone. That is ambiguous: a longer process can share the same 15-byte prefix, and could be mistaken for the requested daemon.
- Keep exact comm-only matching for fields shorter than 15 bytes. When comm fills the kernel's 15-byte field, require an exact executable argv0 basename or a 15-byte prefix plus exact argv1 basename. The empty-cmdline path also remains fail-closed for full-width comm.
- Updated regressions: an ambiguous 15-byte comm without matching argv evidence is ABSENT; a true exact-15-byte executable whose argv0 basename matches is RUNNING. Long-script argv1 positive and mismatched-argv1 negative tests remain.
- Parent `e13e59e4e002cecdbfa73b30972dd74a9cd95d42` Process lifecycle #47533296509, inventory #47533296379, AI handoff #47533296406 and XY-C1 #47533296430 were pending at last poll; this follow-up requires new exact-head runs.

## 2026-12-05 UTC — Correct process matching for the Linux 15-byte comm limit

- `proc_parse_stat()` previously marked `comm_truncated` only when the parsed field exceeded 15 bytes. Linux task comm is capped at 15 visible bytes, so real procfs never supplies such a longer value. The argv1 fallback for long script names was consequently unreachable on-device, even though the synthetic unit fixture passed with an impossible long comm field.
- Treat a full 15-byte comm field as potentially truncated. Preserve exact equality for process names whose complete requested name is exactly 15 bytes; longer names require a matching 15-byte prefix plus exact argv1 basename when argv0 is an interpreter.
- Reworked fixtures to use realistic 15-byte stat comm values. Added a negative case where the prefix matches but argv1 names a different script, plus a positive long-script match and an exact 15-byte comm with empty argv0.
- Parent `38d780f086d4a7a7c93863cbe348a8e926788812` Process lifecycle #47532929728 was pending; Process inventory #47532929819 and other listed checks passed. This source/test commit requires exact-head compilation, sanitizer and lifecycle regression validation.

## 2026-12-05 UTC — Expect stop success when foreign PID reuse proves target absence

- Exact Process lifecycle #47532749936 on `0e2c6e4638fc156cb1c5d3920413b459f54fb8e3` failed at the post-TERM foreign-comm replacement case.
- The test fixture (updated in parent commit by the repository owner) makes pidof report status 1 after TERM replaced PID 123 with `foreign-daemon`. The complete procfs fallback then sees that no process with comm `test-daemon` remains, so `pl_stop_named()` correctly returns success: the requested daemon is absent. The replacement must not receive KILL.
- Changed the test to expect successful stop and retained the explicit TERM-to-original-PID and zero-KILL assertions. Earlier stale positive pidof candidates with foreign comm remain separately asserted UNKNOWN.
- Parent Process inventory #47532749860 and AI handoff #47532749778 PASS. Parent Process lifecycle #47532749936 is failed only by the inverted test expectation. Exact-head regression is pending on this atomic test/docs commit.

## 2026-12-05 UTC — Correct foreign-comm pidof test fixture

- Process lifecycle #47532485123 on `37323a547952937ceb5fc8dd454671012db29909` passed the positive-pidof, post-scan-race and multi-PID snapshot regressions, then failed at `foreign comm race returned 2`.
- Job #145712542917 showed that the fake pidof still reported PID 123 after the TERM hook had replaced its comm with `foreign-daemon`. The strengthened production helper correctly classified that stale positive pidof result as UNKNOWN, not confirmed ABSENT.
- Adjusted only the fake pidof state table: the post-TERM `foreign` state now reports pidof absence, allowing the full procfs scan to confirm the requested daemon name is absent. The earlier live candidate with a foreign comm remains tested as UNKNOWN under the normal `running` pidof state.
- No production source is changed. Exact-head Process lifecycle and related Actions must be rerun on the new atomic test/document commit.

## 2026-12-05 UTC — Align detached-start fixtures with procfs-backed RUNNING

- Exact Process lifecycle run #47532253442 on `0e32b1f4b3c497d144d58255b128d3b99882601a` passed the new positive-pidof, post-scan-race and multi-PID snapshot/TERM regressions, then failed at the pre-existing detached-start assertion `RUNNING start rejected`.
- The old startup fixture only changed the pidof stub state to RUNNING; it did not create a matching procfs task. Under the new source contract this correctly remains UNKNOWN. The fixture now provides a valid PID/stat record for immediate readiness, removes it before ABSENT polling, and creates a real fake process when the delayed-start sleep hook transitions to RUNNING.
- No production source change is made in this test repair. Re-run the complete exact-head Process lifecycle workflow and the XY-C1 validation for the resulting SHA; earlier failure is a fixture mismatch, not a reason to weaken procfs verification.

## 2026-12-05 UTC — Normalize multi-PID process lifecycle snapshots

- `pl_process_snapshot()` validated pidof's whitespace-separated PID tokens but then fed the original one-line output to a line-oriented `while read` loop. Multiple live instances were merged into one invalid PID path, so identity-bound stop could not capture or stop a valid multi-instance daemon.
- Normalize the already validated unique PID tokens to one PID per line before the per-PID procfs starttime/comm validation. This retains all live instances while still rejecting malformed and duplicate candidates.
- Regression captures PIDs 123 and 456 with distinct starttimes, checks the exact two-line snapshot, then runs the identity-bound stop transaction and requires TERM for both PIDs.
- Also corrected the preceding host-test fixture: the synthetic live PID must be removed before the ABSENT assertion, otherwise the fail-closed procfs fallback correctly reports RUNNING. Earlier exact Process run #47531946246 failed only at that fixture assertion. Parent `4c2d30024111b8b06a8bff006da709f7ef94fd04` exact-head Process/XY checks were not yet complete; this new source/test commit needs its own exact-SHA validation.

## 2026-12-05 UTC — Revalidate the post-scan pidof race candidate

- The first RUNNING-path fix left a second positive pidof path in `pl_process_state()`: after a complete procfs absence scan, the final pidof race check still treated any syntactically valid PID list as proof of RUNNING.
- Extract the positive-candidate check into `pl_pidof_process_running()` and use it for both the initial and post-scan pidof success results. At least one candidate must still have the requested comm and live task state in procfs; stale or recycled candidates leave the result UNKNOWN.
- Added an interleaving regression: first pidof reports absence, the procfs scan completes without the daemon, and the final pidof returns a stale PID. The result must be UNKNOWN.
- Parent source/test commit `958b8c60d7ddbce106d412f169889715cbd8ef3b` had exact Actions queued; this follow-up requires exact-head Process lifecycle and XY-C1 validation. DDNSTO #47529938757, Process inventory #47529938750, AI #47529938699 and XY-C1 #47529938657 passed on `e8beac482d5cdd98976aa9548fa499b14440a0f8`, including Build/TRX/artifact. Hardware L4 remains NOT VERIFIED.

## 2026-12-05 UTC — Revalidate positive pidof candidates before reporting RUNNING

- `pl_process_state()` accepted a syntactically valid `pidof` exit-0 PID list without verifying that any listed PID still represented the requested live process. Exit/reuse between pidof and the caller's readiness check could therefore produce a false RUNNING postcondition.
- Normalize the whitespace-separated PID list and validate each candidate against `/proc/PID/stat` through the existing `pl_process_start_time()` helper. At least one matching live identity is required; if all candidates are stale, recycled, or unverifiable, return UNKNOWN.
- Extended the shared shell regression with a confirmed-live PID, stale candidate, recycled PID with foreign comm, and a multi-PID result where the second candidate is the live match. Existing ABSENT/UNKNOWN and procfs-race coverage remains intact.
- The existing Process lifecycle workflow runs this shell test and XY-C1 watches the production helper. Exact-head Process and XY-C1 results are pending on the atomic source/test commit. The preceding DDNSTO source SHA `e8beac482d5cdd98976aa9548fa499b14440a0f8` passed DDNSTO #47529938757, Process inventory #47529938750, AI handoff #47529938699 and XY-C1 #47529938657 through Build/TRX/artifact. Physical L4 remains NOT VERIFIED.

## 2026-12-05 UTC — Bind DDNSTO procfs metadata to one PID generation

- Found a PID-reuse TOCTOU in `ddnsto_process_state()`: starttime was read before separate UID and executable-inode procfs reads, but was not checked again afterward. A replacement process sharing UID, comm and executable inode could be accepted using the old starttime and receive TERM/KILL during signal revalidation.
- Added a second shared `pl_process_start_time()` read after UID/executable validation. Changed starttime skips the stale candidate; missing/malformed metadata remains UNKNOWN. Only an unchanged generation enters the PID/starttime snapshot.
- Added deterministic regression on the second signal-snapshot scan: fake stat replaces PID 12345 after the before-snapshot while preserving UID and executable identity, changes starttime, and verifies no signal is emitted.
- Exact DDNSTO lifecycle, Process inventory, AI handoff and XY-C1 checks for this source SHA are pending. Prior Dropbear #47529169404, Process #47529169310, inventory artifact #47529169370 and AI #47529169289 passed on their exact SHAs.

---

## 2026-12-05 UTC — Make Dropbear PID-reuse race injection persistent

- Exact Dropbear #47528888182 on `96d682432c42631ea4589c246818be5a19b9722b` passed shell syntax and existing process identity/lifecycle cases, then failed at the new regression's injection-counter assertion.
- The counter was a shell variable mutated inside a command-substitution subshell, so the parent test never saw it; the fake replacement stat record also lacked a terminating newline. Production code was not implicated by this failure.
- Reworked the fixture to persist the call count in a file and emit valid stat records. The interleaving now publishes a same-executable replacement generation during stat resolution and an unrelated final comm before the production after-snapshot.
- Parent Process inventory #47528035020, AI handoff #47528035121 and Firewall Startup #47528035064 passed; parent XY-C1 #47528035026 had Build XY-C1 active with TRX/artifact pending.

---

## 2026-12-05 UTC — Bind Dropbear procfs metadata to one PID generation

- Found a PID-reuse TOCTOU in `dropbear_process_identity_matches()`: it compared comm/starttime from one `/proc/PID/stat` read with an executable inode resolved later from `/proc/PID/exe`. A PID recycled to a different process running the same executable could pass the stale identity check and receive TERM/KILL.
- Added a shared strict proc-stat identity reader and bracket executable inode resolution with before/after stat snapshots; starttime must remain identical and both snapshots must still describe a live `dropbear` process. UNKNOWN procfs still fails closed.
- Added an interleaving regression: after inventory snapshots the old Dropbear PID, the second executable lookup replaces that PID with an unrelated comm running the same test binary. `func_stop()` must detect the generation change and send neither TERM nor KILL.
- Parent Process inventory/lifecycle #47528035020 and AI handoff #47528035121 passed; XY-C1 #47528035026 was still at Build XY-C1, with TRX and artifact pending at the prior poll.

---

## 2026-12-05 UTC — Repair SSHD checker signatures and restore complete dev log

- Exact checker-sync SHA 4d288cf653ff9557a603ba9dfa587b977eb2d729 exposed two remaining checker implementation errors, not a daemon-code regression. Firewall Startup #47527799000 failed because the new modem checker encoded the C newline as a literal backslash-n; Process lifecycle #47527799016 failed because the SSH firewall checker used the same over-escaped signature in its public-wrapper assertions.
- Exact AI handoff #47527798991 found that the prior checker-sync update had replaced the entire root `dev_log.md` with a single entry instead of prepending its update. Restore the complete parent log from 63b0f8d1783c95b2d9cf38cd9eacf2a0de08119b (88 complete entries) and prepend this event; archive shards/index remain untouched.
- Exact XY-C1 #47527799021 also stopped before Build/TRX/artifact because the same modem checker failed. These are confirmed test-contract/document retention failures; this commit changes the checker function lookup to stable bare function identifiers and restores log history. New exact-SHA Firewall/Process/AI/XY runs must be inspected.

---

## 2026-12-05 UTC — Serialize SSH daemon RC lifecycle operations

- Production trace found that public `start_sshd()`, `stop_sshd()` and `restart_sshd()` lacked a common process-shared lock, unlike telnetd. Concurrent RC instances could race duplicate daemon launch or split a restart's stop, readiness and firewall-reconciliation sequence.
- Added `sshd_lifecycle_lock.h` using descriptor-held POSIX record locks, O_NOFOLLOW/CLOEXEC, regular-file/UID/single-link/private-mode checks, bounded acquisition and stable-inode release. All three public RC operations acquire once around the entire transaction.
- Split internal stop/start/restart work into unlocked helpers; failed-start recovery and restart/firewall cleanup use `stop_sshd_unlocked()` while the outer lock remains held, avoiding same-process recursive fcntl locking.
- Added an ASan/UBSan cross-process lock test (symlink/hard-link rejection, bounded contention/timeout and successful release), and extended the SSHD Actions source contract/workflow to verify wrappers and compile/run the new regression.
- Parent exact SHA faa3eed788c896faf1af7dc0ab8b9581d0bb23f9: IAPP #47527026375, AI handoff #47527026409 and Process inventory #47527026341 PASS; Process lifecycle #47527026465 and XY-C1 #47527026360 were still running (Build in progress) at the previous poll. Current-slice SSHD/Process/AI/XY checks must be checked on the new exact SHA.

---

## 2026-12-05 UTC — Clarify IAPP stale-lock recovery contract

- Correct the IAPP lock comment: it previously claimed later invocations reclaimed abandoned owner locks, but automatic reclaim was deliberately removed after identifying a TOCTOU race. The owner PID is now only used to reject a live owner and verify release; stale-looking lock directories fail closed and are never automatically stolen.
- Exact parent SHA 275d0316e18448ac4a0a7572f0b7235a04f84f46 validation: IAPP firewall lifecycle #47526660942 PASS; process inventory artifact #47526660915 PASS; process inventory/lifecycle fail-closed regression #47526660951 PASS; AI handoff #47526660891, 802.1x #47526660904, MiniUPnP UDP #47526660901, select #47526660964 and NFQUEUE #47526660870 PASS. XY-C1 #47526660992 was still IN_PROGRESS; do not claim current-tree L3 until Build XY-C1, TRX verification and artifact upload finish.
- The FRP synthetic proc-stat fixture follow-up on 2f18561361dd83e5e9cb0eaa08d36d9945228cd2 passed exact FRP lifecycle run #47526486735. The earlier production process-generation guard d7b4fca0 failed only because fixture stat records were absent; the test-only follow-up fixed fixtures and added missing-stat UNKNOWN coverage.

---
## 2026-12-05 UTC — Roll back partial firewall repair for an already-running IAPP daemon

- The idempotent `start` path reconciled TCP then UDP rules sequentially. If the daemon was already running, TCP was missing and got added, but UDP insertion then failed, the command correctly returned failure yet left the newly-added TCP half behind. That made a failed repair mutate the previously-running service's firewall state.
- Track whether each exact tagged rule was added by the current call. Reconcile both halves as one transaction and remove only rules newly introduced by this attempt if either step fails; preserve pre-existing managed rules and the original failure status. Cleanup failures are logged without masking the primary error.
- New host regression starts with a running daemon and no tagged rules, injects failure into the second append, and asserts that only the newly-added TCP rule is rolled back, UDP is not deleted, the existing daemon remains, and the original error status is returned. Exact IAPP lifecycle Action must pass on this SHA.

---

## 2026-12-05 UTC — Complete FRP procfs fixtures for generation-bound matching

- The first FRP exact-head run #47526272686 passed downloader and atomic extraction regressions, then failed in the asynchronous-start suite at the wrong-config decoy. The new validator correctly returned UNKNOWN because the synthetic live-process fixture omitted `/proc/PID/stat`; actual Linux tasks expose that metadata while alive.
- Add valid stat records for wrong-config, executable-impostor, extra-argv and malformed-argv fixtures so tests distinguish definite identity mismatch from missing metadata. Add a separate missing-stat regression asserting UNKNOWN and zero stop signals.
- The earlier production SHA d7b4fca0d675c8ff03b2d4fc103cae24392edb09 is not treated as PASS; this follow-up requires fresh exact-head FRP and same-source XY-C1 validation.
- Parent IAPP lifecycle #47526055547, Process inventory #47526055533 and Process fail-closed #47526055504 are SUCCESS; parent XY-C1 #47526055477 remains separately pending.

---

## 2026-12-05 UTC — Bind FRP procfs metadata to one PID generation

- Review found that `frp_process_matches()` read executable target, command line and EUID before taking its only `/proc/PID/stat` start-time sample. If the PID were reused during those separate reads, the function could associate metadata from different processes with the replacement's start time when no earlier expected token was provided.
- Load the shared process helper before metadata collection, capture start time first, then require an identical start-time sample after executable/argv/EUID checks. The existing expected snapshot is compared against that stable generation.
- The stop regression now captures the old executable path, injects PID reuse and changes the executable before returning from the readlink mock; the validator must reject the mixed-generation snapshot. Exact FRP workflow and same-source XY-C1 validation are pending for this commit.
- IAPP lock regression on the parent was closed by e53d91194d77b3898ec741e351d55348fd104e1f: exact IAPP #47526055547 PASS after its predecessor #47525933739 exposed the single-dollar writer defect. Parent Process inventory #47526055533 / Process fail-closed #47526055504 and XY-C1 #47526055477 were still pending at last poll.

---

## 2026-12-05 UTC — Preserve runtime PID while disabling stale-lock stealing

- Review found a TOCTOU race in automatic stale-lock reclamation: competing reclaimers could remove a replacement owner directory after a stale PID recheck. The 0c99bd0 commit removed automatic reclaim and made stale-looking locks fail closed.
- Post-commit inspection found the lock-creation writer in 0c99bd0 had collapsed the shell $$ token to one literal dollar (the release comparison remained correct). THIS commit writes the exact two-character shell PID token; verify the exact-head IAPP lifecycle action.
- Stale-looking, active, malformed, incomplete, and symlinked lock paths are refused with status 75. Stale lock cleanup must be manual only after independent owner verification, or reboot (the lock lives under /var/run).

---
## 2026-12-05 UTC — Remove racy automatic stale-lock reclamation

- Review of the IAPP directory-lock stale-owner path found a TOCTOU race: after re-reading a dead owner PID, two reclaimers could both proceed; one could remove the old directory, a new caller could create a replacement lock, and the second reclaimer could then unlink the replacement owner's PID file and remove its directory. That would allow overlapping start/stop/restart transactions despite the lock.
- Remove automatic stale-directory reclamation. Active, stale-looking, malformed, incomplete, and symlinked lock paths now all fail closed with status 75; a stale-looking lock requires manual cleanup only after its owner is independently verified gone. This trades automatic recovery after SIGKILL for preservation of mutual exclusion. The /var/run lock is normally cleared by reboot.
- Update the regression to assert that a dead-PID lock is left byte-for-byte intact and refused, alongside the existing active-owner/malformed-owner tests. Exact IAPP lifecycle Action on this commit must pass.

---

## 2026-12-05 UTC — Preserve shell PID token in IAPP lock owner records

- Exact IAPP lifecycle run #47525119076 on 7b635849 failed in the new stale-lock regression: the writer stored a literal dollar and the recovery test could not observe the current process PID. Post-commit source inspection found the preceding attempted correction had repeated the same replacement-token escaping issue. This commit now writes and compares the exact shell PID token; verify the new exact-head IAPP run.
- The optional IAPP event-log MIPS compile in the same failed run succeeded; the lifecycle shell test is the failing component.

---

## 2026-12-05 UTC — Correct IAPP lock owner PID expansion

- Post-commit inspection of the published shell source caught a literal-expansion defect in the lock helper: the owner write and release comparison contained a single dollar rather than the shell's current PID token. This would make the lock refuse release after the action. Correct both sites to use the runtime PID, then re-run the IAPP shell regression on the new exact SHA.
- No action result from the preceding lock commit is treated as PASS until the fix is validated.

---

## 2026-12-05 UTC — Serialize Ralink IAPP daemon and firewall lifecycle

- Caller trace found Ralink IAPP is restarted from start_services_once() and stopped through stop_services() during firmware-update/power-down paths. Unlike nearby RC daemons, /usr/bin/iappd.sh had no lifecycle lock: concurrent start/stop could interleave process snapshots, TERM/KILL, and TCP/UDP firewall reconciliation, leaving a stopped daemon with stale tagged rules or a running daemon with incomplete rules.
- Add an atomic /var/run directory lock around the full start/stop/restart transaction; leave read-only test/status unlocked. Active owners, malformed/incomplete locks and symlinked paths fail closed; a well-formed stale owner PID is reclaimed only after kill -0 proves it is gone. Release verifies the recorded owner, and EXIT cleanup handles process termination.
- Extend the host lifecycle harness: a held lock blocks start/stop/restart before any launch, signal or firewall side effect while status remains available; stale PID recovery and malformed-owner refusal are covered. Exact Process lifecycle workflow must run the full shell regression on this commit.

---

## 2026-12-05 UTC — Cover detailed errno from identity validation callbacks

- Added a missing direct regression for the validation side of the service-lifecycle errno contract. Existing coverage verified scan UNKNOWN→EACCES; this test now makes the identity validator itself return UNKNOWN with EACCES and asserts notification preflight preserves errno while sending zero signals. The fake callback also retains its legacy UNKNOWN-with-no-errno behavior for fallback coverage.
- The exact 19ed8a0 process regression, XY-C1 build and inventory checks were still running at the last poll. Process inventory #47523768093, MiniUPnP UDP #47523768074, NFQUEUE #47523768073, AP/router #47523768115, watchdog #47523768222, select #47523768146, HTTPD security #47523768123, 802.1x #47523768228, LLTD #47523768238, VPN server #47523768077 and AI handoff #47523768216 were/are SUCCESS on that SHA. NVRAM audit #47523768181 and process regression #47523768095 remained in progress.
- This test-only change requires a fresh exact-head Process regression; it does not alter firmware production inputs. XY-C1 remains tied to its exact source SHA, and hardware L4 is not verified.

---
## 2026-12-05 UTC — Preserve identity-validation errno through PID-file callers

- A downstream audit found process_pidfile_read_identity() and process_pidfile_signal() still converted every UNKNOWN from process_identity_validate() into EIO. This masked the detailed EACCES/ENOMEM/EAGAIN errno now emitted by the shared validator, so the RC PID-file lifecycle adapter could never receive the underlying reason.
- Both wrappers now save errno before releasing the snapshot, preserve a positive errno for UNKNOWN (EIO only if missing), and normalize confirmed ABSENT to ESRCH. The integration checker pins both call paths and forbids the unconditional UNKNOWN→EIO override. Production behavior for known success remains unchanged.
- Exact 72b805523d28adead934703ec27636fc345c112d validations were starting at last poll: AI handoff #47523586130 and AP/router checked-consumer #47523586081 SUCCESS; Process #47523586064, Process Inventory #47523586112, XY-C1 #47523586101 and NVRAM audit #47523586089 were queued/in progress. New exact-head checks must include this downstream propagation fix.

---
## 2026-12-05 UTC — Align PID-file lifecycle scan errno with tri-state snapshot

- A focused review found the PID-file branch of service_lifecycle_scan_target() did not mirror the ordinary procfs branch's errno contract. An UNKNOWN PID-file read could fill snapshot.error with EIO while leaving errno zero; missing read_pidfile callbacks set snapshot.error=EINVAL without setting errno; and confirmed ABSENT could leave ENOENT behind. That made callers of stop_targets() observe different errno semantics depending on whether the service was found by procfs or a PID file.
- Set errno to the same normalized error for UNKNOWN (including EIO fallback), EINVAL for a missing reader, and ENOMEM on allocation failure; clear errno for known RUNNING/ABSENT results. Regression covers exact EACCES preservation, UNKNOWN→EIO fallback, ABSENT errno clearing, and missing-reader EINVAL.
- This is a distinct lifecycle policy slice; the exact e1c1ccc6 process suite already passed (including process scanner, all-target service lifecycle, identity revalidation and zero-signal gates), DNSMasq #47523220956 and AI docs #47523220963 passed. The exact XY-C1 build #47523220936 was still in progress at last poll. New exact-head process/XY checks must include this PID-file errno change.

---
## 2026-12-05 UTC — Preserve procfs errno from identity revalidation

- Follow-up review found one remaining loss point: process_identity_validate_with_ops() captured the low-level proc_read_identity() error locally but discarded it for UNKNOWN. The lifecycle wrapper therefore had to synthesize EIO for identity-revalidation EACCES/ENOMEM, even though inventory scans now preserved their detailed errors.
- Return EINVAL for invalid arguments, propagate the captured procfs error (or EIO fallback) for UNKNOWN, and clear errno for known RUNNING/ABSENT results. Regression captures a valid identity, injects EACCES for revalidation, and verifies exact errno; it also verifies that stale errno is cleared for RUNNING and confirmed ABSENT.
- On exact SHA 2b390e23dbb22a537150763c7e8bec6bca616953, DNSMasq #47522997692, AI docs #47522997698, 802.1x #47522997754, MiniUPnP UDP/NFQUEUE/select #47522997722/#47522997685/#47522997863 and workflow-size guard #47522997715 all SUCCESS. Process regression #47522997816 was still running at last poll; the earlier e373 run passed the lifecycle test but failed an inline LAN source check, fixed in 2b390e2. Exact-head validation must run on the new source/test SHA.

---

## 2026-12-05 UTC — Synchronize inline process/DNSMasq source contracts

- Exact process-lifecycle run #47522517352 on `e373158c21d528e2a04b33f285cac265c680c23f` passed the GNU89 all-target lifecycle build/regression (including the new UNKNOWN/EACCES/zero-signal test) and shared-library/RC integration checker, then failed in the workflow's inline LAN startup source assertion. The checker looked for `return operation_status;`, but `start_lan()` deliberately normalizes the NVRAM snapshot error into `lan_interface_start_status` and returns that value before calling `ifconfig()`. Update the assertion to match the actual fail-closed return path.
- Exact DNSMasq run #47522759373 on `29c7660434141a3a33a344fb43edc26620a4578f` passed the standalone `check_dnsmasq_start_rollback.py` after its prior correction, then failed at a duplicate inline workflow assertion that still expected 3 restore calls. The current function has 4 (including the LAN readiness rollback); synchronize that assertion too. No production source changes in this commit.
- Exact `29c7660` AI handoff contract #47522759257, MiniUPnP UDP #47522759173, NFQUEUE #47522759231, select #47522759313 and 802.1x #47522759371 all SUCCESS. Exact `e373158` process inventory #47522517408 and AI handoff #47522517376 are SUCCESS; XY-C1 #47522517373 was still in progress at the last poll and must be checked before attributing current-tree L3.
- Both workflow inline corrections require exact-head revalidation on the resulting main SHA. No hardware-router L4 evidence is available.

---

## 2026-12-05 UTC — Synchronize DNSMasq rollback source-count assertion with LAN readiness gate

- Exact DNSMasq workflow #47522517371 on `e373158c21d528e2a04b33f285cac265c680c23f` passed its earlier policy/config/lock checks and failed at `check_dnsmasq_start_rollback.py:171`: the checker expected 3 calls to `dnsmasq_generated_files_snapshot_restore_preserving_primary()`, but the current `start_dns_dhcpd_locked()` correctly has 4.
- The additional fourth branch restores the staged last-good generated files when the LAN interface readiness preflight refuses DNSMasq startup. Update the expected call count and explicitly require that LAN-readiness rollback call; this is a checker synchronization, not a production-code change.
- The e373 process-lifecycle change remains under exact-head validation: Process regression #47522517352 was still running, the AI handoff contract #47522517376 passed, the inventory run #47522517408 passed, and XY-C1 #47522517373 was still running. Do not mark the e373 code/test slice PASS until its own workflow completes.
- The previous XY-C1 #47518610154 validates only older product SHA `27e2bfd...`; later LAN source hardening changed `net_lan.c` and `services_ex.c`, so current-tree L3 remains pending the newer XY-C1 run.

---

## 2026-12-05 UTC — Preserve procfs failure errno through identity-bound notifications

- The legacy `pids()` / `find_pid_by_name()` caller audit found no caller that treats UNKNOWN as ABSENT: all 26 `pids()` callsites either report an active/wait state or retain fail-closed behavior; `find_pid_by_name()` has no external Padavan caller. The audit is closed without changing the Boolean compatibility adapter.
- A distinct direct caller was confirmed in `lan_restart()`: `signal_services_by_identity(httpd_services, SIGUSR1)` reports incomplete identity-bound HTTPD notifications. Its wrapper unconditionally replaced every UNKNOWN inventory failure with EIO, discarding precise procfs errors such as EACCES/ENOMEM before logging them.
- Carry `process_snapshot.error` into errno at the lifecycle scan boundary, isolate validation errno from stale scan errno, and make the wrapper synthesize EIO only when no lower-level error exists. The new regression injects EACCES and asserts UNKNOWN remains fail-closed with zero notification signals while preserving errno. Exact-head Process lifecycle and AI handoff checks must pass on this commit.
- The LAN bridge checker fixes are closed: exact-head #47521865332, #47521865316, #47521865275, #47521865229, #47521865266 and #47521865230 all SUCCESS on `64cd8f24f8151ec90cfc258e1d3accee637dc8a3`. Product firmware SHA `27e2bfd...` retains its separate XY-C1 Build/TRX/artifact SUCCESS; checker-only commits do not alter that product-source claim.

---

## 2026-12-05 UTC — Restrict LAN readiness ordering assertion to active DNSMasq startup

- Exact main LAN workflow #47521626132 on `17fc47f4f6822b3ed0c2f45a0d1d764f23029ee0` passed both GNU89/ASan/UBSan regressions, then exposed a second stale source-order assertion: the checker compared the readiness gate against the *first* `arpbind_clear()`, which intentionally belongs to the disabled-service cleanup branch and returns without launching DNSMasq.
- Keep the disabled-service cleanup path valid, and assert that after the enabled-service readiness gate, the active startup ARP clear precedes static ARP apply and DNSMasq launch. This preserves the real fail-closed behavior instead of treating benign disabled cleanup as a service-start side effect. No product source changed.
- The previous checker correction also synchronized the multiline `stop_lan()` call-order contract. Exact current-head LAN validation must pass on this new checker commit; other exact-head workflows for `17fc47f` (MiniUPnP UDP/NFQUEUE/select, 802.1x, AI handoff docs) passed.
- The latest product-source bridge baseline remains `27e2bfd51e711c478f37ba3e2fbafec45cf05e02`; its XY-C1 #47518610154 completed Build, TRX and artifact upload successfully. Physical-router L4 remains NOT VERIFIED.

---

## 2026-12-05 UTC — Normalize LAN stop-lifecycle source assertion whitespace

- Exact main push workflow #47520227596 on `cf2c836f6feb5bee495717992d2cd91c1b8bd69f` passed the GNU89 bridge policy and EINTR-safe wait regressions, then failed in the source checker because the `stop_lan()` call arguments span source lines while the checker expected a single-line literal. The production source was not implicated.
- Normalize whitespace in the extracted `stop_lan()` body before checking that stopping the AP DHCP client precedes publication of the LAN readiness result. This keeps the ordering contract while removing the formatting dependency. No product source changed.
- Exact XY-C1 run #47518610154 on product-source SHA `27e2bfd51e711c478f37ba3e2fbafec45cf05e02` completed SUCCESS, including Build XY-C1, TRX verification and artifact upload. L3 is verified for that product-source tree; physical-router L4 remains NOT VERIFIED.
- Exact-head validation for this checker correction will run on the resulting main commit. Next: continue the caller-backed P1 process-lifecycle audit; inspect only concrete legacy `find_pid_by_name()` / `pids()` callers and preserve the conservative UNKNOWN compatibility contract.

---

## 2026-12-05 UTC — Keep LAN bridge down after incomplete topology and gate downstream LAN services

- Confirmed a fail-open in `init_bridge()`: required Ethernet topology setup and optional radio/guest initialization shared one aggregate status, while the bridge IFUP decision only checked the wireless settle wait. Commit `2d295c7e0825a7166cb0ec7ac9e87b3535ae8c54` introduced a separate first-error status for the required bridge/interface/VLAN/port operations; optional radio/guest failures remain outside that gate.
- Follow-up inspection found the direct IFUP gate was not sufficient: `start_lan()` independently re-enabled `IFNAME_BR` and proceeded with DHCP, routes, resolver and IPv6 setup. Commit `27e2bfd51e711c478f37ba3e2fbafec45cf05e02` persists bridge-start permission from `init_bridge()` and rejects `start_lan()` before any side effects when required topology or settle wait failed.
- Added pure block-status coverage for positive/negative required-setup and wait errors, and source-order contracts proving the `start_lan()` guard precedes LAN IFUP.
- The first exact LAN workflow #47518610216 on `27e2bfd` failed solely on stale checker assertions; its GNU89 bridge-policy and wait regressions passed. Checker-only commit `dcfb40650924d9074f73fa28d62b2ba218fd3983` aligned the source-order and policy assertions. Exact LAN bridge workflow #47518713985 on `dcfb406` PASS.
- Related exact checks on `27e2bfd`: Process inventory #47518610303, NVRAM #47518610097, WAN route #47518610156, DNSMasq #47518610142, Firewall Startup #47518610172, Samba #47518610235, IPv6 #47518610143, AP/router #47518610144 and Process lifecycle #47518610099 PASS.
- XY-C1 #47518610154 on `27e2bfd` was still at Build XY-C1 (IN_PROGRESS) at last poll; TRX/artifact pending. No firmware L3 claim until all three pass. Physical-router L4 remains NOT VERIFIED.
- Next: poll the exact XY-C1 run, then inspect actual legacy process-API callers for one concrete UNKNOWN-as-ABSENT or error-loss path. Do not globally change the legacy `pids()` Boolean compatibility contract.

---

## 2026-12-05 UTC — Close FTP stop/firewall fail-closed gap and synchronize lifecycle contracts

- DDNSTO regression fixture recovery: default unset TEST_MODE in mocked-signal shims to remain safe under set -u, then isolate the multi-PID counter fixture in its own subshell. Exact DDNSTO #47516487432/#47516512745 and process inventory #47516512835 passed.
- FRP PID-reuse stop regression: persist the mocked readlink counter as an actual newline-delimited number, move the marker assertion to the stop test that owns the PID-reuse scenario, and remove the stale checker continuation. Exact FRP lifecycle #47516779033 passed on 791d89e.
- VSFTPD stop path: control_ftp_fw() previously returned success when its post-stop process recheck saw RUNNING or UNKNOWN, even though firewall/UPnP reconciliation was deliberately skipped. Production commit fe7a6a58bae5a4bead3ac3f383387f0eef1000f0 now refreshes only for confirmed ABSENT; RUNNING reports EBUSY and UNKNOWN preserves the inventory errno or reports EIO. Added state-policy unit coverage and updated VSFTPD workflow source contracts.
- The FTP production change correctly invalidated stale source-string checks in modem/WAN and storage workflows. Checker-only commits b042ede52b67b3b26ea12ae9586f648fc4d7797a and 21fe6e5d10b346bb7e7224f3c2d5bfc69b1b4df5 synchronize those contracts without weakening the new state assertions.
- Exact checks passed: VSFTPD #47517014253; USB modem #47517125869; Firewall Startup #47517125875; Process lifecycle #47517125874; WAN route #47517125854; WAN DHCP callback #47517125879; USB storage hotplug #47517207769. Current-head XY-C1 #47517207787 was host-only: firmware detection passed, while Build/TRX/artifact steps were skipped. No current-source L3 claim; hardware L4 remains unverified.
- Next scoped audit: classify required bridge-interface prerequisites in init_bridge() before changing whether the LAN bridge may be brought up; do not gate on every recorded optional/degraded operation.

---

## 2026-12-05 UTC — AliDDNS stop now terminates the keeper worker session

- Confirmed a lifecycle leak: the keeper was launched as a normal background shell but aliddns_stop_keeper() only signalled its PID. A synchronous DNS/API child could survive the shell and continue after stop returned.
- c7dc1e4285a549e120de84460b42f25fb1ea1420 adds aliddns-session.c, a minimal setsid() + SID/PGID verification + execvp() launcher. Startup now accepts a keeper only after exact argv/start-time identity and session isolation are both confirmed. Stop discovers isolated groups and signals the entire group with bounded TERM/KILL and disappearance checks; non-isolated pre-upgrade keepers retain the old direct-PID compatibility path.
- Packaging compiles and installs /usr/bin/aliddns-session. The lifecycle test launches a real child worker which ignores TERM and attempts a delayed marker write; stop must kill the entire session before that late action. The test fixture exports both nested script and marker variables.
- Exact AliDDNS workflow #47514026189 on 44c3b77696806a6bd09362d99cf80a832260a521 PASS, including all prior API, IPv4/IPv6, retry, lock, NVRAM, CA, HMAC and lifecycle tests plus the new session-group test. Process lifecycle inventory #47514026184 on the same SHA PASS. Process inventory regression #47514026193 still IN_PROGRESS at this checkpoint.
- XY-C1 #47513867199 on production code SHA c7dc1e4285a549e120de84460b42f25fb1ea1420 still IN_PROGRESS at Build; TRX verification and artifact upload pending. 4c0c018... and 44c3b77... are test-only follow-ups.
- RT3352 iNIC shutdown fix fe409... and isolation-before-lock-order fix b48... have exact XY-C1 Build/TRX/artifact PASS. Physical router L4 remains NOT VERIFIED.

---

## 2026-12-05 UTC — Continue iNIC fail-safe teardown after monitor-stop failure

- Fixed `stop_wifi_all_rt()` for RT3352 MII: a failed `stop_inicd()` no longer returns before switch isolation, guest/main VIF shutdown and RGMII disable. The monitor-stop failure remains sticky in the aggregate shutdown result, so callers still receive failure and can abort/recover safely.
- Added the GNU89 regression to `tests/wireless_radio_policy.c` and an independent workflow source contract that checks all fail-safe operations occur in order with no early return. Exact Wireless radio state run #47511869518 on `fe40932e5c3c98b7c34733850ac6b1229b8ba559` passed.
- The same code SHA's iNIC signal workflow initially exposed an outdated checker expecting the old early return. Commit `0536122dc582b097b6affef71643b29b2c201a7b` updates the checker to assert the new behavior; exact rerun #47511971608 passed. Exact process lifecycle #47511869412 and NVRAM transaction audit #47511869397 on `fe40932...` also passed.
- XY-C1 #47511869418 on `fe40932...` remained in progress at cross-build, with TRX and artifact upload pending. Older XY-C1 #47511387227 on `6820c3e...` also remained in progress. Older #47511146709 on `575b539...` completed Build, TRX and artifact upload successfully. Physical router L4 remains NOT VERIFIED.

---

## 2026-12-05 UTC — Update process-lifecycle integration contract for EAPoL rollback helper

- Exact 6820c3e6e77dce16e40bf157f717c7535d5b52da process-lifecycle regression reached step 121 and failed only because scripts/check_process_lifecycle_integration.py still searched for direct _eval(wpa_argv...) and _eval(cli_argv...) calls removed by the callback-driven wpa_eapol_start_with_rollback() implementation. The actual EAPoL workflow #47511387255 passed on that exact SHA, as did 802.1X event-loop safety #47511387156, AP/router checked-consumer #47511387260, inventory #47511387168, MiniUPnP packet/descriptor regressions and workflow-size guard.
- Updated the independent process-lifecycle source contract to assert both wrapped launcher call sites, their order after atomic config publication, cleanup callback routing, preserved primary errno and all policy regression cases. This tightens the new rollback invariant instead of weakening the old check to a text-presence assertion. The exact-head process-lifecycle workflow must be rerun on this correction.
- XY-C1 #47511387227 on 6820c3e and parent SIT fix XY-C1 #47511146709 on 575b539 were still building at last poll; do not claim L3 until their Build/TRX/artifact stages finish. Physical router L4 remains NOT VERIFIED.

---

## 2026-12-05 UTC — Roll back partial wired EAPoL launches

- `start_auth_eapol()` previously cleaned up `wpa_supplicant` and `wpa_cli` only when the later `wpa_cli` launch failed. If the first background `wpa_supplicant -B` command returned failure after leaving a partially created process, it returned immediately without stopping either process, potentially leaving an unauthenticated supplicant running while WAN address/lease setup was skipped.
- Added a callback-driven launch/rollback policy that calls `stop_auth_eapol()` after either background launch failure, preserves the original launch status/errno when cleanup also fails, and skips cleanup on success. New GNU89/Werror/ASan/UBSan regression tests exercise partial-start cleanup, cleanup failure, primary-error preservation and the no-cleanup success path. EAPoL and XY-C1 path filters now cover the helper/test, with source contracts pinning both production launch sites.
- Validation is pending for the new exact commit SHA. Parent f656e21944c0f709ab4279325fd8301ab8d18556 WAN 6rd #47510482149, WAN DHCP callback #47510482182, NVRAM audit #47510482187 and process inventory #47510482214 passed. Its XY-C1 #47510482142 failed in `net_wan6.c`: the rollback path referenced an undeclared `previous_ifname6`. Descendant `575b539af51d74a87a1adce9fa0b7210e5cfe853` declares and initializes `char previous_ifname6[IFNAMSIZ]`; its exact XY-C1 #47511146709 is in progress and recompiles this fix. Physical router L4 remains NOT VERIFIED.

---

## 2026-12-05 UTC — Match WAN DHCP SIT-replacement source contract to braced cleanup

- The WAN 6rd failure-path hardening in `8f1eb9ebf16bb43b512489a903ce701c9ccb43da` correctly brackets the existing-tunnel deletion and marks cleanup required inside that branch. The older embedded WAN DHCP source contract still searched for `if(sit_if_exists)WAN6_SIT_CHECK(...)`, omitting the newly added brace; the 8f1eb9e and checker-correction descendant `c0eedcb81b2894ac7e18878ff0046ed681f38064` therefore failed the same stale assertion even though the standalone 6rd policy binary passed.
- Updated the compacted source contract to require the braced branch `if(sit_if_exists){WAN6_SIT_CHECK(...)`, keeping the assertion anchored to the exact cleanup branch rather than weakening it to a bare symbol check. Standalone WAN 6rd regression #47510277494 passed on `c0eedcb...`; WAN DHCP callback #47510277531 failed only at this obsolete brace-insensitive source assertion. The corrected embedded contract's exact-head Actions are pending.
- No new product-source change in this slice; the SIT replacement logic remains the separately committed `8f1eb9e...` change. Physical-router L4 remains NOT VERIFIED.

---

## 2026-12-05 UTC — Validate Ralink enterprise own_ip_addr against LAN IPv4 policy

- The Ralink auth snapshot copied `lan_ipaddr_t` into `own_ip_addr` but only rejected line breaks/overlong text. The LAN form requires a valid dotted IPv4 address and rejects unspecified, loopback and multicast/reserved first-octet ranges; `valid_LAN_IP()` also excludes the classful range endpoints. In WPA/WPA2-Enterprise and direct RADIUS modes the generator publishes this value as the driver's `own_ip_addr`, so malformed persistent/runtime NVRAM could reach wireless driver config despite the UI checks.
- Added a backend normalizer matching the LAN page's unicast restrictions and enabled it only for the three auth selectors that emit enterprise/802.1X own-IP configuration (`wpa`, `wpa2`, `radius`). OPEN, shared-key and personal-PSK modes no longer depend on reading an unused LAN field. Added boundary/canonicalization regressions and extended the source checker to pin the LAN page's corresponding validation contract; the Ralink workflow now watches that page.
- No validation result is claimed yet. Require exact-head Ralink config regression and XY-C1 Build/TRX/artifact validation; hardware router L4 remains NOT VERIFIED.

---

## 2026-12-05 UTC — Trigger XY-C1 builds for every RAETH MII manager production header

- The RAETH MII manager translation unit directly includes `mii_mgr.h`, `mii_mgr_indirect_policy.h`, `mii_mgr_phy_address_policy.h` and `raeth_mdio_cl45_address_policy.h`. The XY-C1 workflow watched `mii_mgr.c` and some adjacent policy headers, but omitted these four included production headers. Consequently, changing the indirect-MDIO alignment policy in `b08ca0148203d382642506d606014da90cb8649a` triggered its host Switch CLI regression (#47508302622 PASS) but no XY-C1 firmware run.
- Added all four headers to the XY-C1 main-push path filter and extended the firmware-input detector regression to require each trigger exactly once and classify each header as a firmware input. The detector-test path is itself a firmware-validation checker, so this correction must exercise the full firmware build, TRX verification and artifact upload instead of allowing a host-only false green. This milestone changes CI coverage/tests, not product source; exact-head Actions must be checked before accepting it.

---

## 2026-12-05 UTC — Bound firewall hook source-open interruptions and continue WAN policy review

- `firewall_hook_file_stage()` previously used a raw `open(O_RDONLY | O_NOFOLLOW | O_NONBLOCK)`, unlike its bounded read/write EINTR loops. A one-off signal interruption therefore aborted staging even though the source file remained available. It now uses the shared `rc_io_open_with_retry()` adapter, with an injectable opener. The regression proves eight EINTR retries recover, the ninth is bounded and leaves no staged file, and EACCES is not retried.
- Production/test commit `39a52105e9dd751b83cbfd79d7a8ed77f90452b6`; the initial new test had an over-escaped `'\\\\0'` literal and exact Firewall run #47507054565 failed compilation under `-Werror=multichar`. Test-only correction `ea290b0f90474cba53c8fb9167feb5c93cf56065` fixed the C literal. Firewall Startup #47507096173 and HTTPD Security #47507096180 both PASS on the exact corrected SHA; add-on hook staging also passes. Exact XY-C1 #47507243051 on the product-equivalent `a6baa5813e4d0962b786bdbdd88b1690d4188af8` was still building; TRX/artifact pending at last poll.
- Re-reviewed the core firewall restore path and private rule-file staging. The int rule-builder helpers contain some `return 0` open-failure branches, but the staging wrapper first marks/aborts the enclosing restore transaction and the caller checks the sticky transaction state before finish; no false successful commit was reproduced. No speculative change made.
- Reviewed WAN conntrack limit fallback and IGMP/MLD checked snapshot/apply logic, as well as the WAN-down coherent route snapshot and owned-route cleanup path. Existing policy and integration paths preserve backend errors and avoid deriving gateway host-route ownership from mixed generations; no new reproducible defect found.
- Main subsequently advanced through VPN ACL username uniqueness and comment placement to `f0383495a2fae21f856d620adecb9e0d1f6958d4`. Exact VPN #47507296908, AP/router #47507296873 and Process inventory #47507296864 PASS on this SHA. NVRAM boundary #47507296912 remained in progress at the raw ioctl/kernel caller audit. Physical router L4 is not verified.

---

## 2026-12-05 UTC — Gate Ralink TXBF on factory calibration and preserve VPN peer identity

- The 5 GHz Ralink generator now reads the MT76x2 phase-response calibration window exactly once from board-specific `OFFSET_TXBF_PARA`. The 14-byte policy matches the driver's seven 16-bit words: reject read/size errors and all-erased data, otherwise enable TXBF. Checked `wl_txbf_en` publication errors fail startup. Production commits: `40c7dbee7cf49e269e73e6ee12d6a1bc8745127c` and `485199fa4243d4853876f1862a0c1cc10ac68595`. EEPROM/MTD #47504373483 PASS; XY-C1 #47503732466 completed Build/TRX/artifact successfully on the exact TXBF production source.
- VPN lease publication now verifies exact peer-name round trips; route callbacks safely skip peers longer than the 32-byte ACL username bound. Production commits: `1365383778724334ecdff50bbce4e6d23c4b5252` and `f43f08f7fcc22fc0bf25bcc54bd178809607e02f`. The first latest-head VPN checker runs failed on an incorrect assertion location; `1aa8cef1b75dbf72acd76dfe033025379bfb4e51` fixes the checker, and VPN server lifecycle #47506355524 PASS on that exact SHA.
- Exact-source XY-C1 #47506139770 on `f43f08f7fcc22fc0bf25bcc54bd178809607e02f` remains IN PROGRESS at Build; TRX/artifact pending. Firewall Startup #47506139822 is IN PROGRESS. Physical router/hardware L4 remains NOT VERIFIED.

---

## 2026-12-05 UTC — Arbitrate OpenVPN client ownership across protocol changes

- `start_vpn_client_locked()` previously checked the OpenVPN PID identity only when the current NVRAM profile selected OpenVPN. If a prior OpenVPN client remained alive after the selected profile changed to PPTP/L2TP, the PPP preflight could treat the slot as empty, replay a saved PPP route lease and launch another client.
- The start gate now independently checks the OpenVPN client identity before route-lease replay for every profile and combines it with pppd/xl2tpd ownership. RUNNING preserves the current owner and route lease; UNKNOWN fails closed; only all-ABSENT state permits replay and a new launch. Added a host regression for cross-protocol RUNNING/UNKNOWN/ABSENT cases.
- Product/test commit `96ba1cffe2f77b0b80bc2661775436cc5b1a0e0c`; source-contract follow-ups `7b785c9cd6367aed1562d1e2acbe16f8bd03d849` and `8ddc4238895de3d2dab94832446c15ec8f1eb84f`. The first exact-head VPN runs exposed stale source-checker expectations; after updating both dependent checkers, VPN lifecycle #47501462355 PASS on exact main `8ddc4238895de3d2dab94832446c15ec8f1eb84f` (34 steps).
- Exact-source XY-C1 #47501281765 on product tree `04d93cbcc2ea12c4560c0f51843da0aee09657ab` passed firmware-input detection, Build XY-C1, TRX verification and artifact upload (artifact #15924893281, 12,939,294 bytes). L3 verified for this source tree; hardware/router L4 remains NOT VERIFIED.

---

## 2026-12-05 UTC — Enforce the 32-byte SSID limit in the browser

- The backend now correctly enforces the 32-byte 802.11 SSID limit, but the browser only applied an HTML `maxlength=32` character cap. Because the UI allows CJK U+4E00–U+9FA5 (three UTF-8 bytes each), users could enter 32 Chinese characters and only discover the byte-length rejection when the backend generated wireless configuration.
- Added byte-aware counting to `validate_string_ssid()`: allowed ASCII contributes one byte and allowed CJK contributes three. The UI now rejects values over 32 bytes before submission and gives a localized validation message.
- Added a Node regression that executes the real browser validator for ASCII/CJK/mixed boundaries and invalid Unicode, added the new message to all 13 locale dictionaries plus the English fallback, and extended the Ralink workflow/static checker to verify both translations and runtime cases. Ralink #47501281753 PASS; exact-source XY-C1 #47501281765 passed Build, TRX verification and artifact upload (artifact #15924893281, 12,939,294 bytes) on `04d93cbcc2ea12c4560c0f51843da0aee09657ab`. L3 verified for this product tree; hardware/router L4 remains NOT VERIFIED.

---

## 2026-12-05 UTC — Initialize bounded RADIUS IPv4 scan state

- The follow-up exact-head review of `c6d70e48275262cfbf3ad635e8476701abdc00a6` caught an initialization mistake before accepting its CI result: after replacing `strlen()` with a capacity-bounded scan, the `length` cursor was left uninitialized and the old `status` local became unused.
- Initialize `length` to zero and remove the obsolete local. This is a correction to the size-aware RADIUS parser; exact-head compile and runtime regression must pass before considering the IP validation slice complete.
- Hardware/router L4 remains NOT VERIFIED.

---

## 2026-12-05 UTC — Respect actual destination capacity in RADIUS IPv4 normalization

- Exact Ralink run #47500395281 on `d968dd2f21ba11a6faad0b10278a7ed445cba035` compiled both C regression binaries but failed the RADIUS IPv4 unit test: the helper required every caller buffer to be at least 16 bytes, while the helper's public size argument should allow a valid shorter mutable string buffer such as `127.0.0.1`.
- Replaced the fixed minimum-size check and unbounded `strlen()`/generic line scan with a scan bounded by the supplied capacity. The helper still caps source text at 15 bytes, rejects CR/LF and unterminated buffers, and checks canonical output capacity before copying.
- No production caller behavior changes (the snapshot has a 16-byte field); the unit now exercises the helper's correctly size-aware contract. Fresh exact-head Ralink validation is required. Hardware/router L4 remains NOT VERIFIED.

---

## 2026-12-05 UTC — Validate and canonicalize RADIUS server IPv4 addresses

- Both security pages run `validate_ipaddr_final(..., 'radius_ipaddr')`: an empty address is allowed; otherwise the UI requires exactly four decimal octets in 0..255 and rejects first octet 0, 224 or 255. The snapshot only checked line safety and 15-byte length, allowing malformed or forbidden address strings to reach `RADIUS_Server`.
- Added backend IPv4 parsing with the same UI restrictions and canonical decimal output, preserving valid loopback/private addresses and optional empty values while normalizing legacy leading zeroes. Added regressions for octet/range, syntax, forbidden first octets and canonicalization.
- Extended the integration checker to pin the real JavaScript parser and both band-specific page calls. Exact-head Ralink validation is pending; hardware/router L4 remains NOT VERIFIED.

---

## 2026-12-05 UTC — Fix adjacent C hex escape in SSID regression

- Exact Ralink run #47500020787 on `c849614aa1529b81cdab6cfa21014142f28e0f11` compiled the config-publication regression, then failed compiling the new SSID-policy test because the trailing `B` was consumed as part of the preceding `\\x80` hexadecimal escape.
- Split the mixed ASCII/UTF-8 test value into adjacent C string literals so the UTF-8 bytes and trailing ASCII byte are unambiguous. The backend SSID policy is unchanged; rerun the exact-head regression.
- Hardware/router L4 remains NOT VERIFIED.

---

## 2026-12-05 UTC — Match Ralink SSID validation to the browser allowlist

- The 2.4/5 GHz AP, guest and AP-client pages use `validate_string_ssid()`, whose character allowlist is printable ASCII plus CJK U+4E00–U+9FA5. The backend SSID policy previously checked only 32-byte length and CR/LF, so tab/control bytes, malformed UTF-8, other Unicode and out-of-range codepoints could still be published in the vendor config.
- Replaced the length-only SSID policy with bounded UTF-8 decoding for the exact browser allowlist while preserving valid ASCII and supported Chinese SSIDs. Added boundary/invalid-sequence regressions and pinned the real browser validator in the integration checker.
- The Ralink workflow now watches the SSID validator and all six AP/guest/AP-client pages. Exact-head Ralink and XY-C1 firmware validation are pending; hardware/router L4 remains NOT VERIFIED.

---

## 2026-12-05 UTC — Correct RADIUS validator regression C literals

- Exact Ralink run #47499665500 failed at the test compile step because the initial fixture-generation escaped C quotes and NULs twice; the production RADIUS validator itself compiled and the main config regression passed. The compiler log identified `embedded_quote` and multi-character `'\\0'` literals as the cause.
- Rebuilt the fixture using explicit byte arrays for quote cases and one-level C escapes for tab/newline/CR/NUL, then checked the emitted source text before committing.
- Exact-head Ralink validation must be rerun after this test-only correction. Hardware/router L4 remains NOT VERIFIED.

---

## 2026-12-05 UTC — Match RADIUS shared-secret validation to both security pages

- Both 2.4 GHz and 5 GHz RADIUS security pages call `validate_string()` for the shared secret and cap the input at 64 bytes. The Ralink generator previously enforced only line breaks and the byte limit, allowing leading quotes, tabs, other controls and non-ASCII bytes to reach `RADIUS_KeyN` output.
- Added a dedicated backend validator matching the UI's printable-ASCII/leading-quote contract without changing generic line-value handling. Added regressions for empty/space values, embedded quote, leading quote, tabs, line breaks, high-bit bytes and the 64-byte boundary.
- The source checker now pins both security-page validators and the workflow watches both pages. Exact-head Ralink and firmware validation are pending; hardware/router L4 remains NOT VERIFIED.

---

## 2026-12-05 UTC — Correct WEP leading-quote regression fixture

- The first exact-head WEP validation (#47499237747) passed the primary Ralink publication regression but failed compilation of the MII policy test: the C string literal for a leading-quote key was over-escaped and terminated early.
- Replace the literal with an explicit five-byte test array beginning with `"`, so the regression exercises the same leading-quote rejection as the UI rather than testing malformed C syntax.
- The implementation still awaits a fresh exact-head Ralink run. Hardware/router L4 remains NOT VERIFIED.

---

## 2026-12-05 UTC — Validate active Ralink WEP keys against the wireless UI

- The 2.4 GHz and 5 GHz `validate_wlkey()` functions accept only 5 printable ASCII or 10 hex bytes for WEP-64, and 13 printable ASCII or 26 hex bytes for WEP-128. The backend previously inferred `KeyNType` from length alone, so non-hex values of length 10/26 could be treated as valid hex and written to the driver config.
- Added auth/mode-aware validation for the selected key only when OPEN/SHARED actually consumes WEP; disabled WEP, WPA/WPA2, Enterprise and RADIUS retain their legacy unused-key behavior. Both bands' UI validators are now pinned by the integration checker and its workflow path filter.
- Exact-head Ralink host, NVRAM transaction and XY-C1 firmware runs are pending. Hardware/router L4 remains NOT VERIFIED.

---

## 2026-12-05 UTC — Remove published OpenVPN client credentials after stop and failed startup

- OpenVPN client stop previously removed only stale `.tmp.*` staging files; the final mode-0600 `secret` containing username/password remained after the daemon stopped. Added descriptor-pinned, no-follow unlink plus parent-directory fsync, with ENOENT idempotence and preserved errors.
- Extended host regressions to prove the final symlink is unlinked without touching its target, EINTR retries are bounded, EACCES is propagated, and failed deletion retains the credential for retry. Exact OpenVPN client credential regression #47497956909 passed on the stop-cleanup source.
- Follow-up startup hardening tracks whether a new secret was published, removes it after config/callback failures only after two clean process-inventory scans confirm ABSENT, and passes ownership into the normal rollback path. RUNNING/UNKNOWN defers removal; server rollback never owns a client secret.
- Several first-pass failures were stale source-checker contracts: two-argument config call signature, checking a parameter in the extracted function body rather than declaration, and an undefined checker variable. Each was corrected in test-only atomic commits. Final OpenVPN client credential regression #47498836508 PASS on `b8c0dfb457063c373711f3d7b3d4f0465cd47fdd`; VPN server lifecycle #47498652671 PASS on `d2522c4e97f668610e4b92bad8a9124c06cd90d8`. The earlier checker FAIL runs remain FAIL and are not counted as passes.
- Physical-router behavior remains unverified; exact-source XY-C1 is tracked separately.

---

## 2026-12-05 UTC — Enforce WPA-Personal PSK format in Ralink snapshots

- The web UI's `validate_psk()` requires 8–63 printable ASCII bytes or exactly 64 hexadecimal digits, but the Ralink backend only enforced a 64-byte limit and CR/LF exclusion. In `psk` mode it therefore accepted empty, short, non-ASCII/control and non-hex 64-byte credentials; the same gap affected AP, guest and AP-client snapshots.
- Added an auth-mode-aware backend validator matching the UI contract, retaining optional empty/legacy key fields for OPEN and Enterprise modes. Applied it at all three snapshot callers and added regressions for the credential boundaries.
- The Ralink CI contract now checks the actual UI validator and watches `state.js`; exact-head Ralink and XY-C1 validation are pending. Physical-router L4 remains NOT VERIFIED.

---

## 2026-12-05 UTC — Trigger XY-C1 builds for Ralink policy header changes

- The XY-C1 firmware workflow watched ralink.c and the Ralink config-file header but omitted ralink_config_mode_policy.h, even though ralink.c includes this policy header and its static-inline logic is compiled into rc.
- Add the production policy header to the workflow path filter. The workflow file itself is already watched, so this correction also queues an exact-head firmware validation for the current ACL hardening.
- Ralink host regressions are tracked separately by the Ralink configuration workflow. Hardware/router L4 remains NOT VERIFIED.

---

## 2026-12-05 UTC — Clear partial ACL output on invalid MAC digits

- Exact Ralink configuration run #47498052144 on SHA 11d9976d909e7b97daa525095e7ad2a7a2487b41 compiled the policy but exposed a regression in the new malformed-MAC test: the helper stopped at an invalid nibble while leaving the already formatted prefix in the output buffer.
- Clear the formatted output before returning the legacy empty-slot result. The regression now checks that non-hex suffixes, separators and whitespace leave both include disabled and the output empty.
- Exact-head Ralink validation is required for this correction. Hardware/router L4 remains NOT VERIFIED.

---

## 2026-12-05 UTC — Reject malformed Ralink ACL MAC tokens

- ACL/WDS snapshots previously treated every 12-character NVRAM value as a MAC address and inserted separators without validating hexadecimal digits. Malformed values could therefore be serialized into the vendor wireless configuration instead of being omitted as the helper contract intended.
- Added strict hexadecimal validation for every nibble and canonical uppercase formatting. Empty, short, broadcast and all-zero entries retain their existing omission behavior; backend read errors still propagate from the transaction caller.
- Added regressions for lowercase canonicalization and non-hex characters/separators/whitespace, and pinned the new policy/test in the production integration checker. Exact-head Ralink Actions pending; hardware/router L4 remains NOT VERIFIED.

---

## 2026-12-05 UTC — Restore Shadowsocks cold-boot startup and reconcile DDNS restart contracts

- `start_services_once()` did not call the Shadowsocks start entrypoint even when `APP_SHADOWSOCKS` was built in; the package installs `/usr/bin/shadowsocks.sh`, and RC already exposes its runtime restart lifecycle. Add an `APP_SHADOWSOCKS`-guarded boot call through `start_ss_for_firmware_restore()`, log a nonzero result and aggregate it into the existing startup status. That wrapper preserves valid local-SOCKS-only deployments when no global node is selected. Production fix: `95e3d3e480afa05aaeed5aafcc6ae0e8b996ee8a`.
- The first Shadowsocks source-contract run failed only on a whitespace-sensitive checker assertion; subsequent checker-only attempts still disagreed about whether whitespace was normalized. The current checker normalizes the extracted C block with `" ".join(split())`; exact-head Shadowsocks workflow #47495439691 PASS on main `0f7513967575b1c164943cf596fb1533a3703cbf`. Startup status, DNSMasq cleanup, process lifecycle, Adblock and ROMFS integration steps all passed.
- WAN/DNSMasq DDNS checks failed on source SHA `95e3d3e` because the checkers still expected selector reads inline in PID 1 dispatch. The real implementation has already moved AP-mode and enable reads into checked callbacks under the `restart_ddns()` lifecycle lock. Updated the WAN source checker and DNSMasq workflow contract to validate that adapter and its no-side-effect error regression; also made the inline C function extractor skip forward declarations. Test-only commit `57630e3d845c02d2dcf7e6fd1ab8acc8f0f4567b`.
- Exact SHA `57630e3d845c02d2dcf7e6fd1ab8acc8f0f4567b`: DNSMasq lifecycle #47495375062 PASS; WAN route status #47495375069 PASS; AI handoff contract #47495375060 PASS; workflow file-size guard #47495375126 PASS. The original failed runs #47494890152 and #47494890098 are superseded by these exact-head reruns.
- Main at this checkpoint: `0f7513967575b1c164943cf596fb1533a3703cbf`. Backup remains `72f4f157a084f8184b9597ca5bf334b8080e5807` and was not modified. XY-C1 #47494890324 is still running on production-source SHA `95e3d3e`; Build was IN_PROGRESS, TRX verification and artifact upload PENDING at last poll. Firmware L3 is not yet claimed; physical-router L4 remains NOT VERIFIED.

Next: poll XY-C1 #47494890324 on `95e3d3e480afa05aaeed5aafcc6ae0e8b996ee8a`. Once its Build/TRX/artifact steps are settled, continue with a distinct caller-backed P1/P2 defect; do not reopen the closed DDNS or Shadowsocks slices without new evidence.

---

## 2026-12-05 UTC — Serialize the complete HTTPD NVRAM backup snapshot

- A final review of the new checked-read backup path found that each `nvram_get_checked()` took and released the shared NVRAM lock independently. A multi-key UI apply/update could therefore interleave between reads and produce a syntactically valid but mixed-generation configuration backup even though every individual read succeeded.
- Changed `ej_backup_nvram()` to hold one `nvram_transaction` across all requested keys and `http_id`, copying each transaction-cache value before the next read. The transaction is ended before JavaScript output; read, allocation or transaction-release failures still abort before output, and the failure path releases any held transaction while preserving the original error.
- Tightened the HTTPD source-contract regression to require begin → all transaction reads → end → first output, and to forbid per-key unlocked checked-get calls in the backup path. Exact HTTPD / NVRAM / XY-C1 Actions for this source SHA are pending. The transaction lock is shared-userland serialization; physical-router L4 remains NOT VERIFIED.

---

## 2026-12-05 UTC — Fix NVRAM-backup checker boundary escapes

- Reviewed commit `26834c690bf55857b20fce927131ce6f37905961`: the new production `ej_backup_nvram()` path now snapshots every checked NVRAM read before emitting JavaScript, aborting the backup on backend errors or allocation failures. This avoids silently exporting a partial configuration.
- The same commit added source-contract boundaries with doubled Python string escapes, which search for literal backslash-n text instead of C source newlines. Corrected the function-start and following-preprocessor boundary literals; production code unchanged.
- HTTPD, process, USB, NVRAM and XY-C1 workflows were queued/running on the product SHA when this check was made. Exact-head Actions for the checker-only correction are pending.

---

## 2026-12-05 UTC — Keep AliDDNS stop available during NVRAM outages

- The public `stop` action previously read the enable selector and, when enabled, loaded interval, credentials, domains and retry state before reaching the lifecycle lock. A failed or malformed unrelated NVRAM read therefore exited before identity-bound keeper teardown, leaving an already-running DDNS process impossible to stop through its normal command.
- Added an explicit action policy: `stop` and read-only `status` bypass enable/config reads, optional helper provisioning and custom-script initialization. Start/restart/check/keep retain checked configuration bootstrap; stop still executes the serialized exact-identity TERM/KILL/postcondition path.
- Added a focused action-policy regression and source-contract checks for every bootstrap gate. Exact AliDDNS Actions and same-source XY-C1 Build/TRX/artifact are pending on this commit; physical-router L4 remains NOT VERIFIED.

---

## 2026-12-05 UTC — Repair PID 1 optional-daemon restart source contract

- Parent main: `450e81e2821079e38b9854fce313dbb0a02343c6`; final main after four atomic workflow-checker commits: `1e9f919fe6e7eb57765389f6205a27aee6645995`.
- The PID 1 checker was updated to verify WireGuard's checked enable read, fail-before-teardown behavior and single locked shell restart; SCUT client and MentoHUST were given their own assertions for the same atomic launcher contract.
- Exact-source checker runs initially exposed three checker defects: WireGuard still fell through to the generic split-start expectation (#47488925561); compacting whitespace also compacted C declarations (#47489031241); and the service display name `SCUT client` was compacted to `SCUTclient` (#47489100760). Each was corrected in a separate fast-forward atomic commit; none changed production service code.
- Final exact-head gates on `1e9f919`: PID 1 notification queue #47489180328 PASS; AI handoff contract #47489180360 PASS; workflow size guard #47489180353 PASS.
- Process lifecycle #47488802385 PASS on source SHA `34ac54aebc75fec9829e1cdfeb744db2be5606c3`. XY-C1 run #47488802387 on that source SHA was still building at the last poll: Build IN_PROGRESS, TRX verification and artifact upload PENDING. Physical-router L4 remains NOT VERIFIED.

---

## 2026-12-05 UTC — Update firmware notification checker for SQM return-status aggregation

- Process lifecycle #47488442672 and XY-C1 #47488442616 on `11502cd37a9bcdb9bdb572336f5b4460d0b8f1e4` both reached `scripts/check_firmware_update_notification.py` and failed on the same stale source assertion: it required `exit "$stop_status"` directly in the SQM coordinator.
- The concurrency-safe coordinator now keeps stop aggregation in `sqm_stop_all()` (`return "$stop_status"`), passes the exact first error through the lock-held restart action (`return "$restart_stop_status"`) and exits once at the public entrypoint (`exit "$action_status"`). Update the checker to verify this explicit control flow instead of requiring an early exit from a helper.
- SQM functional lifecycle #47488442651 passed on `11502cd`. The failed firmware run skipped the build, TRX and artifact steps; a new exact-SHA build is required. Physical-router L4 remains NOT VERIFIED.

---

## 2026-12-05 UTC — Align PID 1 restart contract checker with SQM atomic restart

- PID 1 notification queue workflow #47488296757 on `c8294d877f57f81042cb9996c6aa6ac865fa7a6b` failed at its generic optional-app `restart_*()` checker. It expected SQM to call `return start_sqm();`, but SQM now correctly performs a checked `sqm_enable` read before teardown and uses one `/usr/lib/sqm/run.sh restart` call under the shell lifecycle lock.
- Add a separate SQM assertion branch for status-read failure propagation, disabled-only stop, atomic shell restart and the absence of a split start call. Other app contracts remain unchanged; this is a stale test expectation, not a production defect.
- SQM lifecycle #47488442651 passed on exact source SHA `11502cd37a9bcdb9bdb572336f5b4460d0b8f1e4`. Process regression #47488442672 and XY-C1 #47488442616 were IN_PROGRESS at the last observation. Physical-router L4 remains NOT VERIFIED.

---

## 2026-12-05 UTC — Allow safe root-owned sticky /tmp as SQM lock parent

- SQM lifecycle #47488296341 on `c8294d877f57f81042cb9996c6aa6ac865fa7a6b` passed all shell syntax checks but failed the pre-existing run_status test at inactive stop-all. The host runner's temporary lock inode is owned by the runner UID, while the legitimate shared parent `/tmp` is root-owned mode 1777; the first lock policy incorrectly required the parent to have the same owner as the caller.
- Permit only root or the current UID as the lock parent owner. Continue requiring sticky protection whenever group/world write bits are present, and keep the lock file itself strictly caller-owned, mode 0600, regular, non-symlink and single-link. This preserves router-root behavior and lets unprivileged CI use safe shared `/tmp`.
- Extend the SQM source contract to assert this ownership rule. Base main: `c8294d877f57f81042cb9996c6aa6ac865fa7a6b`. Exact SQM, Process and XY-C1 validations on the correction SHA are pending. Physical-router L4 remains NOT VERIFIED.

---

## 2026-12-05 UTC — Serialize SQM shaping transitions and make RC restart atomic

- Normal RC boot and delayed optional-app autostart both invoke `/usr/lib/sqm/run.sh`; the coordinator previously had no inter-process lock around qdisc programming or state-file publication/deletion. Concurrent starts could both pass the absent-state check, while stop could race a start before its state marker appeared.
- RC `restart_sqm()` called stop and start as separate invocations. A failed checked NVRAM read in the later `start_sqm()` gate could therefore be discovered only after the old shaper had already been removed.
- Added a protected stable lock at the public run.sh coordinator, covering qdisc metadata generation and all-interface teardown; added one lock-held restart action that aborts on stop failure; and preflights the SQM enable selector before RC restart tears down state. Read-only status remains unlocked.
- Added a dedicated host lifecycle test for symlink refusal, lock inode mode/link count, start/stop contention without side effects, stop-before-start restart, failed-stop rollback and read-only status while locked. The SQM workflow now runs the test for push and pull_request.
- Base main: `beddebc2f0d749ee9a920433d1efc919d75d0121`. Exact SHA and SQM/Process/firmware Actions remain pending at commit time. Physical-router L4 remains NOT VERIFIED.

---

## 2026-12-05 UTC — Correct second stale AdGuardHome return-contract assertion

- Process lifecycle #47487427787 on `5d70f03abefecef4c8137c4ee1f37bf9e3941a39` passed its preceding product and host regressions, then failed at step 83 in `check_optional_app_start_status.py`. Its optional-start checker still grouped AdGuardHome with the two legacy void wrappers and required `return;`.
- Production `start_adguardhome()` is an int-returning status wrapper: checked NVRAM errors propagate as `config_status`, disabled returns 0, and enabled returns the launcher status. Restrict the void-only contract branch to DDNS.to and Adbyby. No product C changes; exact Process rerun pending.
- WireGuard lifecycle #47487427759 passed on the same pre-fix SHA `5d70f03`; Process inventory #47487315642 passed on product source `4eb629`. XY-C1 #47487315175 remained in Build at last poll on `4eb629`, with TRX/artifact pending. Physical-router L4 remains NOT VERIFIED.

---

## 2026-12-05 UTC — Fix persistent lock inode left by WireGuard setup-failure fixtures

- Exact WireGuard lifecycle #47487315167 on 4eb629 passed shell syntax but failed the host test while creating its symlink lock fixture: the test's earlier checked-NVRAM failure cases had legitimately created the persistent lock file, so `ln -s` encountered an existing regular inode.
- Remove the fixture lock inode immediately before creating the symlink. This preserves the production stable-inode semantics while ensuring the symlink regression starts from a truly absent path. No production behavior changes.
- Base main: 4eb629666befd199b5f8e807acf3de5b401bb21c. Exact corrected WireGuard, Process and XY-C1 Actions pending. Physical-router L4 remains NOT VERIFIED.

---

## 2026-12-05 UTC — Correct WireGuard lock-parent validation for host lifecycle fixtures

- WireGuard lifecycle run #47487197392 on bb972f3 passed shell syntax but failed the host lifecycle test at the interface-deletion status assertion. Investigation showed the test's redirected lock inode lived in a per-run temporary directory, while the helper still validated /tmp ownership against the unprivileged runner UID; the production lock path is under /tmp on the router and should retain the same strict owner/mode/sticky checks.
- Derive the validated directory from the configured lock-file path so production validates /tmp while the test validates its owned temporary directory. Pin the production lock path in the source contract and simplify the symlink target sentinel fixture. The target BusyBox config confirms flock/stat/id/sleep support.
- Base main: bb972f3f6c7f9523ba8fc1c676803d2f5c32d82d. The corrected WireGuard lifecycle regression and exact-SHA Actions remain pending. Physical-router L4 remains NOT VERIFIED.

---

## 2026-12-05 UTC — Serialize WireGuard start/stop/restart and preserve restart as one action

- WireGuard is started from both RC start_services_once() and the later optional autostart.sh path. The shell launcher previously had no inter-process lifecycle lock, while RC restart_wireguard() ran stop and start as separate commands. Concurrent boot/autostart/UI operations could interleave interface creation/deletion and firewall rule changes.
- Added a stable, owner/mode/link-count-validated lock under sticky /tmp, bounded nonblocking flock acquisition, and one lock around every mutating start/stop/restart action. Read-only status remains available without taking the lock.
- Added a shell restart action that holds the same lock across teardown and startup and aborts startup on any stop failure. RC now checked-reads the enable selector before teardown; disabled restart performs only a locked stop, and an NVRAM error leaves an existing healthy tunnel untouched.
- Extended the host lifecycle regression with lock-inode mode/link assertions, symlink refusal, start/stop contention no-side-effect checks, atomic restart resource accounting, and failed-stop restart-abort coverage. Extended the boot source contract for lock use and restart routing.
- Base main: 90afbab895604f3826fb3919ab20837d936c60d9. Exact commit SHA and same-SHA WireGuard/Process/XY-C1 Actions are recorded in the next handoff checkpoint. Host tests and exact Actions remain pending at commit time. Physical-router L4 remains NOT VERIFIED.

---

## 2026-12-05 UTC — Correct Process lifecycle contract for status-returning AdGuardHome startup

- The exact-source Process workflow #47485782923 on `bfa1b32d4375e77bc51a95a5bf6cbed482097594` passed its first 82 steps, then failed in `scripts/check_optional_app_start_status.py`: the checker grouped `start_adguardhome()` with legacy void wrappers and searched for `return;`, but production correctly returns `config_status` on checked-read failure and `0` when disabled.
- Restrict the void-return expectation to DDNS.to and Adbyby. AdGuardHome remains in the int-returning status-propagation branch, which requires the checked error return and disabled no-op return. No product C behavior changes.
- The Process workflow already invokes this checker and includes the checker path identically in push and pull_request filters. Validation on the exact checker-fix SHA is pending; the prior current-source Process run #47486269804 was already in progress before this correction.
- This commit is a validation repair for a concrete failed gate, not a standalone documentation refresh: checker, live handoff and one dev-log record are updated together. Product source unchanged.

---

## 2026-12-05 UTC — Start enabled AliyunDrive WebDAV during normal boot

- Parent main SHA: `80bb1c4c9035397c9c4d7394612a4a65630abfad`. WireGuard normal-boot workflow #47485782745 / job #145566981300 passed on production SHA `bfa1b32d4375e77bc51a95a5bf6cbed482097594`; SQM lifecycle #47485868818 / job #145567248353 passed on checker/docs descendant `80bb1c4c9035397c9c4d7394612a4a65630abfad`; NVRAM audit #47485782738 / job #145567046007 passed on the same production source.
- Found a third normal-boot omission: `start_aldriver()` already checked `aliyundrive_enable` and propagated launcher status, but `start_services_once()` never called it. The package installs the daemon and lifecycle script with no init.d hook; the only service start route was an RC restart notification. Persistently enabled WebDAV was therefore not restored by ordinary reboot.
- Added an `APP_ALDRIVER`-guarded start after WAN setup, logging and aggregating the checked result with `rc_first_service_start_status()`. Extended the existing AliyunDrive lifecycle source contract; its workflow already watches `services.c`.
- Exact-head AliyunDrive and XY-C1 validation are pending for the new source SHA. Router WebDAV runtime L4 remains NOT VERIFIED.

---

## 2026-12-05 UTC — Correct SQM boot checker function delimiters

- Parent main SHA: `bfa1b32d4375e77bc51a95a5bf6cbed482097594`. Review caught a quoting defect in the new source-contract script: its Python delimiter strings contained doubled backslash escapes, so they searched for literal `\n` text instead of C source newlines.
- Corrected the delimiters to actual Python newline escapes. This is a checker-only follow-up; the SQM production change remains `bfa1b32d4375e77bc51a95a5bf6cbed482097594`. The first run on the parent may fail on the malformed checker; the descendant run is the authoritative recheck.
- WireGuard exact-head run #47485782745 was still running its private-key staging test at the last observation. Recheck both workflows and the XY-C1 firmware run for the production SHA containing both boot integrations.

---

## 2026-12-05 UTC — Start enabled SQM shaping during normal boot

- Parent main SHA: `85b52aa4a91d9562578bd1e32ade976627a934f3`. WireGuard normal-boot integration was committed at `85b52aa4a91d9562578bd1e32ade976627a934f3`; its exact-head lifecycle workflow is queued.
- Found a distinct boot omission: `start_sqm()` already performs a checked `sqm_enable` read and invokes the QoS runner, and firmware-update rollback plus UI restart paths call it, but normal `start_services_once()` never did. The SQM package installs only its runner/library/config and no init hook, so enabled shaping was not applied during ordinary startup.
- Added an `APP_SQM`-guarded normal boot call after WAN initialization. It logs and propagates runner/checked-NVRAM status using `rc_first_service_start_status()`; disabled state remains a no-op.
- Added a dedicated SQM QoS workflow that exercises the existing state inspection, startup rollback and stop cleanup regressions, plus a source contract for the normal boot caller.
- Exact-head SQM and XY-C1 firmware validation are pending on the resulting source SHA. Physical router qdisc runtime L4 remains NOT VERIFIED.

---

## 2026-12-05 UTC — Start enabled WireGuard during normal boot

- Parent main SHA: `126f54504f8d1f058efc9bafe1bac8be3ebfe63e`; the latest Shadowsocks source-contract correction `0039b2609c0767fd4d60ba75b896d3d9f511c4d7` passed exact-head Shadowsocks #47485184148 and AI handoff #47485184145.
- Confirmed a normal-boot omission: `start_wireguard()` performed checked `wireguard_enable` reads and invoked the lifecycle launcher, but its only existing callers were the restart wrapper and firmware-update rollback; `start_services_once()` had no call and the WireGuard package installs no init script. Thus an enabled tunnel was not automatically restored after ordinary reboot.
- Added an `APP_WIREGUARD`-guarded call in `start_services_once()`, after WAN startup, and folded its return into the existing first-error status. Disabled state remains a no-op; checked NVRAM and launcher failures propagate.
- Added a focused boot integration source contract to the existing WireGuard lifecycle workflow and expanded its path filters to include the production RC caller. Existing POSIX shell and private-key staging tests remain intact.
- Exact-head WireGuard host tests and XY-C1 build/TRX/artifact validation are pending on the resulting source SHA. Physical router tunnel L4 remains NOT VERIFIED.

---

## 2026-12-05 UTC — Match Shadowsocks DNS proxy source contract to configured executable

- Parent main SHA: `7800b0f130595856c3464ea1190368148a49edb1`. Shadowsocks lifecycle run #47485046521 fixed the ChinaDNS and procfs fallback label mismatches but then failed at `DNS proxy startup readiness and rollback`.
- The checker still expected literal `dns2tcp` and `dnsproxy` commands; the production helper intentionally chooses a validated `dns_process_executable` and dispatches per process type, appending the checked upstream in both branches. Updated the source-order contract to require the dynamic executable, exact DNS2TCP/DNSProxy argument forms, readiness wait, rollback cleanup and returned launch status.
- No production script or runtime fixture changed. Continue exact-head checker validation because this workflow has accumulated several obsolete source literals.
- Firmware ash / device proxy runtime L4 remains NOT VERIFIED.

---

## 2026-12-05 UTC — Align Shadowsocks procfs fallback contract with test cases

- Parent main SHA: `ba41c3f78571788ec15e3eeaee662e3bc8d45071`. The first checker correction removed the stale ChinaDNS label; exact-head Shadowsocks run #47484898009 progressed through shell syntax, startup, DNSMasq, process and adblock runtime suites, then exposed a second stale source assertion.
- The checker still expected descriptive labels that were not present in the fixture. The actual test verifies both pidof and pgrep status-1 fallback without the optional `command` builtin, asserts recovered counts, and verifies malformed visible procfs entries remain UNKNOWN for each matcher. Updated the checker to pin those actual behavior labels and assertions.
- No Shadowsocks production code or test behavior changed. Exact-head Shadowsocks re-run is required because the prior checker-only descendant failed.
- Router proxy/procfs behavior under firmware ash and physical-router L4 remain NOT VERIFIED.

---

## 2026-12-05 UTC — Reconcile Shadowsocks ChinaDNS readiness source contract

- Parent main SHA: `460a8b6db4637bd09dc5698089709a57428a8519`. Exact-head Shadowsocks lifecycle run #47484620883 / job #145563267592 passed shell syntax, startup status, DNSMasq cleanup, process lifecycle and adblock publication tests, then failed only in `scripts/check_shadowsocks_lifecycle.py`.
- The checker expected the literal test label `ChinaDNS-ng detached readiness`, but the actual regression validates readiness with a direct assertion that the launched child appears in the process fixture and a launch-count assertion (plus separate duplicate, immediate-exit, UNKNOWN and empty-upstream cases). The test already checks the intended behavior; its wording differs from the stale marker.
- Updated the checker to assert those actual readiness/one-launch invariants instead of the nonexistent label. No production Shadowsocks code or test behavior was changed.
- Re-run the exact-head Shadowsocks job before calling this contract fixed. Physical router proxy/DNS runtime L4 remains NOT VERIFIED.

---

## 2026-12-05 UTC — Start enabled AdGuardHome during normal boot

- Parent main SHA: `9622fecea179993e2fb8108288edb824dcf34259`; VPN callback checker contract was corrected at `9622fecea179993e2fb8108288edb824dcf34259`.
- Found a real boot wiring gap: `start_adguardhome()` existed only as a void wrapper, and its symbol had no normal RC startup caller. `stop_services()` already stopped AdGuardHome and the UI exposed its enable selector, but reboot never invoked the launcher.
- Changed the wrapper to return checked enable-selector failures and launcher status, and wired it into `start_services_once()` behind `APP_ADGUARDHOME` so both AP/router boot paths include it while disabled configurations remain a no-op. The shell launcher remains the owner of DNS/firewall preflight, lifecycle locking and process readiness.
- Extended `scripts/check_adguardhome_config.py` to enforce both status propagation and the normal boot call. The existing AdGuardHome config/security workflow covers changed RC and checker files; exact-head host tests and XY-C1 firmware gates must still pass.
- Physical router DNS behavior and hardware runtime L4 remain NOT VERIFIED.

---

## 2026-12-05 UTC — Retry post-WAN hooks when shell dispatch cannot start

- Parent main SHA: `59a10e3ed46660450fc846ca3778a5fd592f7f78`. The preceding WAN hook chain used `796cfa69c811694b2fa019b489b2e7e11f9c06e1` to queue and validate hook snapshots, `ec8ec437869cfada29505d9490de4184c0e928d6` to test interface-token rejection, `1712485b361860c6c81edd26c59d6b6c36771cbe` to retry hook-inspection failures, and `59a10e3ed46660450fc846ca3778a5fd592f7f78` to preserve inspection errno.
- Fixed the remaining completion gap: `dl_dispatch_post_wan_script_if_pending()` previously discarded the pending marker unconditionally after `doSystem()`, even when its shell launch/wait path returned `-1`. It now captures errno immediately (falling back to EIO), retains the queued event for retry on dispatch failure, and consumes it for every nonnegative wait status so an already-started hook is never replayed solely because the script exited nonzero.
- Added GNU89 policy regressions for errno propagation, missing-errno fallback, successful dispatch, nonzero script exit status, and invalid arguments. Extended the detect-link workflow source contract; the existing GNU89/ASan/UBSan test step exercises the new cases.
- Exact-head detect-link and XY-C1 Actions for the resulting source commit must be checked before declaring validation. The predecessor XY-C1 run #47483106923 on `59a10e3ed46660450fc846ca3778a5fd592f7f78` was still in progress at the last check; it does not validate this source change. Physical router/runtime L4 remains NOT VERIFIED.

---

## 2026-12-05 UTC — Refresh exact-head firmware and audit checkpoint

- Live main: `ad7031b416d8e1349c7a78af9411a9316426aeae`, a docs-only child of the production source tree `c721b71fa7e7e4d922b34f387b7be8e1fe9ab73e`. Frozen backup remains `72f4f157a084f8184b9597ca5bf334b8080e5807`.
- NVRAM transaction-boundary audit #47481535144 / job #145553403773 completed PASS on c721. Other c721 source regressions remain PASS.
- Current-source XY-C1 #47481534938 / job #145553403061 has passed production-input detection and all host prerequisites; Build XY-C1 remains IN_PROGRESS, Verify TRX output and artifact upload are PENDING. The latest log shows active cross-build/configure steps and no failure yet.
- Current-main ad7031 docs-only checks passed: AI handoff #47481814691, MiniUPnP NFQUEUE SSDP #47481814650, UDP framing #47481814629, 802.1x signal/descriptor #47481814659, and select bounds #47481814590.
- Firmware L3 remains pending until the exact c721 build, TRX verification and artifact upload all pass. Hardware/router L4 remains NOT VERIFIED.

---

## 2026-12-05 UTC — Repair disabled-radio manual OFF and persisted wireless no-op reconciliation

- Product parent SHA: `188031d6a335c6f630cef98ed1bd73b35592d57f`; current source checkpoint: `c721b71fa7e7e4d922b34f387b7be8e1fe9ab73e`.
- `2f685ba06c4d5bb6d328dfaa18ae8c835776fe36` separates the manual radio target's NVRAM-write decision from hardware apply, so an already-persisted `radio_x` target still reconciles the runtime radio. `cb58d057103098607f7c15989748e438becc6dd7` applies the same rule to guest-VIF enable/disable, including teardown when the persisted guest flag is already OFF.
- `c721b71fa7e7e4d922b34f387b7be8e1fe9ab73e` fixes a concrete manual-toggle edge: `radio_x=0` must block OFF→ON, but must not short-circuit a request to turn OFF hardware that is still ON. The checked control result is normalized while negative errno is preserved. Added `test_disabled_manual_toggle_can_reconcile_power_off` and corresponding workflow source-contract assertions.
- Checker-only commits `4d83970b64a400f10430a0a315a6df47bfa15a1f` and `a150386951bbe21fee5cc516d87248d23a43809d` update manual-radio and guest-VIF source assertions to match separate `should_write`/`should_apply` semantics. Earlier failures were stale source-contract expectations; exact-head a150 wireless-radio run #47481455603 then passed.
- Exact-head c721 Actions passed: wireless radio #47481534801; watchdog #47481534895; wireless restart marker #47481534841; process inventory #47481534800 and process-lifecycle inventory #47481534927; USB modem #47481534896; iNIC #47481534913; AP/router #47481534936; HTTPD #47481534834; AI handoff #47481534882; workflow-size guard #47481534904.
- Exact-head c721 XY-C1 #47481534938 / job #145553403061: Build XY-C1 IN_PROGRESS; TRX and artifact upload PENDING. NVRAM audit #47481535144 / job #145553403773: IN_PROGRESS. Physical router L4 remains NOT VERIFIED.

---

## 2026-12-05 UTC — Checkpoint current WAN/PPP, wireless and storage checker state

- Parent source/checker SHA: 27d77c9604e19ed9a28ed0a91af81967e51da927.
- Refreshed SESSION_HANDOFF.md with exact-head Actions and next task; preserved its historical tail verbatim. Documentation checkpoint only; product source did not change.
- Current-head XY-C1 #47478275319 and USB storage hotplug #47478275382 were in progress. Ancestor 2b34 wireless, WAN route, NVRAM audit, WAN DHCP, process inventory, Firewall Startup, AI handoff and workflow-size checks passed.
- Hardware/router L4 remains NOT VERIFIED.

---

## 2026-12-05 UTC — Align IPTV restart source guard with checked WAN snapshot

- Parent main SHA: 2b34d98e2c87b401aa7ee77065a73ead756b557f.
- Updated scripts/check_storage_safe_remove.py to assert restart_iptv_locked()'s checked MAN ifname snapshot, valid-existing-VLAN preservation, post-bridge fallback guard and bridge/proxy/stop/start status aggregation.
- Checker-only follow-up to prior IPTV source changes; product source unchanged. New exact-head USB storage and XY-C1 Actions were running.

---

## 2026-12-05 UTC — Treat an already-aligned radio as successful manual change

- Parent main SHA: 2dd0634c60c6c322e463506401e513571096e630.
- Fixed false -EIO from rc_manual_change_radio_status(): after radio_x is saved, control_radio_* returning 0 means hardware already matched the target.
- Added wireless_radio_manual_change_result() to accept 0/1 change results while preserving negative errno; notification snapshot semantics remain separate. Added regression and workflow source guard.
- Wireless #47477925297, WAN route #47477925419, process inventory #47477925306, Firewall Startup #47477925299, AI handoff #47477924918 and workflow-size #47477925332 passed on descendant 2b34. Hardware L4 NOT VERIFIED.

---

## 2026-12-05 UTC — Normalize PPP launch snapshot checker offsets and fixture

- Parent main SHA: 794b5f0a2d273c920e5ca8f77932dd44f897faa1.
- Fixed WAN-route checker indexes that mixed compacted and raw source offsets.
- Corrected the ifname failure fixture so the third PPPoE read is eth0 and access-concentrator/service/options remain aligned; retained six-read failure and cleanup coverage.
- WAN route #47477318283 and NVRAM audit #47477318179 passed on corrected descendant 2dd0634c60c6c322e463506401e513571096e630. Test/checker correction only.

---

## 2026-12-05 UTC — Capture PPPoE interface within coherent launch transaction

- Parent main SHA: 469adf5e0a2cae4315ca5ede11291b32595d1eb0.
- Added interface_name[16] to ppp_wan_option_text_values and read ifname in the same PPPoE transaction as credentials/options; a separate read could observe a different NVRAM generation.
- Launch validates/uses only text_values.interface_name before session teardown, generation changes or options-file publication. Regression mutates fake NVRAM eth0 to eth1 mid-snapshot and proves the captured value remains eth0; read/close failures clear the snapshot.
- PPP options #47477188902 passed. WAN-route checker offset and fixture issues were corrected in the next test-only commit.

---

## 2026-12-05 UTC — Preserve PPPoE interface read failures in daemon launch

- Parent main SHA: 6800392bc1f7a87fca96d4cc9567eb56501cfca1.
- Replaced get_man_ifname(unit) in launch_wan_pppd_locked() with get_wan_unit_value_copy_status() and wan_ifname_snapshot_status(); backend/close errors and invalid names abort before session mutation.
- Added checked-snapshot tests and updated the interface-bounds checker; next commit moved ifname into the coherent options transaction.
- Descendant WAN route #47476694315, EEPROM MTD #47476694265 and XY-C1 #47476694123 passed on 469adf5e0a2cae4315ca5ede11291b32595d1eb0.

---

## 2026-12-05 UTC — Correct WAN interface source-contract expectations

- Parent main SHA: b458043987478a072d5152c927063d1fe6b31837.
- Updated check_wan_ifname_bounds.py to require checked ifname copy, validation and error guard before PPPoE bridge-relay launch; reject the former safe-get-backed selector.
- Checker-only correction; product source unchanged.

---

## 2026-12-05 UTC — Keep valid IPTV VLAN route when WAN fallback is unreadable

- Parent main SHA: 38decd8b011d65f9ea6a342fc4f557126b1cbdb7.
- Refined restart_iptv_locked(): unreadable MAN fallback must not block an already-existing valid IPTV VLAN. Fail early only when no VLAN exists; after bridge setup fail closed if VLAN remains absent and MAN fallback is required.
- Updated source ordering assertions for preflight, bridge/VLAN and post-bridge fallback guards.

---

## 2026-12-05 UTC — Add reusable checked WAN interface snapshot policy

- Parent main SHA: e3ac78b679b6dd1346adb0c75c4bee31d5bcaff5.
- Added wan_ifname_snapshot_status() to clear destination, preserve backend/close errors (or map errno-less failure to EIO), then validate the copied interface token.
- Used in IPTV restart and PPPoE relay policy; added tests and WAN/XY workflow input filters. Follow-up refined VLAN-versus-fallback selection.

---

## 2026-12-05 UTC — Normalize PPPoE checked-read source assertion

- Parent main SHA: d3304ee0775164e474022c2e3cc1fcf1f59d9a21.
- Updated the PPPoE relay checker to normalize whitespace around the line-wrapped get_wan_unit_value_copy_status() call.
- Checker-only change; product source unchanged.

---

## 2026-12-05 UTC — Add shared include path for PPPoE relay sanitizer test

- Parent main SHA: 56fe504dec08d5ab38e2ae9a20a2162b96652844.
- Added -I trunk/user/shared/src to WAN-route host test compile flags for shared process-inventory includes.
- CI integration correction only; product source unchanged.

---

## 2026-12-05 UTC — Fix PPPoE relay sanitizer command continuations

- Parent main SHA: 39bc3b3c36d4fc0454af7cca3ca5767900cf659f.
- Corrected doubled backslashes in WAN-route sanitizer shell command so flags and source paths remain one compiler invocation.
- CI command correction only; product source unchanged.

---

## 2026-12-05 UTC — Check MAN snapshot before PPPoE bridge relay launch

- Parent main SHA: cc909c3d428edfd6a78f167073f642ff361753d2.
- Replaced bridge relay get_man_ifname(0) selector with status-bearing ifname read and validated snapshot. Backend/close errors and invalid tokens refuse launch rather than collapsing into empty safe-get value.
- Added helper, sanitizer regression and source integration checker; WAN-route/XY-C1 filters watch the inputs. Initial Actions exposed shell-continuation/shared-header issues, repaired in follow-ups.

---

## 2026-12-05 UTC — Correct escaped checked-reader assertion in HTTPD workflow

- Parent main SHA: 17bba5fbe62e055992ba76a53123e41b88d2305f.
- Fixed Python assertion escaping to match the checked reader's newline/tab sequence rather than literal backslash characters.
- Workflow checker-only correction; product source unchanged.

---

## 2026-12-05 UTC — Align HTTPD firewall selector assertions with checked runtime interface

- Parent main SHA: 9ec10cabe5c09ac9528559d528e86b3e5dec66b3.
- Updated HTTPD/Firewall Startup guard to match checked wan_if and require NVRAM read/error/validation before raw-rule generation.
- Initial integration exposed stale wan_if_value and legacy-getter expectations; checker-only correction.

---

## 2026-12-05 UTC — Align EEPROM MTD source counts with simplified fallback branch

- Parent main SHA: `204c0af01ee676e9552962305ec09bf718ac590f`.
- Exact EEPROM MTD #47474963118 on `204c0af01ee676e9552962305ec09bf718ac590f`: ASan/UBSan flash-MTD tests, GNU89 factory policy regressions and atomic Ralink publication tests PASS. The production integration checker then failed because it still expected the old count of two positive MTD-completion branches and seven negative branches; removing the two dead overwritten metadata writes converted one existing negative branch into a positive one (three positive, six negative). No source compile or behavioral regression failed.
- Updated only those exact-source branch-count assertions to reflect the deliberate condition simplification; all MAC, country, WPS, TXBF and firmware-identity checks remain enforced. Fresh exact-head EEPROM MTD validation is required.
- Firewall Startup #47474963103 completed SUCCESS and AI handoff #47474963024 was running when last polled; XY-C1 #47474963049 is building with Build/TRX/artifact not yet reported. Hardware/router L4 NOT VERIFIED.

---

## 2026-12-05 UTC — Fail closed on factory firmware-identity NVRAM publication

- Parent main SHA: `c9e43569af87bfa20f80f7c2e972baeff3fe2b4c`.
- Caller trace confirmed `get_eeprom_params()` is a mandatory `init_router()` gate: any nonzero result stops router initialization before wireless modules or services are started.
- Three final firmware-identity writes (`productid`, `firmver`, `firmver_sub`) still used unchecked `nvram_set_temp()`; a failed setter could leave stale identity/version values while startup continued. Replaced all three with the existing errno-capturing checked adapter, preserve the first failure across the group, log it and return it through the existing fatal init gate.
- Removed two earlier unchecked `unknown` writes in the incomplete-kernel-header branch: both were immediately overwritten by the final local fallback values before any read, so they were dead, transient publications. Final fallback behavior is unchanged.
- GNU89 policy regressions now cover first and final metadata setter failures across intervening successful writes. Exact-source integration checks pin all three checked calls, ordering, fatal return, removal of the dead writes and absence of the raw metadata setters.
- Validation: EEPROM MTD and XY-C1 workflows are triggered by `common_ex.c`; exact-head Actions pending. On the current source-equivalent predecessor, Firewall Startup #47474556207, WAN route #47474329695, AI handoff #47474556191, workflow-size #47474556256 and NVRAM transaction audit #47474329633 passed. XY-C1 #47474329889 remains in Build with TRX/artifact pending. Hardware/router L4 NOT VERIFIED.

---

