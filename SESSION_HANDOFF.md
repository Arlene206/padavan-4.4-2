# Cross-session execution mandate

Recover once, then execute. Before context exhaustion, finish the current safe slice and update this handoff with the source baseline, exact-SHA test evidence, and the next concrete task. Each logical task uses one atomic main commit: create all changed blobs and one complete Git tree before creating the commit, then advance `main` with a non-forced compare-and-swap using the expected SHA. Do not create development branches or PRs, and never alter the immutable backup.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Every session MUST inspect the live repository state, compare this handoff with the current main SHA and exact-head Actions, and record material changes before ending. If all checkpoint facts and the first action are already accurate, explicitly conclude the checkpoint with no file change and no no-op commit.

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`.
- `main` before this slice: `64657d732a1bf46999b25102aa07054eee6f8b43` (`fix(dogcom): correct parser patch hunks`); this slice creates a new complete-tree main commit.
- Immutable backup `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`; read-only and unchanged.
- PR #1 remains closed/unmerged; all valid work was ported directly to main in `74b66ff960457379518d13c723c44a3515e6a228`. No complete local checkout is available.

## Active task

- Dogcom CLI path guards remain implemented; exact SHA 457 host regression #52171229394 PASS.
- Exact SHA 64657 Dogcom workflow #52172473604 FAILED. Build step misleadingly reported success because `make | tee` did not enable pipefail; the log shows configparse Hunk #1 failed at line 49, Hunk #2 succeeded with fuzz 2, the CLI step then failed because the binary did not exist, and the DHCP/PPPoE parser regression step was skipped.
- The failed first hunk depended on a wide delimiter/context block despite only replacing the three tokenization lines. This follow-up narrows both parser hunks to the exact three-line source blocks and correct line positions, retaining the existing DHCP/PPPoE guard logic. The Dogcom workflow now enables `set -euo pipefail` in each shell step so package/patch failures cannot be hidden by `tee`.
- On SHA 64657, unrelated exact-head checks passed: 802.1x #52172473536, AI handoff #52172473520, Process inventory #52172473571 and MiniUPnP suites #52172473470, #52172473517, #52172473526, #52172473558, #52172473570, #52172473480. XY-C1 #52172473523 and DBDC #52172473531 were still running at last observation. They used the failed patch and cannot validate this follow-up.
- The module inventory now includes Dogcom; no L3 or physical router L4 validation is claimed.

## Verification boundary

- Exact SHA 457 Dogcom CLI host regression PASS.
- Exact SHA 64657 Dogcom CI FAIL; patch application did not complete and parser harness was skipped. Do not infer L2 success from the build step's prior green label because its pipeline masked the make status.
- This follow-up changes patch hunk scope and CI failure propagation; exact-head reruns must prove patch application, compiler warning gate, CLI invalid-path tests, and DHCP/PPPoE parser harness all PASS.
- Exact SHA 64657 XY-C1/DBDC runs were pending when checked and are stale for the new commit. Require same-SHA target Build, TRX/binary checks and artifact upload before L3.
- No local host test or MIPS build; no physical router L4.

## Exact first action for the next GPT

1. Inspect exact-head Dogcom workflow for this commit. Confirm `patch -N -p1` applies both parser hunks, the warning gate is clean, four CLI error cases pass, and the DHCP and PPPoE blank/whitespace/value-less parser tests both execute and pass.
2. Inspect same-SHA XY-C1 and both JCG DBDC board builds through Build, TRX/RC verification and artifact upload.
3. Fix any remaining exact-head failure before closing Dogcom; then resume the highest-priority independent P1 item in the roadmap (RC/PID 1 startup-result propagation or service lifecycle). Continue main-only atomic commits and preserve the immutable backup.
