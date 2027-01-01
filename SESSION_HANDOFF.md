# Cross-session execution mandate

## Current repository state

- Latest verified base before this atomic correction: `866014698aa5243d91b61bdf3a8640fe9a3fb2e9`; the new commit SHA must be read from live `main`.
- MAN route teardown implementation: `4330ed0d907a6adb02db930ffd3e5202622f0d99`; supporting snapshot initialization fix: `8e966b2af96b7b3262e2626f2ba4fa1abff32890`.
- Frozen backup: `backup/pre-plugin-overhaul-2026-11-14` = `72f4f157a084f8184b9597ca5bf334b8080e5807`; preserve byte-for-byte and read-only.
- Continue only on `main`; no feature branch, PR or force-push.
- No local target cross-toolchain or physical router is available. Host Actions do not establish target firmware or hardware validation.

## Active task

### Make the WAN route workflow recognize the split-line MAN snapshot definition

- MAN teardown now reads the MAN gateway/address/netmask/DNS tuple and protocol/modem/DNS selectors from one seven-field NVRAM transaction via `wan_man_gateway_route_snapshot_read()`. It retains a checked gateway-only fallback after required-tuple failure and invalidates partial route data.
- Teardown uses conservative cleanup selector defaults when optional selectors are unknown; confirmed modem ownership/manual DNS still suppress DNS-route removal. Policy tests and WAN teardown source checks were updated.
- The WAN route workflow's embedded contract was successively updated to remove stale expectations for the deleted four-key helper and standalone selectors. Its new `body()` extractor then failed because the C function signature has a newline immediately after `wan_man_gateway_route_snapshot_read(`, while the checker supplied the complete signature on one line.
- This slice changes only the extraction anchor to the unique function-name prefix; the seven-read transaction, key ordering, selector reads, close/invalidation and call-site assertions remain.

## Verification boundary

- Exact base SHA: `866014698aa5243d91b61bdf3a8640fe9a3fb2e9`.
- Prior exact-head WAN teardown stability `#53173248865` and AI handoff docs `#53173248835` passed on `5168a6dedb345b76df9a664215c360409df78ae8`.
- WAN route status `#53173611051` on `861ecf56a06f15ddeb46dd2082aa93e135b70b35` failed on a workflow-level stale call to the removed `wan_man_gateway_snapshot()`; `scripts/check_wan_dns_read_status.py` had already passed after its correction.
- WAN route status `#53173975885` on `866014698aa5243d91b61bdf3a8640fe9a3fb2e9` failed at the next workflow-level source extractor: Python line 696 called `body()` with the full one-line snapshot reader signature, but the actual C definition splits after the opening parenthesis. The preceding MAN pause/log assertions passed. This correction switches to the function-name prefix.
- At last observation, the other 11 workflows triggered by `866014698aa5243d91b61bdf3a8640fe9a3fb2e9` were still in progress; inspect exact run IDs/head SHA after this commit.
- Local standalone host C test: NOT RUN. Target firmware L3 build and router hardware L4 validation: NOT RUN.

## Exact first action for the next GPT

1. Verify exact-head WAN route status and AI handoff documentation for this signature-anchor correction; inspect every triggered workflow on the new SHA and diagnose any FAIL from complete logs.
2. If WAN route status passes, continue the next unfinished stability item in `REFACTOR_ROADMAP.md`; do not reopen MAN teardown without a new concrete defect.
3. Preserve the frozen backup and completed WAN/USB fixes. Do not claim an unrun target build or hardware test.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional.

Every GPT must inspect live repository state and Actions before ending. Before context exhaustion, finish the current safe slice, verify its exact SHA and relevant Actions, and make the next task explicit. If all checkpoint facts and first action remain accurate, leave this file untouched and make no no-op commit.

## Continuous execution rules

- Each logical task uses one atomic main commit: create all blobs, one complete tree and one commit, then update main using the expected SHA with a non-forced compare-and-swap. Never publish per-file partial commits. Preserve unchanged tree entries.
- PENDING is not a blocker for independent work. FAIL requires full-log diagnosis. Never claim unperformed tests, firmware artifacts or hardware checks.
- Recover once, then execute. Do not ask the user what to do next or request repeated authorization. Preserve existing handoff/roadmap archives byte-for-byte; do not create routine snapshots or chase documentation-only SHAs.
