<!-- CURRENT_SESSION_SNAPSHOT_BEGIN -->
## Latest verified session snapshot — 2026-12-26

- Main code HEAD at refresh: `bba1834ae0a0bdbdef61d1268ec5dcc39345ad15` — docs: refresh cross-session development handoff
- Backup `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`
- Actions queried for this exact main SHA:
- AI handoff documentation contract: completed/failure; run 51939464506; undefined

### Completed code work
- Removable Optware revoke retry/authorization polling; tri-state, fail-closed `/proc/mounts` inventory with shell fixtures.
- MTD/RWFS firewall revocation runs `/usr/bin/opt-revoke.sh` in the retained asynchronous worker; hook result and worker-group retirement are required before clearing pending revoke state or resuming startup.
- MTD revoke policy regression tests cover hook failure and worker-retirement failure; source/workflow checks follow the explicit worker mode.
- Fixed the XY-C1 checker whitespace regex in `scripts/check_rwfs_mount_integration.py` after the earlier exact-SHA cross-build check exposed the over-escaped expression.
- No local MIPS firmware build was run. Treat GitHub Actions as the build/test authority.

### First task for the next session
1. Resolve any non-PASS run listed above for this exact SHA; the process lifecycle and XY-C1 cross-build checks are especially relevant to the RWFS worker and declaration checker.
2. Once exact-SHA CI is green, inspect RWFS child-result read/worker-group retirement edge cases and add a focused regression before changing implementation.
3. Continue the next concrete P1 in `REFACTOR_ROADMAP.md`. Keep commits atomic and update `main` only with `expected_sha` and `force:false`.

<!-- CURRENT_SESSION_SNAPSHOT_END -->

# Session continuation — 2026-12-26

## Verified repository state

- Code HEAD before this handoff-only commit: `f615cf607a26600ffd648c9ed2751fc920079659`
- HEAD commit: docs(dev): checkpoint Optware revoke CI and handoff state
- Backup branch `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`
- Actions queried for the exact code HEAD above (push event):
802.1x event-loop, descriptor and RADIUS safety: completed/success (run 51939367028)
AI handoff documentation contract: completed/failure (run 51939367060)
MiniUPnP select descriptor bounds regression: completed/success (run 51939367059)
MiniUPnP UDP datagram receive framing regression: completed/success (run 51939367002)
MiniUPnP SSDP M-SEARCH header bounds regression: completed/success (run 51939367084)
MiniUPnP NFQUEUE SSDP packet framing regression: completed/success (run 51939366970)
MiniUPnP network and lease text input safety: completed/success (run 51939367047)
MiniUPnP options parser whitespace and pointer safety: completed/success (run 51939367023)

## Work carried forward

- Removable Optware revoke now has bounded retry/authorization polling and a fail-closed tri-state `/proc/mounts` check with shell regression fixtures.
- MTD/RWFS revoke now dispatches `/usr/bin/opt-revoke.sh` through the existing asynchronous private worker, reads the child result, retires the worker group, and only clears revoke state after hook success plus worker-group retirement. Normal MTD startup is gated while revoke is active.
- Host C regression coverage checks revoke completion policy for hook success/failure and worker-retirement failure. Source and workflow checks were updated for the new worker-mode argument.
- The XY-C1 workflow exposed an over-escaped whitespace regex in `scripts/check_rwfs_mount_integration.py`; the regex was corrected in the latest code history. Confirm the exact-HEAD Actions result before treating that regression as closed.
- No local firmware/toolchain build was performed in this session; rely on the exact-SHA CI cross-build results.

## First task for the next session

1. Re-fetch Actions for the code HEAD above and resolve any non-PASS run. In particular, verify the process lifecycle and XY-C1 cross-build checks that exercise the MTD/RWFS worker and the corrected declaration regex.
2. If all exact-SHA checks pass, review the MTD worker result-reader / process-group retirement lifecycle for retry and reauthorization edge cases; add a focused regression before changing code.
3. Continue the next concrete P1 from `REFACTOR_ROADMAP.md`. Preserve the atomic blob → complete tree → commit → expected-SHA main update sequence.

---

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
