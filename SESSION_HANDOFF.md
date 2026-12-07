# SESSION HANDOFF

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`.
- Parent live `main`: `39e156e11b775fb0d736b21f8351501f7527a382`; current slice is built on this exact parent.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`; immutable and unchanged. The branch inventory contains only `main` and this backup.
- No local checkout or target compiler is available in this session; local shell tests are NOT RUN. Physical-router boot/flash L4 is NOT VERIFIED.
- The legacy PR #1 is closed and unmerged (17 commits). Its CA trust-store and HMAC privacy functionality is already present on current main in newer, expanded implementations: private staged CA publication in `copyscripts.sh`, HMAC helper over stdin in `aliddns.sh`, and both HMAC/session tools in the current package Makefile. The PR versions are smaller/older; do not cherry-pick the stale branch or its historical documentation.

## Active task

- AdGuardHome process identity currently verifies PID start_time, the executable inode/path, exact `-c/-w/-v` argv, then rechecks executable and start_time before allowing a PID to be signalled.
- A same-inode `execve()` can keep PID, start_time and executable inode unchanged while replacing argv after the first cmdline read. The previous code did not read cmdline again after the final executable stat, leaving a stale-argv authorization window.
- This slice adds a shared exact-argv validator, invokes it both before and after the final executable observation, adds a deterministic procfs mutation regression, and extends the source checker to pin the ordering. Exact-head Actions for the new commit must establish the outcome.

## Completed engineering slices

- ZeroTier Moon endpoint validation rejects the full loopback `127/8` block; exact ZeroTier lifecycle #47737928673 **PASS** on `39e156e11b775fb0d736b21f8351501f7527a382`.
- XY-C1 firmware on the same source SHA completed Build, TRX verification and artifact upload (**L3 PASS**); artifact #16025325558, 12,960,542 bytes, SHA-256 `17a19506a3db7429f030629bc9b92f62c80c3a71392256436a807a80fbae53ad`.
- The exact-source AI handoff documentation run #47737928443 **FAILED** only because this document omitted the required end-of-session accuracy-checkpoint sentence. This replacement handoff contains that exact contract; rerun on the new SHA.
- AdGuardHome current production/test/checker parents were `5f3b05051e65337c5eb36d2ef929eea09a560117`, `86432b1444ed351c38afcc3cae5f77899f1a0c69`, and `e04eea48c436e3ff45cc895a9b2711a74219e151`.

## Verification boundary

- Parent `39e156e11b775fb0d736b21f8351501f7527a382`: ZeroTier lifecycle #47737928673 completed SUCCESS; XY-C1 firmware #47737928649 completed SUCCESS with Build/TRX/artifact; AI handoff docs #47737928443 completed FAILURE for the missing checkpoint sentence described above.
- The current AdGuardHome source/test/checker changes have not yet been validated by Actions. Do not infer PASS from older AdGuardHome runs on ancestor SHAs.
- No local test, local firmware build, physical router boot, or physical flash was performed. Firmware L3 exists only for the exact parent SHA above; current slice L3 is pending until its own XY-C1 run completes.

# Cross-session execution mandate

Recover once, then execute. Use one atomic main commit per logical slice. For a multi-file change, create every blob, one complete Git tree and one commit, then update main with `force:false` and `expected_sha` equal to the fetched parent. Never force-push, never modify the frozen backup, and never split one logical change into partial file commits. On PASS continue; on FAIL inspect job logs and repair; on PENDING continue independent work. Do not ask the user what to do next.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Every session MUST inspect live main, the frozen backup, relevant exact-head push Actions and the active task before ending. Record only materially changed facts; if the current handoff remains accurate, leave it untouched. The first next action must identify a concrete repository task. Before context exhaustion, finish the current safe slice, commit atomically and leave exact source SHA/test/CI status.

## Exact first action for the next GPT

1. Fetch current live `main` and confirm the frozen backup still points to `72f4f157a084f8184b9597ca5bf334b8080e5807`; do this once, not as a repeated broad audit.
2. Fetch push Actions for the exact new main SHA. Inspect AdGuardHome config security, AI handoff docs, Process lifecycle and XY-C1 results; diagnose every FAILED job from its own logs. PENDING is not a reason to wait when another independent source task is available.
3. If the AdGuardHome regression passes, continue the next caller-backed P1 service-lifecycle or state-consistency item in `REFACTOR_ROADMAP.md`; do not reopen the already covered ZeroTier loopback or legacy PR #1 work.
4. Use a complete Git tree and one parented commit for every multi-file logical slice, then update main with a non-forced expected-SHA compare-and-swap. Before context exhaustion, checkpoint the exact new SHA and test/CI results here.

