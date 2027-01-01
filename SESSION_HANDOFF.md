# Cross-session execution mandate

## Current repository state

- Live `main` before the test-harness member correction: `12efbf56e74924b9d7cf6d57eb9271ea9644856a`; the corrective test-only commit is THIS COMMIT. Frozen backup `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`; read-only.
- The production lifecycle policy and new replacement-generation test were committed as `12efbf5`. Immediate post-commit diff review caught a test harness field declared on `fake_context` but accessed through `fake_service`; this correction moves that trigger member to the owning `fake_service` struct before relying on CI. The dedicated ESRCH-race and process inventory runs for `12efbf5` had not yet appeared at the time of correction.
- Parent `27c1208` exact actions passed: WAN DHCP callback #53191446110; AI docs #53191446011; MiniUPnP #53191446014/#46035/#46064/#46087/#46109/#46135; 802.1x #53191446342; HTTPD #53191446034. Process inventory #53190844186 succeeded on its own exact `a4a4d25` SHA.
- Frozen backup remains unchanged. No local checkout/toolchain or physical router is available. XY-C1 artifact #18419853368 is only for old source SHA `2f1e7ee`; no current-source build artifact or hardware L4 result is claimed.

## Active task

### Complete the post-validation replacement fence regression

- `service_lifecycle_signal_targets()` now rescans a target when exact process validation reports a captured PID absent. New same-name generations return CHANGED/EAGAIN; ordinary disappearance still returns STOPPED.
- `12efbf5` added the policy helper, fake-process interleaving and workflow registration. A manual diff review found the test's `publish_unexpected_after_validations` counter had been put in `fake_context` while accessed as a `fake_service` field. THIS COMMIT moves it to the correct struct; no production policy behavior changes.
- Next: verify the corrected exact SHA through the dedicated GNU89/ASan/UBSan ESRCH workflow and process inventory workflow, then inspect any actionable follow-on lifecycle gap.

## Verification boundary

- `12efbf56e74924b9d7cf6d57eb9271ea9644856a` is a source/test commit awaiting exact-head Actions. Its regression harness initially would not compile because the trigger field was misplaced; this was caught in diff review and corrected before treating that SHA as validated.
- THIS COMMIT has not yet been built/tested by GitHub Actions. No local compiler, firmware build, current XY-C1 artifact, or physical-router L4 result is available.
- Parent `27c1208` Actions passed as recorded above; they do not validate the service lifecycle source/test changes.

## Exact first action for the next GPT

1. Query push Actions for THIS COMMIT. Confirm the dedicated `service-lifecycle-esrch-race` compiles the corrected fake harness and passes the replacement interleaving under GNU89/ASan/UBSan.
2. Check process-inventory CI by exact SHA; if missing, inspect the workflow event/path filters rather than assuming it triggered.
3. Continue only with a separately reproducible service-lifecycle/network-state issue, not speculative races.
4. Preserve the firmware and hardware validation boundary; no current-source XY-C1 or L4 proof exists.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Before context exhaustion, finish the active safe slice, verify its exact commit SHA and relevant Actions, inspect live `main` and the frozen backup ref, and leave the next task explicit. If no material fact changes, do not create a no-op documentation commit.

## Continuous execution rules

- One logical slice, one atomic main commit: create every changed blob, one complete Git tree, and one commit using the current main parent; then update `main` with the expected SHA and a non-forced compare-and-swap. Never publish per-file partial commits or force-push.
- A PENDING Action never blocks independent work. Diagnose FAIL from its job logs; use exact-head PASS only for the SHA that actually ran.
- Preserve the frozen backup and historical handoff archives byte-for-byte. Do not claim tests, commits, firmware artifacts or hardware checks that were not actually performed.
- Before context exhaustion, finish the current safe slice and leave the next GPT the exact first task, commit SHA, tests and CI state.
