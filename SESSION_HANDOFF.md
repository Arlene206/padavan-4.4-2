## Current repository state

- Repository: `Arlene206/padavan-4.4-2`; active branch: `main`. Parent for the handoff-contract repair: `146f5c8adca30ff4ac1ad37db6d5a68dfaae04a0`; fetch the live ref before future writes.
- Frozen archive branch `backup/pre-plugin-overhaul-2026-11-14` remains at `72f4f157a084f8184b9597ca5bf334b8080e5807`; immutable/read-only.
- PR #1 remains closed and unmerged.
- QMI response arena/parser: `7d67423`; generator local declaration: `c6d166e`; WMS odd-digit BCD: `066d7fd`; WMS checker: `ba732e5`; generator executable mode: `36dd227`.
- NVRAM profile directory durability: `2cf0b5d`; test fixture counter reset: `146f5c8`.

## Active task

- NVRAM profile publication fsyncs its containing directory after atomic rename and reports a parent-sync error without claiming durability.
- The first regression failure was caused by the test retaining `directory_fsync_calls` across independent cases; `146f5c8` now invokes `reset_faults()` before the second successful save. The NVRAM profile workflow passed on that exact SHA.
- The same `146f5c8` handoff run failed because an earlier handoff edit replaced the required end-of-session checkpoint and cross-session execution sections with a short “Execution contract”. This commit restores the validator's mandatory contract without changing source behavior.

## Exact-head Actions checkpoint

- Parent `146f5c8adca30ff4ac1ad37db6d5a68dfaae04a0`:
  - NVRAM profile durability #46166255440: completed / success.
  - HTTPD authentication/security #46166255377: completed / success.
  - Process lifecycle inventory #46166255445: completed / success.
  - AI handoff documentation #46166255470: completed / failure; checker reported that the current handoff did not require an end-of-session accuracy checkpoint.
  - NVRAM transaction audit #46166255407: completed / success.
  - XY-C1 firmware validation #46166255402: completed / success as a host-only workflow, but Build XY-C1, TRX verification and artifact upload were skipped by the production-input detector. This is NOT L3 firmware validation; the generator executable-mode repair still lacks a Build/TRX/artifact run.
- The current handoff-only repair requires a fresh exact-head AI check. Earlier parent/push status is not evidence for this SHA.

## Verification boundary

- L1: the NVRAM test failure was a fixture-state leak; the production helper was not implicated. The NVRAM profile, HTTPD and Process checks passed on `146f5c8`.
- L2: test fixture correction has exact-head GitHub PASS; this handoff repair needs exact-head AI validation.
- L3: no XY-C1 Build/TRX/artifact PASS is claimed for this handoff-only commit.
- L4: physical router/NVRAM flash behavior NOT VERIFIED.

## Exact first action for the next GPT

1. Fetch live main and inspect exact-head AI handoff validation for this repair. Confirm it accepts the mandatory checkpoint and execution sections.
2. Check NVRAM audit and XY-C1 run outcomes for the relevant production-source SHA; verify Build XY-C1, TRX validation and artifact upload before recording L3.
3. On PASS, continue with the next independent userland stability/security defect. Do not repeat completed QMI/WMS parser, odd-digit BCD or NVRAM profile directory-fsync work.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Every session MUST inspect live refs, current main, exact-head Actions, verification limits and the first action before ending. If all checkpoint facts remain accurate, explicitly conclude the checkpoint with no file change and no commit. Do not create a no-op commit.

## Cross-session execution mandate

Before context exhaustion, finish the current bounded source slice, commit atomically, inspect Actions for that exact SHA and leave the next GPT an accurate first action.

- one atomic main commit per logical task: create all blobs, one complete Git tree and one commit, then update `main` with `force:false` and the expected parent SHA. Preserve existing executable file modes.
- PASS continues to the next issue; FAIL requires causal diagnosis and repair; PENDING permits independent work without waiting.
- Do not fabricate tests, commits, build results, firmware artifacts or physical-device checks. L4 must remain explicit when no hardware was tested.
