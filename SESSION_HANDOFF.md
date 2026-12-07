# SESSION HANDOFF

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`.
- Live `main`: `9c7cfafa528734fea19d0727389bd2b6f04e6f1f`; this config-regression fixture correction is based on that exact SHA.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`; unchanged and read-only.
- No local checkout/compiler is available; local shell tests are NOT RUN. Physical-router boot/flash L4 is NOT VERIFIED.
- Legacy PR #1 is closed/unmerged (17 commits). Its CA staging and HMAC-stdin behavior are superseded by newer expanded current-main implementations.

## Active task

- Production AdGuardHome identity validates exact `-c/-w/-v` argv before and after the final executable-inode observation.
- The config-security run on `1e698253...` first failed on a duplicated `done`; `8c632378...` removed it. The rerun on `8c632378...` then reached the new race test but failed because the stat shim increments an ordinary shell variable inside `$(stat ...)` command substitutions; each subshell lost the counter, so cmdline was never changed and the process was accepted.
- This slice changes the regression to persist its stat-call counter in a temporary file. The second executable stat then changes only procfs cmdline, preserving PID/start_time/executable inode; identity must reject the new argv.
- The process identity harness now extracts `adg_process_cmdline_matches()` and includes the same race case. Its exact-head run on `9c7cfafa...` was still pending at last poll.

## Completed engineering slices

- ZeroTier Moon endpoint validation rejects loopback `127/8`; exact lifecycle #47737928673 **PASS** on `39e156e11b775fb0d736b21f8351501f7527a382`.
- XY-C1 on `39e156e...` completed Build/TRX/artifact (**L3 PASS**); artifact #16025325558, 12,960,542 bytes, SHA-256 `17a19506a3db7429f030629bc9b92f62c80c3a71392256436a807a80fbae53ad`.
- On `1e698253...`, Process inventory #47740274479 and AI handoff #47740274547 **PASS**.
- On `8c632378...`, Process inventory #47740511882, AI handoff #47740511828, XY-C1 #47740511845 and unrelated MiniUPnP/802.1x workflows **PASS**. AdGuardHome config-security #47740511810 **FAIL** in the race regression because of the subshell counter issue described above.
- Process identity workflow #47740763054 on `9c7cfafa...` was still running at last poll; it includes the updated helper extraction and direct argv-race fixture.

## Verification boundary

- `1e698253...`: AdGuardHome config-security #47740274478 failed on extra `done`; process identity #47740274636 failed because its isolated shell fixture omitted the new helper; both failures have separate test-only corrections.
- `8c632378...`: config-security #47740511810 failed at the argv-race assertion (counter state was lost across command-substitution subshells). Process inventory #47740511882, AI handoff #47740511828 and XY-C1 #47740511845 passed; exact XY artifact on this SHA therefore validates firmware L3 for that version (artifact information is available in the XY workflow output if needed).
- `9c7cfafa...`: Process identity #47740763054, XY-C1 #47740763038, AI handoff #47740763095, Process inventory #47740763016 and other push workflows were in progress at last poll. Exact config-security is not rerun on this commit because its file is unchanged from the previous SHA.
- No local shell test, local firmware build, physical router boot or physical flash was performed. L3 is only claimed for exact XY-C1 source SHAs that completed Build/TRX/artifact.

# Cross-session execution mandate

Recover once, then execute. Use one atomic main commit per logical slice. For a multi-file change, create every blob, one complete Git tree and one commit, then update main with `force:false` and `expected_sha` equal to the fetched parent. Never force-push, never modify the frozen backup, and never split one logical change into partial file commits. On PASS continue; on FAIL inspect job logs and repair; on PENDING continue independent work. Do not ask the user what to do next.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Every session MUST inspect live main, the frozen backup, relevant exact-head push Actions and the active task before ending. Record only materially changed facts; if the current handoff remains accurate, leave it untouched. The first next action must identify a concrete repository task. Before context exhaustion, finish the current safe slice, commit atomically and leave exact source SHA/test/CI status.

## Exact first action for the next GPT

1. Verify live `main` and frozen backup (expected `72f4f157a084f8184b9597ca5bf334b8080e5807`).
2. Inspect exact-head AdGuardHome config-security, process-identity, Process inventory, AI handoff and XY-C1 workflows on this fixture-counter correction. Check each failure from its job log; pending work does not block independent tasks.
3. Once both AdGuardHome host suites pass, continue a caller-backed P1 service-lifecycle or state-consistency defect in `REFACTOR_ROADMAP.md`; do not repeat the closed ZeroTier loopback or PR #1 audit.
4. Use one complete tree/commit for multi-file changes, non-forced expected-SHA updates only, and record exact test/CI evidence before context exhaustion.

