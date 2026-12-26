# Session handoff — 2026-12-26

## Cross-session execution mandate

Continue as the same autonomous developer across conversations. Recover the current repository state once, read this handoff, then execute code changes rather than repeating broad audits. For each logical slice: inspect the live source and relevant tests, fix a confirmed defect, add a regression, run the narrowest meaningful validation, create all changed blobs and one complete tree, create one atomic commit, and update `main` with `expected_sha` and `force=false`. A pending check is not a stop condition; continue an independent safe task. Do not force-push, create partial multi-file commits, claim unobserved tests, or claim physical-router validation without evidence.

One logical slice must be one atomic main commit. Before context exhaustion, update this handoff with the actual source SHA, exact test/Actions state, and a concrete next action. This documentation checkpoint is required now because the earlier handoff's main SHA, active task, and CI evidence became materially stale.

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`.
- Source-validation base SHA before this handoff refresh: `d57a61875397f2e41e6fd09c0bf0451c782ae373`.
- This handoff and the corresponding dev-log entry are being committed together as one complete tree on top of that base. The containing commit becomes the new `main`; the next GPT must read the live ref before any write rather than copying a self-referential SHA into this file.
- Backup branch `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`; left untouched.
- This session used GitHub Git Database operations; no local checkout or local clean-tree claim exists. All ref updates used non-forced compare-and-swap.
- Target compatibility remains the repository's Linux 4.4 / MIPS / uClibc firmware and BusyBox ash environment. Avoid newer libc or shell assumptions.

## Active task

- Completed the previous handoff's focused WDS/APCLI/DBDC lifecycle review in `trunk/user/rc/src/net_wifi.c`, its wireless policy helpers and tests. Existing stop/retry/restore logic was consistent with its fail-closed contracts; no reproducible defect was established, so no speculative wireless change was made.
- Found and fixed a process-generation comparison defect in `service_lifecycle_policy.h`: the lifecycle comparator omitted `argv2_hash` although the authoritative process inventory validator compares it. A replacement generation differing only in argv[2] could therefore be treated as the old process identity. The comparator now checks every captured identity field.
- Extended `tests/service_lifecycle_policy.c` to make fake validation compare the complete identity and to simulate a PID-file generation replacement that changes only `argv2_hash` during notification validation. The regression requires UNKNOWN/EAGAIN and zero notification/TERM/KILL signals.
- The next source focus is a narrow continuation of P1 PID1/RC startup and detached-worker rollback review. Existing PID1 boot gates, alarm fallback and deferred mdev retry were traced; no second production defect was confirmed. The detached exec helper's current tests cover primary exec/read-handshake rollback paths, so only extend it if a concrete unreported cleanup failure can be demonstrated.

### Source and regression commits in this work segment

- `9a4e21cdbb023b38c3cc1d05578fa0034e225a65` — align the PID1/SSH mode-switch checker with the confirmed-absence helper.
- `220413351d457a0e4846dd9189051a88650cb7a0` — route firewall restore-snapshot cleanup through bounded EINTR-aware unlink handling; added an ENOENT regression.
- `a1fb10f553fdda0969d4595c4b4d97f2ba636fa7` — roll back partial FRP launcher failures.
- `5f06eb6af06db48210bf07f3a1f59cf79f675d6a` — use bounded EINTR-aware cleanup for temporary firewall rule files, with transient and persistent interruption tests.
- `d9aece0e205fa529f089823997fd4c4dbe1e8382` — add bounded retry for staged firewall hook cleanup.
- `a2e789f9e1023078b47ba3dc57c1353fa13482d9` — restore the complete hook test fixture after an earlier test-source editing mistake, then add transient/persistent unlink and staging-failure regressions.
- `b1781bed774c2324ec138858529e80c98db18c04` — preserve a staged filename when initial stage cleanup fails.
- `dc9c7607e31f2d647618c3339e19b9110e78aa7b` — adjust the staged-hook source checker; its newline matcher still needed correction.
- `c8b277db7ff0e60bca2aaf2f6f957df5e28c3f04` — add a bounded, path-validated registry for cleanup failures that survive the caller retry; retry outstanding entries before a new firewall rebuild and fail closed if an entry cannot be retained or removed.
- `149b74650ba2203899b32c3352b6b7526fdbfad7` — make the source checker target the unique function definition.
- `d5bd4240300e6d70799c48475dcc9475cf87783d` — align firewall and HTTPD workflow contracts with deferred registry cleanup.
- `d57a61875397f2e41e6fd09c0bf0451c782ae373` — update the daemon-stage error classification regression to the current three-branch `hook_stage_status != ENOENT` contract.
- `e2fcadca83fddf76cfe4b8e97d488a1d65316815` — compare `argv2_hash` in the service lifecycle full process-identity comparator; add a PID-file replacement regression expecting UNKNOWN/EAGAIN and zero notification signals.

The cleanup registry stores up to eight validated `/home/root/` hook paths, deduplicates paths, keeps failed entries, and marks overflow/invalid tracking as untracked. `start_firewall_ex_locked()` retries retained paths before it resets restore state or applies another ruleset; unresolved or untrackable paths prevent a new firewall rebuild. The registry's bounded retry/retention/overflow behavior has a helper regression. Do not replace this with a best-effort unlink or silently clear a failed path.

## Verification boundary

Exact Actions observed for source SHA `e2fcadca83fddf76cfe4b8e97d488a1d65316815`:

- Service lifecycle ESRCH race regression — run `51900350391`: PASS. The dedicated GNU89/`-Werror` AddressSanitizer/UndefinedBehaviorSanitizer test compiled and exercised the lifecycle test harness.
- Process inventory and lifecycle fail-closed regression — run `51900350297`: PASS.
- Process lifecycle inventory — run `51900350324`: PASS (inventory job).
- AP/router mode checked-consumer regression — run `51900350360`: PASS.
- HTTPD Authentication and Security Regression — run `51900350307`: PASS.
- Crond daemon lifecycle stability regression — run `51900350293`: PASS.
- NVRAM transaction boundary audit — run `51900350280`: PASS, including raw userland ioctl/kernel NVRAM API caller review.
- Inadyn fail-closed lifecycle regression — run `51900350273`: PASS.
- Watchdog signal lifecycle stability regression — run `51900350278`: PASS.
- XY-C1 Firmware Validation — run `51900350308`: IN_PROGRESS at the latest poll. Its pre-build checks passed; `Build XY-C1` remained IN_PROGRESS and TRX verification/artifact upload had not completed. Do not claim a firmware build PASS yet.

The earlier source-validation base SHA `f611e306c1c36935d1ca0e84b10d299a02448e64` had its handoff/docs and targeted MiniUPnP/802.1x actions pass; the current source commit's checks above supersede the relevant statuses for `e2fc...`.

No local checkout or local compile was performed in this connector-only session. The dedicated GitHub Actions job compiled and ran the updated service lifecycle test under sanitizers. An Actions PASS is not proof of hardware behavior. No physical router/L4 validation is claimed.

## Exact first action for the next GPT

1. Poll XY-C1 run `51900350308` for source SHA `e2fcadca83fddf76cfe4b8e97d488a1d65316815`; verify the final build result, TRX check and artifact step before recording a firmware PASS.
2. Check the AI handoff-doc contract run triggered by this handoff/log checkpoint. If it fails, inspect its exact job log and fix the specific assertion; do not claim a docs PASS before it completes.
3. Continue the next narrow P1 source task: review PID1/RC startup-result propagation and detached-worker rollback for one concrete state/rollback defect, with a focused regression and exact-SHA Actions. Do not repeat the completed whole-project recovery audit or WDS/APCLI review.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional.

Before context exhaustion, inspect the live `main` ref, its parent commit and tree through GitHub Git Database APIs. In a GitHub-connector-only session, do not claim local `git status` or a clean working tree. Record exact commits, tests, CI states (PASS/FAIL/PENDING/IN_PROGRESS), and the next concrete source task. If those facts and the first action remain accurate, leave the handoff untouched and do not create a no-op commit.
