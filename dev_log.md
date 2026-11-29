## 2026-11-29 — Correct QMI EINTR fixture state and handoff checkpoint

- Exact-head USB/QMI run #46233477426 on `c8ae1fbe2a1819acd7c7b96b9ea7de5256763ac8` passed the earlier modem identity, WAN, credential, atomic-status publication and QMI credential integration checks, then failed only in the new short-write fixture: it left eight synthetic EINTR events queued after the final byte. Disable the injected partial-write mode when the final byte is emitted.
- Exact-head AI handoff run #46233477403 found the rewritten live handoff omitted the required mandatory-checkpoint wording/section. Restore the canonical checkpoint semantics and all required section headings; do not relax the validator.
- Process inventory #46233477370 passed. NVRAM audit #46233477383 and XY-C1 #46233477459 were still in progress at the last inspection. This is a focused test/contract correction; production QMI retry logic is unchanged.

---

## 2026-11-29 — Bound QMI status-file EINTR retries

- `modem_qmi_status_file_publish_pending()` and `modem_qmi_status_file_read()` retried interrupted writes/reads indefinitely. These operations establish the global modem-session recovery marker and read CID/PDH state; a signal storm could pin the RC/hotplug path instead of returning a retryable error.
- Reused `rc_io_retry_policy.h` to cap consecutive `EINTR` retries at eight and reset the budget only after positive I/O progress. Both status-file reads (including the overflow probe) and pending-marker writes now propagate exhausted `EINTR`; failed marker writes remove the staging file and never publish success.
- Added injected GNU89 regression cases for retry exhaustion, the success boundary, interrupted short-I/O progress and the overflow probe. The USB modem workflow now pins the source integration. A local sparse clone could not be created because the GitHub clone endpoint was unreachable; exact-head Actions are required for host and target validation.

---

## 2026-11-29 — Use the next function signature as the QDMA checker boundary

- Follow-up to the source-extraction repair: use the next function's signature directly as the slice terminator rather than a newline escape. This keeps the checker independent of line-ending encoding while excluding the preprocessor-sensitive remainder of the source file.
- The exact-head QDMA sanitizer/source contract must pass on this result; XY-C1 firmware validation is running separately against its own exact source SHA.

---

## 2026-11-29 — Bound QDMA TX source-contract extraction to its function

- Exact-head QDMA workflow #46232723914 on `b849fd22fd4861c09ed2d15bc376d4c284d98321`: both GNU89 ASan/UBSan binaries passed, including descriptor reclaim and queue-index boundary cases. The Python source contract then failed because its raw-brace scanner parsed `ei_qdma_start_xmit()` across conditional-compilation branches and reported an unterminated function.
- Replaced that one extraction with a bounded source slice ending at the next top-level `ei_qdma_xmit_housekeeping()` definition. The queue-policy ordering assertions remain unchanged.
- Exact-head QDMA regression and XY-C1 Build/TRX/artifact validation are pending for this checker repair. No local firmware or hardware result is claimed.

---

## 2026-11-29 — Reject inconsistent QDMA TX queue table dimensions

- Exact-head QDMA workflow #46232590055 on `a13dff387f28aade738e9cc901b0a497b7a55bee`: descriptor-reclaim sanitizer regression PASS; new queue-mapping regression exposed an incomplete total-table boundary case. The helper validated only the selected index, so an undersized global table could accept queue 0 although the configured GMAC1+GMAC2 queue dimensions could not fit.
- Tightened the policy to reject inconsistent total-vs-device queue counts before resolving either GMAC's local queue; added no-output-mutation assertions for inconsistent configurations and updated the source contract. Production call site remains gated before its first per-ring array access.
- Exact-head QDMA workflow and XY-C1 Build/TRX/artifact validation are pending for the corrected policy.

---

## 2026-11-29 — Validate QDMA TX queue mapping before ring-array access

- Parent main SHA: `b591161961a8d0c21d392dbc61647009257c9d6c`. QDMA TX derived `ring_no` directly from the device-local `skb->queue_mapping` plus the GMAC2 queue offset, then indexed `free_txd_num[ring_no]` and free-list state without checking the interface identity or the configured per-device queue count.
- Added a pure queue-index policy that validates GMAC1/GMAC2 identity, the corresponding device-local queue bound and the final global ring bound before publishing an index. Invalid pairs drop and free the skb while accounting a TX drop, without dereferencing the ring arrays. Added GNU89 ASan/UBSan boundary cases and extended the QDMA source/workflow checks; XY-C1 filters include the production policy header.
- Exact-head QDMA host/source and XY-C1 Build/TRX/artifact checks are pending. No local target compile or physical-router result is claimed.

---

## 2026-11-29 — Validate QDMA descriptor reclaim pointers before release

- Parent main SHA: `66ebe51ababa9a3ca9fe93c8b3d542d3468b23d8`. QDMA completion housekeeping trusted the hardware QTX_DRX_PTR and each descriptor NDP as pool indexes. An out-of-range or unaligned pointer could underflow base subtraction and index `txd_pool`, the page-mapping table or `skb_free` out of bounds; a corrupt NDP cycle could trap NAPI in an unbounded loop. Queue mapping silently mapped an unknown descriptor to queue zero.
- Added strict DMA-address-to-index validation and a descriptor-count traversal bound. Housekeeping preflights the full outstanding chain and every descriptor's queue mapping before mutating any free list, DMA mapping, skb ownership or release cursor. Invalid/cyclic chains fail closed with `-EIO`; unknown queue mappings return -1. Also guard the optional GE2 netdev before waking its TX queue because pseudo-device registration may fail and leave it NULL.
- Added GNU89 ASan/UBSan regressions for valid first/last addresses, below-pool, unaligned, one-past-end and invalid parameters, plus cyclic-walk exhaustion. A source contract verifies preflight precedes reclaim mutation. XY-C1 path filtering includes the new production policy header.
- Exact-head QDMA regression, source contract and XY-C1 Build/TRX/artifact checks are pending. No local compile, firmware or hardware result is claimed.

---

## 2026-11-29 — Align RAETH source assertions with whitespace-free normalization

- Exact-head RAETH run #46231952161 on `11f9a1c491fc5a8f211a4c906a6ee6eaef1464fe`: the GNU89 ASan/UBSan regression passed, but the source checker still failed because two expected C snippets retained spaces after their source bodies had been normalized with `"".join(split())`.
- Corrected the rollback-loop and timeout reset-span expected tokens to the same whitespace-free form. No production source changed in this checker-only repair.
- Re-run the exact-head RAETH sanitizer/source contract is required; XY-C1 firmware validation remains pending on the source commits containing the PDMA and QMI changes.

---

## 2026-11-29 — Normalize PDMA rollback helper call assertions

- Tightened the new rollback-span source contract to remove all whitespace before checking a multi-line C helper call. This avoids treating an ordinary newline after `(` as a behavioral difference while retaining exact checks of the busy-vs-CPU-owned reset-span arguments.
- Host sanitizer and source-contract Actions on the exact resulting SHA remain authoritative; no target build is implied by this checker-only change.

---

## 2026-11-29 — Bound QMI global-lock EINTR retries

- Parent main SHA: `23da589f9f9fca371c657adb69ec25b93a0aad33`. QMI ownership and CID/PDH transitions are serialized by `modem_qmi_session_lock_acquire()`, but blocking acquisition and explicit unlock retried `flock()` on EINTR indefinitely. A repeated signal stream could pin WAN start/stop or USB hotplug inside the global critical section.
- Added one injectable flock adapter with at most eight consecutive EINTR retries. Acquisition closes and fails closed when the budget is exhausted; release always closes its descriptor after bounded unlock failure, allowing the kernel to drop the flock. Non-EINTR errno is preserved.
- Added GNU89 cases for success at the retry boundary, exhaustion, immediate EACCES and invalid callbacks. USB source-contract assertions cover both lock paths; an XY-C1 detector regression ensures this production header invokes target build validation.
- Exact-head USB modem, AI handoff and XY-C1 Build/TRX/artifact checks are pending on the resulting SHA. No local host, firmware or hardware result is claimed.

---

## 2026-11-29 — Fix PDMA diagnostics and target-build input coverage

- Parent main SHA: `d4830bbe5848e08c7228991e5e4e0a076d1a1b1a`. Exact-head RAETH host regression #46231364639 PASS and AI handoff #46231364641 PASS on the preceding source; the prior RAETH checker false-positive was corrected by central-reset assertion in `d4830bbe`.
- Source review then found six new PDMA error diagnostics encoded as C `\\\\n` rather than `\\n`, causing literal backslash-n output. Corrected all six and extended the RAETH checker to reject a doubled escape.
- The XY-C1 workflow already included `raether_pdma.c`, but omitted both newly included production policy headers. Added both filter entries and a detector unit test requiring all three production paths to trigger target compilation.
- This commit must pass the exact-head RAETH sanitizer/source contract and XY-C1 Build, TRX and artifact stages. Parent XY-C1 run #46231227067 on `2b49d849` was still in progress at the previous poll; it is not validation of this fix. No local kernel or firmware compile is claimed.

---

## 2026-11-29 — Correct the PDMA bounded-wait source contract

