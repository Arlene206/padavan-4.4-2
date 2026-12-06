# SESSION HANDOFF

## Cross-session execution mandate

Recover once, then execute. Use one atomic main commit per logical slice: create all blobs, one complete tree and one commit; update main only with force:false and expected_sha equal to the parent head. Never force-push. Do not repeat the completed startup audit.

## Current repository state

- Repository: Arlene206/padavan-4.4-2; parent before this slice: 091af2d0d2da209f717815f13a91e8185d3567b0.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`; read-only.
- Root `dev_log.md` has 48 records before this commit and 49 after it, below the 120-record rotation threshold.

## Active task

1. P2 — Make `safe_fread()` and `safe_fwrite()` retry EINTR only for byte-sized elements. The stdio API reports complete elements, not any partial final element already consumed or produced. Retrying a size>1 request from `ret * size` could discard an interrupted partial read or duplicate an interrupted partial write.
2. Both helpers now gate EINTR retry on `size == 1`, where returned progress is an exact byte offset. For multi-byte items they return the partial complete-element count and leave the stream error visible to the caller. A GNU89 ASan/UBSan regression pins the policy; the static source contract verifies both production loops use it.
3. Parent SHA `091af2d0d2da209f717815f13a91e8185d3567b0` added preservation of `fd2str()` realloc errno. Its shared-stdio run #47707703900 was IN_PROGRESS at last poll; XY-C1 #47707703890 and numerous host actions were also IN_PROGRESS/QUEUED. Do not transfer these results to this commit.
4. Earlier exact-head validation: `_eval()` redirection regression on `ce59572090bed595f6523ae6fd54082bd78a44d7` passed (#47707447585). FRP storage path trust regression on `345aa0db94c1af7d797edf1d18dd617d5356a482` passed (#47707234646).
5. No local checkout is available; local C tests and Python source checking were NOT RUN. Exact-head shared-stdio run and XY-C1 Build/TRX/artifact must pass before marking firmware L3. Physical router L4 remains NOT VERIFIED.

## Exact first action for the next GPT

Fetch live main and inspect the exact-push shared-stdio run for this slice. Confirm byte-sized EINTR policy regression and `check_shutils_io_retry.py` PASS alongside fd2str allocation/short-read, text comparison and chomp suites; repair any causal failure. Then confirm exact-head XY-C1 Build, TRX verification and artifact upload all SUCCESS. Continue another source-backed task while independent workflows are pending.

## Verification boundary

- Host Actions L2, firmware artifact L3 and physical router L4 are separate evidence levels.
- No local build or host test is claimed without actual execution.
- Parent-SHA Actions do not validate this commit.

## Verification discipline

Report exact SHA/run evidence only; do not infer firmware L3 from host tests or hardware L4 from CI.

## Mandatory handoff checkpoint

Before ending, inspect live main, exact-SHA Actions, dev-log count and frozen backup SHA. Update documents only for material handoff changes; do not create no-op commits.
