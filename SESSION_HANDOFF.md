# Cross-session execution mandate

Continue on live `main` as the same autonomous developer. Recover repository state once, then implement concrete defects. Each logical task is one atomic main commit: create all required blobs, one complete Git tree and one commit, then update `main` with `expected_sha` and `force=false`. Pending Actions do not block independent work. Never force-push, mutate the frozen backup, create development branches or PRs, publish partial multi-file changes, ask what to do next, or claim unobserved results.

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`; authorized development target: `main`.
- Main SHA at checkpoint: `01c1867520395dc12300a87196f06d11d794f37e`.
- Latest commit message: `test(storage): fix RWFS retry declaration regex`.
- Frozen archive: `backup/pre-plugin-overhaul-2026-11-14` at `72f4f157a084f8184b9597ca5bf334b8080e5807`; never modify, recreate, delete, rename or develop from it.
- Compatibility baseline: Linux 4.4, MIPS/uClibc, GNU89 and BusyBox ash.
- No full target firmware build, TRX artifact verification or physical-router L4 result is claimed.

## Current implementation checkpoint

Removable Optware and MTD/RWFS runtime firewall revocation use asynchronous deferred work; protected-listener callbacks do not synchronously execute user-controlled stop hooks in PID 1. Removable-storage teardown runs reverse-order hooks through `opt-revoke.sh` under the shared lifecycle lock and leaves `/opt` mounted. It uses control/result pipes, a private child process group established before child release, a 30-second deadline and a bounded three-attempt retry policy. Direct-child ownership is checked before group signalling to avoid signalling a reused PGID.

Reauthorization must not restore `usb_opt_start` until stop completion is confirmed. Mount inventory UNKNOWN, unreadable, empty, malformed or duplicate results fail closed. The revoke shell wrapper propagates lifecycle-lock release failures.

The removable revoke finish path preserves worker PID/process-group state on interrupted `waitpid(WNOHANG)`; the poller caches a consumed terminal result byte across those retries, clears it only after worker retirement, resets cache on fresh launch, and fails closed if the result descriptor is missing. Worker-launch failure retains bounded retry backoff. The poller is protected by `#if defined (USE_STORAGE)`.

GNU89 C policy tests cover revoke start gates, deadline boundaries, group-signal ownership, retry budget, reauthorization resume gate, authorization polling, and wait interruption. POSIX shell tests cover lifecycle-lock release propagation. Process and USB workflow source locators are prototype-aware. BusyBox awk compatibility is preserved by avoiding `next` inside a `BEGIN` action.

## Exact-SHA Actions status

The following state was queried for exact main SHA `01c1867520395dc12300a87196f06d11d794f37e`:
- Workflows returned: `3`.
- Workflow conclusions: `0` PASS, `0` FAIL, `3` queued/in progress.
- HTTPD Authentication and Security Regression (`51939247701`): in_progress; jobs in_progress/none=1; https://github.com/Arlene206/padavan-4.4-2/actions/runs/51939247701
- Process inventory and lifecycle fail-closed regression (`51939247709`): in_progress; jobs in_progress/none=1; https://github.com/Arlene206/padavan-4.4-2/actions/runs/51939247709
- XY-C1 Firmware Validation (`51939247606`): in_progress; jobs in_progress/none=1; https://github.com/Arlene206/padavan-4.4-2/actions/runs/51939247606

No completed failed job was returned in this exact-SHA audit.

No cancelled job was returned in this exact-SHA audit.

Cancelled job reruns were requested individually where possible; a rerun request is not a PASS. Recheck the final rerun result before making a success claim. The current revision's policy C compile/run, BusyBox ash parse of `opt-revoke.sh`, and lock-release regression count as passed only when their exact-SHA Actions steps succeed.

## Exact first action for the next GPT

Fetch live `main` and confirm exact-SHA Actions for `01c1867520395dc12300a87196f06d11d794f37e` or any newer head. Resolve each failed job from its own log; poll pending independent jobs without blocking other work. Confirm the Storage Hotplug policy C compile/run, BusyBox ash parse of `opt-revoke.sh`, lifecycle-lock release-failure regression, and a storage-disabled configuration compile after the `USE_STORAGE` guard. Then audit MTD/RWFS revoke completion in `common_ex.c` for the same consumed-result and `waitpid(EINTR)` retention invariant, add regression coverage for any confirmed gap, and continue implementation.

## Before context exhaustion

Compare live main, exact-SHA Actions, source/test state and validation limits. Update this handoff only when resumable facts materially change.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional.
