# Cross-session execution mandate

## Current repository state

- WAN teardown implementation base: `613725aa411369ed29ac72efbbab63cb4c2fc4db`; latest source-checker fix base: `8e966b2af96b7b3262e2626f2ba4fa1abff32890`. Resolve the current live `main` before any further write.
- Frozen backup: `backup/pre-plugin-overhaul-2026-11-14` = `72f4f157a084f8184b9597ca5bf334b8080e5807`; preserve byte-for-byte and read-only.
- Continue only on `main`; no feature branch, PR or force-push.
- No local target cross-toolchain or physical router is available. Host Actions do not establish target firmware or hardware validation.

## Active task

### Unify MAN route teardown with the coherent route/selector snapshot

- `add_man_gateway_routes()` already reads the MAN gateway, address, netmask, DNS list, WAN protocol, modem ownership and DNS mode inside one NVRAM transaction. `man_down_internal()` still used a legacy four-key snapshot and then independently read the three selectors, allowing route data and cleanup policy to describe different NVRAM generations.
- Refactored teardown to consume `wan_man_gateway_route_snapshot_read()` for both route tuple and selectors. On required-tuple failure it still performs only the separately checked gateway fallback for idempotent default-route removal; partial address/netmask/DNS data stays invalidated.
- A defensive follow-up zeroes the snapshot before rejecting a negative unit, so the gateway-only fallback cannot inspect uninitialized stack bytes; WAN teardown Actions enforce this ordering.
- Added teardown-specific selector resolution: unknown protocol is cleared, unknown modem ownership and DNS mode permit idempotent removal of stale scoped DNS routes, while confirmed modem ownership/manual DNS still suppress it. Added GNU89 regression tests and a workflow source contract.
- The first WAN teardown run `#53172864405` failed in `scripts/check_wan_manual_gateway.py`: its source contract still required the removed four-field helper. The new coherent seven-field reader and selector-resolution path are now asserted instead; the earlier route-state, bridge rollback and bridge IPv6 checks in that job passed.
- The preceding firewall MAN endpoint slice is committed at `613725aa411369ed29ac72efbbab63cb4c2fc4db`; its exact-head Firewall Startup Stability, HTTPD Security, WAN route, WAN DHCP, NVRAM audit, AI handoff and workflow-size checks passed. XY-C1 and Wireless DBDC were still pending at the last poll.

## Verification boundary

- Base main SHA for this slice: `613725aa411369ed29ac72efbbab63cb4c2fc4db`.
- Exact-head Actions for the preceding firewall MAN endpoint slice `613725aa411369ed29ac72efbbab63cb4c2fc4db`: Firewall Startup Stability `#53171953187`, HTTPD Security `#53171953112`, WAN route status `#53171953134`, WAN DHCP `#53171953288`, NVRAM transaction audit `#53171953151`, AI handoff docs `#53171953139`, and workflow-size guard `#53171953180` all passed. XY-C1 `#53171953371` and Wireless DBDC `#53171953394` remained in progress at last poll.
- WAN teardown run `#53172864405` on `4330ed0d907a6adb02db930ffd3e5202622f0d99` failed only because this checker referenced the removed legacy helper; the source workflow checks had passed but C compilation did not run after the Python failure. Exact-head rerun is required after the checker correction.

## Exact first action for the next GPT

1. Verify live `main` and inspect the exact-head WAN interface teardown stability run, WAN route status, AI handoff documentation and workflow-size guard; confirm each `head_sha` and diagnose any FAIL from full logs.
2. If the coherent MAN teardown slice passes, continue the next unfinished stability item in `REFACTOR_ROADMAP.md`; do not let PENDING runs block independent work.
3. Preserve the frozen backup and completed WAN/USB fixes. Do not claim an unrun target build or hardware test.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional.

Every GPT must inspect live repository state and Actions before ending. Before context exhaustion, finish the current safe slice, verify its exact SHA and relevant Actions, and make the next task explicit. If all checkpoint facts and first action remain accurate, leave this file untouched and make no no-op commit.

## Continuous execution rules

- Each logical task uses one atomic main commit: create all blobs, one complete tree and one commit, then update main using the expected SHA with a non-forced compare-and-swap. Never publish per-file partial commits. Preserve unchanged tree entries.
- PENDING is not a blocker for independent work. FAIL requires full-log diagnosis. Never claim unperformed tests, firmware artifacts or hardware checks.
- Recover once, then execute. Do not ask the user what to do next or request repeated authorization. Preserve existing handoff/roadmap archives byte-for-byte; do not create routine snapshots or chase documentation-only SHAs.
