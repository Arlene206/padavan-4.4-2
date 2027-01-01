# Cross-session execution mandate

## Current repository state

- Live parent before this implementation slice: `fc8033a4b3a455d5a5abacc1fbb40bd331ee368e`. Fetch live refs at takeover; do not create SHA-only documentation updates.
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

- XY-C1 validation #53160465224 completed SUCCESS on exact ancestor SHA `a78682f53f60c815d08fdb593267802d4f39b2fb`, but Build XY-C1 / TRX verification / artifact upload were SKIPPED and the job explicitly reported host-only validation. This is not an L3 firmware build result; no physical-router L4 test is claimed.
- WAN route source/host regression #53160465176 PASS on exact `a78682f...`.
- Process inventory/lifecycle #53160578251 FAIL on exact `8d6ca4d5120e5be09ed819f33537eff5ac745f2b`: all preceding lifecycle tests passed, but `scripts/check_process_lifecycle_integration.py` line 6890 expected `if (ap_mode_status != 0)` in `get_wan_ip4()`; that function now uses the unified `status` from the same transaction as AP/router mode and WAN identity. Next independent task: align this stale checker assertion after rechecking the live files.
- AI handoff check #53160746908 FAIL on exact `fc8033a4b3a455d5a5abacc1fbb40bd331ee368e` because the handoff lacked the mandatory `Mandatory handoff checkpoint` heading and exact sentence `The checkpoint is mandatory; a document edit is conditional.`. This checkpoint includes both exact requirements; verify the new exact-head AI handoff run.
- PASS on exact `8d6ca4d...`: USB modem WDM/NDIS identity #53160578216, service lifecycle ESRCH #53160578211, LLTD daemon lifecycle #53160578259, HTTPD security #53160578363, workflow-size guard #53160578492.
- PASS on exact parent `fc8033a4b3a455d5a5abacc1fbb40bd331ee368e`: MiniUPnP descriptor #53160746807, NFQUEUE #53160746802, network/lease #53160746760, options parser #53160746743, 802.1X #53160746741, SSDP M-SEARCH #53160746727 and UDP receive framing #53160746723. New-source Actions must be checked separately by exact SHA.

## Exact first action for the next GPT

1. Fetch live `main` and the frozen backup. Check Actions attached to the new exact main SHA, especially WAN IPv4 startup snapshot (both default and `USE_USB_SUPPORT` host binaries), WAN snapshot source checker, firmware input detector, workflow-size guard and AI handoff contract. Inspect full logs for each failure; PENDING does not block independent work.
2. Fix the independent process-lifecycle checker mismatch at `get_wan_ip4()` after confirming the function/checker on live main; do not alter product source solely to satisfy a stale assertion.
3. Continue the highest remaining P1 caller-backed RC/PID1 or network consistency defect. Do not repeat completed `get_wan_ifname()` or MAN route snapshot work.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional.

Every GPT must inspect the live repository state and Actions before ending. Before context exhaustion, finish the current safe implementation slice, verify its exact SHA and relevant Actions, and make the next task explicit. If all checkpoint facts and the first action are accurate, leave this file untouched and make no no-op commit.

## Continuous execution rules

- Each logical task uses **one atomic main commit**: create all blobs, one complete Git tree and one commit, then update `main` using the expected parent SHA with a non-forced compare-and-swap. Never publish per-file partial commits. Preserve unchanged tree entries; never create partial per-file commits.
- PENDING is not a blocker for independent work. FAIL requires full-log diagnosis. Never claim unperformed tests, firmware artifacts or hardware checks.
- Recover once, then execute. Do not ask the user what to do next or request repeated authorization. Preserve existing handoff/roadmap archives byte-for-byte; do not create routine snapshots or chase documentation-only SHAs.
