# SESSION HANDOFF

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`.
- Live `main`: `cd2e3576bfaf2c1a098289b120570ff793c3be6c`; this checker-contract and handoff-wording correction is based on that exact SHA.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`; unchanged and read-only.
- No local checkout/compiler is available; local tests are NOT RUN. Physical-router boot/flash L4 is NOT VERIFIED.
- Legacy PR #1 is closed/unmerged; its CA/HMAC functions are superseded by newer current-main implementations.

## Active task

- Production AdGuardHome identity validates exact `-c/-w/-v` argv on both sides of its final executable-inode observation, preserves cmdline read failures as UNKNOWN and retains trailing empty arguments through the sentinel.
- The fixture cleanup in `cd2e3576...` fixed the earlier contamination: the complete AdGuardHome shell regression now passes, including both new cmdline I/O cases and all later stop/start tests.
- The config workflow then failed only in `scripts/check_adguardhome_config.py`: its new source assertion was over-escaped and expected two literal backslashes while the POSIX shell source correctly contains one. This correction checks the stable `adg_cmdline_args=$(tr ` prefix while preserving the separate sentinel, error-status and AWK classification assertions.
- AI docs workflow on `cd2e3576...` failed because handoff omitted the validator's exact-case phrase `Before context exhaustion`; this replacement includes it. Process inventory #47741648374 **PASS**; XY-C1 #47741648373 was pending at last poll.

## Completed engineering slices

- ZeroTier Moon endpoint validation rejects loopback `127/8`; exact lifecycle #47737928673 **PASS** on `39e156e11b775fb0d736b21f8351501f7527a382`.
- AdGuardHome exact source SHA `bfb55c2fc2bc60cb75979084e3b7cdc637968b42`: config-security #47740879951, Process inventory #47740879988, AI docs #47740879966 and XY-C1 #47740880021 all **PASS**, including Build/TRX/artifact.
- Dedicated AdGuardHome process identity #47740763054 **PASS** on `9c7cfafa528734fea19d0727389bd2b6f04e6f1f`; its test file was unchanged in later source descendants.
- Exact SHA `56097e7...`: Process inventory #47741332557, process identity #47741332568, HTTPD #47741332620, MiniUPnP UDP/NFQUEUE/select and 802.1x **PASS**. The config shell regression exposed stale fake procfs fixtures; AI surfaced the roadmap byte limit. Both have been corrected on `cd2e3576...`.
- Exact SHA `cd2e357...`: full AdGuardHome shell regression **PASS** after fixture cleanup; Process inventory #47741648374 **PASS**. The Python source checker and AI handoff docs are being repaired in this correction. XY-C1 was still running at last poll.

## Verification boundary

- `cd2e357...`: shell syntax and the full AdGuardHome config regression **PASS**. Static config/source contract **FAIL** only because the checker expected over-escaped tr tokens. AI docs **FAIL** only because the required capitalized phrase was missing. Process inventory **PASS**; XY-C1 **PENDING**.
- This correction changes only the checker assertion and handoff wording/log. Exact-head config-security, AI docs, Process inventory and XY-C1 need checking on the resulting SHA before closing the slice.
- No local shell test, local firmware build, physical router boot or physical flash was performed. The bfb firmware artifact does not validate the later cmdline I/O implementation.

# Cross-session execution mandate

Recover once, then execute. Use one atomic main commit per logical slice. For multi-file changes create all blobs, one complete Git tree and one parented commit, then update main with `force:false` and `expected_sha` equal to the fetched parent. Never force-push, never modify the frozen backup, and never split one logical change into partial file commits. On PASS continue; on FAIL inspect its own job log and repair; on PENDING continue independent work. Do not ask the user what to do next.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Every session MUST inspect live main, the frozen backup, relevant exact-head push Actions and the active task before ending. Record only material changes; if the handoff remains accurate, do not rewrite it. The first next action must identify a concrete task and exact SHA. Finish the current safe slice, commit atomically and record exact source/test/CI status. Before context exhaustion, leave the next session an accurate first action and exact evidence.

## Exact first action for the next GPT

1. Verify current `main` and frozen backup `72f4f157a084f8184b9597ca5bf334b8080e5807`.
2. Inspect exact-head config-security, AI handoff, Process inventory and XY-C1 Actions for this checker correction; diagnose failures from their own logs.
3. When the config checker and AI docs pass, close AdGuardHome cmdline I/O hardening using same-source XY-C1 evidence. Continue an independent caller-backed P1 task while XY-C1 is pending.
4. Keep multi-file work in one complete tree/commit with non-forced expected-SHA updates only; preserve backup as read-only.

