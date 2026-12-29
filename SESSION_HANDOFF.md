## 2026-12-28 continuation checkpoint — current

## Current repository state

- Source/test parent SHA: `7a546f6e1cbe8e25b359ffb315f84b4234a86f82`. This checkpoint fixes the regression test double for partitioned whole-disk rollback and performs the required rolling dev-log archive.
- Frozen archive branch `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`. Never modify it. Startup recovery and backup-branch audit were already completed; do not repeat.
- Main-only atomic workflow: create all blobs, one complete tree and one commit, then update `main` non-forced with `expected_sha`. Re-fetch live main before every write.

## Active task

Close the partitioned whole-disk storage rollback regression.

- Exact-head USB storage run #52453255660 on `7a546f6e1cbe8e25b359ffb315f84b4234a86f82` failed at the ASan/UBSan policy binary. The test double for the whole-device callback incremented `fixture.calls` without consuming/checking the expected `sda` slot, so the next child callback compared against the wrong expected entry. The test double now validates the whole-device callback and the fixture expects `sda`, `sda1`, `sda2` in order. Product code did not cause this failure.
- The test asserts that an mdev whole-disk ADD can return success while mounting nothing; the production fresh-inventory confirmation turns this no-op into `EIO`, while both active child partitions are still attempted and the whole restore remains failed.
- The handoff-doc workflow #52453255729 failed because root `dev_log.md` had 123 entries, violating the 20–119 rolling window. Archived the oldest 100 complete records to `docs/dev-log/2026/12/part-091.md`, retained 23 newest records, and indexed the new shard in `docs/dev-log/INDEX.md`.
- Exact-head XY-C1 firmware validation #52453255768 was IN_PROGRESS at last poll; target build/TRX/artifact success is not established. Other workflows on the parent SHA passed: HTTPD auth, MiniUPnP options parser, NFQUEUE/SSDP framing, AP/router checked consumer, network/lease safety, UDP framing, select bounds, 802.1x, process-lifecycle inventory, SSDP M-SEARCH, and NVRAM transaction audit. USB storage #52453255660 and handoff #52453255729 were the two failures addressed in this checkpoint.

## Verification boundary

- The updated storage policy test and documentation archive have not yet been run by Actions on the new head. Do not report them PASS until exact-head USB storage hotplug and AI handoff documentation workflows complete successfully.
- XY-C1 workflow #52453255768 was still IN_PROGRESS at the last observed poll on the parent SHA; do not claim target build/TRX/artifact success or physical-router L4 validation until a later exact-head result confirms it.
- Older SHA results do not validate the new checkpoint commit.

## Exact first action for the next GPT

Read live `main` and poll the exact-head USB storage hotplug, AI handoff docs, and XY-C1 workflows. Inspect any failed job log and repair the causal issue. If both storage and handoff pass, continue with a concrete next P1 defect supported by a production caller and regression; do not re-audit the completed startup or storage recovery work.

## Mandatory handoff checkpoint

Every session MUST inspect the live repository state before ending. The checkpoint is mandatory; a document edit is conditional. If all facts and the first action remain accurate, leave this file untouched and do not create a no-op commit.

# Cross-session execution mandate

Use one atomic main commit per logical source/test slice. Before context exhaustion, finish the current safe slice, run its tests, commit and check exact-SHA Actions, then leave a factual first action for the next GPT. Continue across conversations; recover once, then execute. Do not ask the user what to do next.
