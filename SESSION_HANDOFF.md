# Current handoff — 2026-12-02

## Current repository state

- Current main parent for this append-cache slice: `54e82d352d80353a4e26d832126012d33370b5b0`.
- Frozen backup: `backup/pre-plugin-overhaul-2026-11-14` = `72f4f157a084f8184b9597ca5bf334b8080e5807` (read-only; unchanged).
- UDB public read APIs validate physical record boundaries and clear stale payload caches on rejected/tombstone reads. Successful EMPTY-header writes invalidate writer caches; exact-fit compaction synchronizes the retired source cursor; relative cursor probes detach temporary record views from caller-owned payload arrays.
- Exact `54e82d3`: SkipDBv2 #46840986771 PASS; NVRAM #46840986226 PASS; AI handoff #46840986288 PASS; Process #46840986808 PASS; 802.1x #46840986244 PASS; MiniUPnP select/NFQUEUE/UDP #46840986188/#46840986396/#46840986266 PASS.
- Exact `54e82d3` XY-C1 #46840986723 was still in `Build XY-C1`; TRX verification and artifact upload were PENDING at last poll. No L3 claim for this SHA. Hardware L4 remains NOT VERIFIED.
- This slice fixes a separate stale-cache case: `UDBRecords_newRecord()` reuses `records->record` at EOF, but `UDBRecord_saveWithDatum_()` previously retained bytes loaded from a different row after appending the new header and payload. The cache is now cleared only after the full payload write succeeds.

## Active task — verify append cache invalidation

1. Require exact-head SkipDBv2 source contracts, Configure, complete build and all CTest cases.
2. Confirm the append regression loads row A, appends row B through the same cursor, observes an empty cache, commits, and reads row B back correctly.
3. Poll exact-SHA XY-C1 Build/TRX/artifact independently; claim L3 only when all three pass on the same SHA. Hardware L4 is not verified.
4. Continue bounded UDB persistence review while preserving O(1) PID-index runtime lookups.

## Cross-session execution mandate

Before context exhaustion, finish the active safe slice in one atomic main commit per logical task, inspect exact-SHA Actions, and update this handoff. Keep the frozen backup untouched, preserve O(1) PID-index lookup behavior, and never claim tests or firmware validation without exact evidence.

## Exact first action for the next GPT

1. Verify current `main` and frozen backup refs.
2. Poll the exact current main SHA's SkipDBv2, NVRAM and XY-C1 runs. Inspect failure logs; PENDING/CANCELLED is not PASS.
3. Verify `test_append_invalidates_reused_record_cache` and the source-checker ordering contract on the same SHA.
4. Continue bounded UDB write/recovery review; preserve O(1) PID-index reads.
5. Claim firmware L3 only with same-SHA Build XY-C1, TRX verification, and artifact upload. Hardware/router L4 remains NOT VERIFIED.
