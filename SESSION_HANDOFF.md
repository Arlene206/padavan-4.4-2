# SESSION HANDOFF — Padavan 4.4 maintenance

Updated: 2026-12-24

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Every session MUST inspect the live repository state and exact-head Actions before ending. A relevant exact-head Action changing from PENDING to PASS/FAIL is checkpoint information. If all checkpoint facts and the first action are already accurate, explicitly conclude the check with no file change and no commit. Do not create a no-op commit.

## Latest checkpoint — RWFS Optware SIGCHLD zombie-group teardown

- Main before this handoff update: `e154879c63faabfe67c7dd56247ef616b9114726`.
- Frozen backup remains `backup/pre-plugin-overhaul-2026-11-14` at `72f4f157a084f8184b9597ca5bf334b8080e5807`; it is unchanged and read-only.
- Proven defect: after Optware hook descendants were terminated, PID 1 kept SIGCHLD blocked while checking `kill(-pgid, 0)`. Adopted hook zombies therefore kept the numeric group visible although no live hook remained; reaping only the direct worker could not clear those adopted zombies. A Linux subreaper reproducer demonstrated the behavior: the group remained present after exact-worker reap and disappeared only after the shared SIGCHLD child-drain ran.
- Production fix in `trunk/user/rc/src/common_ex.c`: after the final process-group signal only, PID 1 re-enables SIGCHLD and prompts the existing central handler through up to three bounded child-drain passes. It then checks/reaps only the exact direct child and performs a read-only group-presence check. No process-group signal or group-wide wait is issued after the reaper is re-enabled; non-PID-1 callers keep the conservative path.
- Regression `trunk/user/rc/src/tests/storage_optware_start_policy.c` creates an adopted descendant in the worker group, proves the zombie keeps the group present after exact-worker reap, then invokes the production `pid1_signal_reap_available_children()` helper and asserts the group becomes absent. The test passed in the exact-SHA storage workflow after the subsequent compatibility fix. A separate minimal reproducer also passed 20 iterations; no physical-router test is claimed.
- The strict GNU89 host build initially exposed glibc's enum-typed `getitimer/setitimer` declarations against the policy's intentionally portable int callback seam. The test translation unit now provides thin adapters around those libc calls; production ABI is unchanged.
- The next exact-SHA storage run then exposed a source-check false positive: comments added in `common_ex.c` contained the forbidden `waitpid(-` text pattern even though production code never used group-wide waitpid. The comments were reworded; the source behavior did not change in that follow-up.
- Atomic commits for this slice:
  1. `8e4453a0f30bc56fff065372a3303c84fd653b05` — fix Optware group-zombie reaping after final group signalling; adds runtime regression, static checker coverage, and workflow header filters.
  2. `42dbe169b2c38f11d42b3fda972d8bb51fc36f79` — align the checker with the source's SIGCHLD-handler wording.
  3. `0cd9ace81395f5e76fe2b02aa8d4137c5ef72007` — make the new regression compile with strict glibc host warnings.
  4. `e154879c63faabfe67c7dd56247ef616b9114726` — remove a comment-only false positive from the existing group-wait source guard.
