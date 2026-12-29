## 2026-12-29 continuation checkpoint — Optware checker assertion scope

## Current repository state

- Production fixes: `a5a1481b923a222265fd33bd75d41432bfb7491e` fixes PID 1 LAN caller errno propagation; `d09260ecb80a51c4eb5d9b75eff45f7626c14a3b` fixes watchdog NTP refresh errno; `65364afbb103b91cbb57d007c3def9a24bbf76c7` restores errno after eight wireless AP preflight failures; `2c3ee005c5ad1e7fddedeb4928b7195fe51773a1` fixes MTD Optware stop errno; `f0cf8f0bb85cab12e0de5c5870daf993de641a04` fixes Optware worker busy/command preflight errno and adds policy coverage.
- Current parent main before AP-client patch: `2acdcd69b640bc89686a1be1ccf4f9d37e51bfc5` only normalizes the two Optware worker diagnostic source-check strings; no production change.
- `5ce03b8` and `9d4a070` each repaired a successive whitespace mismatch in the stop checker. The exact Storage daemon run #52479413889 on `9d4a070` was still in progress at last poll; its result does not include the new worker-start code from `f0cf8f0`.
- The worker-start checker added on `f0cf8f0` had two remaining expected-message strings with spaces even though it compacts the C function by removing whitespace. This follow-up normalizes both expected messages; production source and C policy tests are unchanged.
- Exact Storage runs #52479766548 (`f0cf8f0`) and #52479910603 (`2acdcd6`) both compiled and ran both C policy binaries successfully, then failed at the final checker assertion because `policy` points to `storage_service_stop_policy.h` while `storage_optware_stop_result_errno()` is correctly defined in `storage_optware_start_policy.h`. The checker now loads a separate `optware_policy` and verifies the helper in the correct header.
- Exact Storage run #52480296380 on `27de9bd` confirmed the previous scope correction, and both GNU89 C policy binaries again passed. It then exposed the same header-scope mistake in the *second* Optware helper assertion: `storage_optware_start_command_errno()` was still checked against `policy`, not `optware_policy`. This commit switches that assertion too; no production source or C policy changed.
- The `2c3ee` USB storage hotplug #52478968157, Process fail-closed #52478968037, Process inventory #52478967931, NVRAM audit #52478968146, Router mode #52478968136, WAN route #52478967808, workflow-size #52478967955, AI handoff #52478968081 and watchdog signal/lifecycle #52478968063 completed PASS. XY-C1 #52478967914 and Wireless DBDC #52478967895 were still running at last poll; no L3 claim.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14` remains immutable at `72f4f157a084f8184b9597ca5bf334b8080e5807`.

## Active task

Verify the corrected Optware checker on exact-head Storage run triggered by this commit. AP-client errno host regression on `764ffa4` already passed; inspect same-SHA DBDC/XY-C1 status where they complete. Then proceed with a WDS startup errno fix if exact callers still show errno lost after cleanup.

## Verification boundary

- Optware stop implementation and policy tests passed on `2c3ee`, but its first dedicated checker attempt failed on compacted diagnostic strings. `9d4a070` repaired the second stop matcher; its exact run #52479413889 was still in progress at last poll.
- Optware worker-start change `f0cf8f0` compiled and its GNU89 policy passed on exact Storage attempts, but checker runs #52479766548 and #52479910603 failed on wrong-header lookup. The first lookup was fixed at `27de9bd`, then exact #52480296380 caught the second remaining assertion and this commit fixes it. Validate exact-head rerun. AP-client errno commit `764ffa4` passed exact Wireless radio-state #52480126132; DBDC #52480126200 and XY-C1 #52480126130 were still running at last poll. Firmware L3 requires same-SHA Build, TRX and artifact upload PASS; physical-router L4 remains NOT VERIFIED.

## Exact first action for the next GPT

Fetch live `main`; inspect the new exact-head Storage run after the second Optware policy-header assertion fix. If PASS, continue the WDS startup errno correction in `start_wifi_wds_wl_internal()` and `start_wifi_wds_rt_internal()`, with policy tests and source ordering. Poll `764ffa4` DBDC/XY-C1. Startup recovery is complete; never touch the frozen backup.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Every session MUST inspect the live repository state and exact-head Actions before ending. Record material changes to CI conclusions, the engineering baseline, active task, validation boundary and exact first action. If all checkpoint facts and the first action are already accurate, explicitly conclude the check with no file change and no commit.

# Cross-session execution mandate

One logical task, one atomic main commit: use Git data APIs to create all blobs, one tree and one commit, then update `main` with non-forced compare-and-swap against the expected parent SHA. Before context exhaustion, finish the safe source/test slice, inspect its exact-SHA Actions, and update this handoff when material facts change. Never force-push or expose partial multi-file commits. Do not ask the user what to do next.
