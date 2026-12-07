# SESSION HANDOFF

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`.
- Live `main` immediately before this atomic SQM state-lifecycle fix: `83247cda9e3e5c32a3a9bebb4ddd5ca82d1ef362`; the current product-source baseline includes the concurrent FRP executable-identity correction.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807` (verified unchanged; never modify).
- Root `dev_log.md` had 92 dated entries before this commit and will have 93 after it; the 120-entry rotation ceiling is not near.
- All changes use the GitHub Git data API. No local checkout/compiler is available; local shell tests and firmware compilation are NOT RUN.

## Active task

- SQM QoS startup had a confirmed recovery-state gap: `start-sqm` changed qdiscs before persisting the stop-state snapshot; if partial startup cleanup failed, its status was ignored and the marker was deleted.
- This atomic slice changes `write_state_file()` to write a complete mode-0600 snapshot through a bounded exclusive sibling temp + `mv -fT`, and publish it before `sqm_start()`. A failed state write now aborts before kernel changes. Failed-start rollback deletes the marker only on successful cleanup; failed cleanup retains it for later serialized stop/restart.
- Regressions cover atomic write/rename failures preserving the previous complete snapshot, temp-name collisions, write-before-start ordering, failed rollback marker retention, and production source contracts. Exact-SHA Actions for the resulting commit are pending; no local execution is claimed.
- AliDDNS checker correction `9b6f1d54607ae26b8b9ffcbb0924667d491254d8` passed AliDDNS run #47733391480 and AI handoff run #47733391374. Its older stale-checker failure on `fd7766e` is superseded.

## Completed engineering slices

1. WAN6 SIT route-record validation compile fix: `047c577624445491598709c9f8470250e8a3a3d8`.
2. DHCPv6 detached-launch readiness/rollback: `fed9ca408edae62aa60c668694d2e03575e739a6`, with checker repairs `8cdaabed5c223d40479e3ff009cc991d15df10c9`, `0c0cfa05e3bc6c48a45795d18468f75bb2dc27a6`, `8255d69ed0783caf140a25181df9d32eaed1e7cd`, `baf322733249633ea8a4bbd8c54e575ce6062b22`.
3. Bridge hotplug teardown race fix: `6f83d50a800c923b39ce81a0ac938210164e7d37`.
4. WAN teardown / IRQ / docs contract follow-ups: `78abf152542f485e5deec9236d80ecb773c5bb9a`, `3d5c3d68962995197cedbcddacb9263830b2c61d`, `ba908e959e0839ddc1c611194c7c34eb797c52b1`, `5bd1449e68ec919045f9a33c32e62e7667b5497b`.
5. DNS Forwarder strict NVRAM enable-selector validation and regression coverage: `2b0542f4d756e164471fd3f23ea1fe2ffa42ad95`, checker-scope correction `e4258f8cae4199a32542783b2d24ba60a3b914d4`, and exact loop-assertion correction `b5d12a981eca7bbd97d4d7227f9109464cbf9a2c`.
6. Mediatek Ethernet DMA teardown safety: `6d3a61eccd09ec14fa7de6752cbcc21d6f64032d`; if reset plus quiescence cannot be proven, DMA backing memory is not freed. The matching workflow checker count was corrected in `719a405616e7c81428e1646136d9de92ddae8982`.
7. SmartDNS process identity no longer depends on the unavailable BusyBox readlink applet: `9763c70a65dd931711924a06b63fa01506e1e2c9`, followed by checker/test updates `183a64805a75f935da56150b9b00df82a4d6bc4b`.
8. Wing/ipt2socks process identity now uses BusyBox-compatible stat-based executable identity rather than readlink: `fe39854e6c992ac0f53568e67eeaea7f331f7a85`.
9. FRP lifecycle implementation and regression follow-up: inspect the latest exact-head workflow for commit `bbd1df33c914244100ed18558ce606beaea2eb6c`; its subsequent fixture repair is `0b57b01ea7d12dc95955787e848ccc731490cf54`.

## Verification boundary

- AliDDNS signed API transport #47733391480 and AI handoff docs #47733391374: **PASS** on exact SHA `9b6f1d54607ae26b8b9ffcbb0924667d491254d8`.
- On exact source SHA `83247cda9e3e5c32a3a9bebb4ddd5ca82d1ef362`: Process lifecycle inventory #47733538894 **PASS**; FRP asynchronous startup #47733538809 **PASS**; HTTPD #47733538773 **PASS**.
- XY-C1 Firmware Validation #47733538788 was **IN_PROGRESS** on `83247cda9e3e5c32a3a9bebb4ddd5ca82d1ef362` at last inspection; Build was still running and TRX/artifact completion was not confirmed. This is not an L3 PASS.
- The new SQM source/checker/test commit needs exact-head SQM QoS and applicable Process/AI/XY validation. No local shell run or local MIPS build was performed. Firmware L3 requires Build, TRX and non-empty artifact upload on one exact production SHA; physical-router L4 remains NOT VERIFIED.

## Cross-session execution mandate

Recover once, then execute. Use one atomic main commit per logical slice. For a multi-file change, create every blob, one complete Git tree and one commit, then update main with `force:false` and `expected_sha` equal to the fetched parent. Never force-push, never modify the frozen backup, and never split one logical change into partial file commits. On PASS continue; on FAIL inspect logs and repair; on PENDING continue independent work.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Before context exhaustion, inspect live main and the frozen backup, current production-source baseline, active task, exact-SHA Actions, validation boundaries and blockers. If the current facts and exact first action are already accurate, explicitly conclude the check with no file change and do not create a no-op commit.

## Exact first action for the next GPT

1. Fetch live `main` and frozen backup refs; verify the backup remains `72f4f157a084f8184b9597ca5bf334b8080e5807`.
2. Inspect the exact-head SQM QoS and AI handoff Actions for the resulting commit. Diagnose any failed state-writer, startup-order or source-contract step from job logs.
3. Revisit XY-C1 #47733538788 and any Process run attached to `83247cda9e3e5c32a3a9bebb4ddd5ca82d1ef362`; pending firmware work does not block independent changes.
4. Continue a distinct caller-backed defect from the live roadmap. Use one complete Git tree + commit and non-forced expected-SHA main update per logical slice, then inspect Actions for the exact resulting SHA.
5. Update handoff facts only when materially changed; do not claim local shell/firmware or physical-router results without evidence.

## Recent main-branch Actions

#47733391480 AliDDNS signed API transport security regression: completed/success on `9b6f1d54607ae26b8b9ffcbb0924667d491254d8`.
#47733391374 AI handoff documentation contract: completed/success on `9b6f1d54607ae26b8b9ffcbb0924667d491254d8`.
#47733538894 Process lifecycle inventory: completed/success on `83247cda9e3e5c32a3a9bebb4ddd5ca82d1ef362`.
#47733538809 FRP asynchronous startup lifecycle regression: completed/success on `83247cda9e3e5c32a3a9bebb4ddd5ca82d1ef362`.
#47733538773 HTTPD Authentication and Security Regression: completed/success on `83247cda9e3e5c32a3a9bebb4ddd5ca82d1ef362`.
#47733538788 XY-C1 Firmware Validation: in_progress on `83247cda9e3e5c32a3a9bebb4ddd5ca82d1ef362`; Build still running, TRX/artifact not verified.
