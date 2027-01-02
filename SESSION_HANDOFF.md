## End-of-session accuracy checkpoint (MANDATORY)

Before ending a development session or handing work to the next session, perform this checkpoint against live GitHub state; do not rely on remembered or earlier-session values:

1. Fetch `refs/heads/main` and record its exact commit SHA. Fetch `refs/heads/backup/pre-plugin-overhaul-2026-11-14` and confirm it has not been moved or modified.
2. Confirm the final commit SHA is reachable from the current `main`, and report the exact parent/commit relationship. Never claim a commit or push unless the live ref confirms it.
3. Query GitHub Actions for the exact source commit SHA. Record each relevant workflow as PASS, FAIL, IN_PROGRESS, or NOT RUN; inspect the first failing step and job log for every FAIL. Do not substitute a descendant's result for the source SHA without documenting the ancestry and changed files.
4. Distinguish host checks from firmware L3 evidence: L3 requires the relevant board Build, TRX validation, and artifact upload on a commit containing the production source change. Hardware L4 remains NOT VERIFIED unless actual hardware testing evidence exists.
5. Re-read the current `SESSION_HANDOFF.md`, `dev_log.md`, and roadmap after all edits; ensure the next task, exact commit SHA, test results, pending CI, and unresolved blockers match live state. If `main` advanced during the session, refresh and reconcile before handoff.

# 2027-01-02 — MiniDLNA privilege isolation and BusyBox chuid hardening

## Current repository state

- Parent `main` immediately before this handoff/log commit: `944b79f6293f5e5e306582ff76f5d8a96414a2fc` (`fix(minidlna): make unprivileged config readable`). This handoff+log update is one atomic two-file commit with that parent; fetch live `main` to resolve this documentation commit's own SHA.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14` remains `72f4f157a084f8184b9597ca5bf334b8080e5807`; do not move it.
- The root `dev_log.md` has 83 dated records before this update. This entry makes 84, below the 120-record rotation threshold. `docs/dev-log/2027/01/part-103.md` and `docs/dev-log/INDEX.md` remain unchanged.
- Pull request #1 remains closed and unmerged. Development continues directly on `main`; no development branches or force pushes.

## Implemented source/security changes

- `46eedf6a6623be08a6f3dc6ceca04143ab9d2259` — MiniDLNA config writes `user=nobody` and `wide_links=no`; added config-output regression.
- `aa14cd9625d7bcba4184da011dd776b43e2aaec1` — pinned the selected `.dms` target directory through media-link publication, validated its tree descriptor-safely, prepared ownership, and launched MiniDLNA through BusyBox `start-stop-daemon -c nobody`.
- `6b6a706973a24140cc655193e1c33425095dcc20` — corrected tree-walker parameters, APP_MINIDLNA compile scoping, target-FD transfer/close ordering, and unused helper linkage.
- `bded8e0c46c51d635ca760913f845246ea6e0bd9` — made MiniDLNA database directories owner-only searchable/writable (0700) and database files owner-only (0600), while retaining the verified fixed-ownership-filesystem fallback.
- `3e0527465ee1d016fc9d23b8c90d8974068ff80a` and `1329521d59ae13a5de5791ab0e123fc5020712d8` — prevent `start-stop-daemon -c` from inheriting the privileged parent's supplementary groups: use `initgroups()` for named accounts, clear groups for numeric identities, fail closed on errors, then close group database state before `setgid()/setuid()`.
- `6b3440a7ecd8cc7a2a0b9709d11b2a3b19c72676` — preserve legacy behavior for unchanged effective UID/GID; only reset supplementary groups when the requested identity changes.
- `944b79f6293f5e5e306582ff76f5d8a96414a2fc` — fixed a critical follow-up: MiniDLNA is started as `nobody`, but the atomically published config was root-owned mode 0600, so the dropped-privilege process could not read it. The publisher now emits mode 0644 (readable, not writable by non-root); the regression asserts the exact mode. No credentials or secrets are stored in this config.

## Workflow/checker alignment

