# SESSION HANDOFF

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`.
- Live `main` immediately before this AdGuardHome compatibility fix: `23d0e20837d5f76dc11ba98cd8648b86a0a46b05`.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807` (unchanged; never modify).
- Root `dev_log.md` had 93 dated records before this commit and will have 94 after it.
- No local checkout/compiler is available; local shell tests and firmware builds are NOT RUN.

## Active task

- AdGuardHome process identity had two external `readlink /proc/PID/exe` calls despite the XY-C1 BusyBox configuration disabling `CONFIG_READLINK`; this makes otherwise-live daemon identity checks UNKNOWN on firmware. Replaced them with enabled BusyBox `stat -c '%N'`, preserving exact procfs link path/target matching and second-sample execve race detection.
- Updated the host regression to simulate BusyBox stat output, assert the applet config, fail if production calls shell readlink, and cover PID reuse plus executable-symlink replacement between samples. Exact-head validation is pending.
- The preceding SQM lifecycle change `e4378e8440519a4de3d24ec61c94d481f4702d86` passed its dedicated SQM run #47734468453. A checker-only SQM contract repair `23d0e20837d5f76dc11ba98cd8648b86a0a46b05` fixed the stale rollback-order assertion; Process #47734850971 and XY-C1 #47734851999 reruns were in progress at last inspection.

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

- SQM QoS lifecycle #47734468453, AI handoff #47734468501 and Process lifecycle inventory #47734468472: **PASS** on `e4378e8440519a4de3d24ec61c94d481f4702d86`.
- Process lifecycle #47734468502 and XY-C1 #47734468538 failed on `e4378e8` because a shared firmware-update checker expected a standalone `sqm_stop` call. Checker-only follow-up `23d0e20837d5f76dc11ba98cd8648b86a0a46b05` updated the assertion; Process #47734850971 and XY-C1 #47734851999 were running on that SHA at the last check.
- The AdGuardHome BusyBox-stat identity replacement needs exact-head process-identity validation. No local shell test, MIPS build or physical-router test was run. Firmware L3 requires same-SHA Build + TRX + non-empty artifact; L4 remains NOT VERIFIED.

## Cross-session execution mandate

Recover once, then execute. Use one atomic main commit per logical slice. For a multi-file change, create every blob, one complete Git tree and one commit, then update main with `force:false` and `expected_sha` equal to the fetched parent. Never force-push, never modify the frozen backup, and never split one logical change into partial file commits. On PASS continue; on FAIL inspect logs and repair; on PENDING continue independent work.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Before context exhaustion, inspect live main and the frozen backup, current production-source baseline, active task, exact-SHA Actions, validation boundaries and blockers. If the current facts and exact first action are already accurate, explicitly conclude the check with no file change and do not create a no-op commit.

## Exact first action for the next GPT

1. Fetch live `main` and frozen backup; verify backup remains `72f4f157a084f8184b9597ca5bf334b8080e5807`.
2. Inspect exact-head AdGuardHome process-identity, Process lifecycle and XY-C1 Actions for this commit; diagnose any deterministic failure from the logs.
3. Check Process #47734850971 and XY-C1 #47734851999 on `23d0e208`; they were still running at last inspection.
4. Continue another distinct caller-backed stability/security defect with a full atomic Git tree/commit and expected-SHA non-forced update.
5. Do not claim local tests, firmware L3 or router L4 without evidence.

## Recent main-branch Actions

#47734468453 SQM QoS lifecycle: PASS on `e4378e8440519a4de3d24ec61c94d481f4702d86`.
#47734468501 AI handoff docs and #47734468472 Process inventory: PASS on `e4378e8440519a4de3d24ec61c94d481f4702d86`.
#47734468502 Process lifecycle and #47734468538 XY-C1: stale firmware-update/SQM checker assertion failed on `e4378e8`; XY build gate was not reached.
#23d0e208 checker-only SQM assertion repair: Process #47734850971 and XY-C1 #47734851999 were in progress at last check.
