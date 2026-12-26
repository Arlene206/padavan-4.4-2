# Cross-session execution mandate

Continue on live `main` as the same autonomous developer. Recover the repository state once, then implement concrete defects. Every logical slice is one atomic main commit: create all required blobs, one complete Git tree and one commit, then update `main` with `expected_sha` and `force=false`. Pending Actions do not block independent work. Never force-push, mutate the frozen backup, create development branches or PRs, publish partial multi-file changes, ask what to do next, or claim unobserved results.

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`; authorized development target: `main`.
- Parent main SHA for this checker correction: `86d4f988705b5cd4ebc916cf9bc6d7e340cc9062`; latest production-source change is `05d4d0ce69d3f8739328b2b8cedaca0a592085a7` (MTD/RWFS deferred revoke worker). Fetch live main before later writes.
- Frozen archive: `backup/pre-plugin-overhaul-2026-11-14` at `72f4f157a084f8184b9597ca5bf334b8080e5807`; do not modify, recreate, delete, rename or develop from it.
- Preserve Linux 4.4, MIPS/uClibc, GNU89 and BusyBox ash compatibility. No full firmware build/TRX artifact or physical-router L4 validation is claimed.

## Active task

Removable Optware and MTD/RWFS runtime firewall revocation are asynchronous. Protected-listener callbacks queue work instead of executing user-controlled stop hooks in PID 1. Removable-storage teardown runs reverse-order hooks via `opt-revoke.sh` under the shared Optware lifecycle lock, leaves `/opt` mounted, and uses a private child process group, control/result pipes, a 30-second deadline and a three-attempt bounded retry budget. Reauthorization must not restore `usb_opt_start` until stop completion is confirmed. Mount inventory errors are fail-closed.

The removable revoke policy header and GNU89 C regression exercise start gates, deadlines, process-group ownership, retry/resume, authorization polling, and interrupted-`waitpid` handling. The storage revoke finish path now preserves the worker PID, process-group anchor and descriptors when the ownership-check `waitpid(WNOHANG)` is interrupted; it schedules a safe retry rather than clearing state and abandoning a possibly live process group. The poller reference in `services_stor.c` is explicitly guarded by `USE_STORAGE`, so storage-disabled target configurations do not acquire an unresolved reference.

The MTD/RWFS revoke path now uses the same deferred-worker principle: PID 1 retires any old startup worker, launches `opt-revoke.sh` in a distinct private worker, checks the hook result, and confirms process-group retirement before clearing revoke state. The lifecycle policy has negative hook-failure/worker-stop cases, and `rwfs_optware_start_worker(revoke_mode)` separates normal mount from revoke execution. A follow-up shell regression verifies that the revoke wrapper does not hide lifecycle-lock release failures.

The POSIX shell revoke wrapper now treats lifecycle-lock release failure as an unsuccessful revoke, with a shell regression for both failed and successful releases. The Process source checker selects C definitions after prototypes. The USB hotplug workflow still had one brace-bearing locator for `storage_optware_start_result_read()`: its `function_body()` helper searches for `{` after the supplied signature, so the locator must exclude the brace. The correction is checker-only; the production definition follows its prototype and retains bounded EINTR-safe reads. BusyBox awk compatibility is preserved by avoiding `next` in a `BEGIN` action.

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
- Follow-on production commit `05d4d0ce69d3f8739328b2b8cedaca0a592085a7` adds the MTD/RWFS revoke worker; XY-C1 run `51938137058` is IN_PROGRESS on that exact source SHA. Its USB hotplug run `51938137096` was cancelled after a newer commit.
- Current parent SHA `86d4f988705b5cd4ebc916cf9bc6d7e340cc9062`: USB hotplug `51938159233` is IN_PROGRESS; Process fail-closed `51938159221` is queued; Process lifecycle `51938159214` is pending; Transmission `51938159323`, HTTPD `51938159227` are queued; Aria2 `51938159195` is IN_PROGRESS. The brace-bearing locator remains in that parent workflow, so do not infer success from in-progress runs.
- Exact-head Actions for the checker correction commit (hotplug, workflow YAML validator, AI handoff docs and workflow-size guard) are pending. Do not carry parent results forward.
- No full target firmware build, TRX artifact verification, or physical-router test is established here.

## Exact first action for the next GPT

Fetch live `main` and inspect the checker-correction SHA's exact-head USB hotplug run, storage-workflow YAML validator, AI handoff documentation contract and workflow-size guard. Resolve any failure from its own logs. Recheck XY-C1 run `51938137058` only against source SHA `05d4d0ce69d3f8739328b2b8cedaca0a592085a7`; do not treat this workflow-only correction as firmware L3 evidence. Once the locator step is green, continue the roadmap's P1 RC/PID 1 startup-result propagation audit with a concrete caller-backed defect and regression; do not repeat completed startup recovery or broad audits.

## Before context exhaustion

Compare live main, exact-SHA Actions, production-source baseline, validation limits and the next task. Update this handoff only when resumable facts materially change.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional.