- `7372d82521fb354bd6e17f6340b42566c5f01cdc` and `40b9a5398e90d24905458cf909144d67b4190af1` aligned MiniDLNA/storage-enable source contracts with the pinned target-FD publisher and compacted C whitespace.
- `3a57a289c173815c376d98ecb326bf83d0151155` updated the BusyBox procfs scanner's credential-order contract.
- `294b38f554621c2a65ac6ec2679c211fed44e92b` aligned process lifecycle source checks with the DMS-only target-FD publisher.
- `a374f1518e002a400d9cb65eb743b42f1fdcdc30` updated the USB storage workflow's embedded caller/publisher audit.
- `95c000ba80f33e777472fa3c78b273a06ee29352` corrected two compacted target-FD assertions in that embedded audit; the prior USB run failed only because the expected strings retained spaces after source whitespace had been removed.
- No workflow failure was hidden: the exact `a374f15` USB run #53331563533 failed in the aggregate source checker at assertion line 1074; its failing expectation was fixed in `95c000b`. The `95c000b` USB run was cancelled when the next commit advanced `main`; the exact `944b79f` run is now checking the corrected workflow.

## Verification (exact SHA, not inferred)

At exact source SHA `944b79f6293f5e5e306582ff76f5d8a96414a2fc`:

- PASS — MiniDLNA configuration snapshot and INI safety regression #53332379427. This compiled and ran the updated atomic publication/config test, including the mode-0644 assertion.
- PASS — AI handoff documentation contract #53332379444 (this was before this handoff refresh; the documentation change will trigger a new check).
- PASS — GitHub Actions workflow file-size guard #53332379410.
- PASS — Process lifecycle inventory #53332379448.
- PASS — HTTPD authentication/security #53332379468.
- PASS — AP/router mode checked-consumer regression #53332379481.
- IN_PROGRESS — Process inventory/lifecycle fail-closed #53332379459.
- IN_PROGRESS — Wireless DBDC production cross-build #53332379519.
- IN_PROGRESS — NVRAM transaction boundary audit #53332379532.
- IN_PROGRESS — USB storage hotplug regression #53332379564. At last inspection it was in step 19 (Transmission/Aria launcher syntax and startup status propagation); preceding steps 1–18 completed successfully. The key MiniDLNA and media-link tests (steps 55–56) and final aggregate caller audit (step 68) were still pending.
- IN_PROGRESS — XY-C1 Firmware Validation #53332379661; at last inspection dependency installation was in progress, so Build/TRX/artifact upload were still pending.

Ancestor/source-unchanged evidence:

- Exact `6b3440a` start-stop-daemon and process checks passed: BusyBox executable-path regression #53331404328, process-name boundary #53331404312, procps stat parser #53331404288, process inventory #53331404331, NVRAM audit #53331404269, and HTTPD security #53331404694.
- The last production-source commit is `6b3440a`. Descendants `a374f15`, `95c000b`, and `944b79f` contain workflow/checker or MiniDLNA config/test changes; the XY-C1 Build/TRX/artifact workflow on `944b79f` is the authoritative current L3 attempt.
- The `a374f15` USB run passed the early BusyBox build and MiniDLNA/media-link executable regression steps before failing only at the stale embedded source assertion. The `944b79f` USB rerun must finish before treating the aggregate gate as PASS.
- No local full firmware build or local host test is claimed. GitHub Actions are the recorded test evidence. Hardware L4 NOT VERIFIED.

## Exact first task for the next GPT

1. Fetch live `main`, backup ref, and Actions for that exact main SHA. First inspect USB storage hotplug #53332379564, XY-C1 Build/TRX/artifact #53332379661, and any still-running process/NVRAM/DBDC checks. For every FAIL, inspect the first failed step and job log, then fix the source/checker and rerun on a new exact SHA.
2. Confirm the storage workflow's target-FD source audit reaches PASS after the compacted-string correction. Confirm MiniDLNA mode-0644 config regression remains PASS.
3. Complete L3 only when the XY-C1 board Build, TRX validation, and artifact upload are all successful on the production-source lineage; report hardware L4 as NOT VERIFIED.
4. After CI, review MiniDLNA's runtime file paths under `nobody` (config, database/log and PID-file behavior) and make a safe fix only if the actual source/runtime contract demonstrates a defect. Do not assume a PID-file issue without evidence.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Before ending, reconcile the live main SHA, exact-SHA Actions, current root log count, archive inventory/hash/byte size, and the first concrete next task. Preserve accurate state; never invent or overstate tests, commits, builds, artifacts or hardware validation.

# Cross-session execution mandate

Use one atomic main commit per coherent slice. Build all file blobs and one complete Git tree before creating each commit. Update main with non-forced compare-and-swap using the expected current SHA; never create development branches, open PRs or force-push. Keep implementing independent safe tasks while CI is pending. Before context exhaustion, complete and verify the current safe slice and leave its exact first action here.
