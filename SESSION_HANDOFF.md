# Cross-session execution mandate

## Current repository state

- Current main at start of this slice: `45333553e7c11e64b18e9f1b7601c912297f401e`. It corrects HTTPD's firewall tuple source-order expectation.
- Frozen backup: `backup/pre-plugin-overhaul-2026-11-14` = `72f4f157a084f8184b9597ca5bf334b8080e5807`; preserve byte-for-byte and read-only.
- Continue only on `main`; no feature branch, PR or force-push.
- No local target cross-toolchain or physical router is available. Host Actions are not target firmware or hardware validation.

## Active task

### Update WAN/firewall lifecycle checker for transactional interface identity

- The five-field firewall WAN tuple production code is now checked by Firewall Startup Stability and HTTPD Authentication/Security; latest main exact SHA is `45333553e7c11e64b18e9f1b7601c912297f401e`.
- Two additional workflows exposed an unchanged source checker that still searched for the deleted independent `wan%d_ifname` getter: WAN route operation status regression (`#53170504854`) and XY-C1 firmware validation (`#53170750067`). The failing step was `scripts/check_wan_firewall_status.py` line 261, `firewall_locked.index(firewall_man_read)`, ValueError. The compile and preceding policy steps in those jobs completed successfully.
- This commit updates that checker to assert the transactional five-field snapshot, copies both interface names from it, validates them before network-policy side effects, and forbids the old separate getters. This is a test-contract correction, not a production behavior change.
- On SHA `7e08d5100de87e411ea20d42cfda27a9c909479b`, Firewall Startup Stability #53170750318 passed; NVRAM transaction boundary audit #53170750181, AI handoff docs #53170750094 and workflow size guard #53170750179 passed.
- On SHA `45333553e7c11e64b18e9f1b7601c912297f401e`, HTTPD Authentication/Security #53170924812, AI handoff docs #53170928152 and workflow size guard #53170924976 passed. The corrected checker in this commit needs fresh route/XY exact-head runs.

## Verification boundary

- Current exact main SHA: `5e79cffc1d6ef13d4311fa678e03e6dd25e2a5e7`.
- Firewall Startup Stability #53170750318 passed on `7e08d5100de87e411ea20d42cfda27a9c909479b`; NVRAM transaction boundary audit #53170750181, AI handoff docs #53170750094 and workflow size guard #53170750179 passed on that same SHA.
- HTTPD Authentication/Security #53170924812, AI handoff docs #53170928152 and workflow size guard #53170924976 passed on `45333553e7c11e64b18e9f1b7601c912297f401e`.
- On `5e79cffc1d6ef13d4311fa678e03e6dd25e2a5e7`, WAN DHCP callback state stability #53171304685 passed. WAN route status #53171304659 and XY-C1 #53171304716 were pending at the last query. AI handoff documentation #53171304617 failed because this file omitted the required `## Verification boundary` heading; this commit restores that required section. Exact-head validation is still required.
- Local tests outside Actions: NOT RUN. Target firmware L3 build: NOT RUN. Hardware L4 validation: NOT RUN.

## Exact first action for the next GPT

1. Fetch latest main and inspect exact-head WAN route operation status, XY-C1, Firewall Startup Stability, HTTPD, NVRAM audit and handoff checks. Diagnose any failure from full job logs; the route checker fix must pass before starting another source slice.
2. Then inspect `wanx_ipaddr` publisher/consumer lifecycle in `net_wan.c` (manual endpoint publish, DHCP renewal, and teardown/reset semantics) before deciding whether it belongs in the same firewall tuple as WAN address/protocol/interfaces/PPPoE-MAN.
3. Preserve the frozen backup and completed WAN/USB fixes. No branch, PR, force-push or L3/L4 claims.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional.

Every GPT must inspect live repository state and Actions before ending. Before context exhaustion, finish the current safe slice, verify its exact SHA and relevant Actions, and make the next task explicit. If all checkpoint facts and first action remain accurate, leave this file untouched and make no no-op commit.

## Continuous execution rules

- Each logical task uses one atomic main commit: create all blobs, one complete tree and one commit, then update main using the expected SHA with a non-forced compare-and-swap. Never publish per-file partial commits. Preserve unchanged tree entries.
- PENDING is not a blocker for independent work. FAIL requires full-log diagnosis. Never claim unperformed tests, firmware artifacts or hardware checks.
- Recover once, then execute. Do not ask the user what to do next or request repeated authorization. Preserve existing handoff/roadmap archives byte-for-byte; do not create routine snapshots or chase documentation-only SHAs.
