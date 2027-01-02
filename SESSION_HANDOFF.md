## End-of-session accuracy checkpoint (MANDATORY)

Before ending a development session or handing work to the next session, perform this checkpoint against live GitHub state; do not rely on remembered or earlier-session values:

1. Fetch `refs/heads/main` and record its exact commit SHA. Fetch `refs/heads/backup/pre-plugin-overhaul-2026-11-14` and confirm it has not been moved or modified.
2. Confirm the final commit SHA is reachable from the current `main`, and report the exact parent/commit relationship. Never claim a commit or push unless the live ref confirms it.
3. Query GitHub Actions for the exact source commit SHA. Record each relevant workflow as PASS, FAIL, IN_PROGRESS, or NOT RUN; inspect the first failing step and job log for every FAIL. Do not substitute a descendant's result for the source SHA without documenting the ancestry and changed files.
4. Distinguish host checks from firmware L3 evidence: L3 requires the relevant board Build, TRX validation, and artifact upload on a commit containing the production source change. Hardware L4 remains NOT VERIFIED unless actual hardware testing evidence exists.
5. Re-read the current `SESSION_HANDOFF.md`, `dev_log.md`, and roadmap after all edits; ensure the next task, exact commit SHA, test results, pending CI, and unresolved blockers match live state. If `main` advanced during the session, refresh and reconcile before handoff.


# 2027-01-02 — Current handoff checkpoint

## Current repository state

- Live main parent for this checkpoint: `a69fa4f397636a24dc9a6b59428f515cfeef0be3`. Frozen backup `backup/pre-plugin-overhaul-2026-11-14` remains `72f4f157a084f8184b9597ca5bf334b8080e5807` and must not be changed. PR #1 is closed and unmerged.
- Log rotation is present on main: `docs/dev-log/2027/01/part-103.md` preserves 100 oldest complete records verbatim in chronological order (139390 UTF-8 bytes, Git blob `c4f3b629180e3fbcf13f7467fb84273630e0fde2`); `docs/dev-log/INDEX.md` indexes it. Root `dev_log.md` retained its newest 20 and a current milestone (21 dated H2 entries, within the 20–119 window).
- AdGuardHome lock-squatting, RWFS2UBI lock namespace, MTD pre-coldplug provisioning, APCLI strict binary selectors and FRP checked snapshot slices are already implemented; do not re-audit these completed slices absent a new failure.

## Active task

- Vendor source-download TLS hardening: commit `bd57c3256a580ad6bebd932bc2a8085701f6aa3c` removed `--no-check-certificate` from 17 HTTPS package Makefiles and added a Python stdlib checker, unit tests and a focused workflow. Exact Actions on that SHA: source TLS #53321377293 PASS; Process inventory #53321377310 PASS; workflow-size guard #53321377082 PASS.
- Transmission source downloader: `eb791f030914524add740ca5c94b20aa99f64854` restored executable mode for `download_source.sh`. Follow-up `a69fa4f397636a24dc9a6b59428f515cfeef0be3` invokes the helper explicitly through POSIX `sh` and chains download → extract → configure prerequisites to serialize parallel make. Exact runs on `a69fa4f`: Transmission lifecycle regression #53321963587 PASS; Process inventory #53321963551 PASS (artifact #18475501312); source-download TLS policy #53321963496 PASS.
- AI handoff validator #53321963597 on `a69fa4f` failed only because the handoff lacked the required `## Mandatory handoff checkpoint` heading and exact conditional-edit sentence. This commit adds both; verify its exact-SHA rerun rather than assuming success.

## Verification boundary

- XY-C1 run #53321963687 on `a69fa4f` was in progress at the last poll, still installing/restoring ccache; Build XY-C1, TRX verification and artifact upload had not started. On earlier vendor-TLS SHA `bd57c325`, XY-C1 #53321377166 and DBDC #53321377182 were also still running at last check. Do not claim firmware L3 until the same C-bearing SHA completes Build, TRX verification and artifact upload.
- Transmission and vendor Makefile changes are build-helper/package changes; no local repository checkout or local firmware build is claimed. Physical hardware L4 remains NOT VERIFIED.

## Exact first action for the next GPT

1. Fetch live `main` and check this commit's exact-SHA AI handoff documentation workflow. It must pass the mandatory checkpoint, root log-count, part-103 index/hash/byte-count and archive-inventory checks.
2. Recheck XY-C1 #53321963687 and the earlier DBDC #53321377182 / XY-C1 #53321377166. If pending, continue independent work; on failure, inspect the exact failed job log. Only report XY-C1 L3 after Build, TRX and uploaded artifact all succeed on the same C-bearing SHA.
3. Continue the source-download transport audit beyond direct package Makefiles (scripts and non-Makefile download helpers); the new checker does not cover those paths. Review each confirmed URL/command before changing TLS flags and add regression coverage.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Before ending, reconcile the live main SHA, exact-SHA Actions, current root log count, archive inventory/hash/byte size, and the first concrete next task. Preserve accurate state; never invent or overstate tests, commits, builds, artifacts or hardware validation.

# Cross-session execution mandate

Use one atomic main commit per coherent slice. Build all file blobs and one complete Git tree before creating each commit. Update main with non-forced compare-and-swap using the expected current SHA; never create development branches, open PRs or force-push. Keep implementing independent safe tasks while CI is pending. Before context exhaustion, complete and verify the current safe slice and leave its exact first action here.
