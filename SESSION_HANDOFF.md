# Cross-session execution mandate

Continue on live `main` as the same autonomous developer. Recover the repository state once, then implement concrete defects. Every logical slice is one atomic main commit: create all required blobs, one complete Git tree and one commit, then update `main` with `expected_sha` and `force=false`. Pending Actions do not block independent work. Never force-push, mutate the frozen backup, create development branches or PRs, publish partial multi-file changes, ask what to do next, or claim unobserved results.

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`; authorized development target: `main`.
- Parent main SHA for this RWFS worker declaration repair: `b20885d0e43b91f64b555eac4f9e009ef15b8d47`; MTD/RWFS worker implementation originated in `05d4d0ce69d3f8739328b2b8cedaca0a592085a7`. Fetch live main before later writes.
- Frozen archive: `backup/pre-plugin-overhaul-2026-11-14` at `72f4f157a084f8184b9597ca5bf334b8080e5807`; do not modify, recreate, delete, rename or develop from it.
- Preserve Linux 4.4, MIPS/uClibc, GNU89 and BusyBox ash compatibility. No full firmware build/TRX artifact or physical-router L4 validation is claimed.

## Active task

Removable Optware and MTD/RWFS runtime firewall revocation are asynchronous. Protected-listener callbacks queue work instead of executing user-controlled stop hooks in PID 1. Removable-storage teardown runs reverse-order hooks via `opt-revoke.sh` under the shared Optware lifecycle lock, leaves `/opt` mounted, and uses a private child process group, control/result pipes, a 30-second deadline and a three-attempt bounded retry budget. Reauthorization must not restore `usb_opt_start` until stop completion is confirmed. Mount inventory errors are fail-closed.

The removable revoke policy header and GNU89 C regression exercise start gates, deadlines, process-group ownership, retry/resume, authorization polling, and interrupted-`waitpid` handling. The storage revoke finish path now preserves the worker PID, process-group anchor and descriptors when the ownership-check `waitpid(WNOHANG)` is interrupted; it schedules a safe retry rather than clearing state and abandoning a possibly live process group. The poller reference in `services_stor.c` is explicitly guarded by `USE_STORAGE`, so storage-disabled target configurations do not acquire an unresolved reference.

The MTD/RWFS revoke path now uses the same deferred-worker principle: PID 1 retires any old startup worker, launches `opt-revoke.sh` in a distinct private worker, checks the hook result, and confirms process-group retirement before clearing revoke state. The lifecycle policy has negative hook-failure/worker-stop cases, and `rwfs_optware_start_worker(revoke_mode)` separates normal mount from revoke execution. A follow-up shell regression verifies that the revoke wrapper does not hide lifecycle-lock release failures.

The POSIX shell revoke wrapper propagates lifecycle-lock release failures. The USB hotplug C function locator and RWFS startup checker have been corrected. The next exact-head Process/USB validation exposed a real header namespace collision: both removable and MTD Optware policy headers declared `storage_optware_revoke_resume_allowed()` with different argument lists, and the shared revoke-policy test includes both headers. The MTD-only helper is now separately named `storage_optware_mtd_revoke_resume_allowed()`; removable policy keeps its four-argument name. The one-byte result decoder is `static inline` because the revoke-only translation unit includes the common policy header but does not itself call that decoder. Both changes preserve GNU89 compatibility.

## Verification boundary

- Exact source SHA queried: `0e1b7bc4e5f6697c7a665b87214b1a09a52e08de`.
- Exact-SHA push Actions returned `21` workflow run(s), with `19` PASS, `1` queued/in-progress, and `1` FAIL:
- Firewall Startup Stability Regression (`51937482157`): success
- USB modem WDM/NDIS physical identity stability (`51937482210`): success
- Transmission executable identity lifecycle regression (`51937482001`): success
- Storage application checked enable snapshot regression (`51937482361`): success
- IPv6 service-type checked-read regression (`51937482033`): success
- AP/router mode checked-consumer regression (`51937482138`): success
- Firefly configuration credential and INI safety regression (`51937482040`): success
- libdisk share-list output safety (`51937482004`): success
- vsftpd configuration publication stability regression (`51937482239`): success
- Aria2 executable identity lifecycle regression (`51937482162`): success
- shared POSIX file-lock regression (`51937482038`): success
- Storage daemon stop errno regression (`51937481999`): success
- XY-C1 Firmware Validation (`51937482364`): in_progress
- Samba share configuration stability regression (`51937482152`): success
- NFS daemon start and reload lifecycle regression (`51937482085`): success
- Process lifecycle inventory - 0e1b7bc4e5f6697c7a665b87214b1a09a52e08de (`51937482035`): success
- MiniDLNA configuration snapshot and INI safety regression (`51937482179`): success
- HTTPD Authentication and Security Regression (`51937482077`): success
- Process inventory and lifecycle fail-closed regression (`51937482043`): success
- NVRAM transaction boundary audit (`51937482065`): success
- USB storage hotplug stability regression (`51937482169`): failure
- The removable Optware policy C test is wired into the Process and Storage Hotplug regression workflows with GNU89, `-Wall -Wextra -Werror`, and AddressSanitizer/UndefinedBehaviorSanitizer. Do not claim the latest version passed until the exact-SHA run reports success.
- The earlier exact-parent USB hotplug run `51937482169` failed only at its final source-contract step because the locator passed `storage_optware_start_result_read(void)\\n{` into `function_body()`; that helper searches for the opening brace after the signature. All prior steps in that job passed.
- XY-C1 exact-source run `51938137058` failed at `Verify RWFS mount and Optware readiness integration`: `scripts/check_rwfs_mount_integration.py` still asserted the obsolete no-argument call `rwfs_optware_start_worker()`. The production worker now takes `revoke_mode`; normal startup correctly calls `rwfs_optware_start_worker(0)`, while revocation uses `(1)`. The checker has been updated to assert the mode-aware declaration and normal-start argument. The firmware build/TRX steps were skipped after this checker failure.
- Follow-on production commit `05d4d0ce69d3f8739328b2b8cedaca0a592085a7` adds the MTD/RWFS revoke worker; XY-C1 run `51938137058` is IN_PROGRESS on that exact source SHA. Its USB hotplug run `51938137096` was cancelled after a newer commit.
- Parent SHA `86d4f988705b5cd4ebc916cf9bc6d7e340cc9062`: USB hotplug `51938159233` was IN_PROGRESS at last observation; Process fail-closed `51938159221` queued; Process lifecycle `51938159214` pending; Transmission `51938159323`, HTTPD `51938159227` queued; Aria2 `51938159195` IN_PROGRESS. The locator correction on descendant `89d84df8696fc78621c1f08e8cdbc2d4290e4b68` is intended to resolve its stale assertion.
- Latest exact-head USB hotplug run after that correction: `51938347701` IN_PROGRESS at last observation. Exact-head Actions for the current RWFS integration-check fix are pending.
- Exact-head Actions for the checker correction commit (hotplug, workflow YAML validator, AI handoff docs and workflow-size guard) are pending. Do not carry parent results forward.
- Parent exact-head Process run `51938476977` failed in step `Compile and run removable Optware runtime-revocation policy regression`. Compiler diagnostics confirmed a conflicting two-argument MTD and four-argument removable `storage_optware_revoke_resume_allowed()` declaration, followed by invalid arity calls; `storage_optware_start_decode_result` also triggered `-Wunused-function` under `-Werror` when the shared header was included but that helper was not called. The current commit separates the names and makes the decoder `static inline`. Exact XY-C1 run `51938476913` on parent `2b47cace218b269e06a08c34d58855ae8bd10165` completed successfully at its checker stages, but `Build XY-C1`, TRX verification and artifact upload were skipped because that parent commit changed only tests/checkers and documentation; this is not L3 evidence.
- Exact-head XY-C1 run `51938476913` was IN_PROGRESS at the time of this update; no result is carried forward. Exact-head Process policy run `51938476977` failure is confirmed and its cause is fixed in this commit; no PASS is claimed until its descendant exact-SHA rerun completes.
- Exact-head USB hotplug on SHA `89d84df8696fc78621c1f08e8cdbc2d4290e4b68`, run `51938347701`, also failed compiling the same shared revoke-policy test, proving this is shared by Process and storage test workflows.
- Inspection of `common_ex.c` found a second production defect introduced with the MTD retry worker: its definition begins with two consecutive `int` return-type tokens (`int\nint\nretry_rwfs_optware(void)`), which is invalid C and was previously masked by the earlier XY checker failure. The duplicate token is removed and `check_rwfs_mount_integration.py` now pins a single `int` declaration so it cannot regress.
- No full target firmware build, TRX artifact verification, or physical-router test is established here.

## Exact first action for the next GPT

Fetch live `main` and inspect exact-SHA Process, USB hotplug, XY-C1 and AI handoff checks for both the policy namespace fix and the RWFS worker declaration repair. Confirm the removable policy C regression compiles under GNU89 `-Wall -Wextra -Werror` with ASan/UBSan, the MTD two-argument policy test still passes, and the source checker accepts exactly one `int retry_rwfs_optware(void)` definition. The XY-C1 build/TRX/artifact steps must run on a production-source SHA before claiming L3. Then continue the roadmap P1 RC/PID 1 startup-result propagation audit.

## Before context exhaustion

Compare live main, exact-SHA Actions, production-source baseline, validation limits and the next task. Update this handoff only when resumable facts materially change.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional.
