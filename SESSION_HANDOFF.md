## 2026-12-29 continuation checkpoint — source checker and docs budget repair

## Current repository state

- Production commit `a5a1481b923a222265fd33bd75d41432bfb7491e` adds errno capture/normalization/restoration and first-error aggregation around PID 1 `init_router()`'s `start_lan()` call in `trunk/user/rc/src/rc.c`.
- Follow-up `8272ca206995dc591e3319eb2b550a023accbb43` fixes four new source-contract checks in `scripts/check_bridge_init_waits.py` to use the file's existing native `assert` convention. Parent `a5a1481` LAN bridge run #52474664483 had passed all GNU89/ASan/UBSan policy executables and `check_lan_restart_dhcp_stop_recovery.py`, then failed solely with `NameError: require is not defined` in the final source checker.
- AI handoff run #52474665117 on `a5a1481` failed because `REFACTOR_ROADMAP.md` measured 131,283 UTF-8 bytes against the 131,072-byte hard limit. This commit consolidates two overlapping working rules while retaining live/single-copy and material-update-only policy, legacy archive/index/hash preservation, Git history and no routine snapshots. The checker limit is unchanged.
- Exact `a5a1481` workflow-size guard #52474664746, Process lifecycle inventory #52474664486, and WAN route operation status #52474664539 passed. Other exact-SHA checks were pending/queued or still running at last poll; re-poll. No firmware L3 or physical-router L4 claim.
- Frozen branch `backup/pre-plugin-overhaul-2026-11-14` remains immutable at `72f4f157a084f8184b9597ca5bf334b8080e5807`; never modify/delete it. Do not develop on auxiliary `work/*` refs.

## Active task

Verify the corrected LAN bridge source checker and consolidated roadmap size on exact-SHA Actions. Inspect any failures/logs; poll outstanding Process inventory/lifecycle, NVRAM, watchdog, AP/router mode, wireless and XY-C1 checks. Continue an independent, caller-backed P1 production fix while pending CI executes.

## Verification boundary

- `a5a1481` is the production PID1 errno-propagation SHA. `8272ca2` fixes the test checker; its exact-head Actions results must be inspected. The four runtime sanitizer fixtures passed on `a5a1481`, but checker invocation then failed in Python.
- L3 requires Build, TRX verification and artifact upload PASS on the same SHA. Historical L3 evidence does not transfer. Physical-router L4 remains NOT VERIFIED.

## Exact first action for the next GPT

Fetch live `main` and inspect exact-head LAN bridge and AI handoff workflows for `8272ca2` and the docs-budget commit. Poll still-running/queued workflows, investigate any FAIL logs, and continue a distinct caller-backed P1 source fix without waiting for pending CI. Startup recovery has already been completed once; do not repeat it or touch the frozen backup branch.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Every session MUST inspect the live repository state and exact-head Actions before ending. Record material changes to CI conclusions, the engineering baseline, active task, validation boundary and exact first action. If all checkpoint facts and the first action are already accurate, explicitly conclude the check with no file change and no commit.

# Cross-session execution mandate

One logical task, one atomic main commit: use Git data APIs to create all blobs, one tree and one commit, then update `main` with non-forced compare-and-swap against the expected parent SHA. Before context exhaustion, finish the safe source/test slice, inspect its exact-SHA Actions, and update this handoff when material facts change. Never force-push or expose partial multi-file commits. Do not ask the user what to do next.
