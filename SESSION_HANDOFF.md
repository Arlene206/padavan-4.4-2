# Cross-session execution mandate

## Current repository state

- Current `main` base before this integration correction: `70dd6219eecd473040506b216a005e63a4d73736`.
- Previous AP selector hardening commits: `983bf081f095af67c493ee7d5feb1c082a0c9b8b` and `70dd6219eecd473040506b216a005e63a4d73736`.
- On `70dd6219eecd473040506b216a005e63a4d73736`, Firewall Startup Stability `#53175669782` and AI handoff `#53175669783` passed; the GNU89 firewall policy regression completed in the firewall job. Process lifecycle inventory `#53175669878`, NVRAM transaction audit `#53175670042`, HTTPD security and 802.1X passed. XY-C1 `#53175669867`, Wireless DBDC `#53175669828`, and process inventory/lifecycle regression `#53175669812` remained in progress at last poll.
- Frozen backup: `backup/pre-plugin-overhaul-2026-11-14` = `72f4f157a084f8184b9597ca5bf334b8080e5807`; preserve byte-for-byte and read-only.
- No local checkout or physical router is available. Do not claim unrun local tests or L4 hardware behavior.

## Active task

### Normalize AP selector values at the service boot/runtime integration boundary

- Policy helpers reject noncanonical integers, but `services.c` still passed raw selector values into the saved boot snapshot and used C truthiness when promoting the AP-boot runtime state.
- A malformed internal selector could therefore be rejected by a policy gate while still being stored as AP-looking authorization bookkeeping. The normal AP reader is specified to return exactly 0/1; this is defense-in-depth for malformed internal values, not evidence of an NVRAM string currently producing 2.
- Added `firewall_startup_policy_ap_mode_selector_status()`: backend errors remain errors, and a successful read with any selector other than 0/1 becomes `EINVAL`.
- The boot setter and each runtime refresh normalize the selector before authorization of protected listeners, VPN and UPnP. AP runtime-state promotion now requires exactly `1`.
- Added GNU89 tests for canonical 0/1, invalid 2/-1 and backend-error preservation; Firewall Startup workflow checks both service integration boundaries.

## Verification boundary

- Base SHA `70dd6219eecd473040506b216a005e63a4d73736`: Firewall Startup #53175669782 and AI handoff #53175669783 PASS. Process lifecycle inventory #53175669878, NVRAM audit #53175670042, HTTPD security, 802.1X and completed MiniUPnP checks PASS.
- XY-C1 #53175669867, Wireless DBDC #53175669828 and process inventory/lifecycle #53175669812 were IN_PROGRESS at last observation on the base SHA.
- This slice changes firewall policy, its GNU89 test, services integration, workflow contract and handoff/log. Local host test NOT RUN (no checkout). Exact-head Actions for the resulting SHA are authoritative.
- L3 XY-C1 on the base SHA remained pending at last poll; L4 physical-router validation remains NOT VERIFIED.

## Exact first action for the next GPT

1. Inspect exact-head Firewall Startup, AI handoff, XY-C1, Wireless DBDC and process lifecycle Actions for the resulting SHA. Read complete job logs for any FAIL.
2. If checks pass, continue the next unfinished P1 service-lifecycle or network-state item in `REFACTOR_ROADMAP.md`; do not reopen AP mode policy without new evidence.
3. Preserve the frozen backup and handoff archives; do not claim local tests, target builds or hardware checks unless observed.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional.

Every GPT must inspect the live repository state and exact-head relevant Actions before ending. Record material changes such as a relevant exact-head Action changing from PENDING to PASS or FAIL. Before context exhaustion, finish the current safe slice, verify its exact commit SHA and relevant Actions, and leave the next task explicit. If all checkpoint facts and the first action are already accurate, explicitly conclude the check with no file change and no commit.

## Continuous execution rules

- Each logical task uses one atomic main commit: create all blobs, one complete tree and one commit, then update main using the expected SHA with a non-forced compare-and-swap. Never publish per-file partial commits. Preserve unchanged tree entries.
- PENDING is not a blocker for independent work. FAIL requires full-log diagnosis. Never claim unperformed tests, firmware artifacts or hardware checks.
- Recover once, then execute. Do not ask the user what to do next or request repeated authorization. Preserve the frozen backup and existing handoff archives byte-for-byte; do not create routine snapshots or no-op commits.
