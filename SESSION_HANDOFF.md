# Cross-session execution mandate

## Current repository state

- Current `main` base before this checker-contract correction: `200cbca40a6cdd3873680e7e38582601956c05e9`.
- Product change `40f462963012c5adcab1de60bf2491b1a81b21ff` normalizes AP mode selectors at protected-listener boot/runtime service boundaries; workflow extractor newline correction is `200cbca40a6cdd3873680e7e38582601956c05e9`.
- On `200cbca40a6cdd3873680e7e38582601956c05e9`, exact-head AI handoff documentation `#53176813758` PASS and workflow-size guard `#53176813706` PASS. Firewall Startup `#53176813745` failed only at its final UPnP source checker after all prior steps passed, including the GNU89 startup policy regression and inbound-listener containment contract.
- Failure cause: `scripts/check_upnp_firewall_restart.py` still expected the pre-normalization raw `mode_read_status,is_ap_mode` arguments to `miniupnpd_runtime_firewall_authorization_status()`. Production now correctly passes `checked_mode_read_status,checked_is_ap_mode`; the checker is being updated to validate both normalized arguments and the selector normalization call.
- Frozen backup: `backup/pre-plugin-overhaul-2026-11-14` = `72f4f157a084f8184b9597ca5bf334b8080e5807`; read-only and unchanged.
- No local checkout, target cross-toolchain or physical router is available.

## Active task

### Align the UPnP runtime source contract with checked AP mode inputs

- Change only the source checker and handoff/log records; do not weaken runtime policy.
- Require `miniupnpd_runtime_firewall_authorization_status()` to receive `checked_mode_read_status` and `checked_is_ap_mode`.
- Also assert that `services_refresh_protected_listeners_runtime_policy()` invokes `firewall_startup_policy_ap_mode_selector_status(mode_read_status,is_ap_mode)`, so the source contract catches regressions at the normalization boundary.

## Verification boundary

- Exact-head Firewall Startup run `#53176813745` on `200cbca40a6cdd3873680e7e38582601956c05e9`: all steps passed through firewall/NAT regressions, including GNU89 policy test and inbound-listener source contract; its final `Compile UPnP/firewall restart result regression` failed in `scripts/check_upnp_firewall_restart.py` because it expected raw AP mode arguments.
- Exact-head AI handoff docs `#53176813758` PASS; workflow file size guard `#53176813706` PASS.
- Earlier exact-head AP/router checked-consumer `#53176435954` PASS; process inventory/lifecycle `#53176435977` PASS on the product SHA `40f462963012c5adcab1de60bf2491b1a81b21ff`.
- XY-C1 `#53176435877` and Wireless DBDC `#53176435925` were still IN_PROGRESS on that product SHA at last observation; check whether they completed.
- No local host tests are run (no checkout). New exact-head Actions are authoritative. L4 physical-router validation NOT VERIFIED.

## Exact first action for the next GPT

1. Inspect exact-head Firewall Startup Stability and AI handoff documentation Actions for the resulting SHA; read the complete log for any failure.
2. Recheck XY-C1 and Wireless DBDC runs on `40f462963012c5adcab1de60bf2491b1a81b21ff`. If those pass and the source contracts pass, continue the next unfinished P1 service-lifecycle/network-state task in `REFACTOR_ROADMAP.md`.
3. Preserve the frozen backup unchanged; do not claim local tests, target firmware builds or hardware validation.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional.

Every GPT must inspect the live repository state and exact-head relevant Actions before ending. Record material changes such as a relevant exact-head Action changing from PENDING to PASS or FAIL. Before context exhaustion, finish the current safe slice, verify its exact commit SHA and relevant Actions, and leave the next task explicit. If all checkpoint facts and the first action are already accurate, explicitly conclude the check with no file change and no commit.

## Continuous execution rules

- Each logical task uses one atomic main commit: create all blobs, one complete tree and one commit, then update main using the expected SHA with a non-forced compare-and-swap. Never publish per-file partial commits. Preserve unchanged tree entries.
- PENDING is not a blocker for independent work. FAIL requires full-log diagnosis. Never claim unperformed tests, firmware artifacts or hardware checks.
- Recover once, then execute. Do not ask the user what to do next or request repeated authorization. Preserve the frozen backup and existing handoff archives byte-for-byte; do not create routine snapshots or no-op commits.
