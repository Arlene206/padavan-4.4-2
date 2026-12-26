# Cross-session execution mandate

Continue on live `main` as the same autonomous developer. Recover the repository state once, then implement concrete defects. Every logical slice is one atomic main commit: create all required blobs, one complete Git tree and one commit, then update `main` with `expected_sha` and `force=false`. Pending Actions do not block independent work. Never force-push, mutate the frozen backup, create development branches or PRs, publish partial multi-file changes, ask what to do next, or claim unobserved results.

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`; authorized development target: `main`.
- Latest source checkpoint before this handoff commit: `0e1b7bc4e5f6697c7a665b87214b1a09a52e08de`.
- Frozen archive: `backup/pre-plugin-overhaul-2026-11-14` at `72f4f157a084f8184b9597ca5bf334b8080e5807`; do not modify, recreate, delete, rename or develop from it.
- Preserve Linux 4.4, MIPS/uClibc, GNU89 and BusyBox ash compatibility. No full firmware build/TRX artifact or physical-router L4 validation is claimed.

## Active task

Removable Optware and MTD/RWFS runtime firewall revocation are asynchronous. Protected-listener callbacks queue work instead of executing user-controlled stop hooks in PID 1. Removable-storage teardown runs reverse-order hooks via `opt-revoke.sh` under the shared Optware lifecycle lock, leaves `/opt` mounted, and uses a private child process group, control/result pipes, a 30-second deadline and a three-attempt bounded retry budget. Reauthorization must not restore `usb_opt_start` until stop completion is confirmed. Mount inventory errors are fail-closed.

The removable revoke policy header and GNU89 C regression exercise start gates, deadlines, process-group ownership, retry/resume, authorization polling, and interrupted-`waitpid` handling. The storage revoke finish path now preserves the worker PID, process-group anchor and descriptors when the ownership-check `waitpid(WNOHANG)` is interrupted; it schedules a safe retry rather than clearing state and abandoning a possibly live process group. The poller reference in `services_stor.c` is explicitly guarded by `USE_STORAGE`, so storage-disabled target configurations do not acquire an unresolved reference.

The POSIX shell revoke wrapper now treats lifecycle-lock release failure as an unsuccessful revoke. The Process and USB hotplug source contracts select C definitions after prototypes rather than matching forward declarations. BusyBox awk compatibility is preserved by avoiding `next` in a `BEGIN` action.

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
- No full target firmware build, TRX artifact verification, or physical-router test is established here.

## Exact first action for the next GPT

Fetch live `main` and recheck exact-SHA Actions for `0e1b7bc4e5f6697c7a665b87214b1a09a52e08de` (and any newer main head). Resolve any failing job from its logs. Confirm the latest Process/Storage workflow compile-and-run policy step, the BusyBox ash parse of `opt-revoke.sh`, and a storage-disabled configuration compile after the `USE_STORAGE` guard. Then continue with the next concrete production-source defect; do not repeat completed startup recovery or broad audits.

## Before context exhaustion

Compare live main, exact-SHA Actions, production-source baseline, validation limits and the next task. Update this handoff only when resumable facts materially change.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional.
