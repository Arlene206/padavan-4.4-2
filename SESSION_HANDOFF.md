# SESSION HANDOFF

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`.
- Live `main`: `bfb55c2fc2bc60cb75979084e3b7cdc637968b42`; this cmdline I/O hardening slice is based on that exact SHA.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`; unchanged and read-only.
- No local checkout/compiler is available; local shell tests are NOT RUN. Physical-router boot/flash L4 is NOT VERIFIED.
- Legacy PR #1 remains closed/unmerged and superseded by newer main implementations; no stale source was cherry-picked.

## Active task

- AdGuardHome identity now revalidates exact `-c/-w/-v` argv on both sides of the last executable-inode check. Current review found one more fail-closed gap: the original `tr | awk` pipeline masked a `tr` read error behind AWK's status, classifying unreadable cmdline as a mismatch (ABSENT) instead of UNKNOWN. Command substitution also strips all trailing newlines, so an empty extra argument could be hidden.
- This slice captures the `tr` result and its exit status separately, adds a dot sentinel so trailing empty argv remains represented, preserves UNKNOWN when procfs read fails while the PID directory exists, and adds two focused regression cases. The source checker pins those semantics.
- Earlier fixture corrections are complete: the duplicate `done` was removed, process-identity harness imports the extracted helper, and the config race counter now persists through the stat command substitutions.

## Completed engineering slices

- ZeroTier Moon endpoint validation rejects loopback `127/8`; exact lifecycle #47737928673 **PASS** on `39e156e11b775fb0d736b21f8351501f7527a382`.
- AdGuardHome exact-head on `bfb55c2fc2bc60cb75979084e3b7cdc637968b42`: config-security #47740879951 **PASS**, Process inventory #47740879988 **PASS**, AI handoff #47740879966 **PASS**, and XY-C1 #47740880021 **PASS** through Build/TRX/artifact. Thus the AdGuardHome same-inode argv revalidation production change has firmware L3 evidence on this exact source tree.
- Dedicated AdGuardHome process-identity workflow #47740763054 **PASS** on `9c7cfafa528734fea19d0727389bd2b6f04e6f1f` (its process test was unchanged in the bfb descendant).
- On bfb, HTTPD-independent MiniUPnP UDP, NFQUEUE, select and 802.1x event-loop workflows also **PASS**.
- Legacy PR #1 CA staging and HMAC-stdin functions are already implemented in newer current-main versions; do not re-port its older diff.

## Verification boundary

- The bfb SHA above completed all relevant checks: AdGuardHome config-security, process inventory, AI docs and XY-C1 all **PASS**. Firmware L3 evidence covers Build, TRX verification and artifact upload for that SHA. Physical router L4 remains NOT VERIFIED.
- The AdGuardHome process-identity shell regression #47740763054 passed on 9c; the bfb descendant changed only config-security test/docs, not that process identity test.
- New cmdline-read-error and trailing-empty-argv tests/checker/source changes in this commit have not yet run on an exact head. No local shell test, local firmware build, or hardware test was performed.

# Cross-session execution mandate

Recover once, then execute. Use one atomic main commit per logical slice. For a multi-file change, create every blob, one complete Git tree and one commit, then update main with `force:false` and `expected_sha` equal to the fetched parent. Never force-push, never modify the frozen backup, and never split one logical change into partial file commits. On PASS continue; on FAIL inspect job logs and repair; on PENDING continue independent work. Do not ask the user what to do next.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Every session MUST inspect live main, the frozen backup, relevant exact-head push Actions and the active task before ending. Record only materially changed facts; if the current handoff remains accurate, leave it untouched. The first next action must identify a concrete repository task. Before context exhaustion, finish the current safe slice, commit atomically and leave exact source SHA/test/CI status.

## Exact first action for the next GPT

1. Verify current `main` and the frozen backup SHA `72f4f157a084f8184b9597ca5bf334b8080e5807`.
2. Check exact-head AdGuardHome config-security, process-identity, Process inventory, AI handoff and XY-C1 Actions for the new cmdline I/O commit. Diagnose any failed job using its own log.
3. When the new cmdline regressions pass, continue with the next caller-backed P1 lifecycle/state-consistency defect in `REFACTOR_ROADMAP.md`; avoid re-auditing completed ZeroTier or legacy PR #1 work.
4. Keep each logical multi-file change in one complete Git tree/commit and use only non-forced expected-SHA updates; checkpoint exact test and CI evidence before context exhaustion.

