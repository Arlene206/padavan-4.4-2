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

Firewall temporary-file and staged-hook rollback is now hardened against transient unlink interruption and repeated non-EINTR cleanup failure. The next source task is a focused WDS/APCLI lifecycle review in `trunk/user/rc/src/net_wifi.c`, specifically the DBDC/per-interface teardown and restoration paths; add a regression in `trunk/user/rc/src/tests/wireless_radio_policy.c` or the relevant wireless policy test and extend `.github/workflows/wireless-radio-state.yml` only when a concrete defect is established.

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

The cleanup registry stores up to eight validated `/home/root/` hook paths, deduplicates paths, keeps failed entries, and marks overflow/invalid tracking as untracked. `start_firewall_ex_locked()` retries retained paths before it resets restore state or applies another ruleset; unresolved or untrackable paths prevent a new firewall rebuild. The registry's bounded retry/retention/overflow behavior has a helper regression. Do not replace this with a best-effort unlink or silently clear a failed path.

## Verification boundary

Exact Actions observed for source SHA `d57a61875397f2e41e6fd09c0bf0451c782ae373`:

- Firewall Startup Stability Regression — run `51899388632`: PASS.
- HTTPD Authentication and Security Regression — run `51899388674`: PASS.
- USB modem WDM/NDIS physical identity stability — run `51899388654`: PASS.
- WAN route operation status regression — run `51899388631`: PASS.
- WAN DHCP callback state stability regression — run `51899388697`: PASS.
- Process inventory and lifecycle fail-closed regression — run `51899388726`: IN_PROGRESS at the last check.
- XY-C1 Firmware Validation — run `51899388706`: IN_PROGRESS at the last check.

The earlier staged-hook test-source attempt at `d9aece0` failed compilation because its fixture edit removed existing test declarations/functions; the full original test fixture was restored and the replacement regression passed on `a2e789f`, Firewall run `51898241078`. Subsequent C8/149 Actions also exposed stale static workflow assertions; those were reconciled in `d5bd424`/ `d57a618`, and the exact current SHA firewall, HTTPD, and USB checks listed above pass. An earlier AI handoff-doc run `51896998002` failed its handoff checkpoint contract; this refreshed handoff now contains the required explicit end-of-session checkpoint and cross-session phrases. Verify the new exact-SHA docs run rather than assuming it passes.

No local compile was run in this connector-only session. An Actions PASS is not proof of hardware behavior. XY-C1 is not a firmware PASS until its exact run completes successfully; no physical router/L4 validation is claimed.

## Exact first action for the next GPT

1. Poll exact-SHA runs `51899388726` (process inventory) and `51899388706` (XY-C1 firmware validation) for source SHA `d57a61875397f2e41e6fd09c0bf0451c782ae373`. Do not wait on a pending run; continue independent work.
2. Poll the AI handoff-doc workflow triggered by the commit containing this refreshed handoff. If it fails, inspect the exact job log and fix its specific assertion.
3. Start the WDS/APCLI lifecycle review named under Active task. Trace `start_wifi_wds_wl()`/`start_wifi_wds_rt()` and the related APCLI/DBDC restore/stop paths; only change code when a concrete state or rollback defect is demonstrated, and add the narrowest regression in the wireless test suite.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional.

Before context exhaustion, inspect the live `main` ref, its parent commit and tree through GitHub Git Database APIs. In a GitHub-connector-only session, do not claim local `git status` or a clean working tree. Record exact commits, tests, CI states (PASS/FAIL/PENDING/IN_PROGRESS), and the next concrete source task. If those facts and the first action remain accurate, leave the handoff untouched and do not create a no-op commit.
