# Cross-session execution mandate

## Current repository state

- Live `main` before this service lifecycle change: `27c1208e1a38164961415e0c8a16889acee1c1d9`; the policy/regression/workflow change is committed as THIS COMMIT. Frozen backup `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`; read-only.
- Previous correction `27c1208` passed its exact push batch: WAN DHCP callback #53191446110 PASS; AI handoff docs #53191446011 PASS; MiniUPnP network/text #53191446109, UDP framing #53191446135, M-SEARCH bounds #53191446064, select FD bounds #53191446035, parser whitespace/pointer #53191446014 and NFQUEUE SSDP framing #53191446087 PASS; 802.1x #53191446342 PASS; HTTPD Authentication #53191446034 PASS. The earlier Process lifecycle inventory run #53190844186 completed SUCCESS on its own exact `a4a4d25` SHA.
- The service lifecycle ESRCH-race finding and new regression are introduced in THIS COMMIT. No result from the new exact SHA is available yet; the dedicated `service-lifecycle-esrch-race` and process inventory workflow should be queried by the new SHA.
- Frozen backup remains unchanged. Local checkout/toolchain and physical router are unavailable. The latest XY-C1 Build/TRX/artifact evidence is still for production source SHA `2f1e7eecdf46186d52ec8be9311c4bd42f919b64`, artifact #18419853368; it is not current-source evidence. No physical L4 result is claimed.

## Active task

### Fence notification/stop signals after a captured PID disappears

- The service-name lifecycle engine captured process generation A and completed its preflight inventory. If A exited and same-name generation B appeared just after preflight, the second exact-PID validation returned ABSENT and `service_lifecycle_signal_targets()` silently skipped A. It did not rescan the selector, so a notification API could return STOPPED although no signal reached B.
- THIS COMMIT rescans the target after an exact identity validation reports ABSENT. Any new identity outside the original snapshot returns CHANGED/EAGAIN; unreadable or inconsistent inventory remains UNKNOWN. A normal disappearance with no replacement retains the prior STOPPED behavior.
- A GNU89 fake-ops regression injects B exactly after the preflight rescan and during the second validation, then asserts CHANGED/EAGAIN and zero signal side effects. The dedicated ASan/UBSan workflow now asserts the test is present and invoked.
- Next: inspect exact-SHA Actions, then continue a distinct service-lifecycle or network-state issue only with a reproducible caller-backed defect.

## Verification boundary

- Parent `27c1208e1a38164961415e0c8a16889acee1c1d9`: WAN DHCP callback #53191446110 PASS, AI docs #53191446011 PASS, MiniUPnP test runs #53191446014/#46035/#46064/#46087/#46109/#46135 PASS, 802.1x #53191446342 PASS, HTTPD #53191446034 PASS. Process lifecycle inventory #53190844186 was completed SUCCESS only for its exact `a4a4d25` head SHA.
- This commit's `service-lifecycle-esrch-race` and process-inventory CI results are PENDING until runs arrive for THIS COMMIT's exact push SHA. Local GNU89/ASan/UBSan execution has not been possible in this environment.
- No current-source XY-C1 Build/TRX/artifact or physical-router L4 proof exists. Older `2f1e7e` artifact evidence is historical and not applicable to later changes.

## Exact first action for the next GPT

1. Fetch push Actions for THIS COMMIT. The dedicated `service-lifecycle-esrch-race` must compile and pass the new same-name replacement interleaving under GNU89/ASan/UBSan; the process inventory workflow should also complete because the production policy/test files changed.
2. Diagnose any exact-head failure from its own job logs; do not infer a test result from the parent commit.
3. Continue with a separate caller-backed daemon/network defect only after the new race is closed and the current CI results are recorded.
4. Keep firmware and router evidence bounded: no current-source XY-C1 artifact or hardware L4 result is available.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Before context exhaustion, finish the active safe slice, verify its exact commit SHA and relevant Actions, inspect live `main` and the frozen backup ref, and leave the next task explicit. If no material fact changes, do not create a no-op documentation commit.

## Continuous execution rules

- One logical slice, one atomic main commit: create every changed blob, one complete Git tree, and one commit using the current main parent; then update `main` with the expected SHA and a non-forced compare-and-swap. Never publish per-file partial commits or force-push.
- A PENDING Action never blocks independent work. Diagnose FAIL from its job logs; use exact-head PASS only for the SHA that actually ran.
- Preserve the frozen backup and historical handoff archives byte-for-byte. Do not claim tests, commits, firmware artifacts or hardware checks that were not actually performed.
- Before context exhaustion, finish the current safe slice and leave the next GPT the exact first task, commit SHA, tests and CI state.
