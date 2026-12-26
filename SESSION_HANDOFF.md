<!-- CURRENT_SESSION_SNAPSHOT_BEGIN -->
## Latest verified session snapshot — 2026-12-26

- Live main before this task: `6632d369d7281c429e766045a750f903d0aa48c4`; backup `backup/pre-plugin-overhaul-2026-11-14` remains frozen at `72f4f157a084f8184b9597ca5bf334b8080e5807`.
- The MTD/RWFS child-result and worker-group retirement audit is complete. Bounded EINTR handling and fail-closed identity retention are present; no new production-source defect was confirmed in that audit.
- A validation gap is confirmed: `scripts/check_rwfs_mount_integration.py` was listed in the XY-C1 workflow path filter but omitted from `FIRMWARE_VALIDATION_CHECKERS`. A checker-only change therefore skipped the target MIPS build even though it gates production RWFS/MTD code.
- This task adds the RWFS checker to the firmware-build allowlist and a regression proving that changes to it are production-validation inputs. It also repairs the handoff's required section headings and records accurate CI state.
- Exact SHA `6632d369d7281c429e766045a750f903d0aa48c4`: AI handoff docs run `51939600786` FAIL because `## Active task` is missing. Prior source checkpoint `01c1867520395dc12300a87196f06d11d794f37e` had Process, HTTPD and XY-C1 workflows PASS, but XY-C1 Build/TRX/artifact steps were intentionally skipped (host-only checker/docs changes). No L3 build/artifact or hardware L4 result is established.
- No local checkout or target toolchain is available. Exact-SHA GitHub Actions must validate the new detector/test changes and run the XY-C1 build.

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
- Main SHA at checkpoint: `6632d369d7281c429e766045a750f903d0aa48c4`.
- Latest commit message: `docs: refresh verified session handoff and CI state`.
- Frozen archive: `backup/pre-plugin-overhaul-2026-11-14` at `72f4f157a084f8184b9597ca5bf334b8080e5807`; never modify, recreate, delete, rename or develop from it.
- Compatibility baseline: Linux 4.4, MIPS/uClibc, GNU89 and BusyBox ash.
- No full target firmware build, TRX artifact verification or physical-router L4 result is claimed.

## Active task

The MTD/RWFS completion audit is complete: the result reader uses bounded EINTR retry; unreadable results retain the result channel and worker identity; the private control pipe anchors the process group; teardown blocks SIGCHLD around ownership checks, avoids signalling an unowned/reused PGID, and fails closed unless both worker and group are absent. No additional production defect was established, so no speculative source change was made.

The active implementation is the XY-C1 build-gate correction: explicitly classify `scripts/check_rwfs_mount_integration.py` as a firmware-validation checker and add a unit test asserting it is included exactly once in the XY-C1 path filter and is not treated as a host-only path.

## Verification boundary

The exact current parent SHA `6632d369d7281c429e766045a750f903d0aa48c4` has one observed Action: AI handoff docs run `51939600786` FAIL due to missing `## Active task`. The preceding `01c1867520395dc12300a87196f06d11d794f37e` Process, HTTPD and XY workflow runs passed, but the XY-C1 Build/TRX/artifact stages were skipped by the detector's host-only classification. No full target build, TRX artifact validation, or physical-router L4 test has yet been established. No local build was run.

## Current implementation checkpoint

Removable Optware and MTD/RWFS runtime firewall revocation use asynchronous deferred work; protected-listener callbacks do not synchronously execute user-controlled stop hooks in PID 1. Removable-storage teardown runs reverse-order hooks through `opt-revoke.sh` under the shared lifecycle lock and leaves `/opt` mounted. It uses control/result pipes, a private child process group established before child release, a 30-second deadline and a bounded three-attempt retry policy. Direct-child ownership is checked before group signalling to avoid signalling a reused PGID.

Reauthorization must not restore `usb_opt_start` until stop completion is confirmed. Mount inventory UNKNOWN, unreadable, empty, malformed or duplicate results fail closed. The revoke shell wrapper propagates lifecycle-lock release failures.

The removable revoke finish path preserves worker PID/process-group state on interrupted `waitpid(WNOHANG)`; the poller caches a consumed terminal result byte across those retries, clears it only after worker retirement, resets cache on fresh launch, and fails closed if the result descriptor is missing. Worker-launch failure retains bounded retry backoff. The poller is protected by `#if defined (USE_STORAGE)`.

GNU89 C policy tests cover revoke start gates, deadline boundaries, group-signal ownership, retry budget, reauthorization resume gate, authorization polling, and wait interruption. POSIX shell tests cover lifecycle-lock release propagation. Process and USB workflow source locators are prototype-aware. BusyBox awk compatibility is preserved by avoiding `next` inside a `BEGIN` action.

## Exact-SHA Actions status

For main SHA `6632d369d7281c429e766045a750f903d0aa48c4`, the only returned push workflow was AI handoff documentation contract run `51939600786`, completed/FAIL. Its log identifies the precise issue: the handoff lacks required heading `## Active task`. The next validator pass will also require the exact `## Verification boundary` heading; both are added in this checkpoint.

The preceding production/checker checkpoint `01c1867520395dc12300a87196f06d11d794f37e` had:
- HTTPD Authentication and Security Regression `51939247701`: PASS.
- Process inventory and lifecycle fail-closed regression `51939247709`: PASS.
- XY-C1 Firmware Validation `51939247606`: workflow PASS, but Build XY-C1, TRX verification and artifact upload were skipped because its changed paths were classified as non-firmware inputs. Therefore this is not a firmware build or L3 artifact verification.

The root cause is in the detector: `scripts/check_rwfs_mount_integration.py` already appears in the XY-C1 push path filter, but was missing from `FIRMWARE_VALIDATION_CHECKERS`; the generic `scripts/check_*` rule consequently treated it as host-only. The current change corrects that classification and tests the contract. The detector itself and its test are already path-filtered, so this commit should launch the real cross-build. Verify the Build, TRX and upload steps on the resulting exact SHA before making any L3 claim.

## Exact first action for the next GPT

Fetch live `main` and inspect the exact-SHA Actions triggered by the RWFS build-detector correction. Confirm the new regression executes and that XY-C1 runs `Build XY-C1`, `Verify TRX output`, and artifact upload rather than skipping them. Resolve any failure from its own job log. If Build/TRX/artifact pass, record the exact artifact/run and proceed to the next concrete P1 task; do not claim physical-router L4 without hardware testing.

## Before context exhaustion

Compare live main, exact-SHA Actions, source/test state and validation limits. Update this handoff only when resumable facts materially change.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional.
