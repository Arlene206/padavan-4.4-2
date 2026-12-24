# SESSION HANDOFF — Padavan 4.4 maintenance

Updated: 2026-12-24

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Every session MUST inspect the live repository state and exact-head Actions before ending. A relevant exact-head Action changing from PENDING to PASS/FAIL is checkpoint information. If all checkpoint facts and the first action are already accurate, explicitly conclude the check with no file change and no commit. Do not create a no-op commit.

## Latest checkpoint — ebtables static build failure propagation

- Main at this checkpoint: `f3fa0d1958f64dc9cf1b4e00ee983469e3c96c57`.
- Frozen backup remains `backup/pre-plugin-overhaul-2026-11-14` at `72f4f157a084f8184b9597ca5bf334b8080e5807`; it was not modified.
- The ebtables static target now preserves the compiler's real exit code: the recipe uses Make-escaped shell references for both the captured status and final exit, while restoring generated source files before returning failure.
- The negative compiler regression now removes any copied `static` executable from the preceding success-path build before injecting a compiler that exits 37. It verifies failure propagation, no output artifact, and exact restoration of generated sources.
- The source checker verifies the doubled Make-dollar escapes. The initial CI failures on intermediate SHAs were diagnosed and corrected; they are not unresolved on the current source checkpoint.
- Exact-SHA ebtables modprobe regression `51586920188` and HTTPD security regression `51586920172`: **PASS** on `f3fa0d1958f64dc9cf1b4e00ee983469e3c96c57`.
- No current-source firmware artifact, physical-router test, or hardware L4 validation is claimed.

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`.
- Development branch: `main`.
- Main before this documentation commit: `f3fa0d1958f64dc9cf1b4e00ee983469e3c96c57`.
- Latest source/checker/test checkpoint: `f3fa0d1958f64dc9cf1b4e00ee983469e3c96c57`.
- Frozen backup: `backup/pre-plugin-overhaul-2026-11-14` at `72f4f157a084f8184b9597ca5bf334b8080e5807`; read-only, never move or rewrite.
- Multi-file work uses all blobs → one complete tree → one commit with the observed main as sole parent → non-force `update_ref` with `expected_sha`. Never force-push.

## Active task

The ebtables static-target failure-propagation slice is complete at source/checker/test SHA `f3fa0d1958f64dc9cf1b4e00ee983469e3c96c57`.

1. `f44c76cf944b2c7c318579e8fac11c35d36e7c7a` — fix Make's consumption of shell `$?` and `$compiler_status` by escaping them for the shell; restore generated source before returning the real compiler status.
2. `19636331d60abe548077a903f77303803028ede0` — update the source checker to expect the doubled Make-dollar references.
3. `b3bda8b34c7a2677e582296e8ef16e03f77c7ddb` — isolate the injected compiler-failure test from a pre-existing `static` binary copied after the success-path build.
4. `f3fa0d1958f64dc9cf1b4e00ee983469e3c96c57` — make the checker construct the literal dollar sign safely and assert both escaped references.

The exact ebtables regression on the current checkpoint passed, including its real static build, version check, negative compiler-status test, and production modprobe source integration. Do not reopen this slice unless a new regression appears.

Previously completed slices remain closed unless new evidence identifies a regression: SkipDBv2 daemon readiness/PID-file rollback/reap; PPPD sidecar-lock serialization; rp-l2tp exact-child reap; ebtables modprobe child status/reap; LPRng and vsftpd child lifecycle; detect_link/detect_internet transient readiness retries; shared detached-daemon readiness retry; XUPnPD PID+start-time generation checks.

Next work must be a distinct, unreviewed process-control/resource-lifetime defect with a deterministic reproducer. A candidate for proof/disproof is the RWFS Optware worker's PID/process-group identity across PID 1's SIGCHLD reaper and shutdown; do not change it based on speculation.

## Verification boundary

For exact source/checker/test SHA `f3fa0d1958f64dc9cf1b4e00ee983469e3c96c57`:
- ebtables modprobe child wait regression `51586920188`: **PASS** — GNU89 sanitizer policy tests, ethernet-address tests, production static executable build/version check, injected compiler failure/status propagation and source restoration, and production modprobe integration checker.
- HTTPD Authentication and Security Regression `51586920172`: **PASS**.
- Process lifecycle inventory `51586737204`: **PASS** on preceding source SHA `b3bda8b34c7a2677e582296e8ef16e03f77c7ddb`.
- XY-C1 Firmware Validation `51586737347`: **PASS** on `b3bda8b34c7a2677e582296e8ef16e03f77c7ddb`; host-side checks passed, but production firmware inputs did not change, so firmware build/TRX/artifact steps were skipped.

Intermediate exact-SHA ebtables failures were resolved in the subsequent commits: `bd17c417e819e9fea8689dcc3add6aae7de09092` exposed Make consuming unescaped status variables; `f44c76cf944b2c7c318579e8fac11c35d36e7c7a` exposed the stale binary in the negative-test fixture; `b3bda8b34c7a2677e582296e8ef16e03f77c7ddb` exposed the stale source-checker assertion. The ebtables workflow passed on `f3fa0d1958f64dc9cf1b4e00ee983469e3c96c57`.

No production firmware artifact or physical-router/hardware L4 result is claimed.

## Exact first action for the next GPT

Fetch live refs and exact-head Actions once. The frozen backup should remain at `72f4f157a084f8184b9597ca5bf334b8080e5807`. The current source/checker/test checkpoint `f3fa0d1958f64dc9cf1b4e00ee983469e3c96c57` has ebtables and HTTPD Actions **PASS**; Process inventory and XY-C1 host validation passed on the immediately preceding source SHA `b3bda8b34c7a2677e582296e8ef16e03f77c7ddb`. Continue with a deterministic review of one distinct, unreviewed process-control/resource-lifetime path, beginning by proving or disproving the RWFS Optware worker PID/process-group identity race with PID 1's SIGCHLD reaper. Do not re-audit the completed SkipDBv2 readiness/PID-file rollback/reap contract or the ebtables slice; do not wait on unrelated pending Actions.

## Commit and verification discipline

- For each logical task, create all blobs, one complete Git tree, and one commit whose sole parent is the observed main SHA. Update main with `force:false` and `expected_sha=<observed parent>`.
- If the expected-SHA lease fails, inspect the new head and reconcile. Never force-push; keep the frozen backup read-only.
- Regression tests must be deterministic and compiled in the project's supported GNU89 mode where relevant. Report only tests and Actions actually observed.
- Keep `dev_log.md` newest-first with 20–119 dated root entries; archive the oldest 100 before adding entry 120.
- Before context exhaustion, inspect live refs and exact-head Actions, update this handoff only when its first action or material facts changed, and leave one accurate first action for the next GPT.

# Cross-session execution mandate

Continue the same repository development across GPT conversations. Complete source fixes with regression coverage and exact-SHA Actions checks. Use one atomic main commit per logical task; no half-written multi-file commits, no force-push, no PR detours. Before context exhaustion, verify the refs, CI state and next concrete action. Do not ask the user what to do next.
