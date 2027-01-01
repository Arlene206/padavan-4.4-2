# Cross-session execution mandate

## Current repository state

- WAN teardown implementation base: `613725aa411369ed29ac72efbbab63cb4c2fc4db`; latest checker fix base: `5168a6dedb345b76df9a664215c360409df78ae8`. Resolve current live `main` before any further write.
- Frozen backup: `backup/pre-plugin-overhaul-2026-11-14` = `72f4f157a084f8184b9597ca5bf334b8080e5807`; preserve byte-for-byte and read-only.
- Continue only on `main`; no feature branch, PR or force-push.
- No local target cross-toolchain or physical router is available. Host Actions do not establish target firmware or hardware validation.

## Active task

### Unify MAN route teardown with the coherent route/selector snapshot

- `add_man_gateway_routes()` already reads the MAN gateway, address, netmask, DNS list, WAN protocol, modem ownership and DNS mode inside one NVRAM transaction. `man_down_internal()` still used a legacy four-key snapshot and then independently read the three selectors, allowing route data and cleanup policy to describe different NVRAM generations.
- Refactored teardown to consume `wan_man_gateway_route_snapshot_read()` for both route tuple and selectors. On required-tuple failure it still performs only the separately checked gateway fallback for idempotent default-route removal; partial address/netmask/DNS data stays invalidated.
- A defensive follow-up zeroes the snapshot before rejecting a negative unit, so the gateway-only fallback cannot inspect uninitialized stack bytes; WAN teardown Actions enforce this ordering.
- Added teardown-specific selector resolution: unknown protocol is cleared, unknown modem ownership and DNS mode permit idempotent removal of stale scoped DNS routes, while confirmed modem ownership/manual DNS still suppress it. Added GNU89 regression tests and a workflow source contract.
- WAN teardown run `#53173248865` on `5168a6dedb345b76df9a664215c360409df78ae8` passed, including the MAN route policy regression and the corrected `check_wan_manual_gateway.py` contract.
- WAN route operation status run `#53173248847` on `5168a6dedb345b76df9a664215c360409df78ae8` failed at `scripts/check_wan_dns_read_status.py:778`: a second source checker still required the removed standalone protocol and `dnsenable_x` getters in `man_down_internal()`. PPPoE relay, VLAN, DHCP/static route tests and the MAN teardown C policy regression passed before this stale checker assertion stopped the job. The checker now asserts the coherent tuple, selector resolution, checked gateway-only fallback, error accumulation and absence of split-generation reads.
- The preceding firewall MAN endpoint slice is committed at `613725aa411369ed29ac72efbbab63cb4c2fc4db`; its exact-head Firewall Startup Stability, HTTPD Security, WAN route, WAN DHCP, NVRAM audit, AI handoff and workflow-size checks passed. XY-C1 and Wireless DBDC were still pending at the last poll.

## Verification boundary

- Base main SHA for this checker correction: `5168a6dedb345b76df9a664215c360409df78ae8`.
- Exact-head WAN teardown stability `#53173248865` and AI handoff docs `#53173248835` both passed.
- WAN route operation status `#53173248847` failed only on the obsolete teardown getter assertion in `check_wan_dns_read_status.py:778`; all prior compiled route-policy regressions and the WAN teardown stability suite passed. This commit corrects the stale checker; exact-head rerun required.
- The earlier MAN endpoint firewall slice `613725aa411369ed29ac72efbbab63cb4c2fc4db` had Firewall Startup Stability, HTTPD Security, WAN route, WAN DHCP, NVRAM audit, AI handoff and workflow-size checks PASS.

## Exact first action for the next GPT

1. Verify exact-head WAN route operation status and AI handoff documentation Actions for this checker correction. WAN interface teardown stability and AI handoff docs both passed on `5168a6dedb345b76df9a664215c360409df78ae8`; diagnose any new failure from complete logs.
2. If WAN route status passes, continue the next unfinished stability item in `REFACTOR_ROADMAP.md`; do not reopen this MAN teardown fix without a new concrete defect.
3. Preserve the frozen backup and completed WAN/USB fixes. Do not claim an unrun target build or hardware test.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional.

Every GPT must inspect live repository state and Actions before ending. Before context exhaustion, finish the current safe slice, verify its exact SHA and relevant Actions, and make the next task explicit. If all checkpoint facts and first action remain accurate, leave this file untouched and make no no-op commit.

## Continuous execution rules

- Each logical task uses one atomic main commit: create all blobs, one complete tree and one commit, then update main using the expected SHA with a non-forced compare-and-swap. Never publish per-file partial commits. Preserve unchanged tree entries.
- PENDING is not a blocker for independent work. FAIL requires full-log diagnosis. Never claim unperformed tests, firmware artifacts or hardware checks.
- Recover once, then execute. Do not ask the user what to do next or request repeated authorization. Preserve existing handoff/roadmap archives byte-for-byte; do not create routine snapshots or chase documentation-only SHAs.
