# Cross-session execution mandate

## Current repository state

- Live parent before this process-checker correction: `4287142a7d4557091ecbd922c6f3753c4abd703e`. Fetch live refs at takeover; do not create SHA-only documentation updates.
- Product-source baseline before this slice: `9ff2de1288b121b2bd2ad6636b2932dcaa62a9a7`, which introduced the coherent MAN route snapshot. This commit adds the same-generation USB modem ownership/transport tuple to WAN startup.
- Frozen backup: `backup/pre-plugin-overhaul-2026-11-14` = `72f4f157a084f8184b9597ca5bf334b8080e5807`; preserve it byte-for-byte and read-only.
- Continue only on `main`; never create a feature branch or force-push. Historical `work/*` refs are not development targets.
- No local checkout, target cross-toolchain or physical router is available. Host Actions are not target firmware or hardware validation.

## Active task

### Align PID 1 integration contract with coherent WAN mode snapshot

- Exact process-lifecycle run `#53162371501` on `055ff8afb57a15a25eb0ab942605c6ff9ee59d1c` passed every preceding integration assertion, then failed at the generic AP-mode return assertion for `get_wan_ip4(int only_broadband_wan)`.
- The production `get_wan_ip4()` path correctly captures `wan_route_x`, WAN interface and modem identity in one NVRAM transaction; on any transaction/read failure it ends the transaction, preserves `errno=status`, and returns `INADDR_ANY`. It intentionally has no `ap_mode_status` local or `return ap_mode_status`.
- The checker had a dedicated `get_wan_ip4()` validation block and then incorrectly ran an independent generic `else` asserting the old AP-mode return shape. This slice changes only that checker dispatch so the generic assertion excludes the already-special-cased function. No production source change is required.
- WAN route #53162699387, USB modem identity #53162699432, AI handoff #53162699388 and workflow-size guard #53162699303 PASS on exact SHA `4287142a7d4557091ecbd922c6f3753c4abd703e`.


## Verification boundary

- Exact current product/checker baseline before this slice: `4287142a7d4557091ecbd922c6f3753c4abd703e`.
- PASS on exact `4287142...`: WAN route #53162699387; USB modem WDM/NDIS #53162699432; AI handoff #53162699388; workflow-size guard #53162699303; HTTPD authentication/security #53162699421; MiniUPnP NFQUEUE/SSDP #53162699467; descriptor bounds #53162699440; UDP receive framing #53162699435; SSDP M-SEARCH #53162699428; network/lease text safety #53162699397; options parser #53162699338; 802.1x #53162699321.
- Process inventory/lifecycle #53162371501 on exact parent `055ff8a...` failed only at `scripts/check_process_lifecycle_integration.py`'s generic `ap_mode_status` assertion for `get_wan_ip4()`; complete job log confirms all prior integration checks passed. This slice corrects that checker-only false positive.
- XY-C1 run #53162371426 remains `IN_PROGRESS` on exact `055ff8afb57a15a25eb0ab942605c6ff9ee59d1c` at last poll. It cannot be transferred to newer SHA. An earlier XY-C1 run #53160465224 on `a78682f...` was host-only; Build/TRX/artifact steps were skipped. No L3 firmware result or physical-router L4 result is claimed.
- No local target cross-toolchain or physical router is available.


## Exact first action for the next GPT

1. Fetch live `main` and the frozen backup. Check the Process inventory/lifecycle workflow on this checker-fix exact SHA and inspect all steps/logs; recheck XY-C1 separately by its exact production SHA.
2. Continue the roadmap's P1 RC/PID 1 caller-backed audit: trace startup-result propagation through `init_router()` and `start_services_once()`, including first-error and errno preservation, fatal rollback gates, and optional-start aggregation. Change product source only for a reproducible behavior defect; otherwise proceed to the next caller path.
3. Preserve the already PASS-verified WAN/USB coherent startup snapshot. Do not reopen `get_wan_ifname()`, MAN gateway snapshot, or this corrected checker absent new exact-head evidence.


## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional.

Every GPT must inspect the live repository state and Actions before ending. Before context exhaustion, finish the current safe implementation slice, verify its exact SHA and relevant Actions, and make the next task explicit. If all checkpoint facts and the first action are accurate, leave this file untouched and make no no-op commit.

## Continuous execution rules

- Each logical task uses **one atomic main commit**: create all blobs, one complete Git tree and one commit, then update `main` using the expected parent SHA with a non-forced compare-and-swap. Never publish per-file partial commits. Preserve unchanged tree entries; never create partial per-file commits.
- PENDING is not a blocker for independent work. FAIL requires full-log diagnosis. Never claim unperformed tests, firmware artifacts or hardware checks.
- Recover once, then execute. Do not ask the user what to do next or request repeated authorization. Preserve existing handoff/roadmap archives byte-for-byte; do not create routine snapshots or chase documentation-only SHAs.
