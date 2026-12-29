## 2026-12-29 continuation checkpoint — Optware worker start errno

## Current repository state

- Production fixes: `a5a1481b923a222265fd33bd75d41432bfb7491e` PID 1 LAN caller errno propagation; `d09260ecb80a51c4eb5d9b75eff45f7626c14a3b` watchdog NTP refresh errno; `65364afbb103b91cbb57d007c3def9a24bbf76c7` eight wireless AP startup preflight errno restorations; `2c3ee005c5ad1e7fddedeb4928b7195fe51773a1` MTD Optware stop errno restoration.
- `9d4a070624681b39b714f3a869b86729d9f195b5` fixed the second compacted-diagnostic matcher in `check_storage_service_stop_errno.py`. The dedicated Storage run #52479413889 was still running at last poll; the predecessor `2c3ee` C policy binaries passed but overall run failed on the two successive Python literal-whitespace matchers, now normalized.
- `2c3ee` USB storage hotplug #52478968157, Process fail-closed #52478968037, Process inventory #52478967931, NVRAM audit #52478968146, Router mode #52478968136, WAN route #52478967808, workflow-size #52478967955, AI handoff #52478968081 and watchdog signal/lifecycle #52478968063 completed PASS. XY-C1 #52478967914 and Wireless DBDC #52478967895 remained in progress at last poll; no L3 claim.
- New production defect: `rwfs_optware_start_worker()` returned `-1` for busy/unretired worker identity and command formatting/length errors without setting a stable errno. The current slice sets `EBUSY` for the ownership guard; adds a tested mapper for `snprintf` failure (original errno or `EIO`), overlong buffer (`E2BIG`), invalid capacity (`EINVAL`) and success; restores the mapped error after diagnostics.
- The existing dedicated storage workflow already path-filters `common_ex.c`, Optware policy/test files and the shared checker, and compiles/runs the C policy suite. Its exact-SHA run for this slice still needs to execute.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14` remains immutable at `72f4f157a084f8184b9597ca5bf334b8080e5807`; never modify/delete it or work on `work/*` refs.

## Active task

Validate the Optware stop checker repairs and new worker-start errno behavior on the next exact SHA via Storage daemon start/stop errno and USB storage hotplug Actions. Repair any compile/source-contract failure; poll outstanding XY-C1 and Wireless DBDC jobs. Continue a separate verified P1 source slice while CI is queued.

## Verification boundary

- The stop implementation and C policy test passed on `2c3ee`, but its dedicated checker failed at compacted diagnostic string matching; the two matcher fixes are at `5ce03b8` and `9d4a070`. The `9d4a` dedicated workflow was in progress at last poll.
- The new worker-start production/test change has not yet been validated on its exact commit SHA. Firmware L3 still requires same-SHA Build, TRX and artifact upload PASS. Physical-router L4 remains NOT VERIFIED.

## Exact first action for the next GPT

Fetch live `main` and inspect exact-head Storage daemon start/stop errno and USB storage hotplug runs for the worker-start change. Check source-order assertions and GNU89 tests; fix failures from job logs. Poll XY-C1/DBDC status for `2c3ee`. Then continue another concrete caller-backed P1 defect while independent Actions are pending. Startup recovery has already been done; do not repeat it or touch the frozen backup.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Every session MUST inspect the live repository state and exact-head Actions before ending. Record material changes to CI conclusions, the engineering baseline, active task, validation boundary and exact first action. If all checkpoint facts and the first action are already accurate, explicitly conclude the check with no file change and no commit.

# Cross-session execution mandate

One logical task, one atomic main commit: use Git data APIs to create all blobs, one tree and one commit, then update `main` with non-forced compare-and-swap against the expected parent SHA. Before context exhaustion, finish the safe source/test slice, inspect its exact-SHA Actions, and update this handoff when material facts change. Never force-push or expose partial multi-file commits. Do not ask the user what to do next.
