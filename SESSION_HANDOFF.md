# Cross-session execution mandate

## Current repository state

- Live `main` base before this checker correction: `11d844e730b30dd87f887dc49cf16ac358e54bbf`.
- Product source baseline: `40f462963012c5adcab1de60bf2491b1a81b21ff`; it normalizes AP mode selectors at protected-listener boot/runtime service boundaries. The UPnP source-contract follow-up is `11d844e730b30dd87f887dc49cf16ac358e54bbf`.
- Exact-head push Actions on `11d844e730b30dd87f887dc49cf16ac358e54bbf`: Firewall Startup Stability `#53177001357`, AI handoff docs `#53177001408`, HTTPD `#53177001343`, and the other nine returned workflows all PASS.
- A distinct exact-head failure remains to repair: detect_internet workflow `#53176436158` on product SHA `40f462963012c5adcab1de60bf2491b1a81b21ff`. Its GNU89 policy, endpoint, EINTR, daemon-readiness and NVRAM tests all passed; only the final embedded source contract failed with `ValueError: substring not found`. The contract still searched for the removed `wan_man_gateway_snapshot()` call in `man_down_internal()`.
- Current `net_wan.c` performs monitor pause, accumulates/logs its result, then reads the coherent snapshot with `wan_man_gateway_route_snapshot_read(unit, &snapshot)`. The failure is a stale workflow assertion, not evidence of a product C regression. This commit updates that assertion and explicitly rejects the obsolete helper name.
- The same product SHA `40f462963012c5adcab1de60bf2491b1a81b21ff` passed XY-C1 Build, TRX verification and artifact upload in run `#53176435877`; this L3 evidence applies to that production SHA only. Wireless DBDC `#53176435925` had one board complete and the other still building at last observation; recheck once.
- Frozen backup: `backup/pre-plugin-overhaul-2026-11-14` = `72f4f157a084f8184b9597ca5bf334b8080e5807`; read-only and unchanged.
- No local checkout, target cross-toolchain or physical router is available.

## Active task

### Align detect_internet teardown contract with the coherent MAN route snapshot

- In `.github/workflows/detect-internet-signal-stability.yml`, make the embedded MAN teardown source contract require the current `wan_man_gateway_route_snapshot_read(unit, &snapshot)` call.
- Preserve the monitor-pause -> status accumulation -> error log -> coherent snapshot ordering assertion.
- Explicitly reject the obsolete `wan_man_gateway_snapshot()` helper in this function.
- No product C source changes are part of this checker correction.

## Verification boundary

- Detect-internet run `#53176436158`, exact push SHA `40f462963012c5adcab1de60bf2491b1a81b21ff`: five preceding C/source checks PASS; final embedded contract failed at the stale MAN snapshot anchor with `ValueError: substring not found`.
- XY-C1 run `#53176435877` on the same product SHA: Build XY-C1, TRX verification and artifact upload all PASS. This does not verify later source SHAs.
- Wireless DBDC `#53176435925` on the same product SHA: JCG-836PRO/MT7615 passed; JCG-Q10Pro/MT7915 was IN_PROGRESS at the last observation. Recheck; do not block other work.
- Exact-head Firewall Startup Stability `#53177001357` and AI handoff docs `#53177001408` PASS on `11d844e730b30dd87f887dc49cf16ac358e54bbf`; current-head exact push Actions were green for all 10 returned runs.
- Local host tests NOT RUN (no checkout). Target L3 evidence above is SHA-scoped; L4 physical-router validation NOT VERIFIED.

## Exact first action for the next GPT

1. Inspect the new main SHA's detect-internet workflow, AI handoff documentation and workflow-size guard runs; read the complete job log if any fails. Confirm the obsolete-anchor assertion and ordering check pass.
2. Recheck DBDC run `#53176435925` for completion on its original SHA.
3. Once the checker slice is green, continue the roadmap's P1 RC/PID 1 startup-result propagation and service-lifecycle review. Start with a caller-backed status/errno/cleanup defect outside the already closed WAN snapshot and AP-selector slices; do not repeat their audits.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional.

Every GPT must inspect the live repository state and exact-head relevant Actions before ending. Record material changes such as a relevant exact-head Action changing from PENDING to PASS or FAIL. Before context exhaustion, finish the current safe slice, verify its exact commit SHA and relevant Actions, and leave the next task explicit. If all checkpoint facts and the first action are already accurate, explicitly conclude the check with no file change and no commit.

## Continuous execution rules

- Each logical task uses one atomic main commit: create all blobs, one complete tree and one commit, then update main using the expected SHA with a non-forced compare-and-swap. Never publish per-file partial commits. Preserve unchanged tree entries.
- PENDING is not a blocker for independent work. FAIL requires full-log diagnosis. Never claim unperformed tests, firmware artifacts or hardware checks.
- Recover once, then execute. Do not ask the user what to do next or request repeated authorization. Preserve the frozen backup and existing handoff archives byte-for-byte; do not create routine snapshots or no-op commits.
