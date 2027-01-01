# Cross-session execution mandate

## Current repository state

- Latest verified base before this atomic correction: `866014698aa5243d91b61bdf3a8640fe9a3fb2e9`; the new commit SHA must be read from live `main`.
- MAN route teardown implementation: `4330ed0d907a6adb02db930ffd3e5202622f0d99`; supporting snapshot initialization fix: `8e966b2af96b7b3262e2626f2ba4fa1abff32890`.
- Frozen backup: `backup/pre-plugin-overhaul-2026-11-14` = `72f4f157a084f8184b9597ca5bf334b8080e5807`; preserve byte-for-byte and read-only.
- Continue only on `main`; no feature branch, PR or force-push.
- No local target cross-toolchain or physical router is available. Host Actions do not establish target firmware or hardware validation.

## Active task

### Align MAN teardown ordering contract with the coherent route snapshot

- MAN teardown obtains the gateway/address/netmask/DNS tuple and WAN protocol/modem/DNS selectors through `wan_man_gateway_route_snapshot_read()`. The production sequence is: pause internet detection, accumulate/report pause status, read the coherent snapshot, then begin route cleanup.
- Commit `d2c5b18d26ba296439a74ffebe3d3a5bb84d920d` corrected the workflow's `body()` extractor to accept the split-line C definition of `wan_man_gateway_route_snapshot_read(`.
- Source comparison then exposed the next stale workflow marker: the MAN cleanup-order loop still named the removed `wan_man_gateway_snapshot(` helper as its first cleanup point. This assertion would fail after the corrected function extractor allowed the workflow to reach it.
- This slice changes the expected marker to the actual `snapshot_status = wan_man_gateway_route_snapshot_read(unit, &snapshot);` call. Keep the existing monitor-pause/status/snapshot/cleanup ordering assertions intact; no production code change is indicated.

## Verification boundary

- Product-source baseline remains MAN route snapshot commit `4330ed0d907a6adb02db930ffd3e5202622f0d99` plus snapshot initialization fix `8e966b2af96b7b3262e2626f2ba4fa1abff32890`; current main base for this follow-up is `d2c5b18d26ba296439a74ffebe3d3a5bb84d920d`.
- WAN route status run `#53173975885` on `866014698aa5243d91b61bdf3a8640fe9a3fb2e9` failed at the split-line `body()` extractor before the cleanup-order loop could complete. Commit `d2c5b18d26ba296439a74ffebe3d3a5bb84d920d` changed that extractor anchor to the function-name prefix.
- Exact-head WAN route status run `#53174402905` for `d2c5b18d26ba296439a74ffebe3d3a5bb84d920d` was IN_PROGRESS when this follow-up was prepared. AI handoff docs run `#53174402790` on the same SHA passed; other triggered checks included completed passes and still-running HTTPD/XY-C1 jobs.
- This follow-up changes a workflow source-contract expectation and checkpoint records, not product source. No local checkout is available, so local host tests are NOT RUN. The new main SHA's push Actions are authoritative.
- L3 target firmware build and L4 router hardware validation remain NOT VERIFIED; no local target toolchain or router is available.

## Exact first action for the next GPT

1. Inspect the push-triggered WAN route operation status run and AI handoff documentation run for the resulting main SHA. The WAN workflow must pass the MAN pause/status/snapshot/cleanup ordering contract against `wan_man_gateway_route_snapshot_read(unit, &snapshot)`.
2. Diagnose any exact-head failure from the complete job log. If WAN route status passes, continue the highest-priority unfinished stability item in `REFACTOR_ROADMAP.md`; do not reopen MAN teardown without new source evidence.
3. Preserve `backup/pre-plugin-overhaul-2026-11-14` unchanged. Do not claim unrun target build or hardware tests.

