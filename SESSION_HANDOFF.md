## 2026-12-29 continuation checkpoint — storage stop checker repair

## Current repository state

- Production commits: `a5a1481b923a222265fd33bd75d41432bfb7491e` fixes PID 1 LAN caller errno propagation; `d09260ecb80a51c4eb5d9b75eff45f7626c14a3b` fixes watchdog NTP refresh errno; `65364afbb103b91cbb57d007c3def9a24bbf76c7` restores errno after eight wireless AP startup preflight diagnostics; current `2c3ee005c5ad1e7fddedeb4928b7195fe51773a1` fixes MTD Optware stop errno across early/final diagnostics.
- `2c3ee` Storage daemon start/stop errno run #52478968145 passed both C policy binaries, then failed because a compacted C-body matcher retained spaces inside the SIG_BLOCK diagnostic. Commit `5ce03b8` normalized that expected string. While the exact rerun was pending, a second adjacent matcher defect was found: the final worker/group diagnostic prefix also needed the same normalization; this commit fixes it. No production or C policy code changes in either checker follow-up.
- Exact `2c3ee` PASS: AI handoff docs #52478968081, Process lifecycle inventory #52478967931, Router mode NVRAM #52478968136, WAN route #52478967808, workflow-size #52478967955, watchdog signal lifecycle #52478968063. At last poll Storage hotplug #52478968157, Process fail-closed #52478968037, XY-C1 #52478967914, Wireless DBDC #52478967895 and NVRAM audit #52478968146 remained in progress.
- Previous Process lifecycle run #52478515848 on `8447e38` was cancelled; it is superseded by current `2c3ee` Process lifecycle run #52478967931 PASS and fail-closed run #52478968037, not a pass on the old SHA.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14` remains immutable at `72f4f157a084f8184b9597ca5bf334b8080e5807`; never touch it.

## Active task

Verify the complete storage errno checker matcher repair on its exact SHA. Inspect both dedicated storage-stop and broad hotplug Actions; repair any further assertion or sanitizer failure. Poll process fail-closed, XY-C1, DBDC and NVRAM audit. Continue separate confirmed P1 production work while CI is pending.

## Verification boundary

- Storage stop implementation and two C policy tests passed on `2c3ee`, but its overall dedicated workflow is FAIL due only to the Python checker's whitespace-matcher error. The new checker-only repair needs an exact-SHA PASS.
- L3 requires same-SHA XY-C1 Build, TRX and artifact upload PASS. No physical-router L4 claim.

## Exact first action for the next GPT

Fetch live `main`; inspect exact-head Storage daemon start/stop errno and USB storage hotplug runs after the two compacted-diagnostic matcher repairs. Poll Process fail-closed, XY-C1, Wireless DBDC and NVRAM audit. Fix any failure from its job logs; then continue a distinct P1 source defect without waiting. Startup recovery has already been completed once; do not repeat it or modify frozen backup.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Every session MUST inspect the live repository state and exact-head Actions before ending. Record material changes to CI conclusions, the engineering baseline, active task, validation boundary and exact first action. If all checkpoint facts and the first action are already accurate, explicitly conclude the check with no file change and no commit.

# Cross-session execution mandate

One logical task, one atomic main commit: use Git data APIs to create all blobs, one tree and one commit, then update `main` with non-forced compare-and-swap against the expected parent SHA. Before context exhaustion, finish the safe source/test slice, inspect its exact-SHA Actions, and update this handoff when material facts change. Never force-push or expose partial multi-file commits. Do not ask the user what to do next.
