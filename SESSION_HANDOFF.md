# SESSION HANDOFF

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`.
- Live `main`: `8c6323788326b60a6f797c612e47ad6996725f67`; this process-identity harness follow-up is based on that exact SHA.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`; unchanged and read-only.
- No local checkout/compiler is available; local shell tests are NOT RUN. Physical-router boot/flash L4 is NOT VERIFIED.
- Legacy PR #1 is closed/unmerged (17 commits). Its CA staging and HMAC-stdin behavior are already represented by newer expanded main implementations; no stale PR content was cherry-picked.

## Active task

- Production AdGuardHome identity validates exact `-c/-w/-v` argv on both sides of its final executable-inode observation, alongside PID start_time and executable path.
- Config-security run #47740274478 on `1e698253...` failed at line 953 because the new test fixture retained a duplicate `done`; commit `8c632378...` removed it.
- Process-identity run #47740274636 on `1e698253...` failed because the isolated test extraction omitted the newly factored `adg_process_cmdline_matches()` helper; its log was inspected. This follow-up imports the helper, asserts it is invoked twice and injects a same-PID/same-start_time/same-executable-inode argv mutation during the second executable stat.

## Completed engineering slices

- ZeroTier Moon endpoint validation rejects loopback `127/8`; exact lifecycle #47737928673 **PASS** on `39e156e11b775fb0d736b21f8351501f7527a382`.
- XY-C1 on `39e156e...` completed Build/TRX/artifact (**L3 PASS**); artifact #16025325558, 12,960,542 bytes, SHA-256 `17a19506a3db7429f030629bc9b92f62c80c3a71392256436a807a80fbae53ad`.
- AI handoff docs #47740274547 and Process lifecycle inventory #47740274479 **PASS** on `1e698253...`.
- Corrective commit `8c6323788326b60a6f797c612e47ad6996725f67` removed the duplicate test terminator. Its config-security #47740511810, process inventory #47740511882, AI handoff #47740511828 and XY-C1 #47740511845 were still pending at the last poll.
- Legacy PR #1 is closed/unmerged and superseded by newer main implementations; no old source was imported.

## Verification boundary

- On `1e698253...`: AdGuardHome config-security #47740274478 **FAIL** at line 953 (duplicate `done`); process identity #47740274636 **FAIL** because helper was not extracted; Process inventory #47740274479 **PASS**; AI docs #47740274547 **PASS**; HTTPD #47740274421 **PASS**; MiniUPnP UDP #47740274409, NFQUEUE #47740274456, select #47740274620 and 802.1x #47740274442 **PASS**; XY-C1 #47740274452 remained pending.
- On `8c632378...`, the corrective commit's Actions were in progress at last poll; do not claim a result yet.
- No local shell test, local firmware build, physical router boot or physical flash was performed. L3 applies only to the earlier `39e156e...` firmware artifact.

# Cross-session execution mandate

Recover once, then execute. Use one atomic main commit per logical slice. For a multi-file change, create every blob, one complete Git tree and one commit, then update main with `force:false` and `expected_sha` equal to the fetched parent. Never force-push, never modify the frozen backup, and never split one logical change into partial file commits. On PASS continue; on FAIL inspect job logs and repair; on PENDING continue independent work. Do not ask the user what to do next.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Every session MUST inspect live main, the frozen backup, relevant exact-head push Actions and the active task before ending. Record only materially changed facts; if the current handoff remains accurate, leave it untouched. The first next action must identify a concrete repository task. Before context exhaustion, finish the current safe slice, commit atomically and leave exact source SHA/test/CI status.

## Exact first action for the next GPT

1. Verify live `main` and frozen backup (expected `72f4f157a084f8184b9597ca5bf334b8080e5807`).
2. Inspect exact-head AdGuardHome config-security, process-identity, Process inventory, AI handoff and XY-C1 Actions on this follow-up commit; inspect each failed job's own logs.
3. Once AdGuardHome regressions pass, continue a caller-backed P1 service-lifecycle or state-consistency item in `REFACTOR_ROADMAP.md`; do not repeat the ZeroTier 127/8 or legacy PR #1 audits.
4. Keep multi-file fixes as one tree/commit and update main only with a non-forced expected-SHA compare-and-swap. Checkpoint exact source/test/CI status before context exhaustion.