- Exact-host run #46231227062 on SHA `2b49d8492a2f3f8a364d58f1cfcd6ef4bdec6493` compiled and passed the GNU89/ASan/UBSan policy binary, but the Python source contract failed because it looked for `DDONE_bit = 1` inside the page-map error block. Descriptor reset is deliberately centralized in `fe_pdma_reset_tso_descs()`, so the assertion was checking the wrong function body.
- Updated the contract to require the centralized reset call in the rollback path (the helper's DDONE restoration was already asserted separately). Also removed a duplicate push path and added the new wait-policy header to the workflow's pull-request path filter.
- Re-run the exact-head PDMA workflow; no target-kernel/XY-C1 result is inferred from the host policy test.

---

## 2026-11-29 — Bound PDMA TX descriptor waits while the TX lock is held

- The PDMA transmit path contained unbounded `DDONE_bit == 0` loops in the TSO linear-data mapper, page-fragment mapper and send routine. `ei_pdma_start_xmit()` holds `page_lock` across this path, so a stalled TX DMA engine could spin forever while monopolizing the lock and CPU.
- Added a shared 1000-poll wait policy with `cpu_relax()`. The send path preflights the head and descriptor after the packet before modifying the ring, removing the post-build wait. TSO intermediate waits are bounded; a timeout resets only descriptors already CPU-owned, and the page path unmaps all successful page chunks. The still-busy descriptor is left untouched.
- Added policy boundary tests, source-contract checks for bounded waits/preflight/timeout rollback, and extended the host sanitizer workflow. Exact-head host Actions and XY-C1 build are required; no local kernel or firmware compile is claimed.

---

## 2026-11-29 — Remove an unmatched comment terminator blocking the LPRng build

- Exact XY-C1 build run #46230048777 on SHA `a69dc85f439da7ccd4c39864c8479abd2ba6f789` failed compiling `trunk/user/LPRng/src/src/common/lpd.c:1445` with `expected identifier or '(' before '/' token`. The `check_par_usb_prn()` and `checkstatus_usb_par()` definitions ended with an unmatched `*/`; the preceding printer comment was already closed on its opening line.
- Removed the stray terminator without disabling either helper, and extended the LPRng source contract to prevent its reintroduction. The same build log confirms the failure occurred before any firmware/TRX/artifact stage; no L3 claim is made for that SHA.
- The next exact-head XY-C1 build must pass compilation and all subsequent TRX/artifact checks before this LPD series is considered firmware-verified.

---

## 2026-11-29 — Tighten the PDMA rollback checker after first exact-head run\n\n- The initial PDMA TSO rollback commit created the host workflow and production fix. Review of its newly added checker caught two test-harness defects before accepting its CI result: escaped newline/backslash literals in the C lexer were over-escaped, and one source-contract assertion assumed a C loop remained on one line. The underlying production source was unchanged by this correction.\n- Corrected the lexer to recognize actual line breaks and C escape sequences, and normalized whitespace before checking the multi-line rollback loop. The exact-head PDMA workflow must now demonstrate both the GNU89 sanitizer binary and source contract pass.\n\n---\n\n## 2026-11-29 — Roll back PDMA TSO page mappings by exact descriptor slot\n\n- `fe_fill_tx_tso_frag()` previously reconstructed rollback by walking only fully completed earlier fragments and reusing the final `skb_txd_num` parity. A failed mapping after one or more chunks of the current fragment therefore leaked those earlier chunks; the stale parity could also select the wrong descriptor address/length pair for unmap.\n- Added a pure segment-ordinal to ring-descriptor/SDP-slot policy and use the original packet descriptor index to unmap every successfully mapped page chunk exactly once. The failed slot is not unmapped; all touched descriptors are reset to an empty, DMA-done state and the producer index/segment counter are restored before returning the packet error.\n- Added GNU89/ASan/UBSan coverage for SDP0/SDP1 packing, ring wraparound and invalid arguments, plus a source contract for exact rollback bounds, tuple selection and descriptor reset. Exact-head host Actions and the XY-C1 cross-build are required; no local compile or hardware result is claimed.\n\n---\n\n## 2026-11-29 — Fail safely when LPD cannot open its printer status file

- `check_prn_status()` unconditionally passed the result of `fopen("/var/state/printstatus.txt", "w")` to `fprintf()` and `fclose()`. A missing/unwritable state directory or storage error therefore dereferenced a NULL `FILE *` and could terminate the LPD worker during print-state notification.
- Added a NULL check immediately after `fopen()`, logs the filesystem error with `syslog`, and returns without disturbing printer I/O. The status file remains best-effort; failure to publish status no longer crashes the print service.
- Extended the LPRng source contract to require the open check before any write and the close only after guarded writes. Exact-head LPRng and firmware Actions are required; no printer-hardware result is claimed.

---

## 2026-11-29 — Close the printer-mode probe file before returning

- Follow-up inspection of `check_par_usb_prn()` found a second lifetime bug: the successful `status:` branch returned immediately from inside the `fgets()` loop, bypassing the common `fclose(fp)` and leaking one procfs descriptor on each successful probe. This routine is used by both the NetUSB OPEN path and raw printer open path.
- Removed the early return and let the existing `break` leave the read loop; the common `fclose(fp)` now always executes before the function's fallback return. The detected printer mode is retained in `g_useUsb`.
- Extended the LPRng source contract to ensure no return occurs in the procfs status branch and `fclose(fp)` follows the read loop. Exact-head LPRng and XY-C1 Actions are required; no printer hardware behavior is claimed.

---

## 2026-11-29 — Correct the LPD printer-mode fallback placement

- The first `d55ce3a` edit matched the prototype `int check_par_usb_prn()` rather than its definition. Exact-head LPRng CI caught this: the fallback was inserted after the existing return in `lpd_waitpid_system()` and the actual non-USBONLY probe still fell off the end. No functional pass was claimed for that attempt.
- Removed the misplaced statement from the waitpid adapter and placed `return(g_useUsb);` after the procfs probe's `#endif`, in the actual `check_par_usb_prn()` definition. Kept the source contract that requires the real function body to end with the fallback.
- Re-run exact-head LPRng, Process, AI docs, NVRAM and XY-C1 validation on this correction. The previous LPRng policy binaries passed; the failing check was the source contract. No local firmware or hardware result is claimed.

---

## 2026-11-29 — Preserve printer-mode fallback when procfs status is unavailable

- `check_par_usb_prn()` returned `int` but its non-USBONLY build fell off the end without a return whenever `/proc/sys/dev/parport/parport0/devices/lp/deviceid` could not be opened or had no `status:` line. Both LPRng and raw-printer paths call this probe; falling through a non-void C function is undefined behavior even though callers currently use the global `g_useUsb` selection.
- Added an unconditional fallback return of the existing `g_useUsb` state after the conditional probe. This preserves the default/last-known printer mode when procfs discovery is unavailable, without changing successful status parsing.
- Extended the LPRng source contract to require the fallback return to be the final statement in the function. Exact-head Actions are required; no printer hardware behavior is claimed.

---

## 2026-11-29 — Check LPD accept result before reading peer address

- The LPD listener copied `cli_addr.sin_addr` through `inet_ntoa()` before checking whether `accept()` had returned a valid client descriptor. On an interrupted or failed accept, POSIX does not provide a valid peer address, so this read stale/uninitialized stack data and updated the global client address with an invalid value.
- Moved the negative-descriptor guard ahead of peer-address formatting. Added an LPRng source-contract regression requiring every configured accept path to precede the guard and the guard to precede the address copy.
- The focused LPRng workflow will compile/run the existing GNU89/ASan/UBSan policy suites and execute the updated source contract on the exact commit. This is a small source-safety correction; no runtime hardware result is claimed.

---

## 2026-11-29 — Bound networkmap NBNS name reads by received datagram length

- `nbns_query()` previously trusted peer-controlled `number_of_names` after only checking `recvlen > 74`, which guaranteed one 18-byte name record but not the later records it could select. A truncated reply could therefore expose zero-filled fields beyond the received datagram and produce false device identification.
- Added a bounded complete-record counter and require all records in the four-entry layout that the parser may inspect to be present. Replaced raw count checks with the validated count.
- Added GNU89/ASan/UBSan regression cases for exact and truncated one/two/four-record boundaries, oversized declared counts capped to the fixed layout, missing header, zero count and invalid helper parameters. Updated the networkmap source contract to enforce receive-length validation before declared count authorizes field reads.
- The existing networkmap workflow already covers all changed paths; exact-head Actions are pending. No local firmware or hardware result is claimed.

---

## 2026-11-29 — Restore exact atomic-main wording in handoff contract

- Exact SHA `8806cd754d7eba2909e185570b66ff3697581b8f` AI handoff run #46228647517 failed its mandatory handoff phrase check: the handoff described a complete Git tree and atomic commit but omitted the exact required wording `one atomic main commit`. All other checks reached that assertion; the handoff validator is fail-fast, so the follow-up run is the authoritative full result.
- Restored the exact phrase under the cross-session execution mandate without changing code or roadmap state. The new exact-head AI documentation Action must pass.

---

## 2026-11-29 — Correct LPRng exact-child wait wrapper arity

- XY-C1 run #46227703608 failed at `trunk/user/LPRng/src/src/common/child.c:88`: the production wrapper passed five arguments to `lpd_wait_exact_child_with_retry()`, while its policy header declares four. The helper already passes blocking options `0` to the injected callback, so the extra literal was invalid.
- Removed the redundant argument from `plp_waitpid_with_retry()` and updated the LPRng source contract to assert the real four-argument call after whitespace normalization. Existing GNU89/ASan/UBSan policy coverage already verifies the callback receives options `0`, exact-child identity, bounded EINTR retries and status handling.
- The predecessor focused LPRng run #46227345589 passed on `aab732023fafc604e63f3bf5abf3d6306480a108`, but did not compile the production child.c translation unit. This is a CI-discovered production build defect. New exact-head LPRng, Process, AI docs and XY-C1 build/TRX/artifact runs are required; no local compile or L3/L4 result is claimed.

---

## 2026-11-29 — Exclude C literals and comments from PPPD syscall checks

- Exact main SHA `e53aac72e81d6c299860e2c8135dbfcad5bbd0a2`, Process lifecycle run #46228405321 failed at the PPPD source contract after the crond policy regression, crond source contract and PPPD GNU89/ASan/UBSan wait-policy binary passed. The regex added in e53aac72 still searched raw source text, so the diagnostic string "Call manager waitpid(%d) failed" was misidentified as an executable syscall.
- Added a small C lexical masker for comments and string/character literals before checking the PPTP function for a direct waitpid() call. Added checker self-tests proving diagnostic text is ignored while a real call remains detectable. Production source and runtime policy are unchanged.
- The new Process and AI handoff Actions must validate this exact commit; no local full checkout, MIPS build or hardware test is claimed.

---

## 2026-11-29 — Correct PPPD checker regex escaping

- The exact source-contract fix at `64c465889acd2b54f166e99734c2efdb24d2b20a` used a raw Python regex but contained doubled backslashes, which would match literal backslash characters instead of a `waitpid(` call token.
- Corrected the regex to the intended single-backslash word-boundary and whitespace pattern. Re-run the checker on the next exact SHA; do not treat the previous source-check result as passing.

---

## 2026-11-29 — Make PPTP checker distinguish wait calls from diagnostics

- Exact SHA `290fd10ebb722c4ba2f1083c040957497e670faf` passed the crond source contract and all host policy binaries, but PPPD source validation flagged the PPTP block because the literal diagnostic string `"Call manager waitpid(%d) failed"` matched a naive substring check.
- Changed the checker to detect the actual C call token with a word-boundary/optional-whitespace regex, so error messages mentioning the syscall do not look like raw calls. The complete PPTP function signature matcher is now anchored to the definition, not its earlier prototype.
- No production behavior or runtime test changed; exact-head Process Lifecycle Actions must re-run the source checker.

---

## 2026-11-29 — Repair PPPD and crond source-contract matchers

- Exact SHA `5de281f67307c13109bdf4d37fd280456ef5565b`: the crond host policy binary and prior regression cases passed, but its source-contract assertion compared a one-line string against a deliberately wrapped C call. Normalize the extracted body whitespace before checking the call.
- Exact SHA `85abe0be5727539891a0d817b40c1c6989ee2fec`: bounded PPPD wait tests passed, but the PPTP checker selected the forward declaration's first occurrence and therefore extracted the wrong function body. Anchor the matcher to the complete definition signature plus opening brace.
- These are CI source-contract corrections only; no production code or runtime test policy changed. New exact-head Actions must validate both repaired matchers.

---

## 2026-11-29 — Keep uncertain cron child state from starting duplicate jobs

- BusyBox `crond.c:check_completions()` treated every negative `waitpid(pid, NULL, WNOHANG)` result as proof the job had finished. An `EINTR` or other transient/unexpected error could therefore clear `cl_pid` while the command was still running, allowing the next scheduler pass to launch a duplicate instance.
- Added a nonblocking exact-child poll policy: retry `EINTR` up to eight times, treat exact PID or `ECHILD` as finished, return running on zero, and preserve the tracked-running state on other errors or retry exhaustion. Crond logs unknown wait failures and does not permit overlap.
- Added GNU89 `-Werror` ASan/UBSan policy regressions for running/finished/ECHILD, exact PID and WNOHANG forwarding, EINTR retries/exhaustion, hard errors and invalid input. Added a workflow source-contract check and XY-C1 production path filters; board config confirms `CONFIG_CROND=y`.
- Exact-head host regression and XY-C1 firmware build are pending.

---

## 2026-11-29 — Repair PPTP adapter source-check marker

- Exact SHA `ede04197329f4ba82de9971a3611856290463b39` adds the bounded PPTP call-manager wait and a source-contract check. Review caught that the checker marker encoded a literal backslash followed by `n`, while the C function declaration spans an actual newline.
- Corrected the Python string escape so the checker finds the real `static pid_t` / `pptp_waitpid_call()` declaration. The GNU89/ASan/UBSan shared PPPD wait-policy regression passed locally; the new checker and exact-head XY-C1 build remain subject to the follow-up SHA Actions.
- This is a checker-only correction; PPTP production logic and test behavior are unchanged.

---

## 2026-11-29 — Bound PPTP call-manager child wait

- `plugins/pptp/pptp.c:open_callmgr()` ignored the return from blocking `waitpid(pid, &status, 0)` and immediately inspected `status`. On `EINTR` or any other wait error this read an uninitialized status value and could misclassify a failed call-manager launch; the one-shot wait also had no interruption bound.
- Reused the existing `pppd_waitpid_with_retry()` policy with an exact call-manager PID and blocking options. The parent now fails closed on any unsuccessful wait before inspecting status, and classifies normal, signaled and unexpected terminal states deterministically.
- Extended the GNU89 wait regression to assert the callback receives the exact PID and blocking options, added the PPTP source contract, and wired `pptp.c` into Process and XY-C1 path filters.
- Host policy regression and exact-head Process/XY-C1 Actions are pending; no target firmware result is claimed yet.

---

## 2026-11-29 — Repair LPRng checker after wait API consolidation

- Exact SHA `d78d59cd6d789dbe5879fde509650d8c6fb95106`, LPRng Actions #46227187858 failed only in the source checker. All five preceding GNU89/ASan/UBSan test executables passed, including the new exact-child wait policy regression.
- The checker still expected the policy include and raw `waitpid()` adapter inside `user_auth.c`, but the same commit intentionally moved both into LPRng's `child.c` abstraction to preserve opaque `plp_status_t` compatibility. Updated assertions to validate the actual central wrapper and both PGP call sites rather than the pre-consolidation implementation.
- No production code or test behavior changed. Exact-head LPRng/AI runs are required for this checker-only repair; XY-C1 production build for `d78d59c` was still in progress at the last poll.

---

## 2026-11-29 — Bound all remaining blocking LPRng child waits

- Process inventory showed three more production LPRng `waitpid()` loops that retried `EINTR` forever: filter execution in `linelist.c`, the delegated LPC command in `lpc.c`, and terminal clear in `lpq.c`.
- Promoted the retry helper behind `plp_waitpid_with_retry()` so it preserves LPRng's `plp_status_t`/legacy union-wait abstraction. The helper now accepts opaque status storage; PGP encode/decode and the three other blocking callers share the same bounded exact-child implementation.
- Added source-contract assertions for the central wrapper and all four call sites, and added the new production sources/headers to both LPRng regression and XY-C1 firmware path filters. GNU89/ASan/UBSan exact-child policy regression remains part of the focused workflow.
- Exact-head host and XY-C1 build checks are pending; no target firmware result is claimed before those Actions finish.

---

## 2026-11-29 — Bound LPRng PGP exact-child waits

- Both `Pgp_decode()` and `Pgp_encode()` retried `waitpid(pid, ..., 0)` on `EINTR` with unbounded loops. A sustained unrelated signal stream could pin the LPRng authentication worker indefinitely.
- Added an injected exact-child wait policy with an eight-interruption budget. It waits only for the PGP PID, returns non-`EINTR` errors immediately, and fails closed with `EINTR` when the budget is exhausted; PGP status handling and authentication error behavior remain intact.
- Added GNU89 `-Werror` ASan/UBSan regressions for retry, retry-boundary success, exhaustion, `ECHILD`, invalid inputs and impossible zero results. Extended the LPRng checker/workflow and XY-C1 production-input path filter for the actual linked source.
- Policy regression compiled and executed locally with GNU89, `-Werror`, ASan and UBSan: PASS. Exact-head Actions and XY-C1 production build are pending on this commit.

---

## 2026-11-29 — Validate PPPD WINBIND child registration in XY-C1 firmware

- The production fix in `plugins/winbind.c` is compiled through the XY-C1 PPPD plugin path, but the firmware workflow's push path allowlist did not include that source. The Process lifecycle host regression already passed on `15415a3f`; its exact-head XY-C1 Build/TRX was not triggered.
- Added the WINBIND plugin source to the XY-C1 workflow push filter. The detector deliberately treats a workflow-file change as requiring a full firmware build, so this change will trigger production cross-build, TRX verification and artifact upload on the new exact main SHA. Future direct edits to the plugin will also trigger it.
- Result: THIS COMMIT; firmware validation is pending its exact-head Actions run.

---

## 2026-11-29 — Fix LPRng send-adapter source-contract signature

- Exact parent SHA `74d96b718a7469f706a1982c883d7703cd1d7d78`, LPRng run #46226337586 failed only in `scripts/check_lprng_sigchld.py`: the four preceding GNU89/ASan/UBSan regressions passed, but the source checker searched for `static ssize_t lpd_system_send(` on one line. Production defines the adapter with `static ssize_t` and the function name on the next line.
- Changed both send/write adapter lookups to use an explicit newline (`chr(10)`) so they match the real declarations; no production code or regression behavior changed.
- The repair is committed on top of current main and needs its own exact-head LPRng/AI checks. No local toolchain or firmware result is claimed here.
- Result: THIS COMMIT.

---

## 2026-11-29 — Track PPPD WINBIND helper with the central SIGCHLD reaper

- `plugins/winbind.c:run_ntlm_auth()` used `wait()`, which could consume the exit status of an unrelated pppd child and bypass its registered callback/accounting. It also retried EINTR without a bound.
- Register the successful `safe_fork()` child immediately with `record_child(forkret, ntlm_auth, NULL, NULL, 0)`; pppd's existing SIGCHLD event loop now performs the eventual reap. Remove the arbitrary-child wait and its unused status/sys/wait dependency.
- Extended `scripts/check_pppd_reap_wait.py` to assert registration precedes parent pipe handling and that the WINBIND routine contains no `wait()`/`waitpid()`. Added `winbind.c` to both push and pull-request path filters.
- No local full-tree checkout or toolchain is available; GNU89/ASan/UBSan and production plugin compilation are not claimed. Exact-head Process Actions will execute the existing bounded-reaper test and the new source contract.
- Result: THIS COMMIT.

---

## 2026-11-29 — Handle short writes and EINTR across LPRng TCP responses

- `lpd.c` contained 14 direct `send(sockfd, ...)` calls across LPT response headers/bodies and one direct `write(*talk, ...)` for the single-byte LPR ACK. Their return counts were ignored, so a short TCP send could truncate a protocol response and EINTR could silently drop bytes.
- Added `lpd_socket_send_policy.h:lpd_send_all_with_retry()`. It advances after partial progress, resets the EINTR counter only after delivered bytes, limits consecutive interruptions using the shared eight-retry policy, turns zero progress into EIO and preserves hard errors such as EPIPE. Production adapters use `send(..., 0)` for TCP payloads and `write()` for the legacy ACK descriptor.
- Routed all 14 response sends and the ACK write through the helper. Added GNU89/Werror/ASan/UBSan fault-injection tests for partial writes, EINTR after progress, bounded exhaustion, EPIPE, zero progress and invalid arguments. Added LPRng workflow path filters, compile/run step and source-contract assertions.
- Previous exact source SHA 527 Process #46225712361 PASS and AI handoff #46225712377 PASS. USB-printer predecessor SHA 1e68: USB modem #46225639306 PASS and AI handoff #46225639367 PASS. This LPRng source commit requires its own exact-head LPRng/AI/firmware checks; no local build or L3/L4 result is claimed.

---

## 2026-11-29 — Correct Process lifecycle adapter-definition lookup

- Exact c5 SHA `c5ccdac96ec443babab83194555139ec92018b30`: WAN route #46225518658 PASS and AI handoff #46225518630 PASS; Process #46225518653 failed at the adapter parser in `scripts/check_process_lifecycle_integration.py`. The newly added signature string accidentally searched for the two literal characters `\n` rather than an actual newline, so the C adapter definition was not found.
- Replaced that fragile escape with an explicit `"static pid_t" + chr(10) + "shutils_waitpid_call("` signature, then parse the body from the exact declaration offset.
- On b545, Process inventory #46225419572, USB storage #46225419580, AI docs #46225419613 and NVRAM #46225419614 PASS. The old Process checker failure was fixed in c5; the old USB-printer contract failure was fixed in 1e68. XY-C1 #46225419616 was still running at the last poll.
- Exact 1e68 AI #46225639367 and USB modem #46225639306 were queued at last poll; no outcomes are claimed until checked on this SHA.

---

## 2026-11-29 — Update USB-printer NVRAM source contract for bounded child reaping

- Exact b545 SHA `b545de347f69018ff179dbece87d8ce06c474c53`: USB printer NVRAM workflow #46225419594 failed at `scripts/check_usb_printer_nvram.py:122`, whose old assertion required `while (result < 0 && errno == EINTR)`. The production helper was deliberately changed to the shared eight-retry `rc_io_retry_on_eintr()` policy; the same workflow's preceding modem identity/module and WAN status contracts passed.
- Updated the USB-printer checker to require the shared retry header/call, the eight-retry constant, absence of the old unbounded loop, and the new retry-exhaustion regression.
- b545 Process inventory #46225419572, USB storage #46225419580 and AI handoff #46225419613 PASS. Process lifecycle #46225419598 failed on a stale direct-`waitpid` assertion now corrected by c5. NVRAM #46225419614 and XY-C1 #46225419616 were still running at last poll.
- c5 WAN route #46225518658 and AI handoff #46225518630 PASS; Process lifecycle #46225518653 was still running. This commit's exact-head checks remain pending.
- No local checkout/toolchain is available; GNU89/ASan/UBSan and firmware validation are CI tasks, not claimed locally.

---

## 2026-11-29 — Update _eval and bridge M2U checker contracts after shared retry abstractions

- Exact a6 source SHA `a6f59a22826d43df57476368282f85ce764d2c72`: GPIO #46225301489 PASS and AI handoff #46225301434 PASS; Process #46225301553 FAIL at `scripts/check_process_lifecycle_integration.py:2978`. The check still called `eval_body.index("ret = waitpid(pid, &status, 0)")` after `_eval()` had been moved to `shutils_sync_waitpid_with_retry()`.
- Exact cc SHA `cc2749a477ff3ea79cae4459a7d525661f550554`: WAN route #46224789195 FAIL because `scripts/check_wan_vlan_setup.py` required direct `open(path, O_RDONLY)` and `read(fd, ...)` markers. The bridge M2U reader now calls the shared bounded `process_io_open_with_retry()` and `process_io_read()`.
- Updated the Process lifecycle checker to assert bounded helper use before signal-mask restoration, exact-PID adapter delegation and absence of direct unbounded wait. Updated the WAN checker to assert the shared bounded sysfs read and preserve the strict integer parse checks.
- b545 USB-printer child reaper Process run #46225419598 was queued at last observation. No test/CI result for b545 is claimed in this entry.

---

## 2026-11-29 — Bound USB printer failed-exec child reaping after EINTR storms

- `usb_printer_reap_failed_exec_child()` in `usb_printer_child_reap_policy.h` used an unbounded do/while loop around exact-child `waitpid()`. A sustained stream of unrelated signal interruptions could trap USB printer startup cleanup indefinitely.
- Replaced the open-ended retry with the shared `rc_io_retry_on_eintr()` budget (eight consecutive EINTR retries). The helper clears errno before each injected wait, preserves the caller errno on successful reaping, returns EINTR on retry exhaustion, and continues to preserve non-EINTR wait failures.
- Expanded the GNU89/ASan/UBSan regression: two interruptions then success with errno preservation, nine EINTR results then bounded EINTR failure, immediate ECHILD, invalid inputs, and a real fork/exit/reap test. Updated Process workflow source contract to require the shared retry policy and new test.
- Previous exact a6 runs #46225301434 (AI handoff), #46225301553 (Process) and #46225301489 (GPIO) were queued at the last poll; no results for them are claimed.
- No local checkout/toolchain is available. Exact-head Actions must run the compile/test and source contracts; firmware/hardware checks remain separate.

---

## 2026-11-29 — Normalize whitespace after _eval() wait-policy call in CI consumers

- Exact SHA `a411ba4eccf7f2040ee19b54f3bb99a3c5cd4d82`: Process #46225162530 and GPIO #46225162529 both reached their source-contract assertions and failed because the real `_eval()` call puts a line break after the opening parenthesis. The checker first compacted whitespace but then expected the argument to follow `(` with zero intervening spaces.
- Updated both contracts to assert the actual normalized spelling, retaining checks for the bounded policy, exact-PID adapter and removal of direct unbounded wait calls. AI handoff #46225162531 PASS on a411. On 6b, NVRAM #46224964489 PASS; XY-C1 #46224964528 remained in progress.
- This is a checker-only correction; no production C behavior changed. Exact-head Process and GPIO runs must validate the new assertions.

---

## 2026-11-29 — Update wait-policy CI consumers after bounded _eval() change

- Exact 6b SHA `6b651df590c8aedc2db59ddf5b1fbc9235a61add` produced Process lifecycle #46224964536 FAIL and GPIO lifecycle #46224964491 FAIL. The Process C GNU89/ASan/UBSan tests ran through the new synchronous-wait policy; its inline Python source contract chose the first `shutils_waitpid_call(` occurrence (the caller) rather than the function definition. The GPIO checker still expected the removed one-shot `waitpid(pid, &status, 0)` text.
- Corrected the Process workflow extractor to select the exact `static pid_t` adapter definition. Updated `scripts/check_gpio_btn_lifecycle.py` to assert the bounded retry helper, exact-PID adapter and `_eval()` integration rather than the obsolete direct-wait string.
- Exact 6b PASS: AI handoff #46224964526, HTTPD #46224964559, shared stdio #46224964561, process inventory #46224964574, legacy wrapper #46224964531, WAN DHCP #46224964640 and DNS Forwarder #46224964488. XY-C1 #46224964528 and NVRAM #46224964489 were still running at the last poll.
- No production source behavior changed in this checker correction. No local checkout/toolchain is available; exact-SHA Process/GPIO reruns must confirm both consumers.
- Next source slice after repair: inspect remaining direct child wait loops outside the now-bounded PID1, bridge sysfs and synchronous _eval() paths.

---

## 2026-11-29 — Bound synchronous _eval() exact-child wait interruptions

- `trunk/user/shared/src/shutils.c:_eval()` blocked SIGCHLD before fork, correctly waited for the exact child and restored the complete prior signal mask, but its `waitpid(pid, &status, 0)` loop retried EINTR without a bound. Unrelated signal delivery could keep a synchronous caller stuck indefinitely.
- Added injectable `shutils_sync_waitpid_with_retry()` to the existing sync-wait policy. It uses the shared eight-interruption budget; after exhaustion it returns EINTR so `_eval()` can restore the mask and return an error, leaving any pending SIGCHLD for PID 1's normal reaper.
- Added deterministic GNU89 regression for success after the full retry budget, exhaustion, immediate ECHILD, and invalid input. Added Process workflow source contract proving `_eval()` uses the policy and its adapter still calls exact-PID waitpid.
- cc exact Actions at the start of this slice: Process #46224789042 and XY-C1 #46224789044 IN_PROGRESS; process inventory #46224789069 and USB modem #46224789040 PASS. AI docs #46224789093 failed on missing cross-session mandate/active-task requirements; this handoff update restores them alongside the next source task.
- No local checkout/toolchain is available; CI must run the GNU89/ASan/UBSan test and integration contract on this commit. No L3/L4 claim is made.

---

## 2026-11-29 — Bound bridge-port sysfs open/read EINTR handling

- `brport_get_param_int()` in `trunk/user/shared/src/netutils.c` read bridge-port M2U sysfs parameters using one-shot `open()` and `read()`. An unrelated signal could turn either call into a false M2U configuration failure or rollback error.
- Switched the path to `process_io_open_with_retry(..., process_io_system_open, NULL)` and `process_io_read()`, reusing the shared eight-interruption bound. Existing close/error and strict integer parsing behavior is unchanged.
- Extended the GNU89/ASan/UBSan `process_inventory.c` regression with an injected read callback: retry success, retry-budget exhaustion, immediate EACCES failure, invalid callback and invalid buffer. Added a Process workflow source contract requiring production brport integration and test invocation.
- Exact 9ba Actions: Process #46224540418 PASS; HTTPD #46224540429 PASS; AI handoff #46224540416 failed because the rewritten handoff omitted the mandatory-checkpoint heading and sentence. This commit restores both exact required strings and contains the source fix. Earlier c12 NVRAM #46224233557 PASS; XY-C1 #46224233628 remained IN_PROGRESS at last observation.
- No local checkout/toolchain is available, so no local compile result is claimed. Exact-head Process/AI and XY-C1 validation are required for this commit; physical L4 remains NOT VERIFIED.

---

## 2026-11-29 — Fix exact-SHA PID1 source-contract assertion and roadmap hard-limit regression

- c12 exact-head runs #46224233474 (Process) and #46224233453 (AliyunDrive) both reached the same `scripts/check_dev_init_boot.py` assertion and failed because the production comparison is split across lines while the checker matched a single-line string. PID1 clock, dev_init shell and AliyunDrive lifecycle tests passed before the shared source-contract failure.
- AI handoff run #46224233491 independently reported `REFACTOR_ROADMAP.md` at 131,475 bytes, 403 above the 131,072-byte hard limit. Replaced the overlong PID1 matrix row with a bounded summary; details remain in the handoff and log.
- The checker now normalizes whitespace in the extracted reaper function before validating the retry-bound expression. No production behavior changed in this correction.
- Exact c12 successes: Process inventory #46224233500, PID1 mdev #46224233505, USB storage #46224233575, RC timezone #46224233597, DNS forwarder #46224233492, DNSMasq #46224233482, PID1 notifications #46224233514 and HTTPD security #46224233558.
- NVRAM audit #46224233557 and XY-C1 validation #46224233628 were still running at last observation. This correction commit must pass its own exact-SHA Actions; no L3/L4 result is claimed.

---

## 2026-11-29 — Bound PID 1 SIGCHLD reaper retries and preserve deferred wakeup

- Base main SHA: `0a32f951917af6e1ce07a25667ae972debc22f11`. Production defect: `catch_sig_reap()` called `pid1_signal_reap_available_children()`, whose `waitpid(-1, NULL, WNOHANG)` loop retried EINTR without a limit. A signal storm could monopolize PID 1 in asynchronous signal context.
- Added an eight-consecutive-EINTR budget. On exhaustion the signal-safe policy publishes `reap_pending`; PID 1's main loop treats it as a wake condition and retries the WNOHANG drain outside signal context, with a one-second delay if the retry is still interrupted. The flag retains the reap request, avoiding a lost SIGCHLD wakeup.
- Added GNU89-compatible policy regression cases for bounded exhaustion, deferred exact-child reaping, success after eight interruptions and errno preservation. Extended `scripts/check_dev_init_boot.py` to require the handler bound and main-loop handoff.
- Process workflow already compiles this test with GNU89/Werror/ASan/UBSan and executes the source contract; its push/pull filters already include the modified source, header, test and checker. No workflow-path edits were necessary.
- Tests: not executed locally (no repository checkout/toolchain in this environment); exact-head Process, inventory, NVRAM, AI docs and XY-C1 Actions are PENDING for THIS COMMIT. No L3/L4 result is claimed.
- Remaining risk: target MIPS/uClibc compilation and live signal-storm behavior require exact CI/firmware/hardware validation; next source review is the checked RC/shared-userland read and wait call sites recorded in `SESSION_HANDOFF.md`.

---

## 2026-11-29 — Detect LPRng printer open failures by negative descriptor

- Production defect: the ASUS `NET_CMD_ID_OPEN` path tested `fdPRN == 0` as its "failed to open printer port" condition. POSIX `open()` returns `-1` on failure, so a missing or inaccessible `/dev/usb/lp0` or `/dev/lp0` was allowed to continue through `ioctl(-1, LPGETSTATUS, ...)`; the zero-initialized status could then be interpreted as success and the client received ERR_SUCCESS.
- Changed the global descriptor sentinel to `-1` and the open failure condition to `fdPRN < 0`. Descriptor zero remains a valid successful open.
- Extended the LPRng source checker to extract the `NET_CMD_ID_OPEN` branch, require the negative-fd failure condition and reject the old `== 0` check.
- Parent checker repair SHA `de775e77814724bc87714ea8b4cae1952405b883`: LPRng #46223590828 PASS and AI docs #46223590830 PASS. The new runtime SHA needs fresh exact-head verification; no L3/L4 claim.

---

## 2026-11-29 — Fix LPRng READ source-checker branch extraction

- Exact-head LPRng run #46223436834 on `1c04f74c90df4bbbefcc7d57c7e733e767acd962` showed the child-reaper, bounded PID/raw-stream I/O and new READ-length C regression executables all PASS under GNU89/Werror/ASan/UBSan.
- The workflow then failed in the Python source contract because the new READ-branch extraction looked for a double-escaped newline sequence instead of an actual C source boundary. Replaced it with a branch-local `break;` anchor followed by the outer `free(para_buf);` boundary; the existing no-direct-index, validated-ParaLength and ioctl-bound assertions remain.
- On the same SHA, AI docs #46223436918 and Process inventory #46223436787 PASS; Process regression #46223436825, NVRAM #46223436768 and XY-C1 #46223436813 remained IN_PROGRESS at last observation. The checker repair requires fresh exact-head validation; no firmware/L4 result is inferred.

---

## 2026-11-29 — Validate ASUS MFP READ parameters before indexing

- Security/stability defect: the ASUS MFP `NET_CMD_ID_READ` branch dereferenced `para_buf[1]` and `para_buf[0]` without checking `pHdrCmd->ParaLength`. A zero-byte or one-byte command could cause a NULL/heap out-of-bounds read in a worker.
- The old length expression also shifted Linux `BYTE` values declared as signed `char`, misdecoding valid lengths when bit 7 was set.
- Added `lpd_decode_read_length()`: rejects NULL pointers and any parameter length other than two before indexing, decodes little-endian bytes as unsigned, and tests invalid lengths plus boundary values 128, 32767, 32768 and 65535.
- The READ handler rejects malformed requests before dereference and bounds impossible ioctl byte counts before writing a terminator. LPRng CI compiles the focused test with GNU89/Werror/ASan/UBSan, and the source contract checks the live handler integration.
- Parent source SHA `cdde8f662b1ca702956a13209a2670209a582515`: LPRng #46223068076, Process #46223068074, Process inventory #46223068110 and AI docs #46223068119 PASS; NVRAM #46223068025 and XY-C1 #46223068042 were IN_PROGRESS at the last check. The new source SHA needs fresh exact-head Actions; no L3/L4 claim.

---

## 2026-11-29 — Correct the parallel printer path used by LPRng raw printing

- `check_par_usb_prn()` switches `g_useUsb` to FALSE when the detected parallel-port status is nonzero. The corresponding `open_printer()` branch opened `"dev/lp0"` relative to the LPD working directory, so a configured standard parallel printer could fail to open in raw-print mode.
- Changed the path to the absolute Linux device node `"/dev/lp0"`. Extended the LPRng source contract to verify both USB and parallel device paths are absolute and reject the relative-path regression.
- Exact CI repair SHA `3c6ee1cfd70a4711fd4145b287179f8aaa62df81` had LPRng #46222813280 PASS, Process umbrella #46222813268 PASS and AI docs #46222813265 PASS. A docs-only child commit `32f095ae972543aca32db2f4725b9fef308960bb` then failed AI docs #46222970892 solely because the rewritten handoff omitted the required literal `one atomic main commit`; that literal is restored here. The new source SHA requires its own exact-head Actions. No L3/L4 claim.

---

## 2026-11-29 — Handoff checkpoint refresh

- Refreshed `SESSION_HANDOFF.md` from the live `main` ref and the workflow runs attached to the exact source SHA `3c6ee1cfd70a4711fd4145b287179f8aaa62df81`. The frozen backup ref was verified unchanged.
- Consolidated the LPRng SIGCHLD setup, bounded WNOHANG/PGP waits, nonblocking child-owned printer grace and exact-source verification boundary into one continuation checkpoint.
- Roadmap entry points to the handoff for current Actions status; no build or L4 status is inferred beyond exact reported runs.

## 2026-11-29 — Repair LPRng and Process umbrella CI integration contracts

- Exact-head Actions on `25d5dc292d90b701e380eaaae8aff3985d99351a` showed three concrete integration defects:
  - Process regression #46222557231 failed compiling `lpd_pidfile_policy.c` because the test now includes shared `process_io_retry_policy.h`, but the umbrella compile step omitted `-I trunk/user/shared/src`. The Process workflow already tracks the shared header in its path filters; only the compiler include directory was missing.
  - LPRng #46222557334 ran its C reaper and PID/raw-stream regression tests successfully, then the Python source contract raised IndexError because it split on an obsolete `/*set the fds*/` comment. The production source now uses a longer explanatory comment and a live listener guard; anchor the check to the listener guard after the ASUS listener is created.
  - AI docs #46222557272 rejected the handoff because it lacked the literal `The checkpoint is mandatory; a document edit is conditional.` contract; it also lacked the required `## Active task` section.
- The listener newline follow-up on subsequent main SHA `74a0307adedb7c30db318edba8f60b657b1bbf1d` changed only `lpd.c` and `dev_log.md`; its LPRng #46222676958 and AI-doc #46222676930 checks also failed at the same two checker/documentation gates. Process regression #46222676928 and inventory #46222676996 were still running at last observation; XY-C1 #46222676993 and NVRAM #46222677028 were IN_PROGRESS. Current CI repair requires fresh exact-head checks; no L3/L4 claim.

---

## 2026-11-29 — Preserve the LPRng printer status file newline

- Corrected the status-file write in the deferred child-reap callback so `PRN_CLIENT=""` ends with an actual newline escape, not a literal backslash followed by `n`. This preserves the original line-oriented status-file format.
- The source contract now guards the exact newline escape and rejects the accidentally double-escaped form.

## 2026-11-28 — Guard LPRng listener descriptors before FD_SET

- The main LPD accept loop also placed both LPR listener sockets into `fd_set` without checking `FD_SETSIZE`; optional raw-print listener setup had the same issue. A descriptor outside the representable range could corrupt the listener's stack/global fd_set before the newly hardened `waitsock()` was reached.
- Added startup validation for the LPR and optional raw-print listener descriptors. When raw printing is enabled, its fd is also included when computing `nfds`. Out-of-range descriptors fail startup with EINVAL before any `FD_SET`.
- Extended the LPRng source-contract checker to require both listener guards before the loop's descriptor-set initialization. Exact-head LPRng/Process/inventory/NVRAM/AI/XY-C1 verification pending; no L3/L4 claim.

---

## 2026-11-28 — Bound LPRng socket readiness and validate select descriptors

- Confirmed `waitsock()` passed caller-controlled socket descriptors directly to `FD_SET` without checking `FD_SETSIZE`; common libc FD_SET macros do not provide a safe bounds check. An out-of-range fd could write beyond the fd_set object. It also returned immediately on EINTR, and `RECV()` treated only timeout 0 as failure, proceeding to a potentially blocking `recv()` after a select error.
- Added pre-FD_SET validation for negative/out-of-range descriptors and invalid timeouts, with EINVAL on rejection. The select loop rebuilds fd_set/timeval per attempt and uses the shared eight-interruption budget for EINTR. `RECV()` now treats every non-ready result as failure and uses the bounded process read helper after readiness.
- Extended the LPRng source contract to require the FD_SETSIZE guard before FD_SET, bounded select retry, readiness error propagation and bounded socket reads. Exact-head LPRng/Process/inventory/NVRAM/AI/XY-C1 verification remains pending; no L3/L4 claim.

---

## 2026-11-28 — Bound LPRng raw-print stream I/O and propagate failures

- Production defect: active `copy_stream()` used raw socket `read()` and printer `write()`; EINTR could truncate a print stream, and write failures were returned as a positive byte count so `processReq_Raw()` could mistake a failed stream for success. A zero-byte printer write made no progress but could spin forever.
- Switched stream reads/writes to shared bounded `process_io_read()` / `process_io_write()`. A zero-byte write is now EIO; read, write and printer-readiness errors publish the error state and return -1. Partial writes advance the buffer as soon as bytes are accepted, before readiness polling, so a readiness timeout no longer causes those bytes to be resent; the final busy buffer is drained before the printer is marked ONLINE.
- Added fault-injected write-policy coverage for success after eight EINTRs, ninth-interruption exhaustion and immediate EIO, complementing existing read-policy cases. The LPRng source contract now requires both bounded helper call sites, zero-progress handling, and error propagation.
- This exact-source slice is committed while previous SHA `14ace89f8a688dae8b957f1ce3360c5390eecbe9` had LPRng #46222083638, Process #46222083660, inventory #46222083639, NVRAM #46222083637, AI docs #46222083631 and XY-C1 #46222083661 queued/pending at last observation. Current slice requires fresh exact-head verification; no L3/L4 claim.

---

## 2026-11-28 — Remove unsafe LPRng signal-handler exit and errno clobber

- Found two remaining signal-handler contract defects in active `lpd.c`: the SIGINT/SIGQUIT cleanup handler called libc `exit()`, which is not async-signal-safe and can deadlock if a signal interrupts stdio; the SIGUSR2 child-removal handler called async-signal-safe `kill()` but failed to restore the interrupted code's `errno`.
- Replaced handler-side `exit(0)` with `_exit(0)`, which is async-signal-safe and preserves the existing successful termination status. The SIGUSR2 handler now saves errno before checking/signalling the printer child and restores it before returning.
- Extended the LPRng source-contract checker to extract and validate the SIGINT/SIGQUIT and SIGUSR2 handlers, reject unsafe cleanup operations, and require errno preservation around the signal-safe kill call.
- This is an independent source/checker follow-up committed while the previous exact-head Actions were PENDING. On parent SHA `e14e01c17468c72533629d9d3f7ad6b633ce5310`, LPRng #46221955149, Process #46221955107, inventory #46221955105, NVRAM #46221955102, AI docs #46221955119 and XY-C1 #46221955109 were all IN_PROGRESS at last observation; each later source SHA requires its own exact-head result. No L3/L4 claim.

---

## 2026-11-28 — Bound legacy LPRng PID-file read interruptions

- Production defect: the compatibility fallback `read_lpd_pidfile_legacy()` used unbounded EINTR loops both while filling its fixed-size PID buffer and while checking for overflow. A sustained signal storm could indefinitely delay LPD startup even after the primary SIGCHLD handler was made signal-safe.
- Replaced both raw reads with the shared `process_io_read()` policy, which allows at most eight consecutive EINTR retries per syscall and propagates exhaustion as EINTR. Short-read accumulation, EOF handling, overflow detection, strict PID parsing and the no-follow/root-owned metadata checks remain unchanged.
- Extended the LPD PID parser regression with injected-read cases for success after eight interruptions, ninth-interruption exhaustion and immediate EIO propagation; the LPRng workflow now compiles/runs that regression under GNU89/Werror/ASan/UBSan and checks both production call sites.
- This follow-up is a source/test/workflow milestone on main; exact-head LPRng, Process, inventory, NVRAM, AI-doc and XY-C1 Actions are pending. The preceding a17d8 source SHA had LPRng/Process/inventory/AI PASS, with NVRAM and XY-C1 still in progress at last observation. No L3 result for this new source slice or physical L4 result is claimed.

---

## 2026-11-28 — Move LPRng SIGCHLD cleanup out of signal context

- Production defect: active `lpd.c::sig_child()` called `waitpid`, stdio, `sleep(10)` and printer-status routines from SIGCHLD context. Non-async-signal-safe stdio/NVRAM/status work could deadlock on libc locks and the long wait ran inside the signal handler.
- The handler now only preserves `errno` and sets a `volatile sig_atomic_t` notification. The main event loop atomically takes that flag with SIGCHLD briefly blocked, then reaps with an injectable WNOHANG policy capped at eight EINTR retries. Exhaustion re-arms the flag; a one-second select timeout bounds notification latency and retry pacing.
- Printer status-file writes, the legacy ten-second slow-printer grace and `check_prn_status()` now run in normal process context. The grace sleep resumes after intervening signals so its duration is retained.
- Added GNU89/Werror ASan/UBSan policy tests for multi-child drain, retry success/exhaustion, ECHILD, EIO and invalid callbacks, plus a source-level signal-handler safety contract. Local ASan/UBSan regression PASS; exact Process workflow and XY-C1 firmware checks pending.

## 2026-11-28 — Bound Ralink 802.1X authenticator startup-child reaping

- Production defect: both launcher failure branches in `trunk/user/802.1x/src/rtdot1x.c` retried blocking `waitpid(child_pid)` forever on EINTR after readiness failure. Signal storms could indefinitely block wireless-authenticator startup failure handling.
- Reused a callback-injectable policy in `auth_startup_handshake.h`, capped at eight consecutive EINTR retries. The launcher still kills the daemon child on readiness timeout/error, waits for that exact PID, preserves the original readiness errno for its diagnostic, and reports a reap failure rather than spinning indefinitely.
- Extended the existing GNU89/Werror/ASan/UBSan startup-handshake test with retry-budget, bounded-exhaustion, ECHILD, zero-result and missing-callback cases; strengthened the Process workflow's source contract to forbid raw waitpid calls inside main().
- Standalone GNU89/Werror+UBSan wait-policy test: PASS. Parent 02c821 Process inventory #46220138832, VPN #46220138868, NVRAM #46220138830 and AI docs #46220138814 PASS; Process regression #46220138816 failed because the PPPD checker matched a new forward declaration instead of the adapter definition (its selector is fixed in this slice). XY-C1 #46220138827 remains in Build. No physical-router L4 claim.

## 2026-11-29 — Bound PPPD synchronous script and connection waits

- Production defect: main.c::device_script() and synchronous run_program(..., wait=1) both used unbounded exact-child waitpid() EINTR loops, despite the same file already using the bounded PPPD wait policy for SIGCHLD reaping.
- Reused the existing eight-interruption pppd_waitpid_with_retry() adapter for both blocking call sites. Exact-child semantics, tracked-child cleanup, connection accounting and the existing fatal error path are preserved; retry exhaustion now fails instead of spinning indefinitely.
- Extended check_pppd_reap_wait.py to require both call sites to use the bounded helper and to permit a direct waitpid() only inside the single syscall adapter. Existing GNU89/Werror/ASan/UBSan wait-policy tests cover budget, exhaustion and non-EINTR errors.
- Parent e816 exact-source Process lifecycle regression and source inventory PASS; this additional source-contract slice requires new exact-head Process and XY-C1 verification. No full MIPS/uClibc build or router L4 claim until XY-C1 Build/TRX/artifact complete.

## 2026-11-29 — Bound PPPD PAP passprompt pipe I/O interruptions

- Production defect: `plugins/passprompt.c` retried parent-side password-pipe `read()` and blocking `waitpid(kid)` on EINTR without a retry limit. A sustained signal storm could hold PPP authentication in an unbounded retry loop.
- Reused PPPD's eight-interruption waitpid policy for the exact prompt child and added an injectable eight-interruption read policy. Both preserve ordinary/partial read and exit semantics; exhausted or non-EINTR failures remain fail-closed and the secret is not accepted unless the exact child exits successfully.
- Added GNU89/Werror/ASan/UBSan policy coverage for successful read after the retry budget, bounded exhaustion, EIO, EOF, missing callback and invalid buffer; expanded the passprompt source contract and exact Process/XY-C1 path filters.
- Local GNU89/`-Wall -Wextra -Werror` and UBSan regression PASS. Local ASan runtime did not start because of library ordering, but exact Process regression #46219613882 (including the ASan run) and XY-C1 Build/TRX/artifact #46219613874 PASS on e816 (L3); physical-router L4 is not claimed.

## 2026-11-29 — Preserve UQMI child reaping after waitpid EINTR

- Parent main SHA: 05eb9992d2b3e79212266807521ead9a3d17114e; frozen backup unchanged.
- Fixed `uloop_handle_processes()`: it cleared `do_sigchld` before the waitpid drain, then returned on EINTR. A competing signal could therefore consume the only reaper trigger and leave a child zombie/callback pending.
- Added an eight-interruption wait policy; exhaustion schedules a one-second uloop timeout which re-arms `do_sigchld`. This preserves bounded work per event-loop turn and avoids a tight retry spin.
- Added GNU89/Werror ASan/UBSan policy cases for normal retry, budget exhaustion, ECHILD, no ready child and invalid callback, plus source-contract and USB modem workflow integration.
- Exact-source USB WDM/NDIS #46218657303, Process inventory #46218657159, NVRAM #46218657172 and XY-C1 #46218657178 (Build/TRX/artifact) PASS; AI docs #46218797319 PASS on docs-only descendant bdcb90c. UQMI source L3 verified; physical L4 unverified.

---

## 2026-11-29 — Fail closed on PPPD passprompt child failures

- Parent main SHA: 61a8c7d857d1a22d1ca186b566b45c4aaaac5c57; frozen backup unchanged.
- Fixed the external PAP password prompt plugin's fail-open status handling: failed waitpid left the child status uninitialized but fell through to a successful hook result; signalled and nonzero-exit children were also accepted. The warning path accidentally read pppd's global status instead of the child wait status.
- The parent now retains and validates the exact waitpid return before inspecting status, requires WIFEXITED and WEXITSTATUS==0, and reports PAP failure for wait errors or unsuccessful child completion.
- Added GNU89/Werror ASan/UBSan policy cases for successful exit, nonzero exit, signal termination and failed wait; added a source contract and exact push/PR process-lifecycle workflow scopes.
- Local policy regression PASS. Exact-source Process/AI workflow and full MIPS plugin build remain pending; no L3/L4 claim.

---

## 2026-11-29 — Bound PPPD SIGCHLD reaper interruptions

- Parent main SHA: 30d502502fabcdaf1c6a3f639436d1818aa32206; frozen backup remains 72f4f157a084f8184b9597ca5bf334b8080e5807.
- Fixed a lost-reap trigger in pppd's mainline child reaper: after waitpid(-1, ..., WNOHANG) returns EINTR, the prior SIGCHLD flag had already been consumed, so no later signal was guaranteed to trigger another reap.
- Added a callback-tested waitpid policy with eight consecutive EINTR retries. When exhausted, the reaper defers a retry by one second and the timer re-arms got_sigchld, avoiding both an unbounded retry loop and a hot retry loop in the event loop.
- Added GNU89/Werror ASan/UBSan policy coverage for normal retry, exhaustion, ECHILD, no-ready-child and invalid callback; integrated a source contract and exact push/PR workflow path scope.
- Local policy regression PASS. Exact-source Process/AI and XY-C1 Build/TRX/artifact remain pending; no L3/L4 claim.

---

## 2026-11-29 — Bound Samba passdb child wait after EINTR storms

- Parent main SHA: 492b0d6eab7556d26e2b21de7bbe4948bcc0094a; frozen backup remains 72f4f157a084f8184b9597ca5bf334b8080e5807.
- Replaced the unbounded `waitpid(child, ..., 0)` EINTR loop in `samba_run_smbpasswd()` with a shared child-wait policy and production syscall adapters. The policy caps consecutive interruptions at the RC I/O retry budget.
- On exhaustion, it fences the exact child against SIGCHLD-handler reaping/PID reuse, kills only a confirmed-live child, reaps it before the caller's passdb transaction rollback, and restores the original signal mask. If masking fails, it avoids unsafe PID signalling and still collects the child before returning failure.
- Added a real fork/wait regression for below-budget retries, over-budget SIGKILL + mandatory reap, and ECHILD without signalling an unowned PID; added a source checker and Samba push/PR workflow integration.
- Local standalone GNU89/Werror ASan/UBSan child-wait policy regression: PASS. Exact-SHA Samba workflow, downstream checks and XY-C1 verification remain pending; no L3/L4 claim.

---

## 2026-11-28 — Bound shared shutils file and stdio EINTR retries

- Parent main SHA: e3d809c48323d70463f153896217eaeaf85d1968; frozen backup unchanged.
- Fixed three shared-userland I/O retry loops: `fd2str()` now delegates each chunk to bounded `process_io_read()`; `safe_fread()` and `safe_fwrite()` cap consecutive EINTR retries and reset only after positive byte/item progress. Each stdio attempt clears stream state and errno first so stale EINTR cannot be misclassified.
- Added a standalone GNU89/Werror ASan/UBSan retry-progress regression, a Python source contract for all three production call sites, and a push/PR workflow scoped to the changed source, helper, test and checker.
- OpenVPN PID-file fix passed VPN server lifecycle #46216461748 and client-secret #46216461712 on c6fb3cc. Its AI handoff check failed because the OpenVPN checkpoint omitted the literal `Before context exhaustion`; the follow-up e3d809c restores it and is pending exact-SHA AI validation. XY-C1 for bd3b88a #46215951921 remained in Build at last poll.
- New shared stdio workflow and same-SHA downstream checks are pending; no L3/L4 claim.

---

## 2026-11-28 — Restore explicit context-exhaustion checkpoint phrase

- Parent main SHA: c6fb3cc04acd43973808dd31bf3c1fbcf6c50738; frozen backup unchanged.
- Exact-head AI handoff job #46216461646 rejected the OpenVPN source commit's handoff because it lacked the exact required literal `Before context exhaustion`. The previous handoff run #46216328275 had passed with that phrase; replacing the handoff for the OpenVPN task had inadvertently omitted it.
- Restored the explicit checkpoint sentence under the cross-session execution mandate. Both exact rule literals are now present: `one atomic main commit` and `Before context exhaustion`. Handoff size: 2988 UTF-8 bytes (64 KiB limit).

---

## 2026-11-28 — Bound OpenVPN PID-file EINTR retries

- Parent main SHA: 19b296e452e56785191412057b9ec9ab8eb0bd68; frozen backup remains 72f4f157a084f8184b9597ca5bf334b8080e5807.
- Fixed two unbounded retry loops in `vpn_openvpn.c`: the process identity PID-file reader caps consecutive EINTR failures and resets only after positive progress; the OpenVPN server callback PID marker read shares the eight-retry budget. Exhaustion follows existing UNKNOWN/fail-closed paths and cannot signal or accept a stale daemon.
- Extended the VPN server lifecycle source contract and push/PR gates to run the shared GNU89/Werror ASan/UBSan retry-policy regression and assert both production integrations.
- AI handoff correction run #46216328275 was pending at last poll. Source bd3b88a had Storage/Samba/EAPOL/Process/Watchdog/Firewall/NVRAM and related gates PASS; XY-C1 #46215951921 was still building. New exact-SHA VPN, OpenVPN client-secret and firmware checks remain pending; no L3/L4 claim.

---

## 2026-11-28 — Satisfy exact cross-session atomic-commit handoff rule

- Parent main SHA: c2a5e6bcd819f80817d91aec033bf6534c411856; frozen backup remains 72f4f157a084f8184b9597ca5bf334b8080e5807.
- Exact AI handoff run #46216154511 failed because the checker requires the case-sensitive literal `one atomic main commit`; the handoff had the same words capitalized at sentence start. Corrected the normative sentence to include the exact lower-case phrase without weakening or changing the rule.
- Root handoff size: 4835 UTF-8 bytes (limit 65,536); roadmap: 130310 UTF-8 bytes (limit 131,072).
- Source verification on bd3b88a: Storage, Samba, EAPOL, Process, Process inventory, Watchdog, Firewall, USB modem, WAN DHCP, DNSMasq, Crond, HTTPD auth, WAN route, Router NVRAM update and NVRAM transaction audit passed. XY-C1 #46215951921 result is recorded below from the live poll.

---

## 2026-11-28 — Remove superseded queue duplicates and repair AI roadmap-size gate

- Parent main SHA: bd3b88adb872d5e46802ac3f303fe41aa90c31fe; frozen backup remains 72f4f157a084f8184b9597ca5bf334b8080e5807.
- Exact-head AI handoff #46215951881 failed because REFACTOR_ROADMAP.md reached 131,638 bytes, 566 bytes over the 131,072-byte hard cap. The preceding compact SESSION_HANDOFF was 4,083 characters; the remaining blocker was six duplicated/superseded P2 queue entries for the now-implemented shared EINTR work. Removed them and replaced them with one active follow-through item while preserving the historical verification ledger.
- On source SHA bd3b88a, Storage #46215951907 PASS (including the RWFS common_ex caller graph and shared bounded-I/O regression); Samba #46215951954 PASS; EAPOL #46215951915 PASS; Process lifecycle #46215951846 PASS; Process inventory #46215951896 PASS; Watchdog #46215951972 PASS; Firewall #46215951862 PASS; USB modem #46215951869 PASS; WAN DHCP #46215951946 PASS; DNSMasq #46215951839 PASS; Crond #46215951930 PASS; HTTPD auth #46215951859 PASS; WAN route #46215951838 PASS; Router NVRAM update #46215951858 PASS. NVRAM #46215951919 and XY-C1 #46215951921 were still running; same-SHA Build/TRX/artifact was not yet confirmed.
- Local shared retry-policy GNU89/Werror ASan/UBSan test: PASS. This follow-up changes only handoff/log/roadmap documentation; no production source changes.

---

## 2026-11-28 — Bound auth and RWFS Optware EINTR retry loops

- Parent main SHA: 2b64bb9889c7c9b5317177b47bc803abc669120e; frozen backup SHA: 72f4f157a084f8184b9597ca5bf334b8080e5807.
- Fixed unbounded consecutive EINTR loops in the LAN-auth private password-file writer and RWFS Optware worker wait, process-group reap, result read and three child result writes. The shared eight-interruption budget propagates repeated signal storms through existing cleanup/error paths instead of spinning indefinitely; successful group reaping resets the budget.
- Extended Storage, Samba and EAPOL push/PR contracts to verify production call sites and compile/run the shared GNU89/Werror ASan/UBSan retry regression.
- Repaired the prior exact-head AI handoff failure: SESSION_HANDOFF.md had reached 70,185 bytes against a 65,536-byte hard limit. Duplicate historical session snapshots are replaced with a concise active checkpoint; dated history remains in the canonical log archive.
- Parent #46215577271 AI handoff failed only on the byte limit; watchdog #46215577245, firewall #46215577286, process #46215577270/#46215577257, DNSMasq #46215577391, WAN DHCP #46215577280, FULLCONENAT #46215577248, HTTPD #46215577317/#46215577339, IPv6 #46215577387 and WAN route #46215577285 passed. Parent NVRAM #46215577373 and XY-C1 #46215577290 were pending at last poll. New exact-SHA checks are pending.

---

## 2026-11-29 — Bound watchdog and firewall procfs read retries

- Parent main SHA: d0aa030f1acc11075319cec298a302e35d380e8c; frozen backup SHA: 72f4f157a084f8184b9597ca5bf334b8080e5807.
- Found two remaining unbounded EINTR loops in critical procfs readers: watchdog process identity verification of /proc/<pid>/cmdline, and firewall rp_filter snapshot reads from /proc/sys/net/ipv4/conf/<ifname>/rp_filter.
- Reused the shared eight-consecutive-EINTR retry helper. Watchdog resets its budget only after positive read progress and sends exhaustion through its existing process-identity read-error path (so it does not infer a non-watchdog identity). Firewall returns the bounded read error to the existing rp_filter restore decision, keeping firewall changes fail-closed.
- Added both source paths to their dedicated push/PR gates, shared policy regression execution, and source-contract assertions. Exact-SHA watchdog/firewall, Storage, Process/AI/NVRAM and XY-C1 checks are pending.

---

## 2026-11-29 — Align USB exec-pipe checker with shared retry constant

- Parent main SHA: 93118619634bbaa24e2493bb5cc78e55c27aba39; frozen backup SHA: 72f4f157a084f8184b9597ca5bf334b8080e5807.
- The USB exec-pipe implementation now aliases its retry limit to RC_IO_MAX_EINTR_RETRIES, but the storage-hotplug checker still required the previous literal "8U" definition. Updated that exact-source assertion to require the shared alias; production code is unchanged.
- The same workflow now enforces that retry counters reset before each do-loop at both XUPnP fsync sites and persisted system-time open/read sites. The corrected call-site implementation was reviewed in the committed diff.
- Exact-SHA Actions for this checker-only correction are pending; no L3 claim.

---

## 2026-11-29 — Correct bounded-I/O counter placement before CI gate

- Parent main SHA: 24e053545156581a34911ccbd3cf7fae038dfe80; frozen backup SHA: 72f4f157a084f8184b9597ca5bf334b8080e5807.
- A post-commit diff inspection found the generic retry counter reset had been placed inside two XUPnP fsync do-loops and both persisted-time do-loops, which would have restarted the budget on every EINTR. The second XUPnP fsync loop also retained its old unlimited condition. Corrected the reset to occur once before each individual syscall loop, routed both fsyncs through the same bounded helper, and fixed loop indentation.
- Strengthened the storage-hotplug Python source contract to require reset-before-do ordering for both XUPnP fsyncs and persisted-time open/read. No L3 claim was made for the intermediate commit.
- The shared policy and USB exec-pipe C regressions passed locally, but exact-SHA Actions for the intermediate source are not a release gate; the corrected source now needs its own full Storage/Process/AI/NVRAM/XY-C1 validation.

---

## 2026-11-29 — Bound EINTR retries across RC configuration and result I/O

- Parent main SHA: af9aa6e453faed5cb3949b95428bd1aaa490bd89; frozen backup SHA: 72f4f157a084f8184b9597ca5bf334b8080e5807.
- Reused one eight-consecutive-EINTR retry policy in the USB printer exec handshake, then applied it to Samba's private smbpasswd input writer, both ends of the asynchronous Optware result pipe, both XUPnP staged-config fsyncs, and persisted system-time open/read. Progress resets the retry budget; persistent signal storms become caller-visible I/O failures, so staged publication aborts and queued hotplug work remains retryable.
- Added a GNU89/Werror ASan/UBSan policy regression for retry exhaustion, progress reset, non-EINTR reset and NULL handling. Local host run PASS: RC bounded EINTR retry policy: PASS. USB exec-pipe regression also passes against the shared helper.
- Exact parent validation: Storage hotplug #46214659219 PASS (including USB exec-pipe test and whole caller-graph source contract); AI handoff #46214659275 PASS; Process lifecycle #46214659335 PASS; Process inventory #46214659239 PASS; USB modem #46214659299 PASS. XY-C1 #46214659337 remained in Build, and NVRAM audit #46214659336 remained in progress at the last parent poll.
- This commit's exact-SHA Actions and XY-C1 Build/TRX/artifact are pending. No new firmware L3 or hardware L4 claim.

---

## 2026-11-29 — Bound USB printer exec-handshake EINTR retries

- Parent main SHA: 5b872acc7dd500a0d8646d05b5117907998d5f5b; frozen backup remains 72f4f157a084f8184b9597ca5bf334b8080e5807.
- The U2EC/LPRng exec-status pipe retried read() and write() on EINTR without a limit in both fork sides. Repeated signal interruptions could pin the RC hotplug/startup path indefinitely before readiness checks, rollback or event acknowledgement.
- Added an injectable exact-frame I/O policy with at most eight consecutive EINTR retries, consecutive-interruption reset after progress, correct partial-frame/EOF handling, zero-progress write rejection and preserved non-EINTR errors. Production U2EC/LPRng launcher now uses it for both ends of the close-on-exec pipe.
- Added GNU89/Werror ASan/UBSan regression cases for partial transfers, interrupted-then-success, persistent EINTR bounds, EOF, zero progress, invalid callbacks and error propagation. Local host compile/run PASS: USB printer exec-pipe bounded I/O policy: PASS.
- Wired the regression and both new paths into the storage-hotplug workflow's push/pull filters and source contract. Exact-SHA Actions and XY-C1 Build/TRX/artifact are pending; no firmware L3 or router L4 claim.

---

## 2026-11-29 — Align DNSMasq source contract with port-53 handoff

- Parent SHA: `3217d55eca4832dbc9b0a41089fb5648d00e99fc`; frozen backup SHA `72f4f157a084f8184b9597ca5bf334b8080e5807`.
- Exact DNSMasq lifecycle #46213839324 ran all six new port-53 handoff regressions successfully, then failed at the old source contract `stop.index("/sbin/restart_dhcpd")`. The source now dispatches through `smartdns_restart_dnsmasq()` and intentionally has different order for 53 vs non-53. Updated checker to validate both branches and restoration ordering; production files unchanged.
- Parent `3217d55`: AI docs #46213839342 and Process lifecycle #46213839260 PASS; Process inventory #46213839282, USB storage #46213839262 and XY-C1 #46213839328 in progress. New exact-SHA actions pending.
- Result: THIS COMMIT.

---

## 2026-11-29 — Avoid DNSMasq/SmartDNS port-53 bind collision on disable

- Parent SHA: `aa3a4aa9c81bef42aa3b103b68b893e3da6a852d`; frozen backup SHA `72f4f157a084f8184b9597ca5bf334b8080e5807`.
- SmartDNS disable previously removed DNSMasq's managed `port=0` directive and restarted DNSMasq before stopping the SmartDNS listener on port 53. The restart path checks daemon readiness, so DNSMasq could fail to bind while SmartDNS still held the socket.
- Port 53 now defers DNSMasq restart until SmartDNS is verified stopped; failed restart restores the prior daemon only if it was running and preserves saved state for retry. Non-53 keeps its existing availability-preserving order. Unknown process state fails closed.
- Added six shell regression cases; isolated local fixture PASS. Exact-SHA SmartDNS lifecycle/AI/XY-C1 runs pending. Parent `aa3a4aa` Storage, Process, AI and NVRAM checks PASS; its XY-C1 run #46213065707 was still in progress. Previous PID 1 clock commit `e38e64e` XY-C1 Build/TRX/artifact PASS.
- Result: THIS COMMIT.

---

## 2026-11-29 — Enforce USB root-port identity boundaries

- Parent SHA: `69521c463e6d7172dc4e07b2542e4412a34e5f0b`; frozen backup SHA `72f4f157a084f8184b9597ca5bf334b8080e5807`.
- Tightened port matching to require exact, dot-descendant, or interface-colon boundary after a configured root-port token. This prevents `1-10` and `1-11.*` from falsely matching configured root port `1-1`.
- Added near-prefix collision regression; standalone GNU89 `-Wall -Wextra -Werror` ASan/UBSan test PASS. Exact-SHA Actions pending for this follow-up; parent USB workflows were queued and parent clock XY-C1 remains in progress. No L3/L4 claim.
- Result: THIS COMMIT.

---

## 2026-11-29 — Preserve USB printer services on incomplete sysfs binding scans

- Parent SHA: `e38e64eb4cfe02bd9db1506cd50f056cf60dc8d4`; frozen backup SHA `72f4f157a084f8184b9597ca5bf334b8080e5807`.
- `usb_port_module_used()` conflated all sysfs `opendir()` failures with “unused” and ignored `readdir()`/ `closedir()` failures. During printer unplug, an unreadable/partial directory could therefore stop shared spoolers and acknowledge the event while another printer was still bound.
- Added a tri-state policy: complete match -> used; complete no match or ENOENT binding directory -> unused; other open/read/close/validation failures -> UNKNOWN. The deferred handler retains the event and defers spooler shutdown on UNKNOWN. Checked path construction/module component; restores errno after logging. Added nine injected GNU89 regressions. Local standalone ASan/UBSan host test PASS; exact-SHA Actions pending. No hardware L4 claim.
- Parent PID 1 clock fix `e38e64e`: exact Process lifecycle #46212574836 PASS including the clock policy test; AI docs #46212574803, USB storage #46212574805 and NVRAM #46212574712 PASS. XY-C1 Build run #46212574710 still IN_PROGRESS; no L3 claim.
- Result: THIS COMMIT.

---

## 2026-11-29 — Propagate PID 1 early clock initialization errors

- Parent SHA: `17a74d34249ac1f55f7f0ca3bf33a0dcf589962b`; frozen backup SHA `72f4f157a084f8184b9597ca5bf334b8080e5807`.
- `init_time()` ignored failures from `time()`, `localtime_r()`, `mktime()` and `stime()`; a failed localtime conversion could feed uninitialized `struct tm` data into `mktime()`, while a failed system-time write was silently ignored. Added an injectable checked clock policy, propagated its first error through PID 1's existing degraded-boot status, and preserved independent sysctl attempts/fatal prerequisite gates.
- Added GNU89 ASan/UBSan tests for valid RTC retention, fallback normalization, all failure boundaries, errno fallback, `time_t -1`, and invalid inputs. Updated Process workflow path filters/test step, source-contract checks, and XY-C1 path filter. Local execution NOT RUN (no checkout); exact-head Process/AI/XY-C1 Actions pending. No L3/L4 claim.
- Parent `17a74d3` AliDDNS commit's Process/AliDDNS/HTTPD/AI checks PASS; XY-C1 #46212314159 was IN_PROGRESS at handoff.
- Result: THIS COMMIT.

---

## 2026-11-29 — Propagate AliDDNS failure-state persistence errors

- Parent SHA: `6589ad6227bf9c845d272e1e4014953b56e46b57`; frozen backup SHA `72f4f157a084f8184b9597ca5bf334b8080e5807`.
- Replaced unchecked failure-state `nvram set aliddns_last_act=...` with the existing checked writer; logs storage errors and returns the exact NVRAM status. All six failed-update call sites now propagate the helper result.
- Added shell fault injection for lookup failure plus NVRAM status 37, and Python integration assertions for the checked failure-state writer and six caller return paths.
- Parent Process/AI handoff workflows #46212010518/#46212010540 passed. XY-C1 Build/TRX/artifact passed on separate production SHA `d0c76a0...`.
- Exact-head AliDDNS Actions pending; no router runtime claim.
- Result: THIS COMMIT.

---

## 2026-11-29 — Correct PPPoE checker regex escaping

- Parent SHA: `ecc229d305e0642e9ed79fcb09b581434fd4825e`; frozen backup SHA `72f4f157a084f8184b9597ca5bf334b8080e5807`.
- Review found the previous whitespace-tolerant regex was over-escaped in the Python raw string: it would match literal backslashes rather than line breaks/spaces. Replaced its doubled backslashes with normal regex escapes while preserving the exact two-argument readiness-call requirement. This changes only the checker; production C is unchanged.
- Parent exact-head Process #46211968570 and AI docs #46211968516 were IN_PROGRESS when this correction was prepared. Local tests NOT RUN (no checkout); exact-head verification is required.
- Result: THIS COMMIT.

---

## 2026-11-29 — Make PPPoE readiness contract formatting-independent

- Parent SHA: `4ef2e05477cd039f489e80241cdb103731b8be57`; frozen backup SHA `72f4f157a084f8184b9597ca5bf334b8080e5807`.
- Exact-head Process run #46211802387 failed only at the PPPoE integration assertion: production calls `pppoe_relay_confirm_started(start_status, launch_errno)` across two lines, but the checker required one-line formatting. Replaced literal matching with a whitespace-tolerant regex that still requires both arguments and the call terminator. The preceding process/lifecycle regressions passed; product C is unchanged.
- Exact-head AI docs #46211802360 PASS on the parent. XY-C1 production run #46211092445 PASS on source SHA `d0c76a0ee43526eea15d30021b109e054720ad77`, including firmware Build, TRX and artifact upload. This checker-only follow-up does not change firmware inputs; do not transfer L3 evidence to changed product sources. Local execution NOT RUN (no checkout); this fix awaits exact-head CI.
- Result: THIS COMMIT.

---

## 2026-11-29 — Restore Process integration and AI log gates

- Parent SHA: `775507fbeb3ea4e0ed45a8378a0906a5aeb35756`; frozen backup SHA `72f4f157a084f8184b9597ca5bf334b8080e5807`.
- Process workflow #46211253269 failed at one stale integration assertion: the checker expected a one-argument PPPoE readiness call, while production now passes both launch status and saved errno. Updated the assertion; preceding host scanner and lifecycle stages passed.
- AI documentation workflow #46211253289 found 235 dated root log entries. Archived the oldest 200 complete records in two chronological 100-record shards and retained the newest 35 records; this new checkpoint makes 36 root entries, within the 20–119 window. Original archived record contents are preserved verbatim.
- XY-C1 #46211092445 remained IN_PROGRESS on production SHA `d0c76a0...`; Build was running, TRX/artifact pending. No firmware result is inferred.
- Result: THIS COMMIT.

---

## 2026-11-29 10:10:00 CST (UTC+8) — Repair PPPoE rollback integration checker

- Parent SHA: `d0c76a0ee43526eea15d30021b109e054720ad77`; frozen backup SHA `72f4f157a084f8184b9597ca5bf334b8080e5807`.
- Exact-head Process lifecycle run #46211092408 failed only in `check_process_lifecycle_integration.py`: the checker expected the old one-argument PPPoE readiness function and obsolete `return wait_status;` branch. The new rollback policy binary and its source contract passed; all earlier scanner and lifecycle steps passed.
- Updated the checker to use the existing C-aware function extractor, match the new `(launch_status, launch_errno)` signature and assert the rollback callback/identity-safe stop path. Production source was not changed.
- Exact-parent Process inventory #46211092452, AI handoff #46211092456 and DNSMasq lifecycle #46211092407 passed. XY-C1 #46211092445 passed PPPoE-MWAN changed-input checks and remained in Build; TRX/artifact had not started.
- Exact-head rerun required. No local firmware or device claim.
- Result: THIS COMMIT.

---

## 2026-11-29 09:50:00 CST (UTC+8) — Roll back failed PPPoE relay launches safely

- Parent SHA: `c325c2eb310e529f812f35d9a4d63ec3cb4c40ad`; frozen backup SHA `72f4f157a084f8184b9597ca5bf334b8080e5807`.
- Parent Process inventory/lifecycle #46210700287 and AI handoff #46210700452 passed. The older XY-C1 run was still in progress; its result does not apply to this source change.
- `pppoe_relay_confirm_started()` previously skipped process discovery entirely when the launcher returned failure, and readiness scan/sleep failures could leave a detached relay alive. Added tri-state failed-start rollback: scan first; invoke identity-validating `kill_services()` only if RUNNING is positively observed; rescan and require ABSENT. UNKNOWN and residual RUNNING remain explicit cleanup failures; primary startup failure is preserved.
- Added injected GNU89 rollback state tests under ASan/UBSan and a production `net.c` source contract. The production file was already covered by both Process and XY-C1 path filters.
- No local target firmware build. Exact-head Process and XY-C1 Actions are the validation gates.
- Result: THIS COMMIT.

---

## 2026-11-29 09:34:00 CST (UTC+8) — Fix BusyBox procps source-checker NameError

- Parent SHA: `5d9d415dac0004d8d65ffe647703915e3640e400`. Process lifecycle run #46210508463 failed only at "Verify BusyBox procfs readers use bounded interrupted-open retries": the step referenced `function_body`, which was defined later in another Python step and thus not in this interpreter. The preceding BusyBox source/policy test passed.
- Defined the balanced-brace `function_body()` helper inside the failing step before both `procps_scan()` and `find_pid_by_name()` extraction. Kept all EINTR, directory EOF/error, cleanup and regression assertions unchanged.
- Workflow-only fix, exact-head validation pending.
- Result: THIS COMMIT.

---

## 2026-11-29 09:25:00 CST (UTC+8) — Retry interrupted BusyBox procfs directory reads

- Parent SHA: `91e45d261131fd527ae48393c8fc29acd37253b1`; frozen backup SHA `72f4f157a084f8184b9597ca5bf334b8080e5807`.
- Parent BusyBox procps open/read regression #46210353541 passed; Process lifecycle #46210353581 had its open/read policy test step pass. The parent Process inventory, documentation, NVRAM, storage and XY-C1 workflows were still in progress at last status check.
- BusyBox procps used raw `readdir()` for /proc and optional task directories. A signal-interrupted readdir could be mistaken for EOF, truncating the PID inventory. Added an eight-interruption retry wrapper, preserves terminal errno across scanner cleanup, and changed `find_pid_by_name()` to free/decline partial PID results when enumeration ends with an error. Added host ASan/UBSan fault-injection cases and exact workflow contracts/path filters.
- No local target build. Exact-head Process and XY-C1 validation pending.
- Result: THIS COMMIT.

---

## 2026-11-29 09:15:00 CST (UTC+8) — Retry interrupted BusyBox procfs opens

- Parent SHA: `18700320f2666fbc8e5c2b7699d0d272efc50a3a`; frozen backup SHA `72f4f157a084f8184b9597ca5bf334b8080e5807`.
- The preceding shared scanner open-retry commit had exact-head Process Actions running; predecessor firmware result was not yet available.
- BusyBox 1.24's separate procps scanner still used raw `open()` for each `/proc/PID/stat` even though its read helper already retries EINTR. This could transiently skip a live process in PID enumeration. Added bounded open retry to `procps_io_policy.h`, wired `procps.c`, and added ASan/UBSan injected retry, budget, errno and argument tests with push/PR path and integration assertions.
- No local target build. Exact-head process/XY-C1 validation pending.
- Result: THIS COMMIT.

---

## 2026-11-29 09:05:00 CST (UTC+8) — Retry interrupted procfs file opens

- Parent SHA: `030443d34c3de37cc07a897f6f86ed83eb3e67aa`; frozen backup SHA `72f4f157a084f8184b9597ca5bf334b8080e5807`.
- Parent exact-head Process, AI handoff, NVRAM and USB storage Actions passed. XY-C1 firmware validation remained in progress with the build step running; no TRX/artifact conclusion was available.
- `proc_default_read_file()` returned immediately when `open(path, O_RDONLY)` was interrupted by a signal, despite the process scanner otherwise using bounded EINTR retries. Added an eight-interruption open wrapper; successful retry, exhausted retry budget, non-EINTR errno preservation and invalid callback are covered by the GNU89 ASan/UBSan test binary.
- Full local compile was not run; the exact-head Process workflow is the build/test gate. Target firmware and hardware status are not yet known.
- Result: THIS COMMIT.

---

## 2026-11-29 08:50:00 CST (UTC+8) — Propagate procfs directory-close failures

- Parent SHA: `8b720dd5ee49e5c92f6bf3cd002838415d23feef`; frozen backup SHA `72f4f157a084f8184b9597ca5bf334b8080e5807`.
- Parent exact-head USB storage, USB modem identity, Process inventory and AI handoff Actions passed; XY-C1 firmware validation and NVRAM transaction audit were still running.
- The shared process inventory ignored `closedir()` failure because the injected directory-close operation returned void. Converted the callback to status-bearing; a failed close now returns UNKNOWN and discards the complete-snapshot result rather than silently publishing RUNNING/ABSENT. Added injected EIO and successful-close assertions and an exact-source workflow contract.
- Local compiler execution was not available in this tool session; the Process workflow compiles the production scanner plus fault-injection test as GNU89 with ASan/UBSan. Exact-head Actions pending.
- Result: THIS COMMIT.

---

## 2026-11-29 08:43:00 CST (UTC+8) — Fail closed on incomplete USB topology reads

- Parent SHA: `0f16ce624a885bc7a66577a1810cd966f90e2e23`; frozen backup SHA `72f4f157a084f8184b9597ca5bf334b8080e5807`.
- Parent exact-head checks: IAPP #46208560761 PASS, AI handoff #46208560804 PASS, Process inventory #46208560756 PASS, NVRAM transaction audit #46208560736 PASS. Older XY-C1 firmware #46208422743 was IN_PROGRESS for source SHA `5acc453...`, not this upcoming commit.
- Fixed `get_usb_info()` so read error, full-buffer unterminated record, malloc failure, or fclose failure discards and frees the entire partial list; the API now returns NULL with a failure errno instead of publishing an incomplete topology.
- Added `usb_inventory_snapshot_is_complete()` and a GNU89 regression that accepts only all-zero status and rejects each individual failure/negative status. The standalone test compiled and passed locally under ASan/UBSan with leak detection. Wired it into `storage-hotplug-stability.yml` and added source integration assertions. Full libdisk/XY-C1 build not run locally.
- Exact-head CI for the resulting commit pending.
- Result: THIS COMMIT.

---

## 2026-11-29 08:37:00 CST (UTC+8) — Add cyclic FT hash-chain boundedness test

- Parent SHA: `5acc4530ecb025d4cd318a1d7075ad17a6e503d4`. Parent results: IAPP #46208422805 PASS (both host/source-contract and XY-C1 optional target compile), AI docs #46208422767 PASS, Process inventory #46208422747 PASS; XY-C1 firmware #46208422743, NVRAM #46208422741 and Process fail-closed #46208422762 were running at last poll.
- Added a cycle fixture for the actual `ft_client_hash_policy.h` helpers. A two-node cycle must cause append and missing-node unlink to return false after the capacity bound and leave the cyclic links untouched. The checker requires this regression, and the already-wired IAPP GNU89 ASan/UBSan run executes it.
- Test/checker/docs-only; no production source change. Exact-head CI pending.
- Result: THIS COMMIT.

---

## 2026-11-29 08:36:00 CST (UTC+8) — Fail closed when the IAPP FT client cache cannot record a station

- Parent SHA: `dfd9ae2477c432df16ff88047b7d0b3f936fb429`. Exact QMI checks on `dfd9ae2...`: USB #46207711529 PASS, AI handoff #46207711526 PASS. IAPP source-identical baseline `a3d886a...`: IAPP lifecycle #46169864077 PASS (host regression/source contract and optional XY-C1 MIPS compile); XY-C1 firmware #46169863881 PASS.
- Corrected both `FT_KDP_SIG_FT_ASSOCIATION` and `FT_KDP_SIG_FT_REASSOCIATION`: a NULL `mt_iapp_ft_client_insert()` result now aborts before ADD/MOVE transmission or L2 update. This prevents peer-visible roaming state from being published without local station-to-radio identity.
- Added `tests/ft_client_hash_policy.c` and wired its GNU89 ASan/UBSan execution into the IAPP lifecycle suite. The Python source contract requires both null checks to precede all notification side effects. Local execution is NOT RUN; exact-head Actions are pending.
- Result: THIS COMMIT.

---

## 2026-11-29 08:35:00 CST (UTC+8) — Fix QMI checker extraction scope

- Parent SHA: `f21ac401d0f48ab22eaaefd0e36636e2269dcf12`. Exact-head USB run `#46207571317` failed in the final source-contract step with `NameError: name 'qmi_control_function' is not defined`; AI handoff run `#46207571331` passed. The GNU89 modem identity/metadata test binary, including all newly added QMI filesystem tests, had passed earlier in the same failed job.
- Root cause: `qmi_control_function` was extracted in a separate workflow step, so it was not in the failing step's Python namespace. This fix extracts the dispatcher body and calculates its local start offset in the correct step before asserting marker-absence and owner-removal ordering.
- Workflow-only change; no product or test source changed. Exact-head rerun required.
- Result: THIS COMMIT.

---

## 2026-11-29 08:34:00 CST (UTC+8) — Fix QMI owner-reservation checker NameError

- Parent SHA: `31631a7f8120d8afd61da94d43c44f85b8ce6b52`. USB modem Actions `#46207458057` failed at the final Python source-contract assertion with `NameError: name 'qmi_control' is not defined`. All preceding compile/run steps, including the GNU89 modem identity/metadata regression binary containing the new QMI filesystem cases, passed. Parent exact-head run statuses: AI handoff documentation contract#46207458047=success; Process lifecycle inventory - 31631a7f8120d8afd61da94d43c44f85b8ce6b52#46207458039=success; USB modem WDM/NDIS physical identity stability#46207458057=failure; XY-C1 Firmware Validation#46207458133=in_progress; NVRAM transaction boundary audit#46207458194=in_progress; HTTPD Authentication and Security Regression#46207458046=success.
- Corrected the source checker to use its existing `qmi_control_function` extraction variable in both owner-reservation assertions. This is a workflow-only defect; production and C test sources are unchanged.
- New exact-head USB / AI / XY-C1 Actions required for verification.
- Result: THIS COMMIT.

---

## 2026-11-29 08:33:00 CST (UTC+8) — Test ambiguous QMI start rollback identity retention

- Parent SHA: `f955244fbba32ba8ef076048cd118ccae4c8d6f7`. Exact-head Actions before this slice: XY-C1 Firmware Validation#46207361169=in_progress; NVRAM transaction boundary audit#46207361139=in_progress; AI handoff documentation contract#46207361187=success; USB modem WDM/NDIS physical identity stability#46207361164=success; Process lifecycle inventory - f955244fbba32ba8ef076048cd118ccae4c8d6f7#46207361123=success; HTTPD Authentication and Security Regression#46207361142=success.
- Added a filesystem-backed pending-PDH test using the production atomic pending-marker publisher and secure status reader. It proves a failed ambiguous start requires a stop using the same persisted WDS CID; a failed rollback preserves the pending marker and physical owner for retry.
- Extended the USB workflow source contract to enforce pending publication before `uqmi --start-network`, ambiguity detection before rollback, and owner retirement only after positive absence of both recovery markers.
- No product source changed. Local test is NOT RUN; exact-head GitHub Actions are the verification gate. No hardware L4 claim.
- Result: THIS COMMIT.

---

## 2026-11-29 08:32:00 CST (UTC+8) — Test interleaved WDM ADD/REMOVE owner arbitration

- Parent SHA: `1a2439af8ebe6d5a76dfccd7cae0924e492407df`. Exact-head run statuses at the time of this slice: NVRAM transaction boundary audit#46207183471=in_progress; USB modem WDM/NDIS physical identity stability#46207183499=success; AI handoff documentation contract#46207183505=success; Process lifecycle inventory - 1a2439af8ebe6d5a76dfccd7cae0924e492407df#46207183485=success; HTTPD Authentication and Security Regression#46207183487=success; XY-C1 Firmware Validation#46207183474=success.
- Added a real-filesystem two-device QMI interleaving regression to `tests/modem_node_file.c`: same-owner ADD/REMOVE with active PDH does not erase the CID, foreign ADD/REMOVE cannot clear the first device's state, and exact-owner REMOVE can clean the CID only after PDH absence and then retire the owner after positive two-marker absence.
- Extended the USB workflow's source contract to verify this test is registered and that the production WDM path re-reads both recovery markers before owner removal. No production code changes. Local test execution is NOT RUN; Actions are the verification gate.
- Result: THIS COMMIT.

---

## 2026-11-29 08:31:00 CST (UTC+8) — Add QMI stop teardown retry-state regression

- Parent SHA: `0484a170307ced6e1ba7dbc775d44525fe0217a0`. Parent exact-head checks: AI handoff documentation contract#46206768767=success; Process lifecycle inventory - 0484a170307ced6e1ba7dbc775d44525fe0217a0#46206767958=success; USB modem WDM/NDIS physical identity stability#46206768037=success; HTTPD Authentication and Security Regression#46206768002=success; XY-C1 Firmware Validation#46206768172=success; NVRAM transaction boundary audit#46206768115=success.
- Added a filesystem-backed GNU89 regression in `tests/modem_node_file.c` using the production QMI status-file reader and owner-file helper. It proves stop/PDH/CID cleanup failures preserve the persisted CID and physical owner for retry, that a surviving marker prevents owner retirement, and that complete marker absence permits cleanup.
- Extended `.github/workflows/usb-modem-identity-stability.yml` to execute the regression and assert the production teardown ordering. Product source behavior is unchanged; local test execution is NOT RUN because no repository checkout is available.
- Result: THIS COMMIT.

---

## 2026-11-29 08:30:54 CST (UTC+8) — Test global QMI flock blocking across processes

- Parent SHA: `d0a9ab1ba74fd62ab877595dccc447da80115b47`. The previous commit `d0a9ab1...` adds a filesystem-level two-modem owner-preflight regression; its exact Actions must be inspected independently.
- Added a fork/pipe/poll GNU89 regression around `modem_qmi_session_lock_acquire()`: while the parent holds the actual lock, the child confirms nonblocking flock contention, emits a marker and blocks; only after parent release can it emit the acquired marker. The workflow contract verifies both child flock attempts and the registered test invocation.
- No local host test, firmware build, TRX or hardware result is claimed. Exact-head Actions for this lock test are pending.
- Result: THIS COMMIT.

---

## 2026-11-29 08:28:28 CST (UTC+8) — Add executable two-device QMI owner preflight regression

- Parent SHA: `5b8b88ec4b7635b9fac0dfbbbeb9a5855898212a`. Exact USB #46206333013 PASS and AI #46206332987 PASS on this SHA after the escaped-newline contract repair.
- Extended `tests/modem_node_file.c` to exercise the real persisted QMI owner file against the WAN owner-preflight policy for two physical USB identities. Active CID/PDH state rejects the non-owner, ownerless legacy markers fail closed, unreadable/malformed owner metadata is rejected, and a new modem can claim only after both global markers are absent. The USB Python source contract checks that the executable regression is registered.
- XY-C1 #46205901306 remains IN_PROGRESS at its ancestor SHA `37ea1d4...`; no L3/TRX/artifact result is claimed. This test update has not yet run on Actions; no local test is claimed.
- Result: THIS COMMIT.

---

## 2026-11-29 08:25:32 CST (UTC+8) — Fix Python newline escapes in USB QMI source contract

- Parent SHA: `76cacdab09b051b67e380be809a6334d58adf5d7`. USB #46206136901 failed source-contract step 32 with `ValueError: substring not found`; the preceding 31 regression/source-contract steps passed. The two helper-boundary strings contained doubled backslash-n sequences, making Python search for literal characters rather than the newline in the C definitions.
- Replaced the doubled escapes with single Python newline escapes in both boundary searches; no production source or test behavior changed.
- Exact `76cacda...`: USB #46206136901 FAIL at the malformed boundary lookup; AI #46206136814 PASS. XY-C1 #46205901306 on `37ea1d4...` remains IN_PROGRESS at `Build XY-C1` after all 37 preparatory steps passed; TRX and artifact stages are pending. Process inventory #46205901253 PASS on the same ancestor SHA.
- This checker repair is awaiting exact-head Actions. No L3/L4 claim.
- Result: THIS COMMIT.

---

## 2026-11-29 08:23:02 CST (UTC+8) — Update USB WDM workflow contract for extracted QMI stop

- Parent SHA: `d364dd36951d7ea0cf36b8159384af02bc473557`. USB #46206018725 failed step 32 after 31 prior regression/source-contract steps passed. The remaining assertion sliced the stop logic out of the public `qmi_control_network()`, although it was moved to `qmi_control_network_stop_locked()`.
- Updated workflow assertions to check public lock/identity/owner/start ordering separately and keep the exact WDS CID, PDH cleanup and release-order checks bound to the locked stop helper.
- At the time of repair: AI #46206018655 PASS; parent source `37ea1d4...` Process inventory #46205901253 PASS, XY-C1 #46205901306 in actual build after 37 earlier steps passed, AI #46205901269 and Firewall #46205901268 PASS. USB #46205901285 failed at a different private-credential source checker; fixed in the parent of this task but the new SHA still needs verification.
- No L3 artifact result or physical L4 result is asserted here.
- Result: THIS COMMIT.

---

## 2026-11-29 08:21:36 CST (UTC+8) — Update QMI credential checker for lock-held stop helper

- Parent SHA: `37ea1d49a8bb70c488b23bd385cd987d06f2b6b6`. USB run #46205901285 failed at the private-credentials source checker after the parser, staging integration and sanitizer regressions passed. The failing assertion looked for PDH cleanup inside the public QMI dispatcher even though the stop body was extracted into `qmi_control_network_stop_locked()`; a second stale assertion expected recursive public-dispatcher rollback, which is no longer safe under flock.
- Updated the checker to validate global lock/identity/owner/start sequencing in the public dispatcher, and validate exact WDS CID, stop-network, PDH cleanup and release ordering in the locked stop helper. Rollback assertion now requires reuse of the already-locked stop function.
- On `37ea1d4...`: AI #46205901269 PASS, Firewall #46205901268 PASS, USB #46205901285 FAIL at the stale checker, Process #46205901253 and XY-C1 #46205901306 IN_PROGRESS. No target firmware build result yet.
- Result: THIS COMMIT.

---

## 2026-11-29 08:20:09 CST (UTC+8) — Align WAN/QMI source checker with lock-held stop helper

- Parent SHA: `4c08212e4d175157793415619ed5fd533c85da38`. USB workflow #46205754332 failed at `scripts/check_modem_wan_start_status.py:1637` after all 13 GNU89 tests and the new WDM owner/lock source contract passed; AI handoff #46205754326 passed. The checker still expected the persisted-CID stop implementation inside the public dispatcher, while it now lives in `qmi_control_network_stop_locked()`.
- Updated source checks to validate public lock/identity/owner/start ordering and non-recursive rollback against the dispatcher, and validate persisted WDS CID, PDH, stop-network and final owner cleanup in the lock-held stop function.
- Ancestor `06436d8...` HTTPD #46205642725 and NVRAM #46205642870 passed; Process #46205642794 and XY-C1 #46205642768 failed at the same stale assertion. No target build was reached. This fix's exact-head checks are pending.
- Result: THIS COMMIT.

---

## 2026-11-29 08:18:15 CST (UTC+8) — Fix stale WDM source-contract count

- Parent main SHA: `06436d802b1cb783d30d7e38c2736d07147a1ceb`. USB workflow #46205642776 failed after all C unit/regression steps passed; embedded Python line 262 mapped to an inherited assertion requiring at least three direct calls to `modem_node_file_remove(MODEM_NODE_DIR, device_name)`. New WDM code intentionally centralizes all remove/failure paths at one shared label, leaving one call site.
- Corrected that contract to require the single shared cleanup call and removed a duplicate status-header assertion. Production code is unchanged and no regression assertion was relaxed.
- This follow-up commit's exact-head USB/HTTPD/XY-C1/NVRAM/Process/AI checks are pending. No target build or hardware test claimed.
- Result: THIS COMMIT.

---

## 2026-11-29 08:16:43 CST (UTC+8) — Serialize QMI sessions by persisted physical USB owner

- Parent main SHA: `d3e1b38a883c5d1801ae4ba2d37dc8bad3496d03`. Predecessor exact SHA `d3e1b38a883c5d1801ae4ba2d37dc8bad3496d03` had USB modem #46205371155 PASS, Process #46205371182 PASS and AI handoff #46205371158 PASS; HTTPD #46205371146, XY-C1 #46205371152 and NVRAM #46205371178 were pending.
- Wired persisted USB portid+devnum ownership and a stable global flock into QMI start/stop and WDM add/remove. Owner metadata is written before WDS CID allocation; preflight checks the owner against CID/PDH state under lock; rollback reuses an already-locked stop implementation.
- Stop retains ownership until stop-network, PDH removal, exact WDS CID release, CID removal and final confirmation that both markers are absent. WDM ADD never clears a CID; exact-owner REMOVE may reconcile a CID only after PDH is confirmed absent. Lock opens are nonblocking/no-follow and reject unsafe inode types.
- Added GNU89 policy tests and exact USB workflow source-order contracts. This commit's exact-head CI is pending; no local test, target firmware or hardware validation claimed.
- Result: THIS COMMIT.

---

## 2026-11-28 — Test QMI lock-file object validation

- Extended the GNU89 modem metadata regression to reject a symlink lock path, a FIFO lock path and a hard-linked regular lock file. The tests verify symlink targets are not opened or changed and that non-regular/multi-link objects fail closed.
- The existing mutual-exclusion test still confirms a second descriptor cannot take the flock until the first lock is released. Exact-SHA USB workflow will compile and run the expanded regression.
- Current implementation status and previous SHA-specific validation remain in the sections below.

## 2026-11-29 08:06:32 CST (UTC+8) — Restore mandatory pre-exhaustion handoff wording

- Base main SHA: `d7d481ccbc00b127bb4587319cf71d2fb0addfb1`. Exact-source USB modem #46204639861 PASS and HTTPD security #46204639838 PASS, confirming the corrected GNU89 and metadata source-contract regressions. AI handoff contract #46204639828 failed only because the handoff omitted its required literal phrase `Before context exhaustion`.
- Restored the mandatory wording under the existing cross-session execution section; no source code or source-test behavior changed.
- The next AI documentation-only exact-SHA run must pass. Production-source checks passed on `d7d481ccbc00b127bb4587319cf71d2fb0addfb1`; no new target firmware build is required for this documentation-only correction.
- Result: THIS COMMIT.

---

## 2026-11-29 08:04:33 CST (UTC+8) — Repair exact-head USB identity validation contracts

- Base main SHA: `aa794c2dfc38d7374e83fef98e74861920d1f725`. Exact push run USB modem #46204447831 failed in the embedded Python contract before completion because `metadata_reader` had 20 spaces of indentation inside a 10-space block (`IndentationError`, stdin line 187). The same SHA's HTTPD security run #46204447827 passed its preceding 21 steps and failed the shared USB metadata contract at the stale assertion `devnum >= 1 && devnum <= 127`; the production validator now correctly expresses the equivalent fail-closed rejection as `devnum < 1 || devnum > 127`.
- Corrected the USB workflow indentation. Updated the HTTPD contract to verify the new exclusive 1..127 bound and retain checks for the 1..63 ASCII port-id alphabet, accepted punctuation and slash rejection. No production-source behavior or test assertion was weakened.
- Parent exact-SHA results: USB #46204447831 FAIL (Python indentation only; C identity test passed); HTTPD #46204447827 FAIL (stale source assertion after all earlier steps passed, including USB metadata C regression); AI handoff #46204447807 PASS; Process inventory #46204447834 PASS; NVRAM #46204447798 and XY-C1 #46204447835 were IN_PROGRESS at last check. This follow-up's Actions are pending; no local host test or target build is claimed.
- The QMI owner and lock helper remains unwired into production `qmi_control_network()` and `mdev_wdm_main()`. Integrate only after exact-head helper/contract checks pass.
- Result: THIS COMMIT.

---

## 2026-11-28 — Reject unsafe USB port-id values in shared identity policy

- Exact-SHA USB modem #46203889090 and HTTPD security #46203888993 both failed because the owner-file writer accepted `invalid/port`. The common USB identity predicate checked only non-empty string + devnum range, while the metadata parser independently enforced a restricted port-id alphabet.
- Tightened `modem_node_usb_identity_is_valid()` to require 1–63 ASCII alphanumeric, hyphen, dot or underscore characters. Added regression cases for slash, newline, embedded space and 64-character values; the preexisting owner-file test now verifies that a rejected overwrite leaves the last good owner unchanged.
- Moved the persistent QMI lock pathname into the protected `/tmp/modem` metadata directory and made owner-file removal idempotent when the record is already absent. Added exact workflow checks and ensured the owner header is a trigger path for both push and pull-request events.
- No production QMI owner integration yet. Exact-SHA USB/HTTPD/AI results are pending.

---

## 2026-11-28 — Add QMI owner-state policy, metadata helpers and process lock

- Added fail-closed QMI owner preflight: any non-ENOENT CID or PDH state requires a valid persisted physical portid/devnum owner. Ownerless legacy state fails with EIO; owner mismatch fails with EXDEV; unreadable owner state propagates the error.
- Added `modem_qmi_owner_file.h` for atomically reading/writing/removing the root-managed owner record and for a persistent, no-follow flock lock. The lock file is never unlinked.
- Extended GNU89 regressions to cover marker combinations, missing/invalid/mismatched owners, owner-file round-trip and lock mutual exclusion. USB workflow now compiles the updated tests and checks the helper contract.
- Parent `9033c2119f54912dfe086be1cbb73f7164979fef`: USB identity #46203570250 PASS and AI handoff #46203570275 PASS. Production QMI start/stop and WDM paths remain to be wired; this commit alone does not enforce ownership.

---

## 2026-11-28 — Repair metadata-reader checker and mandatory handoff heading

- USB modem identity #46203448122 reached the final source-contract check and failed because the assertion searched for `port_id_out[0]` in the reader instead of the parser. The reader clears `port_id[0]`; the parser clears `port_id_out[0]`. Updated the checker to verify both at their actual function scopes.
- HTTPD security #46203448130 passed on parent `afedb747d747a4af9fbc5a3b8fdf9a2a3a9a6a42`.
- AI handoff #46203448112 failed because a prior rewrite replaced the protocol's required literal `## Current repository state` with `## Current implementation`. Restored the required heading while preserving content.
- Parent XY-C1 #46203448285, NVRAM #46203448152 and Process inventory #46203448173 were still in progress; follow-up exact-SHA results pending.

---

## 2026-11-28 — Fix GNU89 unused-function failures in complete modem identity reader

- Exact-SHA USB modem run #46203358202 and HTTPD security run #46203358165 both failed while compiling `modem_node_file.h` under `-Werror`: the old internal `modem_node_file_parse_devnum()` adapter became unused after the hardened `modem_node_file_read_identity()` took over parsing.
- Removed the unused adapter and its stale embedded source-checker assertion. Kept the legacy externally used `modem_node_file_read_devnum()` API, which delegates to the shared identity reader. The checker still inspects the actual parser and reader.
- Parent AI handoff #46203358119 PASS; XY-C1 #46203358214 and Process inventory #46203358186 were still in progress. Follow-up exact-SHA validations pending.

---

## 2026-11-28 — Expose complete USB modem identity from protected metadata

- Added `modem_node_file_read_identity()` to return validated USB `portid` and `devnum` together from the existing root-managed metadata record. It keeps the hardened pinned-parent, O_NOFOLLOW, O_NONBLOCK, owner/mode/link-count and bounded-read checks.
- The parser now builds results in local variables and publishes outputs only after all required fields validate; failures clear both outputs. The old `modem_node_file_read_devnum()` remains as a compatibility wrapper.
- Expanded `tests/modem_node_file.c` for exact port identity, short caller buffers, malformed duplicate fields and zeroed outputs; updated the USB workflow's embedded source-contract checks.
- Parent `ba019d481b1a65e25c8fc27cf8b624d4af462cd6`: Networkmap #46203154505, AI handoff #46203154548, Process inventory #46203154515 PASS; NVRAM #46203154507 and XY-C1 #46203154551 were in progress. Exact-SHA USB check pending.

---

## 2026-11-28 — Reject non-contiguous Networkmap subnet masks

- `inet_aton()` accepts dotted IPv4 masks with discontiguous one-bits (such as `255.0.255.0`). The Networkmap scanner uses the inverse mask to derive its scan range, so the accepted string could produce an invalid scan/subnet boundary.
- Added `networkmap_arp_netmask_is_contiguous()` and a check in `nmap_init()` before timeout setup or scan state is used. The GNU89 ARP policy regression covers valid /0, /16, /24, /31, /32 masks and rejects non-contiguous masks.
- Parent SHA `35f567046d162e56070b35b693bc39aa2151a139`: Networkmap workflow #46202900747, AI #46202900743 and Process inventory #46202900738 PASS; XY-C1 #46202900749 and NVRAM #46202900756 were in progress at last poll. Exact-SHA result for this follow-up is pending.

---

## 2026-11-28 — Reject non-unicast router MAC in Networkmap

- Networkmap LAN-init source/contract run #46202731092 passed on parent SHA `6ecd48605f0141f9100086b7179136c1eb456c81`; AI handoff #46202731104 and Process inventory #46202731099 also passed.
- Hardened `nmap_init()` to require the parsed local LAN MAC to pass the existing nonzero/unicast validator; a zero, multicast or broadcast NVRAM MAC can no longer become the source/destination identity for the ARP scanner. The GNU89 policy test already covers these invalid MAC classes, and the checker now asserts the initialization call site uses the predicate.
- Exact-SHA checks for this follow-up are pending. NVRAM #46202731135 and XY-C1 #46202731080 remained in progress on the parent; the older `74fa07c1...` firmware L3 result applies only to that SHA.

---

## 2026-11-28 — Fail closed on invalid Networkmap LAN initialization

- `nmap_init()` previously fell through after invalid/missing `lan_hwaddr`, `lan_ipaddr_t` or `lan_netmask_t`; the only return value was SO_RCVTIMEO setup, so a valid setsockopt masked the configuration failure and allowed the daemon to proceed with zero/stale LAN identity.
- Added an explicit triad validation policy returning EINVAL unless the hardware address, IPv4 address and netmask all parse successfully. Startup and later refreshes now propagate init failure; refresh performs the check before clearing the existing static-IP snapshot and only rebuilds the large-subnet ARP cache after a valid reset.
- Added GNU89 test cases for each missing/invalid field, and strengthened `check_networkmap_signals.py` source-order assertions. The existing Networkmap workflow already filters all touched paths, so no workflow edit was needed.
- Parent `ef1dbda593f386e386503b751485b52049e689ed` exact-SHA QMI/Process/AI/NVRAM/HTTPD/USB-storage checks were PASS. XY-C1 #46202474660 was still at Build when polled; no same-SHA L3 is claimed. Older SHA `74fa07c1c98a633660a453e15d4a6b40ee233606` is confirmed L3 via #46201627592 (Build/TRX/artifact PASS, artifact #15285754424). Networkmap exact-SHA result is pending.

---

## 2026-11-28 — Preserve QMI WDS CID while packet-data state may exist

- `mdev_wdm_main()` previously removed `/tmp/qmi-client-id` for every WDM add and remove event. When `/tmp/qmi-handle` was valid, pending, malformed or unreadable, that discarded the only persisted WDS CID capable of stopping the corresponding session; QMI stop preflight then rejected the PDH-only state with `EIO`.
- Added a fail-closed cleanup gate: read the PDH marker with the hardened status-file reader and clear the CID only when the read returns `ENOENT`. Preserve the CID for every present or uncertain PDH state.
- Added policy regressions for absent, present, malformed and unreadable PDH status, and tightened the USB modem workflow source contract to require the read/gate ordering before CID unlink. Updated the P1 roadmap row and handoff.
- This protects exact-session stop authority but does not yet encode physical USB owner identity; stale-PDH cleanup after a different modem replaces the old device remains a separate follow-up. Exact-SHA USB modem Actions pending; no device runtime claim.

---

