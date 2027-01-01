# Cross-session execution mandate

## Current repository state

- Live `main` base before this indentation repair: `f784d518dcbd187dcfd39c9a6df396ce5e4dde11`.
- Product source baseline: `40f462963012c5adcab1de60bf2491b1a81b21ff`; it normalizes AP mode selectors at protected-listener boot/runtime service boundaries. UPnP checker follow-up is `11d844e730b30dd87f887dc49cf16ac358e54bbf`.
- Exact-head push Actions on `11d844e730b30dd87f887dc49cf16ac358e54bbf`: all 10 returned workflows PASS, including Firewall Startup #53177001357 and AI handoff docs #53177001408.
- Detect-internet workflow #53176436158 on product SHA `40f462963012c5adcab1de60bf2491b1a81b21ff` exposed a stale embedded contract: its C/policy tests passed, but the final check still required removed `wan_man_gateway_snapshot()` in `man_down_internal()`. Production uses `wan_man_gateway_route_snapshot_read(unit, &snapshot)` after monitor pause, status accumulation and logging.
- First correction commit `f784d518dcbd187dcfd39c9a6df396ce5e4dde11` changed the assertion anchor but accidentally lost the Python/YAML block indentation on three following lines. Detect workflow run #53178387379 failed before creating a job (the run was named after the workflow file and returned no jobs). This commit repairs the indentation while retaining the correct helper anchor and stale-helper rejection.
- The same product SHA `40f462963012c5adcab1de60bf2491b1a81b21ff` passed XY-C1 Build, TRX verification and artifact upload in run #53176435877. This L3 result applies to that production SHA only. Wireless DBDC #53176435925 remained in progress at the last check; recheck once.
- Frozen backup: `backup/pre-plugin-overhaul-2026-11-14` = `72f4f157a084f8184b9597ca5bf334b8080e5807`; read-only and unchanged.
- No local checkout, target cross-toolchain or physical router is available.

## Active task

### Finish the detect_internet MAN snapshot contract correction

- Keep the embedded source contract anchored to `snapshot_status = wan_man_gateway_route_snapshot_read(unit, &snapshot);`.
- Retain the monitor-pause -> status accumulation -> error log -> coherent snapshot ordering check.
- Explicitly reject `wan_man_gateway_snapshot()` in `man_down_internal()`.
- Preserve the Python indentation inside the YAML `run: |` block (10-space workflow indentation for every embedded Python statement).
- No product C source changes are part of this checker repair.

## Verification boundary

- Original detect-internet run #53176436158 on `40f462963012c5adcab1de60bf2491b1a81b21ff`: GNU89 signal policy, endpoint, EINTR, daemon-readiness and NVRAM retry tests PASS; final source contract failed at the obsolete MAN snapshot anchor.
- First correction run #53178387379 on `f784d518dcbd187dcfd39c9a6df396ce5e4dde11`: failed before a job was created; the workflow file was mis-indented and the API returned no jobs. Do not count it as a source test.
- XY-C1 #53176435877 on product SHA `40f462963012c5adcab1de60bf2491b1a81b21ff`: Build, TRX verification and artifact upload PASS.
- On `f784d518dcbd187dcfd39c9a6df396ce5e4dde11`, workflow-size #53178389996, HTTPD #53178390025, MiniUPnP, AI handoff #53178389992, 802.1x and other triggered workflows were PENDING/IN_PROGRESS at last observation; inspect their exact-head state after this repair. The detect-internet workflow itself needs fresh validation.
- Local tests NOT RUN (no checkout). Target L3 evidence is SHA-scoped; L4 physical-router validation NOT VERIFIED.

## Exact first action for the next GPT

1. Inspect every push workflow attached to the resulting commit, especially detect-internet, AI handoff docs and workflow-size guard. For detect-internet, verify a real job is created, the embedded Python contract completes, and inspect the complete log if it fails.
2. Recheck DBDC run #53176435925 for completion on its original SHA.
3. Once the checker is green, resume P1 RC/PID 1 startup-result propagation and service-lifecycle review. Start with a caller-backed status/errno/cleanup defect outside the already closed WAN snapshot and AP-selector slices.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional.

Every GPT must inspect the live repository state and exact-head relevant Actions before ending. Record material changes such as a relevant exact-head Action changing from PENDING to PASS or FAIL. Before context exhaustion, finish the current safe slice, verify its exact commit SHA and relevant Actions, and leave the next task explicit. If all checkpoint facts and the first action are already accurate, explicitly conclude the check with no file change and no commit.

## Continuous execution rules

- Each logical task uses one atomic main commit: create all blobs, one complete tree and one commit, then update main using the expected SHA with a non-forced compare-and-swap. Never publish per-file partial commits. Preserve unchanged tree entries.
- PENDING is not a blocker for independent work. FAIL requires full-log diagnosis. Never claim unperformed tests, firmware artifacts or hardware checks.
- Recover once, then execute. Do not ask the user what to do next or request repeated authorization. Preserve the frozen backup and existing handoff archives byte-for-byte; do not create routine snapshots or no-op commits.