- No current firmware artifact, physical-router test, or hardware L4 validation is claimed.

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`.
- Development branch: `main`.
- Main before this documentation commit: `e154879c63faabfe67c7dd56247ef616b9114726`.
- Latest source/checker/test checkpoint: `e154879c63faabfe67c7dd56247ef616b9114726`.
- Frozen backup: `backup/pre-plugin-overhaul-2026-11-14` at `72f4f157a084f8184b9597ca5bf334b8080e5807`; read-only, never move or rewrite.
- Multi-file work uses all blobs → one complete tree → one commit with the observed main as sole parent → non-force `update_ref` with `expected_sha`. Never force-push.

## Active task

The RWFS Optware worker/process-group lifetime slice is implemented. Do not reopen it unless a new exact-SHA regression or new source evidence appears.

- `8e4453a0f30bc56fff065372a3303c84fd653b05`: production fix + runtime and static regressions.
- `42dbe169b2c38f11d42b3fda972d8bb51fc36f79`: checker wording correction.
- `0cd9ace81395f5e76fe2b02aa8d4137c5ef72007`: strict host-build compatibility shim for the new regression.
- `e154879c63faabfe67c7dd56247ef616b9114726`: source-comment adjustment required by an existing static source guard.

Next work is to validate the current exact source SHA's complete storage workflow. The previous SHA failures have identified and corrected two test-harness problems; do not interpret those as unresolved production failures. After validation, select one distinct, unreviewed process/resource-lifetime defect with deterministic evidence. Previously completed slices remain closed unless new evidence identifies a regression: SkipDBv2 daemon readiness/PID-file rollback/reap; PPPD sidecar-lock serialization; rp-l2tp exact-child reap; ebtables modprobe child status/reap and static build failure propagation; LPRng and vsftpd child lifecycle; detect_link/detect_internet transient readiness retries; shared detached-daemon readiness retry; XUPnPD PID+start-time generation checks.

## Verification boundary

For source/checker/test SHA `e154879c63faabfe67c7dd56247ef616b9114726`:

- USB storage hotplug stability regression `51594171352`: **PENDING** at the last check; the job had started and was still running. Its final result has not been observed.
- AP/router mode checked-consumer regression `51594171345`: **PASS**.
- HTTPD Authentication and Security Regression `51594171418`: **PASS**.
- Process lifecycle inventory `51594171430`, NVRAM transaction boundary audit `51594171367`, and XY-C1 Firmware Validation `51594171523`: **PENDING** at the last check.
- USB storage run `51593728440` on `0cd9ace81395f5e76fe2b02aa8d4137c5ef72007` failed only at the later full caller-graph static checker because it matched the comment text `waitpid(-`; the new deferred Optware child-result compile/runtime step and preceding steps had passed. Commit `e154879c63faabfe67c7dd56247ef616b9114726` removed that false-positive comment text.
- Earlier run `51593181371` on `42dbe169b2c38f11d42b3fda972d8bb51fc36f79` failed compiling the new regression because glibc declared timer API parameters as an enum while the injected policy callbacks use int; commit `0cd9ace81395f5e76fe2b02aa8d4137c5ef72007` added test-local adapters, and the later exact-SHA run progressed beyond that test step.
- The independent minimal subreaper reproducer passed 20 iterations. No production firmware artifact or physical-router/hardware L4 result is claimed.

## Exact first action for the next GPT

Fetch live refs and exact-head Actions once. Confirm the frozen backup remains `72f4f157a084f8184b9597ca5bf334b8080e5807`. Inspect the final result and, if needed, exact failing step/logs for USB storage run `51594171352` on source SHA `e154879c63faabfe67c7dd56247ef616b9114726`. If PASS, record that exact SHA as the validated checkpoint and move to a distinct process/resource-lifetime issue; if FAIL, diagnose the first failing step and fix only the proven defect; if PENDING, continue independent work rather than waiting. Do not reopen the fixed glibc test-compile issue or the comment-only static-guard issue unless they recur. Do not re-audit already completed process-lifecycle slices, and do not modify the frozen backup.

## Commit and verification discipline

- For each logical task, create all blobs, one complete Git tree, and one commit whose sole parent is the observed main SHA. Update main with `force:false` and `expected_sha=<observed parent>`.
- If the expected-SHA lease fails, inspect the new head and reconcile. Never force-push; keep the frozen backup read-only.
- Regression tests must be deterministic and compiled in the project's supported GNU89 mode where relevant. Report only tests and Actions actually observed.
- Keep `dev_log.md` newest-first with 20–119 dated root entries; archive the oldest 100 before adding entry 120.
- Before context exhaustion, inspect live refs and exact-head Actions, update this handoff only when its first action or material facts changed, and leave one accurate first action for the next GPT.

# Cross-session execution mandate

Continue the same repository development across GPT conversations. Complete source fixes with regression coverage and exact-SHA Actions checks. Use one atomic main commit per logical task; no half-written multi-file commits, no force-push, no PR detours. Before context exhaustion, verify the refs, CI state and next concrete action. Do not ask the user what to do next.
