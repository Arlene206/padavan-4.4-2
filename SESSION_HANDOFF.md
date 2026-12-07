# SESSION HANDOFF

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`.
- Live `main`: `1e6982530a17662bb8644cf871072a9a26216560`; this corrective test-only slice is based on that exact SHA.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`; verified unchanged and must remain read-only. Branch inventory contains only `main` and this backup.
- No local checkout/compiler is available; local tests are NOT RUN. Physical-router boot/flash L4 is NOT VERIFIED.
- Legacy PR #1 is closed and unmerged (17 commits). Its CA staging/HMAC-stdin changes are superseded by newer, expanded implementations already on main; do not cherry-pick its older source or documentation.

## Active task

- Production AdGuardHome process identity now validates the exact `-c/-w/-v` argv both before and after its final executable-inode observation, in addition to PID start_time and executable checks.
- First exact-head config-security run #47740274478 on `1e6982530a17662bb8644cf871072a9a26216560` passed shell syntax and the earlier runtime cases but failed at test line 953: the newly inserted execve fixture accidentally retained a duplicate `done`. This commit removes that one extra loop terminator; it does not alter production source.
- The new fixture changes only procfs cmdline during the second executable stat, retaining PID/start_time/executable identity, and expects the identity check to reject the altered argv. The corrected test and source checker need exact-head rerun.

## Completed engineering slices

- ZeroTier Moon endpoint validation rejects loopback `127/8`; exact lifecycle run #47737928673 **PASS** on parent `39e156e11b775fb0d736b21f8351501f7527a382`.
- XY-C1 firmware on `39e156e...` completed Build/TRX/artifact (**L3 PASS**); artifact #16025325558, 12,960,542 bytes, SHA-256 `17a19506a3db7429f030629bc9b92f62c80c3a71392256436a807a80fbae53ad`.
- AI handoff docs run #47740274547 **PASS** on exact SHA `1e698253...`; Process lifecycle inventory #47740274479 **PASS** on the same SHA.
- AdGuardHome production/test/checker commit `1e698253...` added shared exact-argv validation before and after the final executable check and a same-inode execve race regression; its first config-security run failed only on the duplicated test terminator now removed.
- Parent AdGuardHome source/test/checker SHAs before that change: `5f3b05051e65337c5eb36d2ef929eea09a560117`, `86432b1444ed351c38afcc3cae5f77899f1a0c69`, `e04eea48c436e3ff45cc895a9b2711a74219e151`.

## Verification boundary

- On `1e6982530a17662bb8644cf871072a9a26216560`: AI handoff docs #47740274547 **PASS**; Process lifecycle inventory #47740274479 **PASS**; AdGuardHome config security #47740274478 **FAIL** at shell test line 953 due to duplicate `done`; shell syntax step itself **PASS**. The Python checker was skipped after the shell test failure.
- AdGuardHome process identity race #47740274636 and XY-C1 #47740274452 were still in progress at the last completed poll; HTTPD security #47740274421 also remained in progress. Recheck relevant exact-head descendants where appropriate; never treat these as PASS.
- No local shell test, local firmware build, physical router boot or physical flash was performed. The only verified firmware L3 is for parent `39e156e...`, not the newer AdGuardHome commits.

# Cross-session execution mandate

Recover once, then execute. Use one atomic main commit per logical slice. For a multi-file change, create every blob, one complete Git tree and one commit, then update main with `force:false` and `expected_sha` equal to the fetched parent. Never force-push, never modify the frozen backup, and never split one logical change into partial file commits. On PASS continue; on FAIL inspect job logs and repair; on PENDING continue independent work. Do not ask the user what to do next.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Every session MUST inspect live main, the frozen backup, relevant exact-head push Actions and the active task before ending. Record only materially changed facts; if the current handoff remains accurate, leave it untouched. The first next action must identify a concrete repository task. Before context exhaustion, finish the current safe slice, commit atomically and leave exact source SHA/test/CI status.

## Exact first action for the next GPT

1. Fetch current `main` and verify the frozen backup remains `72f4f157a084f8184b9597ca5bf334b8080e5807`.
2. Check exact-SHA AdGuardHome config-security and AI handoff Actions for the corrective commit; inspect the shell regression and Python checker results. Also poll the still-pending XY-C1 and AdGuardHome process identity runs for `1e698253...` as historical evidence only.
3. If config-security passes, continue the next caller-backed P1 service-lifecycle or state-consistency defect in `REFACTOR_ROADMAP.md`; do not repeat the already closed ZeroTier loopback or stale PR #1 audit.
4. For every multi-file change, create all blobs, one full tree and one commit, then update main only with a non-forced expected-SHA compare-and-swap. Update this handoff before context exhaustion with exact commit/test/CI results.

