# Cross-session execution mandate

## Current repository state

- Live parent before this checker-contract follow-up: `055ff8afb57a15a25eb0ab942605c6ff9ee59d1c`. Fetch live refs at takeover; do not create SHA-only documentation updates.
- Product-source baseline before this slice: `9ff2de1288b121b2bd2ad6636b2932dcaa62a9a7`, which introduced the coherent MAN route snapshot. This commit adds the same-generation USB modem ownership/transport tuple to WAN startup.
- Frozen backup: `backup/pre-plugin-overhaul-2026-11-14` = `72f4f157a084f8184b9597ca5bf334b8080e5807`; preserve it byte-for-byte and read-only.
- Continue only on `main`; never create a feature branch or force-push. Historical `work/*` refs are not development targets.
- No local checkout, target cross-toolchain or physical router is available. Host Actions are not target firmware or hardware validation.

## Active task

### USB modem identity must match the WAN startup snapshot

- `start_wan_internal()` already captured WAN route mode, protocol, interface, MTU and protocol-specific options through `wan_ipv4_startup_snapshot_read()`.
- Before this slice, USB modem ownership (`wanN_modem_dev`) was read separately with `get_usb_modem_wan_status()`; the global `modem_type` was then read separately after physical interface setup. A concurrent modem reassignment could combine an earlier WAN interface/protocol tuple with a later modem identity/type, selecting a mismatched RAS/NDIS branch.
- This commit extends `wan_ipv4_startup_snapshot` under `USE_USB_SUPPORT` to read modem ownership and, only for an active modem, its transport type inside the same NVRAM transaction. `start_wan_internal()` consumes those snapshot fields and no longer performs split identity/type reads.
- Host regression coverage includes USB-enabled and non-USB builds, modem ownership/type capture, skipping unused type reads for wired WAN, backend failures invalidating the whole snapshot, and legacy-compatible transport-type parsing, including empty/missing values and numeric-prefix defaults.

## Verification boundary

- Exact parent SHA for this checker follow-up: `055ff8afb57a15a25eb0ab942605c6ff9ee59d1c`.
- PASS on that exact SHA: AI handoff #53162371464 and Firewall Startup Stability #53162371502.
- FAIL on that exact SHA: WAN route #53162371538 stopped only because `check_wan_initial_mtu_status.py` still expected the removed standalone `cannot read USB modem identity` branch. The identity is now captured by the initial WAN snapshot, and failures flow through the existing `cannot read coherent startup configuration` branch. This stale list entry is removed in the follow-up.
- FAIL on that exact SHA: USB modem identity #53162371447 stopped only because its inline source contract searched for `get_usb_modem_wan_status()` in `start_wan_internal()`. The function now consumes `startup_snapshot.modem_devnum` and `startup_snapshot.modem_type`; their transactional capture is checked by the WAN startup snapshot policy/test. The workflow contract is updated accordingly.
- Process lifecycle #53162371501 and XY-C1 firmware validation #53162371426 were IN_PROGRESS at last poll. Do not infer results from other SHAs. An earlier XY-C1 run #53160465224 on `a78682f...` completed host-only with Build/TRX/artifact steps skipped; it is not L3. No physical-router L4 result is claimed.
- No local toolchain or physical router is available in this session.


## Exact first action for the next GPT

1. Fetch live `main` and the frozen backup. Check exact-head Actions for this checker follow-up: WAN route, USB modem WDM/NDIS, WAN IPv4 default+USB host variants, firewall aggregation, AI handoff, process lifecycle and XY-C1. Inspect full logs for any new failure; PENDING does not block independent work.
2. Continue P1 caller-backed RC/PID1 or network-consistency work only after reconciling the current exact-head Actions; do not reopen the historical `get_wan_ip4()` assertion absent a new failure.
3. Continue the highest remaining P1 caller-backed RC/PID1 or network consistency defect. Do not repeat completed `get_wan_ifname()` or MAN route snapshot work.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional.

Every GPT must inspect the live repository state and Actions before ending. Before context exhaustion, finish the current safe implementation slice, verify its exact SHA and relevant Actions, and make the next task explicit. If all checkpoint facts and the first action are accurate, leave this file untouched and make no no-op commit.

## Continuous execution rules

- Each logical task uses **one atomic main commit**: create all blobs, one complete Git tree and one commit, then update `main` using the expected parent SHA with a non-forced compare-and-swap. Never publish per-file partial commits. Preserve unchanged tree entries; never create partial per-file commits.
- PENDING is not a blocker for independent work. FAIL requires full-log diagnosis. Never claim unperformed tests, firmware artifacts or hardware checks.
- Recover once, then execute. Do not ask the user what to do next or request repeated authorization. Preserve existing handoff/roadmap archives byte-for-byte; do not create routine snapshots or chase documentation-only SHAs.
